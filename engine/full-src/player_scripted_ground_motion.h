#pragma once
#include "player_ground_motion.h"
#include "actor_instances.h"
namespace hp1native {
// Own Harry scalar source qualification; actual caller admission is separate.
class PlayerScriptedGroundProfile {
public:
    bool ready() const noexcept { return ready_; }
private:
    bool ready_ = false;
    bool finite_caller_ = false;
    std::int32_t actor_id_ = -1;
    ActorScriptEntry entry_{};
    std::uint64_t source_hash_ = 0;
    std::array<std::uint32_t,2> current_headers_{},current_clips_{};
    std::uint32_t coefficient_compare_=0,cap_compare_=0;
    friend struct PlayerScriptedGroundAccess;
    friend bool load_player_scripted_ground_profile(const std::filesystem::path&,
        const CastleHubLevelRecords&, PlayerScriptedGroundProfile&, std::string&);
};
// Original executable and exact own Harry scalar/projection windows.
// Failure leaves the profile unchanged. Loads source data, executes no guest code.
bool load_player_scripted_ground_profile(const std::filesystem::path&,
    const CastleHubLevelRecords&, PlayerScriptedGroundProfile&, std::string&);

struct PlayerScriptedGroundCallerObservations {
    std::uint32_t actor_id = 0, script_id = 0, source_offset = 0;
    std::uint32_t local12 = 0, local11 = 0, current_animation_header = 0;
    // All must be explicitly supplied by the source caller. The generation
    // equality ties consumed semantic contact to its current owned lifetime.
    bool globals_known = false, pose_known = false, animation_known = false;
    bool primary_floor_known = false, primary_surface_known = false, wall_known = false;
    std::uint32_t primary_owner_actor = 0;
    std::uint64_t primary_generation = 0, consumed_primary_generation = 0;
    std::int32_t global5 = 0, global6 = 0, global12 = 0;
    std::int32_t global10 = 0, global148 = 0, global63 = 0;
    TerrainPosition position{};
    std::uint32_t yaw_q12 = 0;
    std::int32_t speed = 0, floor_height = 0;
    std::uint8_t surface = 0;
    std::int16_t wall_angle = -1;
};
// Pure bounded scalar3A88..3DA4/1128 projection for scripted6144/2048,
// retained source cap988, or raw0 on resumed3A5C. Computes3B70 cap itself; command.source_wall_speed_cap
// must agree with it. First3A44/local11=1000/current53 or resumed3A5C/local11=2000/
// current44E14 only. Raw0 preserves yaw and may produce speed0; this scalar
// result does not execute the required stop/idle animation or ASL yield.
// Unknown contacts, airborne/special/override routes refuse
// atomically. No clock, animation commit, callback, inputlock release or yield.
bool tick_player_scripted_ground_motion(const PlayerScriptedGroundProfile&,
    const PlayerPoseTables&, const PlayerScriptedGroundCallerObservations&,
    const PlayerGroundCommand&, const PlayerGroundState&, PlayerGroundTick&, std::string&);
// Own scalar only: current source/profile and typed own idle/moving header domain.
// Actual special coefficient equality refuses; own cap equality uses original
// min(speed,43)/min(strength,988). No entry/animation/context/contact/yield effects.
bool tick_player_owned_scripted_ground_motion(const PlayerScriptedGroundProfile&,
    const CastleHubLevelRecords&,const PlayerPoseTables&,
    const PlayerScriptedGroundCallerObservations&,const PlayerGroundCommand&,
    const PlayerGroundState&,PlayerGroundTick&,std::string&);
} // namespace hp1native
