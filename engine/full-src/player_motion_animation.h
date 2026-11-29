#pragma once

#include "player_pose.h"

namespace hp1native {

struct PlayerGroundAnimationProfile {
    std::uint32_t model = 0;
    std::uint32_t idle_clip = 0, moving_clip = 0, moving_secondary_clip = 0;
    std::uint32_t stop_clip = 0;
    std::uint32_t idle_variation_clip = 0; // source typed one-item40D38 idle table
    std::array<std::uint32_t,3> idle_entry_hold_clips{}; // refs34274/34C18/35040
    std::uint32_t surface_clip = 0, surface_exit_clip = 0;
    std::uint32_t idle_header = 0, moving_header = 0, moving_secondary_header = 0;
    std::uint32_t moving_frames = 0, secondary_frames = 0;
};

// Resolves references from the qualified CastleHub Harry script and the actual
// archive headers. The numeric clip ordinals are never action selectors.
bool resolve_player_ground_animations(const CastleHubLevelRecords&,
                                     const ActorArchive&,
                                     const CastlePlayerBinding&,
                                     PlayerGroundAnimationProfile&,
                                     std::string& error);

struct PlayerGroundAnimationContext {
    // Original local12 state values, NOT shifted Q12 constants. Small opcode44
    // pushes its signed high half unchanged (36F50/3E7D4).
    std::int32_t state = 0x1000;
    std::int32_t previous_state = 0x1000; // local11, last entered mode
    std::int32_t parameter0 = 0x2000;
    std::uint8_t terrain_surface = 0; // actor+E4 byte4 low nibble, field30
    std::int32_t global12 = 0;
    std::int32_t speed = 0; // global14, raw source displacement units/update
    std::uint32_t actor_flags = 0; // actor+9C; field8A is bit4000

    // Earlier script override leaves are deliberately explicit. These must be
    // the caller's current native gameplay values, not inferred from movement.
    std::uint32_t global10 = 0, global44 = 0, global94 = 0, global63 = 0, global31 = 0;
    std::uint32_t global47 = 0, global87 = 0;
    // Values of the predicates at742E4/74354, after earlier idle events. This
    // module does not fabricate clock/random/interaction state to choose them.
    bool idle_context_request = false, idle_variation_due = false;
};

enum class PlayerGroundAnimationStatus {
    Applied, Retained, UnsupportedState, SpecialSurface,
    ScriptOverride, IdleContext, IdleVariation, ActiveTransition
};
struct PlayerGroundAnimationResult {
    PlayerGroundAnimationStatus status = PlayerGroundAnimationStatus::Retained;
    std::uint32_t clip_consumer_offset = 0; // original DPSX7D/1ED site, zero = none
    std::int32_t state = 0x1000; // resulting local12; zero-speed2000 enters1000
    std::int32_t previous_state = 0x1000; // resulting local11
    bool restarted = false, rate_updated = false;
    bool secondary_cleared = false, secondary_retimed = false;
    bool entry_playing_cleared = false, stop_transition_started = false;
};

// Finite ordinary-ground animation stage after3534C's clocks and the native
// ground-motion stage. Ports default7D/restart + full-body1D5/1D6 timing:
// moving74D5C..74E48 and ordinary idle74154..743A0. Entry71C98 uses7E to STOP
// playing without changing clip/time, so1000→2000 need not wait out the idle.
// Moving speed0 starts1ED(ref34C18) at746C8 and enters1000; entry71B5C preserves
// that11-frame stop clip. Caller stores result.state/previous_state for nexttick.
// The C-surface F78 branch,
// scripted overrides and random idle variants return an explicit status and
// leave the animation state unchanged. This is not the complete Harry FSM.
// A successful true return may be a deliberate unsupported/retained status;
// false denotes invalid input/source data. Failure leaves both outputs intact.
bool update_player_ground_animation(const ActorArchive&,
                                    const PlayerGroundAnimationProfile&,
                                    const PlayerGroundAnimationContext&,
                                    PlayerTransitionState&,
                                    PlayerGroundAnimationResult&,
                                    std::string& error);

} // namespace hp1native
