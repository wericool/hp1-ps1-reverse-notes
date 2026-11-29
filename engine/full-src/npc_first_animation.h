#pragma once
#include "npc_first_resume.h"
#include "actor_animation_context.h"
namespace hp1native {
class NpcFirstAnimationProfile {
    bool ready_=false;
    NpcFirstResumeProfile resume_;
    // This map's own NPC program bank and its resolved model/first-clip indices.
    NpcBankDiscovery bank_;
    friend bool prepare_npc_first_animation(const std::filesystem::path&,const CastleHubLevelRecords&,const ActorArchive&,NpcFirstAnimationProfile&,std::string&);
    friend bool plan_npc_first_animation(const NpcFirstAnimationProfile&,const CastleHubLevelRecords&,const ActorArchive&,const NpcFirstWaitPlan&,
        const ActorInstance&,const NativeNormalActorContext&,const hp1_native::gameplay::ActorState&,
        const ActorInstance&,const NativeNormalActorContext&,const hp1_native::gameplay::ProgressState&,
        const struct NpcFirstAnimationObservation&,struct NpcFirstAnimationPlan&,std::string&);
};
struct NpcFirstAnimationObservation {
    NpcFirstResumeObservation pass;
    bool current_root_bound=false,no_intervening_animation_writer=false;
    std::array<std::uint32_t,3> random_returns{}; //registration1A98, selection3D8, rate498
};
struct NpcFirstAnimationPlan {
    bool ready=false,owns_native_random=false;
    NpcFirstResumePlan prefix;
    ActorInstance actor;
    hp1_native::gameplay::ActorState script;
    hp1_native::gameplay::ProgressState progress;
    NpcFirstAnimationObservation observation;
    NativeRandomState random_before,random_after;
    ActorAnimationLayerReference base_after;
    std::int32_t root_metric=0;
    std::uint32_t random_draws=0,source_yield=0,source_next=0;
    std::uint16_t rate=0,fraction=0;
    bool frame_known=false,fraction_known=false,context_absence_preserved=false;
};
bool prepare_npc_first_animation(const std::filesystem::path&,const CastleHubLevelRecords&,const ActorArchive&,NpcFirstAnimationProfile&,std::string&);
//Complete finite next pass1A68 through genuine1E28 loop yield/next1B18.
//Owned current root/progress/constructor animation history and three draws
//are mandatory. No subsequent callback/clock/loop or context allocation.
bool plan_npc_first_animation(const NpcFirstAnimationProfile&,const CastleHubLevelRecords&,const ActorArchive&,const NpcFirstWaitPlan&,
    const ActorInstance&,const NativeNormalActorContext&,const hp1_native::gameplay::ActorState&,
    const ActorInstance&,const NativeNormalActorContext&,const hp1_native::gameplay::ProgressState&,
    const NpcFirstAnimationObservation&,NpcFirstAnimationPlan&,std::string&);
bool plan_npc_first_animation_native_random(const NpcFirstAnimationProfile&,const CastleHubLevelRecords&,const ActorArchive&,const NpcFirstWaitPlan&,
    const ActorInstance&,const NativeNormalActorContext&,const hp1_native::gameplay::ActorState&,
    const ActorInstance&,const NativeNormalActorContext&,const hp1_native::gameplay::ProgressState&,
    const NpcFirstAnimationObservation&,const NativeRandomState&,NpcFirstAnimationPlan&,std::string&);
}
