#pragma once
#include "door_program_site.h"
#include "native_actor_contacts.h"
#include "recovered_gameplay.h"
namespace hp1native {
class DoorContact108AdapterProfile {
    bool ready_=false;
    std::int32_t model_index_=-1;
    // r71/r72: the map's OWN Door program site, so the query revalidates the
    // same map-derived child record the prepare() accepted.
    DoorProgramSite site_{};
    friend bool prepare_door_contact108_adapter(const std::filesystem::path&,const CastleHubLevelRecords&,DoorContact108AdapterProfile&,std::string&);
    friend struct DoorContact108AdapterAccess;
};
struct DoorContact108QueryObservation {
    bool current_owned_boundary_observed=false,query_admitted=false;
    std::int32_t child_actor_id=-1;
    std::uint64_t query_identity=0;
    std::uint32_t source_byte=0;
    //1030/1050 require actual preceding C0 commit and observed surface14.
    bool previous_collision_commit_observed=false;
    std::uint32_t previous_query_source_byte=0;
};
bool prepare_door_contact108_adapter(const std::filesystem::path&,const CastleHubLevelRecords&,
    DoorContact108AdapterProfile&,std::string&);
// Isolated review candidate, not connected to the product. No owner/global/ASL
// mutation. Any current geometry candidate refuses; only complete proved-empty
// normal domain is supported. Readable old collision bytes are flags6/7; later
// source sites additionally require known oldsurface4=14 as their branch guard.
NativeActorContactsStatus query_door_contact108_adapter(
    const DoorContact108AdapterProfile&,const NpcFloorDomainProfile&,
    const TerrainCollision&,const ActorInstance&,const hp1_native::gameplay::ActorState&,
    const DoorContact108QueryObservation&,const NpcFloorDomainPoolObservation&,
    const NativeActorCollisionSnapshot&,NativeActorFloorContactResult&,std::string&);
}
