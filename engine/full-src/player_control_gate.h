#pragma once
#include "actor_events.h"
#include "player_motion_animation.h"
#include "recovered_gameplay.h"

namespace hp1native {

// Finite Harry script11 input core and grounded idle re-entry. This is not the
// whole type2 callback2160, E20 reset, or Harry's complete controller FSM.
struct PlayerControlGateProfile { bool ready=false; };
enum class PlayerControlGateStatus {
    Ok, InvalidProfile, UnsupportedSource, InvalidActor, InvalidInput,
    InvalidAnimation, UnsupportedAnimationSelector, ControlResetRequired,
    UnsupportedMode, InvalidEntryOrigin, IoFailure
};
struct HarryInputSample {
    bool observed=false;
    std::uint32_t held=0, pressed=0; // source fields3F/41, already routed input
    std::int32_t strength=0, heading_q12=0; // source44/46; heading modulo24bits
    // Source field78 is the raw actor-update counter7CCD0, NOT milliseconds or
    // Q12.10110 clears it;35D08 increments once per update, with u32 wrap.
    std::int32_t actor_update_counter=0;
};
enum class HarryInputGateReason {
    Normal, ButtonsMuted, Global4, CameraFlags100, PreviousOrCurrentGlobal12,
    First15Updates
};
struct HarryInputGateResult {
    HarryInputGateReason reason=HarryInputGateReason::Normal;
    std::int32_t strength_before=0,strength_after=0,heading_before=0,heading_after=0;
    std::int32_t previous_global12=0,current_global12=0;
    bool analog_sample_used=false;
};
enum class HarryIdleEntryOrigin { ModeEntry, Global31LoopBreak };
struct HarryIdleEntryResult {
    bool global31_cleared=false, blocked_loop_applied=false;
    bool secondary_cleared=false, playing_cleared=false;
    std::int32_t global31_before=0;
};

bool prepare_player_control_gate(const std::filesystem::path& original_executable,
    const CastleHubLevelRecords&,PlayerControlGateProfile&,std::string& error);

// Actual startup30A0/30A4 sets field1A/A4=1.30BC field86 writes actor+168,
// a distinct property. This supplies the existing event recipient metadata;
// it NEVER adds80000 just to receive camera53's broadcast. Exact Harry only.
PlayerControlGateStatus apply_harry_startup_event_category(const PlayerControlGateProfile&,
    const CastleHubLevelRecords&,ActorInstance&,ActorEventRecipient&,std::string& error);

// Ports the exact1AD0..1C64 input slice reached by183C from2160. Earlier audio,
// fade, scripted motion and E20 effects are outside this function. Call only
// with their actual current Globals and the routed source sample. Global31!=0
// returns ControlResetRequired atomically; it does not fabricate E20 execution.
// g12!=0 or previous local63!=0 clears7/8/9 but PRESERVES6/5. The source then
// stores g12 in local63: after the final g12 decrement there is one blocked
// update before fresh analog input. No OS input is polled or guessed here.
PlayerControlGateStatus apply_harry_input_gate(const PlayerControlGateProfile&,
    const CastleHubLevelRecords&,ActorInstance&,hp1_native::gameplay::Globals&,
    const HarryInputSample&,HarryInputGateResult&,std::string& error);

// Actual idle35F8→11B8. ModeEntry requires current local12=1000; a loop-break
// additionally requires nonzero g31 and executes3A44's g43/g54 clears first.
// Clears g31, pitch/roll, secondary animation and playing exactly on the
// qualified first-scene g148=0/local68..75 source-reference0 branch. Existing
// nonzero custom selectors explicitly refuse; current clip/hold refs are real
// archive offsets, not clip-name guesses. This does not enter1000 from another
// mode, execute E20 or advance an animation clock. Caller owns those stages.
PlayerControlGateStatus apply_harry_idle_entry(const PlayerControlGateProfile&,
    const CastleHubLevelRecords&,const ActorArchive&,const PlayerGroundAnimationProfile&,
    ActorInstance&,hp1_native::gameplay::Globals&,PlayerTransitionState&,
    HarryIdleEntryOrigin,HarryIdleEntryResult&,std::string& error);

} //namespace hp1native
