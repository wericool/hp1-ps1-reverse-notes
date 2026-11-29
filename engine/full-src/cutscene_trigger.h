#pragma once

#include "actor_instances.h"
#include "camera_service.h"
#include "level_globals.h"
#include "recovered_gameplay.h"

namespace hp1native {

// Finite original T1L1M001 actor15/script13 startup through its first D9.
// This is native data/control flow; it does not execute a MIPS/device runtime
// or the following cutscene/camera/animation scripts.
struct CutsceneTriggerProfile {
    bool ready = false;
    ActorScriptEntry trigger_entry, camera_order_site;
    ActorD9Descriptor first_spawn;
    std::uint32_t continuation_word = 0;
};

using CutsceneLevelContext = LevelGlobalsContext;

enum class CutsceneTriggerPhase {
    Constructed, ZeroWait, CameraOrder, Active, Requested, Stopped
};
struct CutsceneTriggerState {
    bool initialized = false;
    std::int32_t actor_id = -1;
    CutsceneTriggerPhase phase = CutsceneTriggerPhase::Constructed;
    std::uint32_t source_word = 0;
    std::uint16_t persistent_bit = 0; // native actor+C2; constructor349B0 clears
    std::uint8_t saved_episode = 0;
    std::uint64_t zero_wait_quantum = 0, last_quantum = 0;
    bool yielded_at_last_quantum = false;
};
struct CutscenePlayerObservation {
    bool available = false;
    std::array<std::int32_t, 3> position_q12{};
};
struct TriggerSpawnRequest {
    ActorD9Descriptor descriptor;
    ActorParentSnapshot parent;
    std::array<std::int32_t, 1> parameters{}; // constructor natural order
};
enum class CutsceneTriggerStatus {
    Ok, InvalidProfile, UnsupportedSource, IoFailure, AllocationFailure,
    InvalidState, InvalidContext, InvalidActor, InvalidLocals, InvalidWaypoint,
    MissingProgress, InvalidProgressId, AllocationLimit, InvalidQuantum,
    YieldedZeroWait, AwaitingCameraOrder, RetryCameraMissing,
    AwaitingNextQuantum,
    InvalidCameraCall, CameraServiceRefused, MissingPlayer,
    WaitingStartBit, OutsideRadius, Global4Busy, AlreadyPlayed,
    SpawnRequested, ContinuationUnsupported
};
struct CutsceneTriggerError {
    CutsceneTriggerStatus status = CutsceneTriggerStatus::Ok;
    std::uint32_t source_byte = 0;
    const char* stage = "";
};
struct CutsceneTriggerResult {
    CutsceneTriggerStatus status = CutsceneTriggerStatus::InvalidState;
    std::uint32_t source_byte = 0;
    std::int32_t squared_distance = 0, squared_threshold = 0, global4 = 0;
    bool camera_order_required = false;
    ActorScriptEntry camera_order_site;
    bool spawn_ready = false;
    TriggerSpawnRequest spawn;
};

// Qualifies exact original EU words, raw script13 code/switch table, the
// actual actor15 entry and first D9 descriptor. Refusal preserves output.
CutsceneTriggerStatus prepare_cutscene_trigger(const std::filesystem::path&,
    const CastleHubLevelRecords&, const CastleCameraServiceProfile&,
    CutsceneTriggerProfile&, CutsceneTriggerError* = nullptr) noexcept;

// Explicit level-loader36E88 ->3E8AC producer: clear all256 Globals values
// before native actor startup. An existing ready context refuses a second
// reset. Caller supplies the selected episode, rather than an invented gate.
CutsceneTriggerStatus initialize_cutscene_level_context(const CutsceneTriggerProfile&,
    std::uint32_t saved_episode, hp1_native::gameplay::Globals&,
    CutsceneLevelContext&, CutsceneTriggerError* = nullptr) noexcept;

// Fresh constructor semantics only: initializes this native actor's C2=0
// state at entry12C. Does not change the actor, globals or progression.
CutsceneTriggerStatus initialize_cutscene_trigger_state(const CutsceneTriggerProfile&,
    const ActorInstance&, CutsceneTriggerState&,
    CutsceneTriggerError* = nullptr) noexcept;

// Quantum is the owner's monotonic dispatch counter, not wall time. First
// call executes the initial C2 test and source0-wait at154, and yields. A
// later quantum requests op170 through camera_order_site. Feed the actual
// apply_camera_order result and current bindings back into this function;
// a missing camera is retry, not a guessed camera-ready success.
// AwaitingCameraOrder and its successful service acknowledgement may occur
// in the SAME quantum. Actual source yields (zero wait, missing camera,
// start-bit/radius/global waits) forbid another dispatch in that quantum.
//
// After admitted170, prepares exact Q12 radius/packed local13, checks the
// actual player and current Globals[4], marks C2, resets current waypoint,
// and emits the qualified D9 request. Stops at34C; no second spawn, mode,
// playback, completion or full120-actor scheduling claim. Root applies the
// request with instantiate_actor_d9; an allocation refusal after emission
// is separate from this source progress mark, which has already occurred.
// A failing admission changes no actor/state/progression. Earlier accepted
// phases (including parameter preparation) remain completed on later waits.
CutsceneTriggerResult advance_cutscene_trigger(const CutsceneTriggerProfile&,
    const CastleHubLevelRecords&, ActorInstance&, CutsceneTriggerState&,
    const CutsceneLevelContext&, const hp1_native::gameplay::Globals&,
    hp1_native::gameplay::ProgressState&, hp1_native::gameplay::ProgressAllocation&,
    std::uint64_t quantum, const CameraServiceBindings&,
    const CameraServiceCallResult* camera_order,
    const CutscenePlayerObservation&, CutsceneTriggerError* = nullptr) noexcept;

} // namespace hp1native
