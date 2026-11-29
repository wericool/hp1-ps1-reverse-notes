#pragma once
#include "selector_target_empty_follow.h"
namespace hp1native {
struct SelectorTargetNear157Observations:SelectorTargetEmptyFollowObservations {
 bool global29_observed=false;
 std::int32_t global29=0;
};
struct SelectorTargetNear157Plan {
 SelectorTargetEmptyFollowPlan continuation;
 std::int32_t selected_actor=-1;
 std::vector<std::array<std::uint32_t,4>> selected_triggers_after;
 ActorEventRequest event;
 ActorEventResult event_result;
 bool event_applied=false;
 std::uint32_t source_yield=0;
};
enum class SelectorTargetNear157Status {
 Yielded,NotNear,InvalidAdmission,InvalidDomain,InvalidInbox,InvalidEvent,AllocationFailure
};
// Whole original268 visit: validates the genuine current157 prelude, advances158,
// selects from the complete current normal list, and runs1E5 on owned transaction
// storage. Caller publishes ALL outputs together; no callback is executed inline.
SelectorTargetNear157Status plan_selector_target_near157(
 const SelectorTargetEmptyFollowProfile&,const ActorEventServiceProfile&,
 const CastleHubLevelRecords&,const SourceAngleTable&,bool,std::uint64_t,
 const ActorInstance&,const SelectorTargetStartupState&,const SelectorTargetMessageState&,
 const SelectorTargetMessageReturnStack&,const ActorInstance&,
 const SelectorTargetNear157Observations&,const SelectorTargetPost324Domain&,
 const std::vector<ActorInstance>&,const hp1_native::gameplay::Globals&,
 SelectorTargetNear157Plan&,std::string&);
}
