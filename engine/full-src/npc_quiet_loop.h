#pragma once
#include "npc_first_animation.h"
#include "player_pose.h"
namespace hp1native {
class NpcQuietLoopProfile {
    bool ready_=false;
    // This map's own NPC program bank and its resolved first-clip index.
    NpcBankDiscovery bank_;
    friend bool prepare_npc_quiet_loop(const std::filesystem::path&,const CastleHubLevelRecords&,const ActorArchive&,NpcQuietLoopProfile&,std::string&);
    friend bool plan_npc_quiet_loop(const NpcQuietLoopProfile&,const ActorArchive&,const NpcFirstAnimationPlan&,
        const ActorInstance&,const NativeNormalActorContext&,const hp1_native::gameplay::ActorState&,const ActorInstance&,
        const hp1_native::gameplay::ProgressState&,const struct NpcQuietLoopState&,const struct NpcQuietLoopObservation&,struct NpcQuietLoopPlan&,std::string&);
};
struct NpcQuietLoopState {
    bool initialized=false;
    std::uint64_t last_quantum=1,visits=0,owner=0,lifetime=0,last_generation=0;
    PlayerAnimationClock clock;
    //3534C writes114; normal returned ASL tail35E2C/30 writesE0 and130 lowhalf.
    bool source114_known=false,source130_known=false;
    std::uint16_t source114=0,source130=0;
};
struct NpcQuietLoopObservation {
    bool admitted=false,current_root_bound=false,no_intervening_writer=false;
    NpcFloorDomainOwnerToken owner;
    std::uint64_t quantum=0,lifetime=0;
};
struct NpcQuietLoopPlan {
    ActorInstance actor;
    NativeNormalActorContext normal;
    hp1_native::gameplay::ActorState script;
    NpcQuietLoopState state;
};
bool prepare_npc_quiet_loop(const std::filesystem::path&,const CastleHubLevelRecords&,const ActorArchive&,NpcQuietLoopProfile&,std::string&);
//Qualified actual rate4203/key90 quiet sequence q2..q50 only. No q51 clock,
//RNG,callback,palette operation,context or automatic animation loop inferred.
bool plan_npc_quiet_loop(const NpcQuietLoopProfile&,const ActorArchive&,const NpcFirstAnimationPlan&,
    const ActorInstance&,const NativeNormalActorContext&,const hp1_native::gameplay::ActorState&,const ActorInstance&,
    const hp1_native::gameplay::ProgressState&,const NpcQuietLoopState&,const NpcQuietLoopObservation&,NpcQuietLoopPlan&,std::string&);
}
