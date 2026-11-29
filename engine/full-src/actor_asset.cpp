#include "actor_asset.h"

#include <algorithm>
#include <cmath>
#include <cstring>
#include <fstream>
#include <limits>
#include <stdexcept>
#include <utility>

namespace hp1native {
namespace {

struct Reader {
    const std::vector<std::uint8_t>& data;
    std::size_t position, end;
    void need(std::size_t bytes) const {
        if (position > end || bytes > end - position)
            throw std::runtime_error("Truncated actor data at WAD offset " + std::to_string(position));
    }
    void skip(std::size_t bytes) { need(bytes); position += bytes; }
    std::uint16_t u16() {
        need(2); const auto value = static_cast<std::uint16_t>(data[position] | (data[position + 1] << 8));
        position += 2; return value;
    }
    std::int16_t i16() { return static_cast<std::int16_t>(u16()); }
    std::uint32_t u32() {
        need(4); std::uint32_t value = 0;
        for (unsigned i = 0; i < 4; ++i) value |= static_cast<std::uint32_t>(data[position + i]) << (8 * i);
        position += 4; return value;
    }
    std::vector<std::uint8_t> bytes(std::size_t count) {
        need(count);
        std::vector<std::uint8_t> result(data.begin() + static_cast<std::ptrdiff_t>(position),
                                       data.begin() + static_cast<std::ptrdiff_t>(position + count));
        position += count; return result;
    }
};

std::uint32_t bounded_count(Reader& input, std::uint32_t limit, const char* name) {
    const auto value = input.u32();
    if (value > limit) throw std::runtime_error(std::string(name) + " exceeds the actor loader limit");
    return value;
}

std::uint32_t header_u32(const std::array<std::uint8_t, 0x68>& header, std::size_t offset) {
    std::uint32_t result = 0;
    for (unsigned i = 0; i < 4; ++i) result |= static_cast<std::uint32_t>(header[offset + i]) << (8 * i);
    return result;
}

std::uint16_t header_u16(const std::array<std::uint8_t, 0x68>& header, std::size_t offset) {
    return static_cast<std::uint16_t>(header[offset] | (header[offset + 1] << 8));
}

Reader section(const std::vector<std::uint8_t>& data, const char* wanted, ActorSourceSpan& span) {
    if (data.size() < 12 || std::memcmp(data.data() + 4, "XSPT", 4) != 0)
        throw std::runtime_error("Expected a standard Europe HP1 WAD section chain");
    Reader chain{data, 4, data.size()};
    for (unsigned i = 0; i < 128 && chain.position < chain.end; ++i) {
        chain.need(8);
        const std::size_t tag = chain.position;
        chain.skip(4); const auto size = chain.u32();
        chain.need(size);
        if (std::memcmp(data.data() + tag, wanted, 4) == 0) {
            span.offset = static_cast<std::uint32_t>(chain.position); span.bytes = size;
            return {data, chain.position, chain.position + size};
        }
        if (std::memcmp(data.data() + tag, " DNE", 4) == 0) break;
        chain.skip(size);
    }
    throw std::runtime_error(std::string("Missing WAD section ") + wanted);
}

std::vector<ActorTexture> read_textures(const std::vector<std::uint8_t>& data) {
    ActorSourceSpan unused;
    auto input = section(data, "XSPT", unused);
    const auto flags = input.u32();
    if ((flags & 4u) != 0) {
        if ((flags & 16u) != 0) input.skip(static_cast<std::size_t>(bounded_count(input, 32, "Title count")) * 48);
        else input.skip(32);
        input.skip(2052);
    }
    const auto count = bounded_count(input, 16384, "Texture count");
    const auto rows = input.u32();
    if (count < 16 || rows > 4) throw std::runtime_error("Invalid HP1 texture metadata header");
    input.need(static_cast<std::size_t>(count) * 12);
    std::vector<ActorTexture> textures(count - 16);
    for (auto& texture : textures) {
        const auto record = input.bytes(12);
        std::copy(record.begin(), record.end(), texture.raw.begin());
        const auto page = static_cast<std::uint16_t>(record[6] | (record[7] << 8));
        if ((page & 0xfe00u) != 0) throw std::runtime_error("Unsupported texture page flags");
        const unsigned ratio = (page & 0x100u) != 0 ? 4u : (page & 0x80u) != 0 ? 2u : 1u;
        const unsigned column = page & 3u;
        const unsigned row = ((page & 4u) >> 1) + ((page & 16u) >> 4);
        const unsigned top_left = (record[0] > record[4] ? 1u : 0u) + (record[1] > record[9] ? 2u : 0u);
        const unsigned xs[4] = {record[0], record[4], record[8], record[10]};
        const unsigned ys[4] = {record[1], record[5], record[9], record[11]};
        const unsigned correction = xs[top_left] * (ratio - 1);
        for (unsigned i = 0; i < 4; ++i) {
            const auto x = (xs[i] + correction + 256 * column + 1u) & ~1u;
            const auto y = (ys[i] + 256 * row + 1u) & ~1u;
            if (x > 1024 || y > 1024) throw std::runtime_error("Texture UV lies outside the derived atlas");
            texture.uv[i] = {static_cast<float>(x) / 1024.0f, static_cast<float>(y) / 1024.0f};
        }
    }
    return textures;
}

std::vector<ActorPoint> read_points(Reader& input, std::uint32_t count, std::uint32_t& groups) {
    input.need(static_cast<std::size_t>(count) * 8);
    std::vector<ActorPoint> result(count);
    groups = 0;
    for (auto& point : result) {
        for (auto& coordinate : point.position) coordinate = input.i16();
        point.countdown = input.u16(); point.group = groups;
        if (point.countdown == 0) throw std::runtime_error("Zero actor vertex group countdown");
        if (point.countdown == 1) ++groups;
    }
    if (!result.empty() && result.back().countdown != 1)
        throw std::runtime_error("Actor vertex group is not terminated");
    if (groups > 256) throw std::runtime_error("Too many actor vertex groups");
    return result;
}

ActorModel read_model(Reader& input, std::size_t texture_count) {
    ActorModel model;
    model.source.offset = static_cast<std::uint32_t>(input.position);
    const auto raw_header = input.bytes(model.raw_header.size());
    std::copy(raw_header.begin(), raw_header.end(), model.raw_header.begin());
    const auto vertices = header_u32(model.raw_header, 0x48);
    const auto faces = header_u32(model.raw_header, 0x54);
    if (vertices > 65535 || faces > 65535) throw std::runtime_error("Actor model counts exceed loader limits");
    model.vertices = read_points(input, vertices, model.group_count);
    std::uint32_t normal_groups = 0;
    model.normals = read_points(input, vertices, normal_groups);
    if (normal_groups != model.group_count) throw std::runtime_error("Actor vertex/normal group mismatch");
    input.need(static_cast<std::size_t>(faces) * 20);
    model.faces.resize(faces);
    for (auto& face : model.faces) {
        for (auto& value : face.normal) value = input.i16();
        face.countdown = input.u16();
        for (auto& vertex : face.vertices) vertex = input.u16();
        face.texture = input.u16(); face.flags = input.u16();
        if (!face.countdown || face.texture >= texture_count) throw std::runtime_error("Actor face group/texture out of range");
        for (unsigned i = 0; i < (face.quad() ? 4u : 3u); ++i)
            if (face.vertices[i] >= vertices) throw std::runtime_error("Actor face vertex out of range");
    }
    const std::size_t extended_count = static_cast<std::size_t>(header_u16(model.raw_header, 0x5c)) +
        header_u16(model.raw_header, 0x5e) + header_u16(model.raw_header, 0x60);
    model.extended_records = input.bytes(extended_count * 32);
    model.source.bytes = static_cast<std::uint32_t>(input.position - model.source.offset);
    return model;
}

std::vector<std::uint32_t> words(Reader& input, std::uint32_t count) {
    input.need(static_cast<std::size_t>(count) * 4);
    std::vector<std::uint32_t> result(count);
    for (auto& value : result) value = input.u32();
    return result;
}

ActorAnimation read_animation(Reader& input, std::size_t& total_group_samples) {
    ActorAnimation animation;
    animation.source.offset = static_cast<std::uint32_t>(input.position);
    for (auto& word : animation.raw_header) word = input.u32();
    const auto flag_count = animation.raw_header[0];
    animation.total_frames = animation.raw_header[2];
    animation.group_count = animation.raw_header[6];
    animation.matrix_format = animation.raw_header[8] == 0;
    animation.stored_frames = animation.matrix_format ? animation.total_frames : animation.raw_header[8];
    if (!animation.total_frames || animation.total_frames > 65535 || !animation.group_count ||
        animation.group_count > 256 || !animation.stored_frames || animation.stored_frames > 65535 ||
        flag_count > 65535) throw std::runtime_error("Animation header count outside loader limits");
    const auto group_samples = static_cast<std::size_t>(animation.group_count) * animation.stored_frames;
    if (group_samples > 1000000 || total_group_samples > 1000000 - group_samples)
        throw std::runtime_error("Archive animation memory budget exceeded");
    total_group_samples += group_samples;
    animation.flags = words(input, flag_count);
    if (animation.raw_header[3] == 0) {
        input.need(static_cast<std::size_t>(animation.total_frames) * 8);
        animation.additional_frame_table.resize(animation.total_frames);
        for (auto& pair : animation.additional_frame_table) { pair[0] = input.u32(); pair[1] = input.u32(); }
    }
    animation.frame_table = words(input, animation.total_frames);
    animation.stored_frame_table = words(input, animation.raw_header[8]);
    input.need(group_samples * (animation.matrix_format ? 24 : 16));
    animation.samples.resize(animation.stored_frames);
    for (std::size_t i = 0; i < animation.samples.size(); ++i) {
        auto& frame = animation.samples[i]; frame.resize(animation.group_count);
        for (auto& group : frame) {
            const unsigned rotation_words = animation.matrix_format ? 9u : 4u;
            for (unsigned j = 0; j < rotation_words; ++j) group.rotation[j] = input.i16();
            for (auto& coordinate : group.translation) coordinate = input.i16();
            group.raw_frame_index = animation.matrix_format ? static_cast<std::uint16_t>(i) : input.u16();
        }
    }
    animation.sample_indices_valid = true;
    if (!animation.matrix_format) {
        for (std::uint32_t group = 0; group < animation.group_count; ++group)
            for (std::size_t frame = 0; frame < animation.samples.size(); ++frame) {
                const auto time = animation.samples[frame][group].raw_frame_index;
                if (time >= animation.total_frames || (frame && time <= animation.samples[frame - 1][group].raw_frame_index))
                    animation.sample_indices_valid = false;
            }
    }
    animation.source.bytes = static_cast<std::uint32_t>(input.position - animation.source.offset);
    return animation;
}

struct Transform { std::array<double, 9> rotation{}; std::array<double, 3> translation{}; };

std::array<double, 4> quaternion(const ActorGroupSample& sample) {
    std::array<double, 4> result{};
    double length = 0;
    for (unsigned i = 0; i < 4; ++i) { result[i] = sample.rotation[i]; length += result[i] * result[i]; }
    if (length == 0) throw std::runtime_error("Animation contains a zero quaternion");
    length = std::sqrt(length);
    for (auto& component : result) component /= length;
    return result;
}

Transform transform(const ActorAnimation& animation, std::uint32_t group,
                    std::uint32_t first, std::uint32_t second, double alpha) {
    if (first >= animation.samples.size() || second >= animation.samples.size() || group >= animation.group_count)
        throw std::runtime_error("Requested animation sample/group is out of range");
    const auto& a = animation.samples[first][group];
    const auto& b = animation.samples[second][group];
    Transform result;
    for (unsigned i = 0; i < 3; ++i) result.translation[i] = (1.0 - alpha) * a.translation[i] + alpha * b.translation[i];
    if (animation.matrix_format) {
        if (first != second && alpha != 0.0 && alpha != 1.0)
            throw std::runtime_error("Old matrix animation interpolation is not implemented");
        const auto& sample = alpha == 1.0 ? b : a;
        // Argonaut's old matrix parser transposes the raw matrix, then row-multiplies vertices.
        for (unsigned r = 0; r < 3; ++r) for (unsigned c = 0; c < 3; ++c)
            result.rotation[r * 3 + c] = sample.rotation[c * 3 + r] / 4096.0;
        return result;
    }
    auto q = quaternion(a);
    if (first != second) {
        auto qb = quaternion(b);
        double dot = 0;
        for (unsigned i = 0; i < 4; ++i) dot += q[i] * qb[i];
        if (dot < 0) { for (auto& component : qb) component = -component; dot = -dot; }
        dot = std::clamp(dot, -1.0, 1.0);
        double first_weight = 1.0 - alpha, second_weight = alpha;
        if (dot < 0.9995) {
            const double angle = std::acos(dot), sine = std::sin(angle);
            first_weight = std::sin((1.0 - alpha) * angle) / sine;
            second_weight = std::sin(alpha * angle) / sine;
        }
        double length = 0;
        for (unsigned i = 0; i < 4; ++i) { q[i] = first_weight * q[i] + second_weight * qb[i]; length += q[i] * q[i]; }
        length = std::sqrt(length);
        for (auto& component : q) component /= length;
    }
    const double w = q[0], x = q[1], y = q[2], z = q[3];
    result.rotation = {1 - 2 * (y*y + z*z), 2 * (x*y - z*w), 2 * (x*z + y*w),
                       2 * (x*y + z*w), 1 - 2 * (x*x + z*z), 2 * (y*z - x*w),
                       2 * (x*z - y*w), 2 * (y*z + x*w), 1 - 2 * (x*x + y*y)};
    return result;
}

ActorRenderMesh build_mesh(const ActorArchive& archive, const ActorModel& model,
                          const std::vector<Transform>& transforms) {
    std::vector<std::array<float, 3>> positions(model.vertices.size());
    for (std::size_t i = 0; i < model.vertices.size(); ++i) {
        const auto& vertex = model.vertices[i]; const auto& pose = transforms.at(vertex.group);
        for (unsigned c = 0; c < 3; ++c) {
            double value = pose.translation[c];
            for (unsigned r = 0; r < 3; ++r) value += vertex.position[r] * pose.rotation[r * 3 + c];
            positions[i][c] = static_cast<float>(value / 1024.0 * (c == 1 ? -1.0 : 1.0));
        }
    }
    ActorRenderMesh mesh;
    mesh.vertices.reserve(model.faces.size() * 4); mesh.indices.reserve(model.faces.size() * 6);
    const unsigned perimeter[4] = {1, 0, 2, 3};
    for (const auto& face : model.faces) {
        const auto base = static_cast<std::uint32_t>(mesh.vertices.size());
        for (unsigned corner = 0; corner < (face.quad() ? 4u : 3u); ++corner) {
            const auto original = perimeter[corner];
            const auto& position = positions.at(face.vertices[original]);
            const auto& uv = archive.textures.at(face.texture).uv[original];
            mesh.vertices.push_back({position[0], position[1], position[2], uv[0], uv[1]});
        }
        mesh.indices.insert(mesh.indices.end(), {base, base + 1, base + 2});
        mesh.triangle_textures.push_back(face.texture); mesh.triangle_flags.push_back(face.flags);
        if (face.quad()) {
            mesh.indices.insert(mesh.indices.end(), {base, base + 2, base + 3});
            mesh.triangle_textures.push_back(face.texture); mesh.triangle_flags.push_back(face.flags);
        }
    }
    return mesh;
}

const ActorModel& compatible_model(const ActorArchive& archive, std::uint32_t model,
                                   std::uint32_t animation) {
    if (model >= archive.models.size() || animation >= archive.animations.size())
        throw std::runtime_error("Actor model or animation selection out of range");
    if (archive.models[model].group_count != archive.animations[animation].group_count)
        throw std::runtime_error("Selected model and animation have different vertex group counts");
    return archive.models[model];
}

} // namespace

bool load_actor_archive(const std::filesystem::path& wad, ActorArchive& out, std::string& error) {
    error.clear();
    try {
        std::ifstream file(wad, std::ios::binary | std::ios::ate);
        if (!file) throw std::runtime_error("Cannot open actor WAD");
        const auto length = file.tellg();
        if (length < 12 || length > 256 * 1024 * 1024) throw std::runtime_error("Actor WAD size outside loader limits");
        std::vector<std::uint8_t> data(static_cast<std::size_t>(length));
        file.seekg(0); file.read(reinterpret_cast<char*>(data.data()), static_cast<std::streamsize>(data.size()));
        if (!file) throw std::runtime_error("Cannot read the complete actor WAD");
        ActorArchive next;
        next.source = wad; next.textures = read_textures(data);
        auto input = section(data, "XSPD", next.dpsx);
        input.skip(8 + 2048);
        const auto model_count = bounded_count(input, 1024, "Model count");
        next.models.reserve(model_count);
        for (std::uint32_t i = 0; i < model_count; ++i) next.models.push_back(read_model(input, next.textures.size()));
        const auto animation_count = bounded_count(input, 4096, "Animation count");
        next.animations.reserve(animation_count);
        std::size_t group_samples = 0;
        for (std::uint32_t i = 0; i < animation_count; ++i) next.animations.push_back(read_animation(input, group_samples));
        out = std::move(next); return true;
    } catch (const std::exception& exception) { error = exception.what(); return false; }
}

bool blend_actor_samples(const ActorArchive& archive, std::uint32_t model,
        std::uint32_t animation, std::uint32_t first, std::uint32_t second, float alpha,
        ActorRenderMesh& out, std::string& error) {
    error.clear();
    try {
        if (!std::isfinite(alpha) || alpha < 0 || alpha > 1) throw std::runtime_error("Pose alpha must be finite and 0..1");
        const auto& selected_model = compatible_model(archive, model, animation);
        const auto& selected_animation = archive.animations[animation];
        std::vector<Transform> transforms; transforms.reserve(selected_model.group_count);
        for (std::uint32_t group = 0; group < selected_model.group_count; ++group)
            transforms.push_back(transform(selected_animation, group, first, second, alpha));
        auto next = build_mesh(archive, selected_model, transforms); out = std::move(next); return true;
    } catch (const std::exception& exception) { error = exception.what(); return false; }
}

bool pose_actor_bind(const ActorArchive& archive, std::uint32_t model,
        ActorRenderMesh& out, std::string& error) {
    error.clear();
    try {
        if (model >= archive.models.size()) throw std::runtime_error("Actor model selection out of range");
        const auto& selected_model = archive.models[model];
        std::vector<Transform> transforms(selected_model.group_count);
        for (auto& transform : transforms)
            transform.rotation = {1, 0, 0, 0, 1, 0, 0, 0, 1};
        auto next = build_mesh(archive, selected_model, transforms);
        out = std::move(next); return true;
    } catch (const std::exception& exception) { error = exception.what(); return false; }
}

bool pose_actor_sample(const ActorArchive& archive, std::uint32_t model,
        std::uint32_t animation, std::uint32_t sample, ActorRenderMesh& out, std::string& error) {
    return blend_actor_samples(archive, model, animation, sample, sample, 0, out, error);
}

bool pose_actor_frame(const ActorArchive& archive, std::uint32_t model,
        std::uint32_t animation, float frame, ActorRenderMesh& out, std::string& error) {
    error.clear();
    try {
        const auto& selected_model = compatible_model(archive, model, animation);
        const auto& clip = archive.animations[animation];
        if (!std::isfinite(frame) || frame < 0 || frame > static_cast<float>(clip.total_frames - 1))
            throw std::runtime_error("Frame coordinate outside the selected clip");
        if (!clip.sample_indices_valid) throw std::runtime_error("Raw group sample indices do not form a valid timeline");
        std::vector<Transform> transforms; transforms.reserve(clip.group_count);
        for (std::uint32_t group = 0; group < clip.group_count; ++group) {
            auto time = [&](std::uint32_t sample) {
                return clip.matrix_format ? static_cast<float>(sample) :
                    static_cast<float>(clip.samples[sample][group].raw_frame_index);
            };
            std::uint32_t second = 0;
            while (second < clip.samples.size() && time(second) < frame) ++second;
            if (second == 0) transforms.push_back(transform(clip, group, 0, 0, 0));
            else if (second == clip.samples.size()) transforms.push_back(transform(clip, group, second - 1, second - 1, 0));
            else {
                const auto first = second - 1;
                const double alpha = (frame - time(first)) / (time(second) - time(first));
                transforms.push_back(transform(clip, group, first, second, alpha));
            }
        }
        auto next = build_mesh(archive, selected_model, transforms); out = std::move(next); return true;
    } catch (const std::exception& exception) { error = exception.what(); return false; }
}

} // namespace hp1native
