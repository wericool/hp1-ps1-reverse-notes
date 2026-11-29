#pragma once
#include "selector_target_continuation.h"
#include "selector_target_scene.h"
#include "selector_target_route.h"
namespace hp1native {
struct SelectorTargetMessageProfile {
 bool ready=false;
 // Map-derived scene site; the former index26/actor63 and 0x3F8/0x86264 literals are gone.
 SelectorTargetSceneSite scene;
 // THIS map's own scene-entry waypoint route (selector_target_route.h); the
 // former literal 156..158 indices and 36-byte records are gone.
 std::int32_t route_first=0,route_last=0;
};
// Explicit source-observed native ASL return frames; offsets are asset IDs,
// never guest/host pointers. This finite first-message service admits depth0.
struct SelectorTargetMessageReturnStack {
 bool source_observed=false;
 std::uint32_t depth=0;
 std::array<ActorScriptEntry,instance_stack_words> frames{};
};
struct SelectorTargetMessageObservations {
 // Receipt from the owner's actual event enqueue, not registration success.
 bool pending_source_observed=false;
 std::uint32_t observed_pending_count=0;
 std::uint64_t enqueue_sequence=0;
 bool backup_known=false,waypoint_links_known=false;
 bool shared137_known=false,global148_known=false;
 std::uint32_t shared137=0,global148=0;
};
struct SelectorTargetMessageState {
 bool callback_active=false,yielded=false;
 std::uint64_t last_quantum=0;
 std::uint64_t consumed_enqueue_sequence=0;
};
enum class SelectorTargetMessageStatus {
 Yielded,NotAdmitted,InvalidProfile,InvalidSource,InvalidActor,InvalidState,
 InvalidQuantum,AwaitingNextQuantum,NoPending,InvalidInbox,ConcurrentPendingUnsupported,
 DispatchBlocked,UnknownObservations,UnsupportedLocals,UnsupportedShared137,
 InvalidWaypoint,InvalidReturnStack,ContinuationUnsupported
};
struct SelectorTargetMessageResult {
 SelectorTargetMessageStatus status=SelectorTargetMessageStatus::InvalidState;
 std::uint32_t source_byte=0x450,pending_consumed=0;
 bool callback_started=false,callback_completed=false,yielded=false,pose_restored=false;
 ActorScriptEntry suspended_return;
};
bool prepare_selector_target_message(const std::filesystem::path& executable,
 const CastleHubLevelRecords&,SelectorTargetMessageProfile&,std::string& error);
// Genuine queued slot0 only. Original358BC schedules before36EC4 executes.
// Qualified locals1/2 zero + observed1374096 selects original first156/value8192
// and yields3E0, hold40/wait0. Callback remains active with suspended450 frame.
// All refusals are atomic; later3E0, collision/progress and completion are
// deliberately outside this service. Owner supplies genuine source admission.
SelectorTargetMessageStatus advance_selector_target_message(
 const SelectorTargetMessageProfile&,const CastleHubLevelRecords&,
 bool update_admitted,std::uint64_t quantum,ActorInstance&,
 SelectorTargetStartupState&,const SelectorTargetContinuationState&,
 const SelectorTargetMessageObservations&,SelectorTargetMessageReturnStack&,
 SelectorTargetMessageState&,SelectorTargetMessageResult&,std::string& error);
}
