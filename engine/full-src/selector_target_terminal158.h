#pragma once
#include "selector_target_empty_follow.h"
namespace hp1native {
struct SelectorTargetTerminal158Plan;
// Real scene0 exit from384: one wrapping G12 subtraction, callback hold
// release, B2 saved450 pop and actual450 yield within the same invocation.
// Root/pose/locals/links/inbox retained; other scenes refuse atomically.
bool plan_selector_target_terminal158_scene0_exit(const SelectorTargetEmptyFollowProfile&,
 const CastleHubLevelRecords&,bool,std::uint64_t,const ActorInstance&,
 const SelectorTargetStartupState&,const SelectorTargetMessageState&,
 const SelectorTargetMessageReturnStack&,const ActorInstance&,
 const SelectorTargetEmptyFollowObservations&,const NpcFloorDomainPoolObservation&,
 const hp1_native::gameplay::Globals&,SelectorTargetTerminal158Plan&,std::string&);
// Actual same-scene384 resume. Copies current root yaw only, retains both
// positions and G5/G6/G10/G12, yields3BC→384 again. No scene exit is guessed.
bool plan_selector_target_terminal158_resume(const SelectorTargetEmptyFollowProfile&,
 const CastleHubLevelRecords&,bool,std::uint64_t,const ActorInstance&,
 const SelectorTargetStartupState&,const SelectorTargetMessageState&,
 const SelectorTargetMessageReturnStack&,const ActorInstance&,
 const SelectorTargetEmptyFollowObservations&,const NpcFloorDomainPoolObservation&,
 const hp1_native::gameplay::Globals&,SelectorTargetTerminal158Plan&,std::string&);
struct SelectorTargetTerminal158Plan {
 SelectorTargetEmptyFollowPlan continuation;
 ActorInstance root_after;
 std::int32_t root_yaw_before=0,root_yaw_after=0;
};
// Genuine first same-scene terminal visit only, from268/current158. Validates
// the entire near prelude before publishing G6zero/rootyaw/true3BC->384.
// Does not releaseG12, execute Harry's nextzero-strength visit, or resume384.
bool plan_selector_target_terminal158(const SelectorTargetEmptyFollowProfile&,
 const CastleHubLevelRecords&,const SourceAngleTable&,bool,std::uint64_t,
 const ActorInstance&,const SelectorTargetStartupState&,const SelectorTargetMessageState&,
 const SelectorTargetMessageReturnStack&,const ActorInstance&,
 const SelectorTargetEmptyFollowObservations&,const NpcFloorDomainPoolObservation&,
 const hp1_native::gameplay::Globals&,SelectorTargetTerminal158Plan&,std::string&);
}
