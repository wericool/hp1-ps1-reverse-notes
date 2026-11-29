#pragma once
#include "selector_target_post324.h"
#include "selector_target_scene.h"
#include "selector_target_route.h"
#include "source_angles.h"
#include "actor_selector_distance.h"
#include "recovered_gameplay.h"
namespace hp1native {
class SelectorTargetEmptyFollowProfile {
 bool ready_=false;
 std::uint64_t angle_hash_=0;
 // Map-derived scene site (selector_target_scene.h); read through the friend
 // accessor. The former index26/actor63 and 0x3F8/0x86264 literals are gone.
 SelectorTargetSceneSite scene_;
 // THIS map's own scene-entry waypoint route (selector_target_route.h); the
 // former literal 156..158 indices and 36-byte records are gone.
 std::int32_t route_first_=-1,route_last_=-1;
 ActorSelectorDistanceProfile distance_;
 friend struct SelectorTargetEmptyFollowAccess;
 friend bool prepare_selector_target_empty_follow(const std::filesystem::path&,const CastleHubLevelRecords&,SelectorTargetEmptyFollowProfile&,std::string&);
};
struct SelectorTargetEmptyFollowObservations {
 NpcFloorDomainOwnerToken owner_token;
 std::uint64_t quantum=0,request_identity=0;
 bool admitted_update_observed=false,root_binding_observed=false,root_pose_observed=false;
 bool waypoint_links_observed=false,backup_observed=false,shared137_observed=false;
 bool global5_observed=false,global6_observed=false,global10_observed=false,global12_observed=false,global148_observed=false;
 std::int32_t admitted_actor_id=-1,root_actor_id=-1;
 // Original field89 scene word7C6E4, not globals[89] or a guessed G137.
 std::uint32_t shared137=0;
 ActorWaypointLinks current_waypoints;
 ActorInstanceBackupPose current_backup;
};
struct SelectorTargetEmptyFollowReceipt {
 NpcFloorDomainOwnerToken owner_token;
 std::uint64_t quantum=0,request_identity=0;
 std::int32_t actor_id=-1,root_actor_id=-1,current_waypoint=-1;
 std::uint32_t source_begin=0,source_yield=0,source_resume=0;
 ActorScriptEntry begin_entry,yield_entry,resume_entry;
 std::int32_t horizontal_metric=0,bearing_q12=0;
 bool copied_root_pose=false,yielded=false,contact_executed=false,event_enqueued=false,waypoint_advanced=false;
};
struct SelectorTargetEmptyFollowPlan {
 ActorInstance actor_after;
 SelectorTargetStartupState prefix_after;
 SelectorTargetMessageState message_after;
 SelectorTargetMessageReturnStack return_stack_after;
 hp1_native::gameplay::Globals globals_after;
 SelectorTargetEmptyFollowReceipt receipt;
};
enum class SelectorTargetEmptyFollowStatus {
 Yielded,NotAdmitted,InvalidSource,InvalidActor,InvalidState,InvalidQuantum,
 UnknownObservations,InvalidDomain,InvalidReturnStack,UnsupportedSceneChange,
 UnsupportedNearWaypoint,UnsupportedWaypoint,UnsupportedMath,AllocationFailure
};
bool prepare_selector_target_empty_follow(const std::filesystem::path&,
 const CastleHubLevelRecords&,SelectorTargetEmptyFollowProfile&,std::string&);
// Qualification for actual384, with fresh owned snapshot. No bearing,
// distance, F5 or shadow268 dispatch. Scene-change continuation refuses.
bool validate_selector_target_terminal158_resume(const SelectorTargetEmptyFollowProfile&,
 const CastleHubLevelRecords&,bool,std::uint64_t,const ActorInstance&,
 const SelectorTargetStartupState&,const SelectorTargetMessageState&,
 const SelectorTargetMessageReturnStack&,const ActorInstance&,
 const SelectorTargetEmptyFollowObservations&,const NpcFloorDomainPoolObservation&,
 std::string&);
bool validate_selector_target_terminal158_scene0_exit(const SelectorTargetEmptyFollowProfile&,
 const CastleHubLevelRecords&,bool,std::uint64_t,const ActorInstance&,
 const SelectorTargetStartupState&,const SelectorTargetMessageState&,
 const SelectorTargetMessageReturnStack&,const ActorInstance&,
 const SelectorTargetEmptyFollowObservations&,const NpcFloorDomainPoolObservation&,
 std::string&);
// Original450 FFFF002B idle main loop after genuine completed callback.
// No inbox dispatch, counter subtraction, pose read/write or fake release.
bool plan_selector_target_terminal158_main_wait(const SelectorTargetEmptyFollowProfile&,
 const CastleHubLevelRecords&,bool,std::uint64_t,const ActorInstance&,
 const SelectorTargetStartupState&,const SelectorTargetMessageState&,
 const SelectorTargetMessageReturnStack&,const ActorInstance&,
 const SelectorTargetEmptyFollowObservations&,const NpcFloorDomainPoolObservation&,
 const hp1_native::gameplay::Globals&,SelectorTargetEmptyFollowPlan&,std::string&);
// Pure atomic subsequent268/current157 or158 continuation. Exact original F5,
// table bearing/45424 metric and374->268 yield; no query or event substitution.
// A metric<10/scene change refuses before publishing any effects.
SelectorTargetEmptyFollowStatus plan_selector_target_empty_follow(
 const SelectorTargetEmptyFollowProfile&,const CastleHubLevelRecords&,
 const SourceAngleTable&,bool update_admitted,std::uint64_t quantum,
 const ActorInstance&,const SelectorTargetStartupState&,
 const SelectorTargetMessageState&,const SelectorTargetMessageReturnStack&,
 const ActorInstance& root,const SelectorTargetEmptyFollowObservations&,
 const NpcFloorDomainPoolObservation&,const hp1_native::gameplay::Globals&,
 SelectorTargetEmptyFollowPlan&,std::string&);
} // namespace hp1native
