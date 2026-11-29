#pragma once
#include "npc_first_query.h"
namespace hp1native {
struct NpcFirstWaitPlan {
    bool ready=false;
    NativeActorRegistry registry;
    hp1_native::gameplay::ActorState script;
    hp1_native::gameplay::ProgressState progress;
    NpcFirstQueryPlan prefix;
    NativeActorFloorContactResult contact;
    NativeActorCollisionSnapshot collision;
    std::uint32_t category_a4=0,gravity_14c=0;
    std::uint16_t physical_150=0;
    std::array<std::uint16_t,2> allocation_cursors{{0,0}}; //captured at visit; no allocations
    std::uint64_t quantum=0;
    NpcFloorDomainOwnerToken after_owner;
    std::int32_t previous_actor_before=-1,next_actor_before=-1,root_actor=-1,root_next_before=-1;
};
// Actual fresh finite ASL visit through genuine wait0/next1A68. Owns the
// mandatory C0 query against the complete candidate current normal domain.
// All output is a candidate; no source allocations are repeated, no RNG or
// resumed FCC/animation is inferred. Failure preserves every input/output.
bool plan_npc_first_wait(const NpcFirstQueryProfile&,const CastleHubLevelRecords&,
    const NativeActorContactsProfile&,const NpcFloorDomainProfile&,const TerrainCollision&,
    const NativeActorRegistry&,const hp1_native::gameplay::ActorState&,
    const hp1_native::gameplay::ProgressState&,const hp1_native::gameplay::ProgressAllocation&,
    const NpcFirstQueryObservation&,const NativeActorCollisionSnapshot&,std::int32_t current_root_actor,
    NpcFirstWaitPlan&,std::string&);
}
