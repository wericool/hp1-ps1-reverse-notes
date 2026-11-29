#pragma once
#include "selector_target_counter8192.h"
#include "selector_target_scene.h"
#include "actor_events.h"
namespace hp1native {
struct SelectorTargetPost324Profile {bool ready=false;std::uint32_t max_actors=0;std::uint64_t level_hash=0,waypoint_hash=0;
 // Map-derived scene site; the former index26/actor63 and 0x3F8/0x86264 literals are gone.
 SelectorTargetSceneSite scene;};
struct SelectorTargetPost324Node {
 std::int32_t id=-1,previous=-1,next=-1;
 bool normal_member_observed=false,category_observed=false,flags_observed=false,pose_observed=false,inbox_observed=false;
 std::uint32_t category_a4=0,flags_9c=0,trigger_count_raw=0;
 TerrainPosition position{};
 std::vector<std::array<std::uint32_t,4>> triggers;
};
struct SelectorTargetPost324Domain {
 bool complete=false;NpcFloorDomainOwnerToken snapshot_token,current_owner_token;
 std::int32_t normal_head=-1;std::vector<SelectorTargetPost324Node> actors;
};
struct SelectorTargetPost324Observations {
 NpcFloorDomainOwnerToken owner_token;std::uint64_t quantum=0,request_identity=0,command68_ack_sequence=0;
 bool command68_cleared_observed=false,root_resource_observed=false,current_dc_observed=false,global12_observed=false;
 std::int32_t root_actor_id=-1,current_dc=-1;
 ActorResourceReference root_current_resource;
 std::uint32_t global12=0;
};
struct SelectorTargetPost324Result {
 bool yielded=false;std::uint32_t source_byte=0,global12_after=0;
 std::int32_t source_dc_after=-1;
 ActorInstance actor_after;SelectorTargetStartupState prefix_after;
 SelectorTargetMessageState message_after;SelectorTargetMessageReturnStack return_stack_after;
};
struct SelectorTargetPost324EventPlan {
 std::uint64_t request_identity=0,quantum=0,command68_ack_sequence=0;
 NpcFloorDomainOwnerToken owner_token;
 ActorEventRequest event;
 std::uint32_t source_event_byte=0x110,global12_before=0;
 SelectorTargetPost324Domain domain_before;
 SelectorTargetPost324Result at_event;
 std::uint32_t expected_matching=0,expected_wrapped=0,expected_eligible=0;
};
struct SelectorTargetPost324State {
 enum class Phase {Fresh,AwaitingEventCommit,Yielded};Phase phase=Phase::Fresh;
 SelectorTargetPost324EventPlan pending;
};
struct SelectorTargetPost324EventCommit {
 std::uint64_t request_identity=0,enqueue_sequence=0;
 NpcFloorDomainOwnerToken before_token,after_token;
 bool actual_enqueue_observed=false,no_intervening_writers=false,global12_observed=false,global29_observed=false;
 std::uint32_t global12=0,global29=0;
 ActorEventRequest actual_request;ActorEventResult actual_result;
};
enum class SelectorTargetPost324Status {EventPlanned,Yielded,AwaitingEventCommit,AlreadyYielded,NotAdmitted,InvalidSource,InvalidState,UnknownObservations,InvalidDomain,InvalidInbox,InvalidCommit};
bool prepare_selector_target_post324(const std::filesystem::path&,const CastleHubLevelRecords&,SelectorTargetPost324Profile&,std::string&);
// Fresh324 only, genuine cleared68 acknowledgement/root-resource replacement.
// Plans source DC/waypoint/return effects. Selected target emits ONE typed1E5
// request; repeat calls while pending do not emit another. No owner mutations.
// Empty path yields268/depth1/global12unchanged. Selected plan stays at114,
// current157/depth2[450,374], until an actual source event commit is acknowledged.
SelectorTargetPost324Status plan_selector_target_post324(const SelectorTargetPost324Profile&,const CastleHubLevelRecords&,bool update_admitted,const ActorInstance&,const SelectorTargetStartupState&,const SelectorTargetMessageState&,const SelectorTargetMessageReturnStack&,const SelectorTargetPost324Observations&,const SelectorTargetPost324Domain&,SelectorTargetPost324State&,SelectorTargetPost324EventPlan&,SelectorTargetPost324Result&,std::string&);
// Verifies real ActorEventService outcome and actual post-enqueue inbox values,
// fresh ownership plus no intervening writers. Then source128 decrements12 and
// yields12C/138 from CURRENT observed29. No callback/clock/progress completion.
SelectorTargetPost324Status acknowledge_selector_target_post324_event(const SelectorTargetPost324EventCommit&,const SelectorTargetPost324Domain& after,SelectorTargetPost324State&,SelectorTargetPost324Result&,std::string&);
} // namespace hp1native
