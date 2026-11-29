#pragma once
#include "npc_quiet_loop.h"
namespace hp1native {
class NpcAnimationRestartProfile {
    bool ready_=false;
    // This map's own NPC program bank, its resolved first/second clip indices.
    NpcBankDiscovery bank_;
    std::array<std::uint32_t,12> clip13_header_{};
    friend bool prepare_npc_animation_restart(const std::filesystem::path&,const CastleHubLevelRecords&,const ActorArchive&,NpcAnimationRestartProfile&,std::string&);
    friend bool plan_npc_animation_restart(const NpcAnimationRestartProfile&,const ActorArchive&,const NpcFirstAnimationPlan&,const NpcQuietLoopState&,
        const ActorInstance&,const NativeNormalActorContext&,const hp1_native::gameplay::ActorState&,const ActorInstance&,const hp1_native::gameplay::ProgressState&,
        const struct NpcAnimationRestartState&,const struct NpcAnimationRestartObservation&,const std::array<std::uint32_t,4>&,struct NpcAnimationRestartPlan&,std::string&);
};
struct NpcAnimationRestartState {
    enum class Route {Ordinary12,Alternate13,Fallback12};
    bool ready=false,owns_native_random=false;
    Route route=Route::Ordinary12;
    std::uint64_t owner=0,lifetime=0,last_generation=0,last_quantum=50,follow_visits=0;
    std::uint32_t clip=12,random_draws=0;
    std::array<std::uint32_t,4> random_returns{};
    PlayerAnimationClock clock;
    NativeRandomState random_before,random_after;
};
struct NpcAnimationRestartPlan {
    ActorInstance actor;
    NativeNormalActorContext normal;
    hp1_native::gameplay::ActorState script;
    NpcAnimationRestartState state;
};
struct NpcAnimationRestartObservation : NpcQuietLoopObservation {
    bool random_observed=false;
    NpcStartupRandomProvenance random_provenance=NpcStartupRandomProvenance::Unobserved;
};
bool prepare_npc_animation_restart(const std::filesystem::path&,const CastleHubLevelRecords&,const ActorArchive&,NpcAnimationRestartProfile&,std::string&);
//Atomic q51 three-branch source restart and subsequent q52..q88 genuine visits.
//q89 callback80/model texture remap is outside this API; no clock is committed there.
bool plan_npc_animation_restart(const NpcAnimationRestartProfile&,const ActorArchive&,const NpcFirstAnimationPlan&,const NpcQuietLoopState&,
    const ActorInstance&,const NativeNormalActorContext&,const hp1_native::gameplay::ActorState&,const ActorInstance&,const hp1_native::gameplay::ProgressState&,
    const NpcAnimationRestartState&,const NpcAnimationRestartObservation&,const std::array<std::uint32_t,4>&,NpcAnimationRestartPlan&,std::string&);
bool plan_npc_animation_restart_native_random(const NpcAnimationRestartProfile&,const ActorArchive&,const NpcFirstAnimationPlan&,const NpcQuietLoopState&,
    const ActorInstance&,const NativeNormalActorContext&,const hp1_native::gameplay::ActorState&,const ActorInstance&,const hp1_native::gameplay::ProgressState&,
    const NpcAnimationRestartState&,const NpcAnimationRestartObservation&,const NativeRandomState&,NpcAnimationRestartPlan&,std::string&);
}
