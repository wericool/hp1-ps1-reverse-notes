#include "level_records.h"

#include <algorithm>
#include <cstring>
#include <fstream>
#include <new>
#include <utility>

namespace hp1native { namespace {

struct ParseFailure { LevelRecordsStatus status; std::uint32_t offset; const char* stage; };
std::uint16_t le16(const std::uint8_t* p) {
    return std::uint16_t(p[0]) | (std::uint16_t(p[1]) << 8);
}
std::uint32_t le32(const std::uint8_t* p) {
    return std::uint32_t(p[0]) | (std::uint32_t(p[1]) << 8) |
           (std::uint32_t(p[2]) << 16) | (std::uint32_t(p[3]) << 24);
}
std::int32_t signed32(std::uint32_t v) {
    const std::int64_t n = v <= 0x7FFFFFFFu ? std::int64_t(v) : std::int64_t(v) - 0x100000000ll;
    return static_cast<std::int32_t>(n);
}
struct Reader {
    const std::uint8_t* bytes; std::size_t size, position = 0; std::uint32_t file_base = 0;
    void reject(LevelRecordsStatus status, const char* stage, std::size_t at) const {
        throw ParseFailure{status, file_base + static_cast<std::uint32_t>(at), stage};
    }
    void require(std::size_t length, const char* stage) const {
        if (length > size - position) reject(LevelRecordsStatus::Truncated, stage, position);
    }
    LevelByteRange skip(std::uint64_t length, const char* stage) {
        if (length > size - position) reject(LevelRecordsStatus::Truncated, stage, position);
        const auto range = LevelByteRange{static_cast<std::uint32_t>(position), static_cast<std::uint32_t>(length)};
        position += static_cast<std::size_t>(length); return range;
    }
    std::uint32_t u32(const char* stage) {
        require(4, stage); const auto value = le32(bytes + position); position += 4; return value;
    }
    void count(std::uint32_t n, std::uint32_t maximum, const char* stage) const {
        if (n > maximum) reject(LevelRecordsStatus::InvalidCount, stage, position);
    }
    void scene_count(std::uint32_t n, std::uint32_t expected, const char* stage) const {
        if (n != expected) reject(LevelRecordsStatus::UnsupportedScene, stage, position);
    }
};
LevelSourcePose pose(const std::uint8_t* p) {
    LevelSourcePose result;
    for (std::size_t i = 0; i < 3; ++i) {
        result.rotation[i] = le16(p + 2 * i);
        result.position[i] = signed32(le32(p + 8 + 4 * i));
    }
    result.rotation_padding = le16(p + 6); result.position_padding = le32(p + 20);
    return result;
}
LevelModelRecord model_header(Reader& r, bool terrain) {
    LevelModelRecord result; result.terrain = terrain;
    result.header = r.skip(result.raw_header.size(), "model_header");
    std::copy_n(r.bytes + result.header.offset, result.raw_header.size(), result.raw_header.begin());
    const auto* h = result.raw_header.data();
    result.vertices = le32(h + 72); result.faces = le32(h + 84);
    result.bound_records = std::uint32_t(le16(h + 92)) + le16(h + 94) + le16(h + 96);
    if (result.vertices > 65536 || result.faces > 65536)
        r.reject(LevelRecordsStatus::InvalidModel, "model_counts", result.header.offset);
    return result;
}
void model_data(Reader& r, LevelModelRecord& m) {
    const auto begin = r.position;
    m.vertex_data = r.skip(std::uint64_t(m.vertices) * 8, "model_vertices");
    if (!m.terrain) m.normal_data = r.skip(std::uint64_t(m.vertices) * 8, "model_normals");
    m.face_data = r.skip(std::uint64_t(m.faces) * (m.terrain ? 12 : 20), "model_faces");
    m.bound_data = r.skip(std::uint64_t(m.bound_records) * 32, "model_bounds");
    m.data = {static_cast<std::uint32_t>(begin), static_cast<std::uint32_t>(r.position - begin)};
}
LevelAnimationRecord animation(Reader& r) {
    const auto begin = r.position; LevelAnimationRecord a;
    const auto header = r.skip(a.raw_header.size(), "animation_header");
    std::copy_n(r.bytes + header.offset, a.raw_header.size(), a.raw_header.begin());
    const auto* h = a.raw_header.data();
    a.trigger_count = le32(h); a.total_frames = le32(h + 8);
    const auto additional = le32(h + 12);
    a.vertex_groups = le32(h + 24); a.stored_frames_header = le32(h + 32);
    if (!a.total_frames || a.total_frames > 4096 || a.vertex_groups > 256 ||
        a.trigger_count > 4096 || additional > 1 || a.stored_frames_header > a.total_frames)
        r.reject(LevelRecordsStatus::InvalidAnimation, "animation_counts", begin);
    a.has_position_deltas = additional == 0;
    a.quaternion_frames = a.stored_frames_header != 0;
    a.stored_frames = a.quaternion_frames ? a.stored_frames_header : a.total_frames;
    a.triggers = r.skip(std::uint64_t(a.trigger_count) * 4, "animation_triggers");
    if (a.has_position_deltas)
        a.position_deltas = r.skip(std::uint64_t(a.total_frames) * 8, "animation_deltas");
    a.frame_info = r.skip(std::uint64_t(a.total_frames) * 4, "animation_frame_info");
    a.stored_frame_info = r.skip(std::uint64_t(a.stored_frames_header) * 4, "animation_stored_info");
    a.poses = r.skip(std::uint64_t(a.stored_frames) * a.vertex_groups * (a.quaternion_frames ? 16 : 24),
                     "animation_poses");
    a.entire = {static_cast<std::uint32_t>(begin), static_cast<std::uint32_t>(r.position - begin)};
    return a;
}
void read_scripts(Reader& r, CastleHubLevelRecords& out) {
    const auto count = r.u32("script_count"); r.count(count, 65536, "script_count");
    out.scripts.reserve(count);
    for (std::uint32_t i = 0; i < count; ++i) {
        LevelScriptRecord s; s.length_offset = static_cast<std::uint32_t>(r.position);
        const auto words = r.u32("script_length"); r.count(words, 262144, "script_length");
        if (!words) r.reject(LevelRecordsStatus::InvalidCount, "empty_script", s.length_offset);
        s.payload = r.skip(std::uint64_t(words) * 4, "script_payload");
        s.words.reserve(words);
        for (std::uint32_t j = 0; j < words; ++j)
            s.words.push_back(le32(r.bytes + s.payload.offset + j * 4));
        out.scripts.push_back(std::move(s));
    }
}
void read_map(Reader& r, CastleHubLevelRecords& out) {
    out.level_offset = static_cast<std::uint32_t>(r.position);
    const auto model_count = r.u32("terrain_model_count"); r.count(model_count, 65536, "terrain_model_count");
    out.terrain_models.reserve(model_count);
    for (std::uint32_t i = 0; i < model_count; ++i) out.terrain_models.push_back(model_header(r, true));
    for (auto& m : out.terrain_models) model_data(r, m);
    out.local_pool_kib = r.u32("local_pool_size"); out.max_particles = r.u32("particle_count");
    const auto pieces = r.u32("level_piece_count"); r.count(pieces, 262144, "level_piece_count");
    const auto parameter_count = r.u32("parameter_count"); r.count(parameter_count, 65536, "parameter_count");
    out.parameters.reserve(parameter_count);
    for (std::uint32_t i = 0; i < parameter_count; ++i)
        out.parameters.push_back(signed32(r.u32("parameter_payload")));
    out.map_offset = static_cast<std::uint32_t>(r.position);
    const auto map = r.skip(out.raw_map_header.size(), "map_header");
    std::copy_n(r.bytes + map.offset, out.raw_map_header.size(), out.raw_map_header.begin());
    const auto* h = out.raw_map_header.data(); out.pieces = le32(h);
    const auto actor_count = le16(h + 4);
    out.polygon_list_size = le16(h + 6); out.max_actors = le16(h + 8); out.level_flags = le16(h + 10);
    out.map_cells = le32(h + 12); out.map_columns = le32(h + 16); out.map_rows = le32(h + 20);
    out.door_records = le16(h + 24); out.other_piece_records = le16(h + 26);
    const auto waypoint_count = le32(h + 32);
    r.count(actor_count, 65535, "actor_count");
    r.count(out.map_columns, 8192, "map_columns"); r.count(out.map_rows, 8192, "map_rows");
    if (out.pieces != pieces || out.map_cells != out.map_columns * out.map_rows || le32(h + 28) != 0)
        r.reject(LevelRecordsStatus::InvalidCount, "map_header_counts", map.offset);
    r.count(waypoint_count, 65536, "waypoint_count");
    // Validate grid's byte-offset references and piece links before skipping it.
    const auto grid = r.skip(std::uint64_t(out.map_cells) * 4, "map_grid");
    const auto links = r.skip(std::uint64_t(pieces) * 8, "map_piece_links");
    for (std::uint32_t i = 0; i < out.map_cells; ++i) {
        const auto value = le32(r.bytes + grid.offset + 4 * i);
        if (value != 0xFFFFFFFFu && ((value & 7) || value / 8 >= pieces))
            r.reject(LevelRecordsStatus::InvalidIndex, "grid_piece_offset", grid.offset + 4 * i);
    }
    for (std::uint32_t i = 0; i < pieces; ++i) {
        const auto* p = r.bytes + links.offset + i * 8;
        const auto next = le32(p + 4);
        if (le32(p) >= pieces || (next != 0xFFFFFFFFu && ((next & 7) || next / 8 >= pieces)))
            r.reject(LevelRecordsStatus::InvalidIndex, "piece_link", links.offset + i * 8);
        // Bound cycles even though the source's links need not be monotonic.
        auto cursor = i;
        for (std::uint32_t visited = 0; ; ++visited) {
            const auto n = le32(r.bytes + links.offset + cursor * 8 + 4);
            if (n == 0xFFFFFFFFu) break;
            if (visited >= pieces) r.reject(LevelRecordsStatus::InvalidIndex, "piece_link_cycle", links.offset + i * 8);
            if ((n & 7) || n / 8 >= pieces)
                r.reject(LevelRecordsStatus::InvalidIndex, "piece_link", links.offset + cursor * 8);
            cursor = n / 8;
        }
    }
    r.skip(256, "map_zone_header");
    const auto zones = r.u32("zone_count");
    if (zones != out.map_cells) r.reject(LevelRecordsStatus::InvalidCount, "zone_count", r.position - 4);
    r.skip(std::uint64_t(zones) * 4, "zone_data");
    r.require(4, "map_optional_lighting");
    if (std::memcmp(r.bytes + r.position, "fvw\0", 4) == 0)
        r.skip(4 + std::uint64_t(out.map_cells) * 2, "map_lighting");
    r.skip(std::uint64_t(pieces) * 24, "piece_positions");
    for (std::uint32_t i = 0; i < pieces; ++i) {
        const auto index_at = r.position; const auto index = r.u32("piece_model_indices");
        if (index >= out.terrain_models.size()) r.reject(LevelRecordsStatus::InvalidIndex, "piece_model_index", index_at);
    }
    r.skip(std::uint64_t(out.door_records) * 84, "door_records");
    out.waypoint_offset = static_cast<std::uint32_t>(r.position);
    out.waypoints.reserve(waypoint_count);
    for (std::uint32_t i = 0; i < waypoint_count; ++i) {
        LevelWaypointRecord w; w.offset = static_cast<std::uint32_t>(r.position);
        const auto raw = r.skip(w.raw.size(), "waypoint_record");
        std::copy_n(r.bytes + raw.offset, w.raw.size(), w.raw.begin());
        w.next_raw = le32(w.raw.data()); w.previous_raw = le32(w.raw.data() + 4);
        w.pose = pose(w.raw.data() + 8); w.value = signed32(le32(w.raw.data() + 32));
        if (w.previous_raw != 0 || (w.next_raw && i + 1 >= waypoint_count))
            r.reject(LevelRecordsStatus::InvalidWaypoint, "waypoint_links", w.offset);
        if (w.next_raw) w.next_index = static_cast<std::int32_t>(i + 1);
        out.waypoints.push_back(w);
    }
    for (std::size_t i = 0; i < out.waypoints.size(); ++i)
        if (out.waypoints[i].next_index >= 0)
            out.waypoints[static_cast<std::size_t>(out.waypoints[i].next_index)].previous_index = static_cast<std::int32_t>(i);
    out.actor_offset = static_cast<std::uint32_t>(r.position); out.actors.reserve(actor_count);
    for (std::uint32_t i = 0; i < actor_count; ++i) {
        LevelActorRecord a; a.offset = static_cast<std::uint32_t>(r.position);
        const auto raw = r.skip(a.raw.size(), "actor_record");
        std::copy_n(r.bytes + raw.offset, a.raw.size(), a.raw.begin());
        const auto* p = a.raw.data(); a.pose = pose(p); a.entry_offset = le32(p + 24);
        bool found = false;
        for (std::size_t j = 0; j < out.scripts.size(); ++j) {
            const auto& s = out.scripts[j];
            if (a.entry_offset >= s.payload.offset && a.entry_offset - s.payload.offset < s.payload.size) {
                a.script_index = static_cast<std::uint32_t>(j); a.entry_byte_offset = a.entry_offset - s.payload.offset;
                found = true; break;
            }
        }
        if (!found || (a.entry_byte_offset & 3)) r.reject(LevelRecordsStatus::InvalidEntry, "actor_script_entry", a.offset + 24);
        const auto count = le32(p + 28); a.parameters_byte_offset = signed32(le32(p + 32));
        if ((count == 0) != (a.parameters_byte_offset == -1))
            r.reject(LevelRecordsStatus::InvalidParameters, "actor_parameter_sentinel", a.offset + 28);
        if (count) {
            if (a.parameters_byte_offset < 0 || (a.parameters_byte_offset & 3) ||
                static_cast<std::uint32_t>(a.parameters_byte_offset) / 4 > out.parameters.size())
                r.reject(LevelRecordsStatus::InvalidParameters, "actor_parameter_offset", a.offset + 32);
            const auto first = static_cast<std::uint32_t>(a.parameters_byte_offset) / 4;
            if (count > out.parameters.size() - first)
                r.reject(LevelRecordsStatus::InvalidParameters, "actor_parameter_extent", a.offset + 28);
            a.parameters.assign(out.parameters.begin() + first, out.parameters.begin() + first + count);
        }
        a.locals = le32(p + 36); a.triggers = le32(p + 40); a.collision_flags = le32(p + 44); a.collision_bones = le32(p + 48);
        a.first_waypoint_byte_offset = signed32(le32(p + 52)); a.last_waypoint_placeholder = le32(p + 56);
        a.flags = le16(p + 60); a.wait = le16(p + 62);
        if (a.last_waypoint_placeholder != 0)
            r.reject(LevelRecordsStatus::InvalidWaypoint, "actor_last_waypoint_placeholder", a.offset + 56);
        if (a.first_waypoint_byte_offset != -1) {
            if (a.first_waypoint_byte_offset < 0 || a.first_waypoint_byte_offset % 36 ||
                static_cast<std::uint32_t>(a.first_waypoint_byte_offset) / 36 >= out.waypoints.size())
                r.reject(LevelRecordsStatus::InvalidWaypoint, "actor_first_waypoint", a.offset + 52);
            a.first_waypoint_index = a.first_waypoint_byte_offset / 36;
            auto last = a.first_waypoint_index;
            while (out.waypoints[static_cast<std::size_t>(last)].next_index >= 0)
                last = out.waypoints[static_cast<std::size_t>(last)].next_index;
            a.last_waypoint_index = last;
        }
        out.actors.push_back(std::move(a));
    }
    // The remainder contains additional lighting/camera/inventory data not yet
    // exposed by this loader. It stays owned and exact in out.dpsx.
}
void parse_dpsx(CastleHubLevelRecords& out) {
    Reader r{out.dpsx.data(), out.dpsx.size(), 0, out.dpsx_file_offset};
    out.dpsx_flags = r.u32("dpsx_header"); out.unique_textures_field = r.u32("dpsx_header");
    r.skip(2048, "dpsx_initial_lookup");
    const auto models = r.u32("actor_model_count"); r.count(models, 65536, "actor_model_count");
    out.models.reserve(models);
    for (std::uint32_t i = 0; i < models; ++i) {
        auto m = model_header(r, false); model_data(r, m); out.models.push_back(m);
    }
    const auto animations = r.u32("animation_count"); r.count(animations, 262144, "animation_count");
    out.animations.reserve(animations);
    for (std::uint32_t i = 0; i < animations; ++i) out.animations.push_back(animation(r));
    read_scripts(r, out); read_map(r, out);
}
LevelRecordsStatus failure(LevelRecordsStatus status, std::uint32_t offset, const char* stage, LevelRecordsError* error) {
    if (error) *error = {status, offset, stage};
    return status;
}
} // namespace

LevelRecordsStatus parse_castle_hub_records(const std::uint8_t* bytes, std::size_t size,
                                          CastleHubLevelRecords& output, LevelRecordsError* error) noexcept {
    if (!bytes) return failure(LevelRecordsStatus::InvalidArgument, 0, "input", error);
    if (size > max_castle_hub_wad_bytes) return failure(LevelRecordsStatus::TooLarge, 0, "input", error);
    try {
        Reader r{bytes, size}; CastleHubLevelRecords candidate;
        candidate.source_bytes = static_cast<std::uint32_t>(size); candidate.wad_prefix = r.u32("wad_prefix");
        constexpr std::array<const char*, 7> tags{{"XSPT", "XSPS", "FINU", "XSPL", "XSPD", "TROP", " DNE"}};
        for (const auto* tag : tags) {
            r.require(8, "wad_section_header");
            if (std::memcmp(r.bytes + r.position, tag, 4) != 0)
                r.reject(LevelRecordsStatus::UnsupportedScene, "wad_section_order", r.position);
            r.skip(4, "wad_section_tag"); const auto length = r.u32("wad_section_length");
            const auto payload = r.skip(length, "wad_section_payload");
            if (std::memcmp(tag, "XSPD", 4) == 0) {
                candidate.dpsx_file_offset = payload.offset;
                candidate.dpsx.assign(bytes + payload.offset, bytes + payload.offset + payload.size);
            }
        }
        if (r.position != r.size) r.reject(LevelRecordsStatus::UnsupportedScene, "wad_trailing_data", r.position);
        parse_dpsx(candidate); output = std::move(candidate);
        if (error) *error = {};
        return LevelRecordsStatus::Ok;
    } catch (const ParseFailure& e) { return failure(e.status, e.offset, e.stage, error); }
      catch (const std::bad_alloc&) { return failure(LevelRecordsStatus::AllocationFailure, 0, "allocation", error); }
      catch (...) { return failure(LevelRecordsStatus::InvalidArgument, 0, "unexpected", error); }
}
LevelRecordsStatus load_castle_hub_records(const std::filesystem::path& path,
                                         CastleHubLevelRecords& output, LevelRecordsError* error) noexcept {
    try {
        std::ifstream input(path, std::ios::binary | std::ios::ate);
        if (!input) return failure(LevelRecordsStatus::IoFailure, 0, "open", error);
        const auto length = input.tellg();
        if (length < 0) return failure(LevelRecordsStatus::IoFailure, 0, "size", error);
        if (static_cast<std::uint64_t>(length) > max_castle_hub_wad_bytes)
            return failure(LevelRecordsStatus::TooLarge, 0, "size", error);
        std::vector<std::uint8_t> bytes(static_cast<std::size_t>(length)); input.seekg(0);
        if (!input.read(reinterpret_cast<char*>(bytes.data()), static_cast<std::streamsize>(bytes.size())))
            return failure(LevelRecordsStatus::IoFailure, 0, "read", error);
        CastleHubLevelRecords candidate;
        const auto status = parse_castle_hub_records(bytes.data(), bytes.size(), candidate, error);
        if (status == LevelRecordsStatus::Ok) { candidate.source = path; output = std::move(candidate); }
        return status;
    } catch (const std::bad_alloc&) { return failure(LevelRecordsStatus::AllocationFailure, 0, "allocation", error); }
      catch (...) { return failure(LevelRecordsStatus::IoFailure, 0, "filesystem", error); }
}
} // namespace hp1native
