#pragma once
#include "npc_first_wait.h"
#include "npc_visible_startup.h"
#include "native_random.h"
namespace hp1native {
class NpcFirstResumeProfile {
    bool ready_=false;
    friend bool prepare_npc_first_resume(const std::filesystem::path&,const CastleHubLevelRecords&,NpcFirstResumeProfile&,std::string&);
    friend bool plan_npc_first_resume(const NpcFirstResumeProfile&,const CastleHubLevelRecords&,const NpcFirstWaitPlan&,
        const ActorInstance&,const NativeNormalActorContext&,const hp1_native::gameplay::ActorState&,
        const struct NpcFirstResumeObservation&,struct NpcFirstResumePlan&,std::string&);
};
struct NpcFirstResumeObservation {
    bool actual_pass_admitted=false,random_observed=false;
    NpcFloorDomainOwnerToken owner;
    std::uint64_t actor_lifetime=0,quantum=0;
    NpcStartupRandomProvenance random_provenance=NpcStartupRandomProvenance::Unobserved;
    std::uint32_t random_return=0;
};
struct NpcFirstResumePlan {
    bool ready=false;
    ActorInstance actor;
    hp1_native::gameplay::ActorState script;
    NpcFirstResumeObservation observation;
    std::uint32_t registration_draws=0,waypoint_count=0;
    //Exact intermediate source boundary; FCC's body is still unexecuted.
    std::uint32_t source_next=0,source_return=0;
    bool owns_native_random=false;
    NativeRandomState random_before,random_after;
};
bool prepare_npc_first_resume(const std::filesystem::path&,const CastleHubLevelRecords&,NpcFirstResumeProfile&,std::string&);
//Pure genuine zero-wait resume1A68 through FC4 waypoint-count/local33,
//stopping BEFORE FCC. One owned BIOS-return observation is mandatory.
//No RNG state is mutated here, no yield or first animation is fabricated.
bool plan_npc_first_resume(const NpcFirstResumeProfile&,const CastleHubLevelRecords&,const NpcFirstWaitPlan&,
    const ActorInstance&,const NativeNormalActorContext&,const hp1_native::gameplay::ActorState&,
    const NpcFirstResumeObservation&,NpcFirstResumePlan&,std::string&);
//Uses exactly one draw from a private copy of caller-owned host RNG. Both
//the script candidate and RNG candidate publish only after full success.
bool plan_npc_first_resume_native_random(const NpcFirstResumeProfile&,const CastleHubLevelRecords&,const NpcFirstWaitPlan&,
    const ActorInstance&,const NativeNormalActorContext&,const hp1_native::gameplay::ActorState&,
    const NpcFirstResumeObservation&,const NativeRandomState&,NpcFirstResumePlan&,std::string&);
}
