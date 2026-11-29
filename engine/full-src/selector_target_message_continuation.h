#pragma once
#include "selector_target_message.h"
#include "selector_target_scene.h"
namespace hp1native {
struct SelectorTargetMessageContinuationProfile {
 bool ready=false;
 // Map-derived scene site; the former index26/actor63 and 0x3F8/0x86264 literals are gone.
 SelectorTargetSceneSite scene;
 // THIS map's own scene-entry waypoint route (selector_target_route.h); the
 // former literal 156..158 indices and 36-byte records are gone.
 std::int32_t route_first=0,route_last=0;
};
enum class SelectorTargetMessageContinuationStatus {
 Yielded,CompletedYielded,NotAdmitted,InvalidProfile,InvalidSource,InvalidActor,
 InvalidState,InvalidQuantum,AwaitingNextQuantum,InvalidInbox,DispatchBlocked,
 UnknownObservations,UnsupportedLocals,UnsupportedShared137,InvalidWaypoint,
 InvalidReturnStack,ContinuationUnsupported
};
struct SelectorTargetMessageContinuationResult {
 SelectorTargetMessageContinuationStatus status=SelectorTargetMessageContinuationStatus::InvalidState;
 std::uint32_t source_byte=0x3E0;
 bool yielded=false,callback_completed=false,return_popped=false;
};
bool prepare_selector_target_message_continuation(const std::filesystem::path&,
 const CastleHubLevelRecords&,SelectorTargetMessageContinuationProfile&,std::string& error);
// ACTIVE callback only: original3E0 jumps20C on a new admitted quantum.
// Observed1374096 repeats yield3E0, preserving saved450; observed1370 follows
//2F1/15E1/89/B2, pops450, then same interpreter yields idle450. No queueing,
//backup/pose reset, shared-counter decrement or next-phase clock is invented.
SelectorTargetMessageContinuationStatus advance_selector_target_message_continuation(
 const SelectorTargetMessageContinuationProfile&,const CastleHubLevelRecords&,
 bool update_admitted,std::uint64_t quantum,ActorInstance&,SelectorTargetStartupState&,
 const SelectorTargetMessageObservations&,SelectorTargetMessageReturnStack&,
 SelectorTargetMessageState&,SelectorTargetMessageContinuationResult&,std::string& error);
}
