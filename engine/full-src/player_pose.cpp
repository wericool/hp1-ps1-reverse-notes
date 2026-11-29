#include "player_pose.h"

#include <cstring>
#include <fstream>
#include <limits>
#include <stdexcept>

namespace hp1native {
namespace {

// Defined arithmetic shift and low-halfword stores, independent of host UB.
std::int32_t shift(std::int64_t value, unsigned bits) {
    const auto divisor = std::int64_t{1} << bits;
    return static_cast<std::int32_t>(value >= 0 ? value / divisor :
                                    -((-value + divisor - 1) / divisor));
}
std::int16_t half(std::int64_t value) {
    const auto bits = static_cast<std::uint16_t>(value);
    std::int16_t result;
    std::memcpy(&result, &bits, sizeof(result));
    return result;
}
std::uint32_t le32(const std::vector<std::uint8_t>& bytes, std::size_t offset) {
    if (offset > bytes.size() || bytes.size() - offset < 4)
        throw std::runtime_error("Truncated EURO1 pose source");
    return std::uint32_t(bytes[offset]) | std::uint32_t(bytes[offset + 1]) << 8 |
           std::uint32_t(bytes[offset + 2]) << 16 | std::uint32_t(bytes[offset + 3]) << 24;
}

void valid_clip(const ActorAnimation& clip) {
    if (!clip.total_frames || clip.total_frames > 65535 || !clip.group_count ||
        clip.group_count > 256 || !clip.stored_frames ||
        clip.samples.size() != clip.stored_frames || !clip.sample_indices_valid)
        throw std::runtime_error("Player animation timeline is invalid");
    for (std::size_t sample = 0; sample < clip.samples.size(); ++sample) {
        if (clip.samples[sample].size() != clip.group_count)
            throw std::runtime_error("Player animation group count differs");
        const auto time = clip.samples[sample][0].raw_frame_index;
        if (time >= clip.total_frames || (sample && time <= clip.samples[sample - 1][0].raw_frame_index))
            throw std::runtime_error("Player group0 keys are unordered");
    }
}

PlayerSamplePair select(const ActorAnimation& clip, std::uint32_t frame) {
    valid_clip(clip);
    if (frame >= clip.total_frames) throw std::runtime_error("Player frame is outside clip");
    if (clip.matrix_format || clip.raw_header[11] == 1) {
        // Renderer205D4..20600 uses its direct frame pointer in these modes.
        if (frame >= clip.samples.size()) throw std::runtime_error("Direct player pose is absent");
        return {frame, frame, 0, false};
    }
    std::size_t first = clip.samples.size();
    while (first && clip.samples[first - 1][0].raw_frame_index > frame) --first;
    if (!first) throw std::runtime_error("Player frame precedes the first stored key");
    --first;
    PlayerSamplePair pair;
    pair.first = static_cast<std::uint32_t>(first);
    pair.second = pair.first;
    if (first + 1 < clip.samples.size()) {
        pair.has_second = true;
        pair.second = pair.first + 1;
        const auto time = clip.samples[first][0].raw_frame_index;
        const auto next = clip.samples[first + 1][0].raw_frame_index;
        pair.weight_q12 = static_cast<std::uint16_t>((std::uint32_t(frame - time) * 4096u) / (next - time));
    }
    return pair;
}

ActorGroupSample lerp_sample(const ActorGroupSample& first, const ActorGroupSample& second,
                            std::uint16_t weight) {
    if (!weight) return first; //53820 preserves the complete original16-byte key.
    ActorGroupSample result = first;
    std::int64_t dot3 = 0;
    for (unsigned c = 0; c < 3; ++c)
        dot3 += std::int32_t(first.rotation[c]) * std::int32_t(second.rotation[c]);
    const auto dot = shift(dot3, 12) + shift(std::int32_t(first.rotation[3]) *
                                          std::int32_t(second.rotation[3]), 12);
    const std::int32_t a = 4096 - weight, b = dot < 0 ? -std::int32_t(weight) : weight;
    //56268: GPF(first) then GPL(second) for components0..2; two separately
    // shifted CPU multiplies for component3. Normalization happens in560E8.
    for (unsigned c = 0; c < 3; ++c) {
        const auto partial = shift(std::int32_t(first.rotation[c]) * a, 12);
        result.rotation[c] = half(shift(std::int64_t(partial) * 4096 +
                                       std::int32_t(second.rotation[c]) * b, 12));
    }
    result.rotation[3] = half(shift(std::int32_t(first.rotation[3]) * a, 12) +
                              shift(std::int32_t(second.rotation[3]) * b, 12));
    for (unsigned c = 0; c < 3; ++c) {
        const auto delta = std::int32_t(second.translation[c]) - first.translation[c];
        result.translation[c] = half(first.translation[c] + shift(std::int64_t(delta) * weight, 12));
    }
    return result;
}

PlayerGroupMatrix matrix(const ActorGroupSample& sample, bool old_matrix) {
    PlayerGroupMatrix result;
    result.translation = sample.translation;
    if (old_matrix) { result.rotation = sample.rotation; return result; }
    const auto w = std::int32_t(sample.rotation[0]);
    const auto x = std::int32_t(sample.rotation[1]);
    const auto y = std::int32_t(sample.rotation[2]);
    const auto z = std::int32_t(sample.rotation[3]);
    //560E8 squares/shifts each term BEFORE summing, then divides8192<<12.
    const auto norm = shift(w * std::int64_t(w), 12) + shift(x * std::int64_t(x), 12) +
                      shift(y * std::int64_t(y), 12) + shift(z * std::int64_t(z), 12);
    if (!norm) throw std::runtime_error("Player quaternion has zero fixed-point norm");
    const auto scale = half((8192 * 4096) / norm);
    const auto sx = half(shift(std::int64_t(x) * scale, 12));
    const auto sy = half(shift(std::int64_t(y) * scale, 12));
    const auto sz = half(shift(std::int64_t(z) * scale, 12));
    const auto wx = shift(std::int64_t(w) * sx, 12), wy = shift(std::int64_t(w) * sy, 12);
    const auto wz = shift(std::int64_t(w) * sz, 12);
    const auto xx = shift(std::int64_t(x) * sx, 12), xy = shift(std::int64_t(x) * sy, 12);
    const auto xz = shift(std::int64_t(x) * sz, 12);
    const auto yy = shift(std::int64_t(y) * sy, 12), yz = shift(std::int64_t(y) * sz, 12);
    const auto zz = shift(std::int64_t(z) * sz, 12);
    // Original560E8 matrix is the transpose of the conventional quaternion
    // formula.2072C..207F4 multiplies its columns into object/view matrices.
    result.rotation = {half(4096 - yy - zz), half(xy + wz), half(xz - wy),
                       half(xy - wz), half(4096 - xx - zz), half(yz + wx),
                       half(xz + wy), half(yz - wx), half(4096 - xx - yy)};
    return result;
}

ActorGroupSample sampled_group(const ActorAnimation& clip, const PlayerSamplePair& pair,
                               std::uint32_t group) {
    auto sample = clip.samples[pair.first][group];
    if (pair.weight_q12)
        sample = lerp_sample(sample, clip.samples[pair.second][group], pair.weight_q12);
    return sample;
}

void valid_playback(const ActorAnimation& clip, const PlayerAnimationClock& clock) {
    valid_clip(clip);
    if (clock.frame >= clip.total_frames)
        throw std::runtime_error("Player clock frame is outside clip");
    if (clip.raw_header[4] != 0)
        throw std::runtime_error("Morph animation tick is not ported");
    for (const auto& delta : clip.additional_frame_table)
        if (delta[0] || delta[1])
            throw std::runtime_error("Root-motion animation tick requires movement integration");
}

PlayerAnimationTick advance_clock(const ActorAnimation& clip, PlayerAnimationClock& clock,
                                  bool emit_flags, bool hold_final_playing, bool* final_hold = nullptr) {
    PlayerAnimationTick result;
    if (final_hold) *final_hold = false;
    if (!clock.playing) return result;
    clock.fraction_q12 = static_cast<std::uint16_t>(clock.fraction_q12 + clock.rate_q12);
    while (clock.fraction_q12 >= 4096) {
        clock.fraction_q12 = static_cast<std::uint16_t>(clock.fraction_q12 - 4096);
        if (emit_flags)
            for (const auto flag : clip.flags)
                if ((flag & 0xFFFFu) == clock.frame)
                    result.trigger_flags |= static_cast<std::uint16_t>(flag >> 16);
        if (clock.frame == clip.total_frames - 1) {
            if (!hold_final_playing) { clock.playing = false; result.finished = true; }
            else if (final_hold) *final_hold = true;
            break;
        }
        ++clock.frame; ++result.frames_advanced;
    }
    return result;
}

void valid_transition(const ActorArchive& archive, const PlayerTransitionState& state) {
    if (state.current_clip >= archive.animations.size())
        throw std::runtime_error("Current player transition clip is absent");
    valid_playback(archive.animations[state.current_clip], state.current);
    if (state.previous_weight_q12 > 4096 ||
        (!state.has_previous && (state.previous_weight_q12 || state.fade_previous)))
        throw std::runtime_error("Player transition context is invalid");
    if (state.has_previous && (state.previous.playing || state.previous_weight_q12)) {
        if (state.previous_clip >= archive.animations.size())
            throw std::runtime_error("Previous player transition clip is absent");
        valid_playback(archive.animations[state.previous_clip], state.previous);
    }
    if (state.fade_previous && (!state.has_previous || !state.previous.playing ||
        !state.previous_weight_q12 || state.previous_weight_q12 % 1024))
        throw std::runtime_error("Player1ED fade is outside its four-update state sequence");
}

ActorRenderMesh assemble(const ActorArchive& archive, const ActorModel& model,
                         const std::vector<PlayerGroupMatrix>& groups) {
    std::vector<std::array<float, 3>> positions(model.vertices.size());
    for (std::size_t i = 0; i < model.vertices.size(); ++i) {
        const auto& vertex = model.vertices[i];
        if (vertex.group >= groups.size()) throw std::runtime_error("Player vertex group is absent");
        const auto& group = groups[vertex.group];
        for (unsigned row = 0; row < 3; ++row) {
            double value = group.translation[row];
            for (unsigned col = 0; col < 3; ++col)
                value += double(group.rotation[row * 3 + col]) * vertex.position[col] / 4096.0;
            positions[i][row] = static_cast<float>(value / 1024.0);
        }
    }
    ActorRenderMesh mesh;
    mesh.vertices.reserve(model.faces.size() * 4); mesh.indices.reserve(model.faces.size() * 6);
    constexpr unsigned perimeter[4] = {1, 0, 2, 3};
    for (const auto& face : model.faces) {
        if (face.texture >= archive.textures.size()) throw std::runtime_error("Player texture is absent");
        const auto base = static_cast<std::uint32_t>(mesh.vertices.size());
        for (unsigned corner = 0; corner < (face.quad() ? 4u : 3u); ++corner) {
            const auto v = perimeter[corner];
            if (face.vertices[v] >= positions.size()) throw std::runtime_error("Player face vertex is absent");
            const auto& p = positions[face.vertices[v]];
            const auto& uv = archive.textures[face.texture].uv[v];
            mesh.vertices.push_back({p[0], p[1], p[2], uv[0], uv[1]});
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

} // namespace

bool load_player_pose_tables(const std::filesystem::path& path, PlayerPoseTables& out,
                            std::string& error) {
    error.clear();
    try {
        std::ifstream file(path, std::ios::binary | std::ios::ate);
        if (!file || file.tellg() < 2048 || file.tellg() > 8 * 1024 * 1024)
            throw std::runtime_error("Cannot read EURO1 pose table source");
        std::vector<std::uint8_t> bytes(static_cast<std::size_t>(file.tellg()));
        file.seekg(0); file.read(reinterpret_cast<char*>(bytes.data()), static_cast<std::streamsize>(bytes.size()));
        if (!file || le32(bytes, 0x18) != 0x10000) throw std::runtime_error("Unsupported pose source load address");
        const auto offset = [](std::uint32_t pc) { return std::size_t(pc - 0x10000 + 0x800); };
        if (le32(bytes, offset(0x13E0C)) != 0x3C020007 ||
            le32(bytes, offset(0x13E10)) != 0x2442C940 ||
            le32(bytes, offset(0x538D8)) != 0x27BDFFE8 ||
            le32(bytes, offset(0x560E8)) != 0x8C820000 ||
            le32(bytes, offset(0x56268)) != 0x8C880000)
            throw std::runtime_error("Original EU pose producers differ");
        PlayerPoseTables next;
        const auto begin = offset(0x6C940);
        if (bytes.size() < begin + next.sine.size() * 2) throw std::runtime_error("Truncated original sine data");
        for (std::size_t i = 0; i < next.sine.size(); ++i)
            next.sine[i] = half(std::uint16_t(bytes[begin + 2*i]) | std::uint16_t(bytes[begin + 2*i + 1]) << 8);
        if (next.sine[0] != 0 || next.sine[1024] != 4096 || next.sine[2048] != 0 || next.sine[3072] != -4096)
            throw std::runtime_error("Original sine quadrants differ");
        out = next; return true;
    } catch (const std::exception& ex) { error = ex.what(); return false; }
}

bool prepare_player_world_matrix(const LevelSourcePose& pose, const PlayerPoseTables& tables,
                                 SourceActorMatrix& out, std::string& error) {
    error.clear();
    // 36C58 sign-extends the original short angles; 13E0C masks after>>12.
    const auto a = std::int32_t(half(pose.rotation[0]));
    const auto b = std::int32_t(half(pose.rotation[1]));
    const auto c = std::int32_t(half(pose.rotation[2]));
    auto sin = [&](std::int32_t angle) { return std::int32_t(tables.sine[std::uint32_t(angle) & 4095]); };
    auto cos = [&](std::int32_t angle) { return sin(angle + 1024); };
    SourceActorMatrix next;
    auto& r = next.rotation;
    // Recovered13E0C..140EC trigonometric sums, with every original shift.
    r[5] = half(-sin(a));
    r[3] = half(shift(sin(a + c) - sin(a - c), 1));
    r[4] = half(shift(cos(a + c) + cos(a - c), 1));
    r[2] = half(shift(sin(a + b) - sin(a - b), 1));
    r[8] = half(shift(cos(a + b) + cos(a - b), 1));
    auto l = sin(a - b + c) - sin(a - b - c) - sin(a + b + c) + sin(a + b - c);
    auto h = sin(a - b + c) + sin(a - b - c) + sin(a + b + c) + sin(a + b - c);
    l = shift(l, 2); h = shift(h, 2);
    l += shift(cos(b - c), 1) + shift(cos(b + c), 1);
    h += shift(cos(b - c), 1) - shift(cos(b + c), 1);
    r[0] = half(l); r[7] = half(h);
    l = cos(a - b - c) + cos(a - b + c) - cos(a + b - c) - cos(a + b + c);
    h = cos(a - b - c) - cos(a - b + c) + cos(a + b - c) - cos(a + b + c);
    l = shift(l, 2); h = shift(h, 2);
    l += shift(sin(b - c), 1) - shift(sin(b + c), 1);
    h -= shift(sin(b - c), 1) + shift(sin(b + c), 1);
    r[1] = half(l); r[6] = half(h);
    next.translation = pose.position;
    out = next; return true;
}

bool select_player_samples(const ActorAnimation& clip, std::uint32_t frame,
                           PlayerSamplePair& out, std::string& error) {
    error.clear();
    try { const auto next = select(clip, frame); out = next; return true; }
    catch (const std::exception& ex) { error = ex.what(); return false; }
}

static bool evaluate_player_group_pose(const ActorArchive& archive, std::uint32_t model_id,
                          std::uint32_t clip_id, std::uint32_t frame,
                          ActorGroupPose& out, std::string& error) {
    error.clear();
    try {
        if (model_id >= archive.models.size() || clip_id >= archive.animations.size())
            throw std::runtime_error("Player model or clip is absent");
        const auto& model = archive.models[model_id];
        const auto& clip = archive.animations[clip_id];
        // r607 item 109: the source renderer (0x20698: s0 = [model+0x4C]) iterates the MODEL groups and reads the clip sample of each
        // group index, so a clip with more groups than the model (M002 actor 40: model 11 = 12 groups, clip 76 = 20) is valid;
        // fewer clip groups stay refused.
        if (clip.group_count < model.group_count) throw std::runtime_error("Player model/clip groups differ (model "+std::to_string(model_id)+" groups "+std::to_string(model.group_count)+", clip "+std::to_string(clip_id)+" groups "+std::to_string(clip.group_count)+")");
        if (clip.raw_header[4] != 0) throw std::runtime_error("Player morph-vertex animation is not ported");
        ActorGroupPose next; next.samples = select(clip, frame);
        next.groups.reserve(model.group_count);
        for (std::uint32_t group = 0; group < model.group_count; ++group)
            next.groups.push_back(matrix(sampled_group(clip, next.samples, group), clip.matrix_format));
        out = std::move(next); return true;
    } catch (const std::exception& ex) { error = ex.what(); return false; }
}

static bool evaluate_actor_secondary_group_pose(const ActorArchive& archive,std::uint32_t model_id,
    std::uint32_t base_clip,std::uint32_t base_frame,const ActorSecondaryPose* secondary,
    ActorGroupPose& out,std::string& error) {
    error.clear();
    if(!secondary||!secondary->weight_q12)
        return evaluate_player_group_pose(archive,model_id,base_clip,base_frame,out,error);
    try {
        if(model_id>=archive.models.size()||base_clip>=archive.animations.size()||
           secondary->clip>=archive.animations.size()||secondary->weight_q12>4096)
            throw std::runtime_error("Secondary pose model/clip/weight outside supported source domain");
        const auto& model=archive.models[model_id];
        const auto& base=archive.animations[base_clip];const auto& old=archive.animations[secondary->clip];
        for(const auto* clip:{&base,&old})
            if(clip->matrix_format||clip->raw_header[11]==1||clip->raw_header[4]||clip->group_count!=model.group_count)
                throw std::runtime_error("Secondary pose requires compatible quaternion groups without morph vertices");
        ActorGroupPose next;next.samples=select(base,base_frame);
        const auto previous=select(old,secondary->frame);next.groups.reserve(model.group_count);
        for(std::uint32_t group=0;group<model.group_count;++group){
            auto sample=sampled_group(old,previous,group);
            if(secondary->weight_q12!=4096)
                sample=lerp_sample(sampled_group(base,next.samples,group),sample,std::uint16_t(secondary->weight_q12));
            next.groups.push_back(matrix(sample,false));
        }
        out=std::move(next);return true;
    }catch(const std::exception& e){error=e.what();return false;}
}

bool evaluate_actor_group_pose(const ActorArchive& archive,std::uint32_t model_id,
    std::uint32_t base_clip,std::uint32_t base_frame,const ActorPrimaryPose* primary,const ActorSecondaryPose* secondary,
    ActorGroupPose& out,std::string& error) {
    error.clear();
    if(!primary)return evaluate_actor_secondary_group_pose(archive,model_id,base_clip,base_frame,secondary,out,error);
    try {
        const bool useSecondary=secondary&&secondary->weight_q12;
        if(model_id>=archive.models.size()||base_clip>=archive.animations.size()||primary->clip>=archive.animations.size()||
           (useSecondary&&(secondary->clip>=archive.animations.size()||secondary->weight_q12>4096)))
            throw std::runtime_error("Layered pose model/clip/weight outside supported source domain");
        if(primary->mask&1u)throw std::runtime_error("Layered pose mask covers group 0 (source delta not yet produced)");
        const auto& model=archive.models[model_id];
        const auto& base=archive.animations[base_clip];const auto& first=archive.animations[primary->clip];
        const ActorAnimation* old=useSecondary?&archive.animations[secondary->clip]:nullptr;
        for(const auto* clip:{&base,&first,old}){
            if(!clip)continue;
            if(clip->matrix_format||clip->raw_header[11]==1||clip->raw_header[4]||clip->group_count!=model.group_count)
                throw std::runtime_error("Layered pose requires compatible quaternion groups without morph vertices");
        }
        ActorGroupPose next;next.samples=select(base,base_frame);
        const auto primarySamples=select(first,primary->frame);
        PlayerSamplePair previous;if(old)previous=select(*old,secondary->frame);
        next.groups.reserve(model.group_count);std::array<std::int16_t,3> delta{};
        for(std::uint32_t group=0;group<model.group_count;++group){
            ActorGroupSample sample;
            if((primary->mask>>(group&31u))&1u){
                sample=sampled_group(first,primarySamples,group);
                for(unsigned c=0;c<3;++c)sample.translation[c]=half(std::int32_t(sample.translation[c])+delta[c]);
            }else if(old){
                sample=sampled_group(*old,previous,group);
                if(secondary->weight_q12!=4096)
                    sample=lerp_sample(sampled_group(base,next.samples,group),sample,std::uint16_t(secondary->weight_q12));
            }else sample=sampled_group(base,next.samples,group);
            if(!group){
                const auto root=sampled_group(first,primarySamples,0);
                for(unsigned c=0;c<3;++c)delta[c]=half(std::int32_t(sample.translation[c])-root.translation[c]);
            }
            next.groups.push_back(matrix(sample,false));
        }
        out=std::move(next);return true;
    }catch(const std::exception& e){error=e.what();return false;}
}

bool evaluate_actor_layered_pose(const ActorArchive& archive,std::uint32_t model_id,
    std::uint32_t base_clip,std::uint32_t base_frame,const ActorPrimaryPose* primary,const ActorSecondaryPose* secondary,
    PlayerEvaluatedPose& out,std::string& error) {
    ActorGroupPose groups;if(!evaluate_actor_group_pose(archive,model_id,base_clip,base_frame,primary,secondary,groups,error))return false;
    try{PlayerEvaluatedPose next;next.samples=groups.samples;next.groups=std::move(groups.groups);
        next.mesh=assemble(archive,archive.models.at(model_id),next.groups);out=std::move(next);return true;
    }catch(const std::exception& e){error=e.what();return false;}
}
bool evaluate_player_pose(const ActorArchive& archive,std::uint32_t model,std::uint32_t clip,std::uint32_t frame,
    PlayerEvaluatedPose& out,std::string& error){
    return evaluate_actor_layered_pose(archive,model,clip,frame,nullptr,nullptr,out,error);
}
bool evaluate_actor_secondary_pose(const ActorArchive& archive,std::uint32_t model,std::uint32_t clip,std::uint32_t frame,
    const ActorSecondaryPose* secondary,PlayerEvaluatedPose& out,std::string& error){
    return evaluate_actor_layered_pose(archive,model,clip,frame,nullptr,secondary,out,error);
}

bool tick_player_animation(const ActorAnimation& clip, PlayerAnimationClock& clock,
                           PlayerAnimationTick& tick, std::string& error) {
    error.clear();
    try {
        valid_playback(clip, clock);
        auto next = clock;
        const auto result = advance_clock(clip, next, true, false);
        clock = next; tick = result; return true;
    } catch (const std::exception& ex) { error = ex.what(); return false; }
}

bool begin_player_transition(const ActorArchive& archive, std::uint32_t model_id,
                             std::uint32_t new_clip, PlayerTransitionState& state,
                             std::string& error) {
    error.clear();
    try {
        valid_transition(archive, state);
        if (model_id >= archive.models.size() || new_clip >= archive.animations.size())
            throw std::runtime_error("Player transition model or target clip is absent");
        const auto& model = archive.models[model_id];
        const auto& target = archive.animations[new_clip];
        valid_playback(target, PlayerAnimationClock{});
        if (target.matrix_format || target.raw_header[11] == 1 ||
            archive.animations[state.current_clip].matrix_format ||
            archive.animations[state.current_clip].raw_header[11] == 1 ||
            model.group_count != target.group_count ||
            model.group_count != archive.animations[state.current_clip].group_count)
            throw std::runtime_error("Player1ED needs compatible quaternion group clips");
        auto next = state;
        next.has_previous = true; next.previous_clip = state.current_clip;
        next.previous = state.current; next.previous.playing = true;
        next.previous_weight_q12 = 4096; next.fade_previous = true;
        next.current_clip = new_clip; next.current = PlayerAnimationClock{};
        state = next; return true;
    } catch (const std::exception& ex) { error = ex.what(); return false; }
}

bool evaluate_player_transition(const ActorArchive& archive, std::uint32_t model_id,
                                const PlayerTransitionState& state,
                                PlayerTransitionPose& out, std::string& error) {
    error.clear();
    try {
        valid_transition(archive, state);
        if (model_id >= archive.models.size())
            throw std::runtime_error("Player transition model is absent");
        const auto& model = archive.models[model_id];
        const auto& current = archive.animations[state.current_clip];
        if (current.matrix_format || current.raw_header[11] == 1 || current.group_count != model.group_count)
            throw std::runtime_error("Player transition current groups or format differ");
        PlayerTransitionPose next;
        next.pose.samples = select(current, state.current.frame);
        const ActorAnimation* previous = nullptr;
        if (state.has_previous && state.previous_weight_q12) {
            previous = &archive.animations[state.previous_clip];
            if (previous->matrix_format || previous->raw_header[11] == 1 || previous->group_count != model.group_count)
                throw std::runtime_error("Player transition previous groups or format differ");
            next.previous_samples = select(*previous, state.previous.frame);
            next.previous_sampled = true;
        }
        next.pose.groups.reserve(model.group_count);
        for (std::uint32_t group = 0; group < model.group_count; ++group) {
            auto sample = sampled_group(current, next.pose.samples, group);
            if (previous) {
                const auto old = sampled_group(*previous, next.previous_samples, group);
                //22DA8 chooses the previous clip directly at weight1000;
                //22EB0..22EF8 performs two clip samples + a third quaternion
                // LERP only for0<weight<1000. No prior matrix approximation.
                sample = state.previous_weight_q12 == 4096 ? old :
                    lerp_sample(sample, old, static_cast<std::uint16_t>(state.previous_weight_q12));
            }
            next.pose.groups.push_back(matrix(sample, false));
        }
        next.pose.mesh = assemble(archive, model, next.pose.groups);
        out = std::move(next); return true;
    } catch (const std::exception& ex) { error = ex.what(); return false; }
}

bool tick_player_transition(const ActorArchive& archive, PlayerTransitionState& state,
                            PlayerTransitionTick& tick, std::string& error) {
    error.clear();
    try {
        valid_transition(archive, state);
        auto next = state; PlayerTransitionTick result;
        const bool previous_advancing = next.has_previous && next.previous.playing;
        const auto old_weight = next.previous_weight_q12;
        result.current = advance_clock(archive.animations[next.current_clip], next.current,
                                       !previous_advancing || old_weight <= 2048, false);
        if (previous_advancing) {
            const auto& previous = archive.animations[next.previous_clip];
            result.previous = advance_clock(previous, next.previous, old_weight > 2048,
                                            next.fade_previous, &result.previous_final_hold);
            if (next.fade_previous) {
                next.previous_weight_q12 -= 1024; //35878 once/update, not once/frame
                if (!next.previous_weight_q12) {
                    next.previous.playing = false; next.fade_previous = false;
                    result.fade_finished = true;
                }
            }
        }
        result.trigger_flags = result.current.trigger_flags | result.previous.trigger_flags;
        state = next; tick = result; return true;
    } catch (const std::exception& ex) { error = ex.what(); return false; }
}

bool prepare_castle_player_grounded_idle(const CastleHubLevelRecords& level,
                                        const ActorArchive& assets,
                                        const CastlePlayerBinding& binding,
                                        const PlayerPoseTables& tables,
                                        CastlePlayerIdlePose& out, std::string& error) {
    error.clear();
    try {
        CastlePlayerBinding checked;
        if (!resolve_castle_player(level, assets, checked, error)) return false;
        if (binding.actor_id != checked.actor_id || binding.script_id != checked.script_id ||
            binding.model_id != checked.model_id || binding.model_header_offset != checked.model_header_offset)
            throw std::runtime_error("Castle player binding is stale");
        const auto& script = level.scripts[checked.script_id];
        // The original never keys this on an address. ASL 0xB1 (handler0x3E810;
        // 0x3E824 lw base from global0x7B528, 0x3E830 addu, 0x3E834 stores it
        // back) rewrites the word that follows it to DPSX_base+operand, and 0x7D
        // (handler0x3BF78) pops that pointer into actor+0x138 as the clip with
        // frame0/0x13C, rate4096/0x140 and sets actor+0x9C bit8/0x3BFBC. The idle
        // clip is therefore whatever THIS map's own player script assigns at its
        // idle consumer site. The site is located by that source shape inside the
        // player bank, never by the absolute DPSX offset0x741CC, which is
        // scene-relative and can only ever be correct for the scene it was read
        // from. Shape: B1 <idle> 0xBA ... B1 <same idle> 0x7D (idle force leaf).
        std::size_t word = 0; bool located = false;
        for (std::size_t w = 5; w + 2 < script.words.size(); ++w)
            if (script.words[w] == 0xB1 && script.words[w + 2] == 0x7D &&
                script.words[w - 5] == 0xB1 && script.words[w - 3] == 0xBA &&
                script.words[w - 4] == script.words[w + 1]) {
                if (located) throw std::runtime_error("Castle idle animation consumer is ambiguous");
                word = w; located = true;
            }
        if (!located) throw std::runtime_error("Castle idle animation consumer is absent");
        const std::uint32_t reference = script.payload.offset + std::uint32_t(word * 4);
        const std::uint32_t consumer = reference + 8;
        const auto offset = script.words[word + 1];
        std::uint32_t clip_id = static_cast<std::uint32_t>(assets.animations.size());
        for (std::uint32_t i = 0; i < assets.animations.size(); ++i)
            if (assets.animations[i].source.offset >= assets.dpsx.offset &&
                assets.animations[i].source.offset - assets.dpsx.offset == offset) { clip_id = i; break; }
        if (clip_id >= assets.animations.size() || clip_id >= level.animations.size() ||
            level.animations[clip_id].entire.offset != offset)
            throw std::runtime_error("Castle idle has no corresponding original clip");
        CastlePlayerIdlePose next;
        next.model = checked.model_id; next.clip = clip_id;
        next.clip_reference_offset = reference; next.clip_consumer_offset = consumer;
        if (!prepare_player_world_matrix(checked.source_pose, tables, next.world, error) ||
            !evaluate_player_pose(assets, next.model, next.clip, 0, next.pose, error)) return false;
        out = std::move(next); return true;
    } catch (const std::exception& ex) { error = ex.what(); return false; }
}

} // namespace hp1native
