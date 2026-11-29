#include "player_motion_animation.h"
#include <algorithm>
#include <cstring>
#include <stdexcept>
#include <string>
#include <vector>

namespace hp1native {
namespace {

// The accepted scene's player bank began at DPSX0x709A4, but a bank only 5727
// words long placed elsewhere holds the identical leaf at a different absolute
// address. A leaf is therefore located by its WORD INDEX inside this map's own
// script, and 0xB1 operands are read from this map instead of compared.
constexpr std::uint32_t player_bank_dpsx = 0x709A4;
constexpr std::uint32_t leaf_index(std::uint32_t dpsx_offset) {
    return (dpsx_offset - player_bank_dpsx) / 4;
}
// Typed "unbound DPSX reference" (see castle_player.h). 0xB1 (handler0x3E810;
// 0x3E824 reads the DPSX base from global0x7B528, 0x3E830 adds, 0x3E834 writes
// back) has no zero branch, so a zero operand becomes DPSX_base+0, and no
// shipped animation starts at DPSX offset0. A consumer that must index the
// archive refuses BY NAME; a consumer that only compares against it proceeds,
// because "no such clip" is exactly what the value means.
constexpr std::uint32_t absent_clip = unbound_player_clip;

// Verifies one original source leaf at its script-relative word index and
// returns the DPSX operands it pushes. Every opcode and immediate must match;
// only the word that follows a 0xB1 is scene-relative, because 0x3E810 rewrites
// it to DPSX_base+operand at load time. This is what the whole-bank FNV-1a pin
// stood in for: the leaves below plus the requirement that each operand resolve
// to this map's own original animation header.
template<std::size_t N>
std::vector<std::uint32_t> source_words(const LevelScriptRecord& script, std::uint32_t index,
                                        const std::uint32_t (&words)[N]) {
    if (index + N > script.words.size())
        throw std::runtime_error("Ground animation source leaf is outside the player script");
    std::vector<std::uint32_t> operands;
    for (std::size_t i = 0; i < N; ++i) {
        if (i && words[i - 1] == 0xB1) { operands.push_back(script.words[index + i]); continue; }
        if (script.words[index + i] != words[i])
            throw std::runtime_error("Ground animation source leaf differs");
    }
    return operands;
}

std::int32_t signed_bits(std::uint32_t value) {
    std::int32_t out; std::memcpy(&out, &value, sizeof(out)); return out;
}
std::int32_t q12_multiply(std::int32_t a, std::int32_t b) {
    const auto value = std::int64_t(a) * b;
    // Original55E04 signed64 product, arithmetic shift, low32 result.
    const auto divided = value >= 0 ? value / 4096 : -((-value + 4095) / 4096);
    return signed_bits(static_cast<std::uint32_t>(divided));
}
std::int32_t script_divide(std::int32_t a, std::int32_t b) {
    if (!b) throw std::runtime_error("Ground animation division by zero");
    // Opcode4C/3E1C8 intentionally shifts8 BEFORE signed division and4 after.
    // Replacing this with(a<<12)/b changes the original phase/rate rounding.
    const auto numerator = signed_bits(static_cast<std::uint32_t>(a) << 8);
    const auto quotient = std::int64_t(numerator) / b;
    return signed_bits(static_cast<std::uint32_t>(quotient) << 4);
}
bool special_surface(const PlayerGroundAnimationContext& context) {
    return ((context.terrain_surface == 12 && context.parameter0 == 0x2000) ||
            context.parameter0 == 0x1000) && !context.global12;
}

const ActorAnimation& clip(const ActorArchive& archive, std::uint32_t model,
                           std::uint32_t id) {
    if (model >= archive.models.size() || id >= archive.animations.size())
        throw std::runtime_error("Ground animation model or clip is absent");
    const auto& animation = archive.animations[id];
    if (!animation.total_frames || animation.total_frames > 65535 ||
        animation.group_count != archive.models[model].group_count ||
        animation.matrix_format || animation.raw_header[11] == 1 ||
        animation.raw_header[4] != 0 || !animation.sample_indices_valid)
        throw std::runtime_error("Ground animation clip format or groups differ");
    for (const auto& delta : animation.additional_frame_table)
        if (delta[0] || delta[1])
            throw std::runtime_error("Ground animation root motion is not admitted");
    return animation;
}

std::uint32_t resolve_clip(const CastleHubLevelRecords& level,
                           const ActorArchive& archive, std::uint32_t model,
                           std::uint32_t header) {
    for (std::uint32_t i = 0; i < archive.animations.size(); ++i) {
        const auto& animation = archive.animations[i];
        if (animation.source.offset >= archive.dpsx.offset &&
            animation.source.offset - archive.dpsx.offset == header) {
            if (i >= level.animations.size() || level.animations[i].entire.offset != header)
                throw std::runtime_error("Ground clip reference/structural header differs");
            (void)clip(archive, model, i); return i;
        }
    }
    throw std::runtime_error("Ground animation reference has no original header");
}
// One typed resolution of a DPSX reference read from THIS map's own bank:
//   operand0 -> DPSX_base+0 -> unbound clip (typed absence, never invented);
//   nonzero operand with an original header -> that clip id;
//   nonzero operand with NO original header -> a real data error, refused.
std::uint32_t resolve_clip_reference(const CastleHubLevelRecords& level,
                                     const ActorArchive& archive, std::uint32_t model,
                                     std::uint32_t header, bool unbound) {
    if (unbound || header == 0) return absent_clip;
    return resolve_clip(level, archive, model, header);
}
// THE CONSUMER POLICY. A consumer that actually needs the clip gets a named
// refusal; nothing is substituted and no header is fabricated. Consumers that
// only compare against a clip id use the id directly, because an unbound value
// can never equal a real clip and therefore correctly means "no such clip".
const ActorAnimation& required_clip(const ActorArchive& archive, std::uint32_t model,
                                    std::uint32_t id, const char* consumer) {
    if (id == absent_clip)
        throw std::runtime_error(std::string("Ground animation ")+consumer+
                                 " is unbound in this map");
    return clip(archive, model, id);
}

void clear_secondary(PlayerTransitionState& state, PlayerGroundAnimationResult& result) {
    //1D8 clears context+10 and flag10000. Unreferenced payload/weight and the
    // inactive fade flag have no effect; the typed native state drops them.
    state.has_previous = false; state.previous_weight_q12 = 0;
    state.previous.playing = false; state.fade_previous = false;
    result.secondary_cleared = true;
}
void start_clip(PlayerTransitionState& state, std::uint32_t id, std::uint32_t site,
                PlayerGroundAnimationResult& result) {
    //7D/3BF78 only replaces the base clock. It does not invent1ED blending.
    state.current_clip = id; state.current = PlayerAnimationClock{};
    result.restarted = true; result.clip_consumer_offset = site;
}

} // namespace

bool resolve_player_ground_animations(const CastleHubLevelRecords& level,
                                     const ActorArchive& archive,
                                     const CastlePlayerBinding& binding,
                                     PlayerGroundAnimationProfile& out,
                                     std::string& error) {
    error.clear();
    // Counted so a consumer refusal NAMES the typed absence it happened under,
    // exactly as the NPC/selector decisions publish their counts.
    std::uint32_t unbound_references = 0;
    try {
        CastlePlayerBinding checked;
        if (!resolve_castle_player(level, archive, checked, error)) return false;
        unbound_references = checked.unbound_clip_references;
        if (binding.actor_id != checked.actor_id || binding.script_id != checked.script_id ||
            binding.model_id != checked.model_id || binding.model_header_offset != checked.model_header_offset)
            throw std::runtime_error("Ground player binding is stale");
        const auto& script = level.scripts[checked.script_id];
        const std::uint32_t idle_gate[] = {
            0x00300007,0x45,0xC000,0x4E,0x00000004,0x20000044,0x4E,0xB5,
            0x00000004,0x10000044,0x4E,0xB6,0x000C0006,0xAE,0xB5,0x002A0014};
        const std::uint32_t moving_gate[] = {
            0x00300007,0x45,0xC000,0x4E,0x00000004,0x20000044,0x4E,0xB5,
            0x00000004,0x10000044,0x4E,0xB6,0x000C0006,0xAE,0xB5,0x003E0014};
        const std::uint32_t idle_prefix[] = {
            0x001E0007,0x004E0004,0x4E,0x00020014,0x004F0004,0x7D,0xF6570011};
        const std::uint32_t idle_force[] = {
            0x008A0007,0x001E0007,0xB1,0x42314,0xBA,0xB5,0x00040014,
            0xB1,0x42314,0x7D,0x00720016,0x000D0007,0x00700015,
            0x001E0007,0x004E0004,0xBA,0x006C0014};
        const std::uint32_t idle_default[] = {0xB1,0x42314,0x7D};
        const std::uint32_t moving_prefix[] = {
            0xF48B0011,0x001E0007,0x004E0004,0x4E,0x00020014,0x004F0004,0x7D};
        const std::uint32_t idle_entry[] = {
            0x001E0007,0xB1,0x34274,0xBA,0x001E0007,0xB1,0x34C18,0xBA,
            0xB5,0x001E0007,0xB1,0x35040,0xBA,0xB5,0x00010014,0x7E,
            0x000C0004,0x000B0041,0x44,0x000E0043,0x44,0x002B0043,
            0x002B0006,0x000F0041,0xB2};
        const std::uint32_t moving_entry[] = {
            0x000B0004,0x10000044,0x4E,0x00120014,0x001E0007,0xB1,0x34274,
            0x4E,0x000C0014,0x001D0007,0x001F0007,0x4C,0x002E0041,
            0xB1,0x355C8,0x1ED,0x002E0004,0x001F0007,0x4B,0x166,
            0x00010016,0x7E,0x000C0004,0x000B0041,0x44,0x00120041,0xB2};
        const std::uint32_t stop[] = {
            0x000E0006,0x44,0x4E,0x00060014,0xB1,0x34C18,0x1ED,
            0x10000044,0x000C0041,0x02250016};
        const std::uint32_t moving_leaf[] = {
            0x000D0007,0x00070015,0x001E0007,0x004E0004,0xBA,0x00030014,
            0xB1,0x44E14,0x7D,0x001E0007,0xB1,0x44E14,0x4E,0x002E0014,
            0x000E0006,0x002B0044,0xBC,0x000A0014,0x1D8,0x04CC0044,
            0x000E0006,0x45,0x5D753,0x4B,0x1CCC0044,0x158,0xFF,0x001F0016,
            0x001D0007,0x002E0041,0xB1,0x43954,0x1D5,0x44,0x00910007,
            0x002E0004,0x4B,0x001F0007,0x4C,0x00910007,0x158,0x1D6,
            0x44,0x000E0006,0x002B0044,0x4A,0x45,0x1DB9F,0x4B,0x10000044,
            0x158,0x00920040,0x001F0007,0x00910007,0x4C,0x10000044,
            0x00920007,0x157,0xFF,0x001F0016,0x1D8};
        // Third of the six local->clip entries of the idle table (local5), which
        // is the entry harry_idle_context resolves as the40D38 variation source.
        const std::uint32_t variation_source[] = {
            0x000A0014,0x001B0004,0x00050041,0x001A0004,0x001B0004,0x00000049,
            0xB1,0x40D38,0x000001B0,0x001B0008,0x00000047,0x00080004};
        // These four leaves carry no 0xB1 operand, so a non-empty result would
        // mean a DPSX reference this module never validates.
        if (!source_words(script,leaf_index(0x7406C),idle_gate).empty() ||
            !source_words(script,leaf_index(0x74764),moving_gate).empty() ||
            !source_words(script,leaf_index(0x74154),idle_prefix).empty() ||
            !source_words(script,leaf_index(0x7489C),moving_prefix).empty())
            throw std::runtime_error("Ground animation gate leaf carries an operand");
        const auto idle_force_ops = source_words(script,leaf_index(0x741B0),idle_force);
        const auto idle_default_ops = source_words(script,leaf_index(0x74398),idle_default);
        const auto idle_entry_ops = source_words(script,leaf_index(0x71C34),idle_entry);
        const auto moving_entry_ops = source_words(script,leaf_index(0x71C98),moving_entry);
        const auto stop_ops = source_words(script,leaf_index(0x746B0),stop);
        const auto moving_leaf_ops = source_words(script,leaf_index(0x74D5C),moving_leaf);
        const auto variation_ops = source_words(script,leaf_index(0x73ECC),variation_source);
        if (idle_force_ops.size()!=2 || idle_default_ops.size()!=1 ||
            idle_force_ops[0]!=idle_force_ops[1] || idle_default_ops[0]!=idle_force_ops[0])
            throw std::runtime_error("Harry idle assignment leaves disagree");
        if (moving_leaf_ops.size()!=3 || moving_leaf_ops[0]!=moving_leaf_ops[1])
            throw std::runtime_error("Harry moving assignment leaves disagree");
        if (idle_entry_ops.size()!=3 || moving_entry_ops.size()!=2 || stop_ops.size()!=1 ||
            variation_ops.size()!=1 || idle_entry_ops[0]!=moving_entry_ops[0] ||
            idle_entry_ops[1]!=stop_ops[0])
            throw std::runtime_error("Harry idle-entry hold references disagree");
        PlayerGroundAnimationProfile next; next.model = checked.model_id;
        next.idle_header = idle_force_ops[0];
        next.moving_header = moving_leaf_ops[0];
        next.moving_secondary_header = moving_leaf_ops[2];
        // Each operand below was read from THIS map's own bank, so it must
        // resolve to this map's own original animation header. An operand of 0
        // is the typed unbound reference and is carried as such; the consumer
        // decides below, and only a consumer that needs the clip refuses.
        next.idle_clip = resolve_clip_reference(level,archive,next.model,next.idle_header,next.idle_header==0);
        next.moving_clip = resolve_clip_reference(level,archive,next.model,next.moving_header,next.moving_header==0);
        next.moving_secondary_clip = resolve_clip_reference(level,archive,next.model,next.moving_secondary_header,
                                                            next.moving_secondary_header==0);
        for (std::size_t i=0;i<next.idle_entry_hold_clips.size();++i)
            next.idle_entry_hold_clips[i]=resolve_clip_reference(level,archive,next.model,idle_entry_ops[i],
                                                                 idle_entry_ops[i]==0);
        (void)resolve_clip_reference(level,archive,next.model,moving_entry_ops[1],moving_entry_ops[1]==0);
        // The idle table may leave52 playing when the cutscene lock ends. It is an
        // ordinary source clip, not an override and not one of the three special
        // idle-entry hold references, and this scene may leave it unbound.
        next.idle_variation_clip = resolve_clip_reference(level,archive,next.model,variation_ops[0],
                                                          variation_ops[0]==0);
        next.stop_clip=next.idle_entry_hold_clips[1];
        // Slots 78/79. These two are the ONLY startup clip references this port
        // consumes, and the only consumer compares the current clip against
        // them - it never indexes them here. An unbound value therefore means
        // "this map has no such clip" and must NOT deny the whole binding.
        next.surface_clip = resolve_clip_reference(level,archive,next.model,
            checked.clip_references[2].header_offset,checked.clip_references[2].unbound);
        next.surface_exit_clip = resolve_clip_reference(level,archive,next.model,
            checked.clip_references[3].header_offset,checked.clip_references[3].unbound);
        // These two are indexed on every update, so a consumer that needs them
        // refuses BY NAME here rather than dereferencing an unbound id.
        // These two are indexed on every update, so a consumer that needs them
        // refuses BY NAME here rather than dereferencing an unbound id.
        next.moving_frames = required_clip(archive,next.model,next.moving_clip,"moving clip").total_frames;
        next.secondary_frames = required_clip(archive,next.model,next.moving_secondary_clip,
                                              "moving secondary clip").total_frames;
        out = next; return true;
    } catch (const std::exception& ex) {
        error=ex.what();
        if (unbound_references)
            error+=std::string(" (unbound startup clip references: ")+std::to_string(unbound_references)+")";
        return false;
    }
}

bool update_player_ground_animation(const ActorArchive& archive,
                                    const PlayerGroundAnimationProfile& profile,
                                    const PlayerGroundAnimationContext& context,
                                    PlayerTransitionState& state,
                                    PlayerGroundAnimationResult& out,
                                    std::string& error) {
    error.clear();
    try {
        // CONSUMER POLICY, applied one consumer at a time.
        // These clips are indexed and walked on every update, so each of them
        // MUST exist: an unbound one refuses here BY NAME.
        const auto& moving=required_clip(archive,profile.model,profile.moving_clip,"moving clip");
        const auto& secondary=required_clip(archive,profile.model,profile.moving_secondary_clip,
                                            "moving secondary clip");
        (void)required_clip(archive,profile.model,profile.idle_clip,"idle clip");
        // The surface pair is used ONLY as a comparison key in this stage
        // (next.current_clip==profile.surface_clip). It is never indexed, so an
        // unbound value is not a missing clip the consumer needs: it means the
        // map has no surface clip and the comparison is simply never true. A
        // clip that does not exist cannot be format-validated, so it is skipped
        // rather than substituted.
        if (profile.surface_clip!=absent_clip) (void)clip(archive,profile.model,profile.surface_clip);
        if (profile.surface_exit_clip!=absent_clip) (void)clip(archive,profile.model,profile.surface_exit_clip);
        const auto& current=required_clip(archive,profile.model,state.current_clip,"current clip");
        if (state.current.frame>=current.total_frames || context.terrain_surface>15 || context.speed<0 ||
            context.speed>4096 || profile.moving_frames!=moving.total_frames ||
            profile.secondary_frames!=secondary.total_frames)
            throw std::runtime_error("Ground animation clock, speed or profile is invalid");
        PlayerGroundAnimationResult result; result.state=context.state;
        result.previous_state=context.previous_state;
        auto unsupported=[&](PlayerGroundAnimationStatus status) {
            //Nothing from the tentative stage was committed. Report only the
            //declined source leaf, never effects on the temporary copy.
            PlayerGroundAnimationResult declined;declined.status=status;
            declined.state=context.state;declined.previous_state=context.previous_state;
            out=declined;return true;
        };
        if ((context.state!=0x1000 && context.state!=0x2000) ||
            (context.previous_state!=0x1000 && context.previous_state!=0x2000))
            return unsupported(PlayerGroundAnimationStatus::UnsupportedState);
        if (special_surface(context)) return unsupported(PlayerGroundAnimationStatus::SpecialSurface);
        // The remaining ordinary leaf has no dynamic assignments to these
        // known clips. Other current action clips require their own source path.
        const bool entry_hold=std::find(profile.idle_entry_hold_clips.begin(),
            profile.idle_entry_hold_clips.end(),state.current_clip)!=profile.idle_entry_hold_clips.end();
        // absent_clip can never equal a valid current_clip, so a scene whose
        // variation reference is unbound simply has no variation clip to be in.
        if (state.current_clip!=profile.idle_clip && state.current_clip!=profile.idle_variation_clip &&
            state.current_clip!=profile.moving_clip &&
            state.current_clip!=profile.surface_clip && state.current_clip!=profile.surface_exit_clip && !entry_hold)
            return unsupported(PlayerGroundAnimationStatus::ScriptOverride);
        if (context.global94 || (context.state==0x1000 ? context.global44!=0 :
                                context.global10!=0 || context.global63!=0))
            return unsupported(PlayerGroundAnimationStatus::ScriptOverride);
        auto next=state;
        auto mode=context.state;
        if (mode==0x2000 && context.previous_state==0x1000) {
            //71C98..71CF0: the special34274→355C8 phase-preserving entry
            // remains outside this finite ordinary-ground stage.
            if (next.current_clip==profile.idle_entry_hold_clips[0])
                return unsupported(PlayerGroundAnimationStatus::ScriptOverride);
            next.current.playing=false; result.entry_playing_cleared=true; //7E71CEC
        }
        if ((mode==0x2000 && context.speed==0) ||
            (mode==0x1000 && context.previous_state==0x2000)) {
            if (context.speed!=0) return unsupported(PlayerGroundAnimationStatus::UnsupportedState);
            // The stop transition indexes the clip, so the stop clip is a
            // consumer that needs it and refuses BY NAME when unbound.
            (void)required_clip(archive,profile.model,profile.stop_clip,"stop clip");
            if (!begin_player_transition(archive,profile.model,profile.stop_clip,next,error))
                return false;
            mode=0x1000; result.stop_transition_started=true;
            result.clip_consumer_offset=0x746C8;
        }
        if (mode==0x1000 && context.previous_state!=0x1000) {
            if (context.global31) return unsupported(PlayerGroundAnimationStatus::ScriptOverride);
            const bool held=std::find(profile.idle_entry_hold_clips.begin(),
                profile.idle_entry_hold_clips.end(),next.current_clip)!=profile.idle_entry_hold_clips.end();
            if (!held) {next.current.playing=false;result.entry_playing_cleared=true;} //7E71C70
        }
        if (next.current_clip==profile.surface_clip)
            start_clip(next,profile.surface_exit_clip,mode==0x1000?0x74168:0x748B4,result);
        if (mode==0x1000) {
            if ((context.actor_flags&0x4000) && next.current_clip!=profile.idle_clip)
                start_clip(next,profile.idle_clip,0x741D4,result);
            else if (!next.current.playing && next.current_clip!=profile.surface_clip) {
                if (context.global47 || context.global87)
                    return unsupported(PlayerGroundAnimationStatus::ScriptOverride);
                if (context.idle_context_request)
                    return unsupported(PlayerGroundAnimationStatus::IdleContext);
                if (context.idle_variation_due)
                    return unsupported(PlayerGroundAnimationStatus::IdleVariation);
                start_clip(next,profile.idle_clip,0x743A0,result);
            }
        } else {
            if (!next.current.playing && next.current_clip!=profile.surface_clip)
                start_clip(next,profile.moving_clip,0x74D7C,result);
            if (next.current_clip==profile.moving_clip) {
                if (context.speed<=43) {
                    clear_secondary(next,result);
                    //74DA8..74DC8: [minimum, speed*coefficient, maximum]
                    // feeds opcode158. The minimum is not an added bias.
                    const auto value=q12_multiply(context.speed,0x5D753);
                    next.current.rate_q12=static_cast<std::uint16_t>(std::clamp(value,1228,7372));
                } else {
                    if (next.fade_previous)
                        return unsupported(PlayerGroundAnimationStatus::ActiveTransition);
                    const auto old_phase=static_cast<std::int32_t>(next.current.frame*4096u+next.current.fraction_q12);
                    //1D5 starts a fresh previous clock every script update;
                    //1D6 advances it to the remapped whole frame, with zero
                    // fraction. Both clips' native geometry remains assembled.
                    next.has_previous=true; next.previous_clip=profile.moving_secondary_clip;
                    next.previous=PlayerAnimationClock{};
                    const auto previous_span=static_cast<std::int32_t>(secondary.total_frames*4096u);
                    const auto current_span=static_cast<std::int32_t>(moving.total_frames*4096u);
                    const auto phase=std::clamp(script_divide(q12_multiply(previous_span,old_phase),current_span),
                                               0,previous_span);
                    next.previous.frame=std::min(static_cast<std::uint32_t>(phase)>>12,secondary.total_frames-1);
                    const auto weight=std::clamp(q12_multiply(context.speed-43,0x1DB9F),0,4096);
                    next.previous_weight_q12=static_cast<std::uint32_t>(weight);
                    const auto ratio=script_divide(current_span,previous_span);
                    const auto rate=4096+q12_multiply(ratio-4096,weight);
                    next.current.rate_q12=static_cast<std::uint16_t>(rate);
                    result.secondary_retimed=true;
                }
                result.rate_updated=true;
            } else clear_secondary(next,result); //74E4C; unhandled turn/rate clips refused above
        }
        result.state=mode; result.previous_state=mode;
        result.status=(result.restarted||result.rate_updated||result.secondary_cleared||result.stop_transition_started)?
                       PlayerGroundAnimationStatus::Applied:PlayerGroundAnimationStatus::Retained;
        state=next;out=result;return true;
    } catch (const std::exception& ex) {error=ex.what();return false;}
}

} // namespace hp1native
