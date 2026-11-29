#pragma once

#include "level_records.h"
#include "player_pose.h"
#include "terrain_collision.h"
#include "source_angles.h"
#include <string>

namespace hp1native {

// Harry script11, ordinary grounded local12=2000 branch. All distances remain
// original raw world units. One call is one35CD0 actor-update, not a draw frame.
struct PlayerGroundProfile {
    std::uint32_t actor_id = 13, script_id = 11;
    std::uint32_t helper_offset = 0x1128, speed_offset = 0x3abc;
    std::int32_t normal_target = 181, animation_target = 123;
    std::int32_t speed_step = 16, turn_threshold = 43;
    std::int32_t turn_base_q12 = 0x100000, turn_reduction_q12 = 0xedcfe7;
    std::int32_t airborne_gap = 409;
    bool source_qualified = false;
};
// Verifies this scene's Harry entry, complete ordinary helper and selected
// speed/turn words, plus the original EU arithmetic/position handler anchors.
// This loads executable DATA only. No CPUState or guest execution is involved.
// Refusal leaves output unchanged.
bool load_player_ground_profile(const std::filesystem::path& executable,
                                const CastleHubLevelRecords&,
                                PlayerGroundProfile&, std::string& error);

struct PlayerGroundInput {
    std::int32_t strength_q12 = 0;
    std::uint32_t heading_q12 = 0; // 24-bit angle; camera+stick modulo4096
};
// Original field44/46. stick_angle is already the SDK angle sample; this API
// does not substitute floating atan2 for the independently unported sampler.
PlayerGroundInput decode_player_ground_input(std::uint32_t radial_magnitude,
                                             std::int16_t camera_angle,
                                             std::int16_t stick_angle) noexcept;
// Exact3B70..3BDC predicate for the43/988 caps. input_heading is global5,
// retained when input strength becomes zero. current_animation_355c8 is an
// asset-reference comparison, not a guessed action label. Invalid angles
// refuse atomically. The enclosing global63 branch belongs to the caller.
bool evaluate_player_ground_wall_speed_cap(std::int16_t wall_angle,
                                           std::uint32_t actor_yaw_q12,
                                           std::uint32_t input_heading_q12,
                                           bool current_animation_355c8,
                                           bool& cap) noexcept;

struct PlayerGroundCommand {
    PlayerGroundInput input;
    // Script conditions are explicit rather than guessed from animation names.
    bool animation_reference_3a910 = false;
    bool global10 = false, global148 = false;
    bool source_wall_speed_cap = false; // caller must qualify3B70..3BDC
    bool global63 = false; // actor-relative turn153 path remains unsupported
    std::int32_t local0 = 0x2000, global12 = 0;
};
struct PlayerGroundState {
    TerrainPosition position{};
    std::uint32_t yaw_q12 = 0;
    std::int32_t speed = 0, velocity_x = 0, velocity_z = 0;
    // Previous42CC8 result is consumed BEFORE this tick's X/Z displacement.
    std::int32_t ground_height = 0;
    std::uint8_t ground_surface = 0;
};
enum class PlayerGroundDisposition { Moved, IdleTransition, AirborneTransition };
struct PlayerGroundTick {
    PlayerGroundState state;
    PlayerGroundDisposition disposition = PlayerGroundDisposition::Moved;
    std::int32_t strength_q12 = 0, target_speed = 0;
    std::uint32_t turn_step_q12 = 0;
};
// Native port of3A88..3BFC,3C00/3D04..3DA4 and1174..11B4. The interaction
// helper0BBC and animation changes are not executed here. global63 and the
// special C000/F78 branch refuse rather than pretending to be ordinary motion.
// Idle/airborne dispositions request the caller's original state transition;
// their later animation/physics branches are separate. Failure is atomic.
bool tick_player_ground_motion(const PlayerGroundProfile&, const PlayerPoseTables&,
                               const PlayerGroundCommand&, const PlayerGroundState&,
                               PlayerGroundTick&, std::string& error);

struct PlayerGroundCollisionProfile {
    std::uint32_t actor_flags = 0, interaction_flags = 0;
    std::int32_t radius = 0, height = 0;
    std::int16_t vertical_offset = 0;
};
struct PlayerGroundContactState {
    std::int32_t height = 0;
    std::uint8_t surface = 0;
    std::uint16_t flags = 0;
    std::int16_t wall_angle = -1;
    TerrainContact floor;
};
struct PlayerGroundContactStep {
    TerrainPosition position{};
    PlayerGroundContactState contact;
    std::uint32_t wall_contacts = 0;
    TerrainPosition applied_push{};
    bool floor_selected = false, missing_floor = false, rolled_back_xz = false;
};
// Static branches of44068 then42CC8, after the VM movement. Exactly one
// averaged push; clears flags4/8 at360A8 before the queries. No invented
// maximum-step test or repeated push iterations.
// Missing-floor edge guard restores PREVIOUS X/Z under source flags40000/A0.
// Y is not snapped here: the following script tick consumes contact.height.
// Dynamic actor floors/walls, collision dispatch gates, ceiling and callback
// side effects remain separate; this is an explicit static-ground subset.
// Refusal leaves output unchanged.
TerrainStatus apply_player_ground_contacts(const TerrainCollision&, const SourceAngleTable&,
                                           const PlayerGroundCollisionProfile&,
                                           const TerrainPosition& previous,
                                           const TerrainPosition& moved,
                                           const PlayerGroundContactState&,
                                           PlayerGroundContactStep&,
                                           TerrainError* = nullptr) noexcept;

} // namespace hp1native
