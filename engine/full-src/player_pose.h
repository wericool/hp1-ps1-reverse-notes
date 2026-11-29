#pragma once

#include "actor_asset.h"
#include "castle_player.h"
#include "world_basis.h"
#include <array>
#include <filesystem>

namespace hp1native {

// Original 4096-entry Q12 sine data. Loaded from EURO1.GAM as an asset; this
// module executes native C++, with no PS1 CPU, device, or memory interface.
struct PlayerPoseTables { std::array<std::int16_t, 4096> sine{}; };
bool load_player_pose_tables(const std::filesystem::path& executable,
                            PlayerPoseTables&, std::string& error);

// 36C58..36C98: signed map angles become long angles <<12; translations are
// copied unchanged. 13E0C and34528 construct the row-major Q12 object MATRIX.
bool prepare_player_world_matrix(const LevelSourcePose&, const PlayerPoseTables&,
                                 SourceActorMatrix&, std::string& error);

struct PlayerSamplePair {
    std::uint32_t first = 0, second = 0;
    std::uint16_t weight_q12 = 0;
    bool has_second = false;
};
// 538D8 uses group0 time, not a separate timeline for each bone. The original
// 53750 integer division truncates the Q12 weight; no guessed clip FPS.
bool select_player_samples(const ActorAnimation&, std::uint32_t frame,
                           PlayerSamplePair&, std::string& error);

struct PlayerGroupMatrix {
    std::array<std::int16_t, 9> rotation{};
    std::array<std::int16_t, 3> translation{};
};
// Integer output of22C2C needed by source geometry. No float mesh is built.
struct ActorGroupPose {
    PlayerSamplePair samples;std::vector<PlayerGroupMatrix> groups;
};
struct PlayerEvaluatedPose {
    PlayerSamplePair samples;
    std::vector<PlayerGroupMatrix> groups;
    ActorRenderMesh mesh; // complete actor-local mesh, source-positive Y, units / 1024
};
// Native port of53820/56268/560E8 + the base-clip branch of22C2C. Explicit
// clip/frame; active supplemental layers/morph vertices are not inferred.
// Quaternion interpolation is fixed-point, sign-corrected LERP, not SLERP.
// Failure leaves output unchanged. Mesh positions use the derived Q12 matrices
// as floating native geometry; no historical screen/vertex quantization.
bool evaluate_player_pose(const ActorArchive&, std::uint32_t model,
                          std::uint32_t clip, std::uint32_t frame,
                          PlayerEvaluatedPose&, std::string& error);

// Read-only 22C2C secondary full-body branch. No clocks, flags, or actor
// movement are advanced here. Root-motion tables belong to the already
// completed game update; this consumer only samples skeletal groups.
// A null pointer or zero weight selects the base without reading a secondary
// frame. Primary masked layers and morph vertices remain separate paths.
struct ActorSecondaryPose {
    std::uint32_t clip=0,frame=0,weight_q12=0;
};
bool evaluate_actor_secondary_pose(const ActorArchive&,std::uint32_t model,
    std::uint32_t base_clip,std::uint32_t base_frame,const ActorSecondaryPose*,
    PlayerEvaluatedPose&,std::string& error);
// r607: the masked PRIMARY context layer of the original render pose 0x22C2C. A group whose bit (1 << (group & 31)) is set in `mask`
// (context +0C) takes the primary clip's key (rotation AND translation) plus the delta computed after group 0:
// delta = final group-0 translation - primary group-0 translation (16-bit wrap); masked groups skip any secondary blend.
struct ActorPrimaryPose {
    std::uint32_t clip=0,frame=0,mask=0;
};
// Same source selection/interpolation/masked layers as the mesh wrappers.
// Failure preserves out. Morph and undefined group0 mask remain refused.
bool evaluate_actor_group_pose(const ActorArchive&,std::uint32_t model,
    std::uint32_t base_clip,std::uint32_t base_frame,const ActorPrimaryPose*,const ActorSecondaryPose*,
    ActorGroupPose&,std::string& error);
bool evaluate_actor_layered_pose(const ActorArchive&,std::uint32_t model,
    std::uint32_t base_clip,std::uint32_t base_frame,const ActorPrimaryPose*,const ActorSecondaryPose*,
    PlayerEvaluatedPose&,std::string& error);

struct PlayerAnimationClock {
    std::uint32_t frame = 0;
    std::uint16_t fraction_q12 = 0, rate_q12 = 0x1000;
    bool playing = true;
};
struct PlayerAnimationTick {
    std::uint32_t frames_advanced = 0;
    std::uint16_t trigger_flags = 0;
    bool finished = false;
};
// Base3534C semantics for clips without root-motion/morph payloads. One call is
// one original actor-update tick. Seconds→tick scheduling belongs to the game.
// Holds final frame and clears playing; does not invent an automatic loop.
bool tick_player_animation(const ActorAnimation&, PlayerAnimationClock&,
                           PlayerAnimationTick&, std::string& error);

// Full-body previous-clip context from opcode1ED/4183C. Clip IDs refer to the
// parsed archive, not guessed action names. The separately masked primary
// layer at context+0/+C is outside this API.
struct PlayerTransitionState {
    std::uint32_t current_clip = 0;
    PlayerAnimationClock current;
    bool has_previous = false;
    std::uint32_t previous_clip = 0;
    PlayerAnimationClock previous;
    std::uint32_t previous_weight_q12 = 0; // context+1C, 4096 = previous only
    bool fade_previous = false; // actor flag20000; previous.playing = flag10000
};
struct PlayerTransitionPose {
    PlayerEvaluatedPose pose;
    PlayerSamplePair previous_samples;
    bool previous_sampled = false;
};
struct PlayerTransitionTick {
    PlayerAnimationTick current, previous;
    std::uint16_t trigger_flags = 0;
    bool previous_final_hold = false;
    bool fade_finished = false;
};
// Saves the current clip/frame/rate/fraction as previous, then starts the new
// clip at0/rate1000/fraction0, enables both clocks and weight1000 (41870..E4).
bool begin_player_transition(const ActorArchive&, std::uint32_t model,
                             std::uint32_t new_clip, PlayerTransitionState&,
                             std::string& error);
// 22C2C full-body path: interpolate each clip first, then fixed quaternion /
// translation LERP with context weight, then560E8. Never matrix/vertex blending.
bool evaluate_player_transition(const ActorArchive&, std::uint32_t model,
                                const PlayerTransitionState&,
                                PlayerTransitionPose&, std::string& error);
// 3534C base+previous clocks and35868 fade: previous final holds while fading;
// weight decreases400 once/update. Previous triggers when weight>800, current
// when<=800, assessed before the decrement. No root-motion/morph/primary layer.
bool tick_player_transition(const ActorArchive&, PlayerTransitionState&,
                            PlayerTransitionTick&, std::string& error);

struct CastlePlayerIdlePose {
    std::uint32_t model = 0, clip = 0, frame = 0;
    std::uint32_t clip_reference_offset = 0, clip_consumer_offset = 0;
    SourceActorMatrix world;
    PlayerEvaluatedPose pose;
};
// Qualified source grounded-idle choice at script741CC..741D4, frame0, source
// map placement. This is an explicit native controller's initial idle state,
// NOT a claim that all original startup/cutscene/collision branches are ported.
bool prepare_castle_player_grounded_idle(const CastleHubLevelRecords&,
                                        const ActorArchive&,
                                        const CastlePlayerBinding&,
                                        const PlayerPoseTables&,
                                        CastlePlayerIdlePose&, std::string& error);

} // namespace hp1native
