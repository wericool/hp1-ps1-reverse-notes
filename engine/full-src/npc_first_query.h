#pragma once
#include "actor_registry.h"
#include "native_actor_contacts.h"
#include "npc_bank_discovery.h"
#include "recovered_gameplay.h"
#include <string>

namespace hp1native {
class NpcFirstQueryProfile {
    bool ready_=false;
    // The NPC program bank and the map actor that enters it, both discovered
    // from this map's own bytes (npc_bank_discovery.h). No placement value is
    // stored here that was not read from the map.
    NpcBankDiscovery bank_;
    std::size_t actor_index_=0;
    friend bool prepare_npc_first_query(const std::filesystem::path&,const CastleHubLevelRecords&,NpcFirstQueryProfile&,std::string&);
    friend bool plan_npc_first_query(const NpcFirstQueryProfile&,const CastleHubLevelRecords&,const ActorInstance&,const NativeNormalActorContext&,
        const hp1_native::gameplay::ActorState&,const hp1_native::gameplay::ProgressState&,
        const hp1_native::gameplay::ProgressAllocation&,const struct NpcFirstQueryObservation&,
        const NativeActorCollisionSnapshot&,struct NpcFirstQueryPlan&,std::string&);
};
// Acknowledges already executed native progress initialization. These are
// source-equivalent allocation leaves, not a claim of the retail actor schedule.
struct NpcFirstQueryObservation {
    bool actual_pass_admitted=false,allocation_acknowledged=false;
    NpcFloorDomainOwnerToken owner;
    std::uint64_t actor_lifetime=0,quantum=0;
    std::uint16_t scalar_before=0,scalar_after=0,bit_before=0,bit_after=0;
    std::array<std::int32_t,3> allocation_ids{{-1,-1,-1}}; //24/25/27
};
struct NpcSceneCachePatch {
    std::uint32_t source_byte=0,scene_offset=0;
};
struct NpcFirstQueryPlan {
    bool ready=false;
    NpcFirstQueryObservation observation;
    ActorInstance actor;
    hp1_native::gameplay::ActorState script;
    NativeActorCollisionSnapshot collision;
    // Source writes with no existing ActorInstance semantic alias. Owned here;
    // no untyped guest pointers or inferred constructor field knownness.
    std::array<std::uint16_t,3> source_d3{{0,0,0}};
    std::uint16_t source_122=0;
    std::uint32_t metadata_script=6,metadata_byte=0;
    std::array<NpcSceneCachePatch,12> scene_cache;
    bool shared_dirty=false;
    std::uint32_t next_source_byte=0;
};
bool prepare_npc_first_query(const std::filesystem::path&,const CastleHubLevelRecords&,NpcFirstQueryProfile&,std::string&);
// Pure fresh discovered-NPC-program entry→BEFORE18D4 candidate. No C0, floor, yield,
// RNG, list edit, category update, allocation or progress mutation. Do not
// publish its temporary waypoint probe as the completed first actor visit.
// Radius/auto-request must remain at original pre-query values.
bool plan_npc_first_query(const NpcFirstQueryProfile&,const CastleHubLevelRecords&,const ActorInstance&,const NativeNormalActorContext&,
    const hp1_native::gameplay::ActorState&,const hp1_native::gameplay::ProgressState&,
    const hp1_native::gameplay::ProgressAllocation&,const NpcFirstQueryObservation&,
    const NativeActorCollisionSnapshot&,NpcFirstQueryPlan&,std::string&);
}
