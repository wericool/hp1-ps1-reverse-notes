#pragma once
#include "camera_service.h"
#include <array>
#include <string>

namespace hp1native {

// Recovered script44+11F0, parameter10000, first path56->57 only.
// Positions are original raw signed32 values; angles are original signedQ12
// angle words. Source arithmetic and op38 writes are independent of a renderer.
struct CastleIntroCameraProfile {
    bool ready=false;
    ActorScriptEntry child_entry, camera_entry;
    std::int32_t first_waypoint=56, next_waypoint=57, last_waypoint=60;
    std::int32_t duration_raw=0, frame_duration_q12=0, phase_step=0;
    std::int32_t path_group_count=0; //original1A8 counts groups, not records
    std::array<std::int32_t,3> start_position{}, position_delta{};
    std::array<std::int32_t,3> start_angles_q12{}, angle_delta_q12{};
};
enum class IntroCameraStatus {
    Ok, InvalidProfile, InvalidSource, InvalidChild, MissingCameraBinding,
    MissingPreludeContext, PendingPrelude, ChangedPrelude, InvalidState,
    UnsupportedCounterChange, UnsupportedPlayerAdjustment, NextSegmentBoundary
};
struct IntroCameraPreludeService {
    // Source service invocation, not a played action/completed trigger callback.
    std::uint16_t opcode=0;
    std::uint32_t source_byte=0, original_handler=0;
    std::int32_t target_actor_id=-1; //1E5 only; broadcasts use mask
    std::uint32_t mask=0;
    std::int32_t message=0;
};
struct IntroCameraPreludeServiceResult {
    IntroCameraPreludeService request;
    bool applied=false; // supplied by the actual qualified native service
};
struct IntroCameraOtherPlayer {
    bool observed=false; // must distinguish actual null from missing context
    std::int32_t actor_id=-1;
    std::uint32_t mask_a4=0;
    std::array<std::int32_t,3> position{};
};
struct IntroCameraPreludeContext {
    bool globals_ready=false, controller_floor_known=false;
    std::array<std::int32_t,256> globals{};
    std::int32_t controller_floor=0;
    std::uint32_t modal_lock_counter=0; //original789AC, op118 increments1
    IntroCameraOtherPlayer other_player; //original78A2C, distinct from root
};
struct IntroCameraNativeWrite {
    std::uint32_t source_byte=0;
    std::uint16_t global_index=0;
    std::int32_t value=0;
};
struct IntroCameraPreludePlan {
    bool ready=false;
    std::int32_t child_actor_id=-1, root_actor_id=-1, camera_actor_id=-1;
    std::array<IntroCameraPreludeService,3> services{};
    std::uint32_t service_count=0;
    std::array<IntroCameraNativeWrite,10> global_writes{};
    std::uint32_t global_write_count=0;
    std::int32_t controller_floor=0, counter_q12=4096;
    std::uint32_t controller_mask_a4=0x200000, modal_lock_counter=0;
    std::int32_t prepared_waypoint=57; //9C0 advances to the segment endpoint
    IntroCameraOtherPlayer other_player;
};
struct IntroCameraPreludeApplied {
    // Actual caller-owned native data after the source-ordered plan. This API
    // does not manufacture/execute broadcast receipts, locks, actor properties,
    // globals, collision queries or gameplay callbacks to enter camera motion.
    std::array<IntroCameraPreludeServiceResult,3> services{};
    std::uint32_t service_count=0;
    std::array<std::int32_t,256> globals{};
    std::int32_t child_actor_id=-1, controller_floor=0, counter_q12=0;
    std::uint32_t controller_mask_a4=0, modal_lock_counter=0;
    bool actor_property_dirty=false; //field1A setter -> originalBA68=1
};
struct CastleIntroCameraState {
    bool ready=false, at_next_segment=false;
    std::int32_t child_actor_id=-1, camera_actor_id=-1;
    std::uint32_t completed_samples=0, phase=0;
    IntroCameraOtherPlayer other_player;
};
struct IntroCameraTickContext {
    std::int32_t counter_q12=4096; //actual field89; different value seeks path
    std::int32_t vertical_offset=0; //actual global26, added by E34/E38
    IntroCameraOtherPlayer other_player;
};
struct IntroCameraPoseAction {
    IntroCameraStatus status=IntroCameraStatus::Ok;
    bool pose_valid=false; //six original E28..E5C op38 base writes only
    bool requires_focus_adjustment=true; //D60 E60..E98 must still execute
    bool completed_camera_pose=false; //not set by this finite first-segment API
    std::int32_t child_actor_id=-1, camera_actor_id=-1, next_waypoint=-1;
    std::uint32_t sample=0, phase=0;
    std::array<std::int32_t,3> position{}, angles_q12{};
    std::uint32_t source_write_byte=0xE28, original_write_handler=0x3DDA0;
};

bool prepare_castle_intro_camera(const std::filesystem::path& original_executable,
    const CastleHubLevelRecords&, CastleIntroCameraProfile&, std::string& error);
// Pure plan from qualified actual child, bindings, floor/globals and observed
// nullable OtherPlayer. Does not apply any source actions. No global4 write is
// present in this entry before the first camera pose; message handlers may have
// separate effects.1E6/1F4 are required;1E5(root,message2000) is required ifg43=0.
IntroCameraStatus plan_castle_intro_camera_prelude(const CastleIntroCameraProfile&,
    const ActorInstance& child, const ActorInstance& camera,
    const CameraServiceBindings&, const IntroCameraPreludeContext&,
    IntroCameraPreludePlan&, std::string& error);
// Begins only after the caller actually applies all planned services and data
// writes. Unknown/missing/unapplied prelude refuses with no state change. This
// is a finite behavior boundary, not a complete script scheduler/ASL resume.
IntroCameraStatus begin_castle_intro_camera(const CastleIntroCameraProfile&,
    const ActorInstance& prepared_child, const ActorInstance& camera,
    const CameraServiceBindings&, const IntroCameraPreludePlan&,
    const IntroCameraPreludeApplied&, CastleIntroCameraState&, std::string& error);
// Original main1428..1430 adds coarse op4C step BEFORE the first pose.215 source
// samples are supported; the216th reaches the next-segment branch and returns
// NextSegmentBoundary/pose_validfalse (negative next duration is not guessed).
// Updates owned controller state and returns a six-field op38 action. Original
// D60 then adjusts camera focus at E60..E98 using original trigonometric table;
// that separate qualified finalizer is mandatory before using a rendered view.
// This action is not a completed original camera pose. It does
// not mutate camera/actors/globals or render pixels. Refusals are atomic.
IntroCameraStatus tick_castle_intro_camera(const CastleIntroCameraProfile&,
    const ActorInstance& camera, const CameraServiceBindings&,
    const IntroCameraTickContext&, CastleIntroCameraState&,
    IntroCameraPoseAction&, std::string& error);

} //namespace hp1native
