#pragma once
#include "actor_events.h"
#include "cutscene_camera.h"

namespace hp1native {
struct IntroTailWaypoint {
    std::array<std::int32_t,3> position{},angles_q12{};
    std::int32_t duration_frames_q12=0;
    std::uint32_t flags=0;
};
struct CastleIntroCameraTailProfile {
    bool ready=false;
    std::array<IntroTailWaypoint,5> waypoints{}; // original56..60
    std::int32_t groups_q12=8192,second_phase_step=544;
};
enum class IntroTailStage {
    Prepare57,Pause57,Enter58,Move58,Pause59,Pause60,
    Resume1620,Resume1638,Resume1650,Resume1784,Done
};
struct CastleIntroCameraTailState {
    bool ready=false;
    IntroTailStage stage=IntroTailStage::Prepare57;
    std::int32_t child_actor_id=-1,camera_actor_id=-1,root_actor_id=-1;
    std::int32_t waypoint=57,counter_q12=4096,pause_remaining_q12=0;
    std::uint32_t phase=0,base_pose_count=0;
    std::uint64_t last_dispatch=0;
};
// These are actual owner observations. No ASL globals/input/OtherPlayer are
// silently invented. scheduler_runnable means the original wait/yield boundary
// has been serviced by the owner's native actor scheduler for this dispatch.
struct IntroTailContext {
    bool globals_observed=false,counter_observed=false,input_observed=false;
    bool scheduler_runnable=false;
    std::array<std::int32_t,256> globals{};
    std::int32_t counter_q12=4096;
    std::uint32_t input_field65=0,controller_flags_9c=0,modal_lock_counter=0;
    std::uint64_t dispatch=0;
    IntroCameraOtherPlayer other_player;
};
enum class IntroTailEffectKind {
    GlobalWrite,CounterWrite,WaypointWrite,BaseCameraPose,Enqueue,
    OtherPlayerClear,ModalLockWrite,WaitZero,ControllerFlagsWrite
};
struct IntroTailEffect {
    IntroTailEffectKind kind=IntroTailEffectKind::GlobalWrite;
    std::uint32_t source_byte=0,index=0;
    std::int32_t value=0;
    ActorEventRequest event;
};
enum class IntroTailStatus {
    Ok,InvalidProfile,InvalidActor,InvalidState,MissingObservation,NotRunnable,
    UnsupportedCounterChange,UnsupportedPlayerAdjustment,Finished
};
struct IntroTailPlan {
    bool ready=false;
    std::array<IntroTailEffect,24> effects{};
    std::uint32_t effect_count=0;
    // Emit at the BaseCameraPose effect, using camera_focus before storing.
    // g26 is included once here; no smoothing/jitter/current-player seek branch.
    IntroCameraPoseAction base_camera;
    CastleIntroCameraTailState next_state;
};
bool prepare_castle_intro_camera_tail(const std::filesystem::path& original_executable,
    const CastleHubLevelRecords&,CastleIntroCameraTailProfile&,std::string& error);
// Call begin and plan on the SAME admitted dispatch where the first module
// returns NextSegmentBoundary (its216th visit). That module intentionally did
// not perform the branch: this tail starts with original phase65664 at1408.
IntroTailStatus begin_castle_intro_camera_tail(const CastleIntroCameraTailProfile&,
    const CastleIntroCameraState& first_segment,const ActorInstance& child,
    const ActorInstance& camera,const CameraServiceBindings&,
    CastleIntroCameraTailState&,std::string& error);

// Pure next-dispatch plan. Original writes/enqueues/yields remain in source
// order; applying them and committing next_state belongs to the owner. An
// enqueue means pending-count delivery only. This never executes callbacks or
// claims that Harry/camera has returned to its normal behavior. Four source
// wait0 sites can be encountered by the fresh g13==1000 ending; each requires a
// distinct scheduler admission, not an invented wall-clock delay.
IntroTailStatus plan_castle_intro_camera_tail(const CastleIntroCameraTailProfile&,
    const CastleIntroCameraTailState&,const CameraServiceBindings&,
    const IntroTailContext&,IntroTailPlan&,std::string& error);
} //namespace hp1native
