#pragma once
#include "actor_instances.h"
#include "npc_floor_domain.h"
#include "terrain_collision.h"

namespace hp1native {
// Raw bytes have storage values independently of original initialization.
// Bit n means byte n has known current source provenance, not merely storage.
struct NativeActorCollisionSnapshot {
    std::int32_t actor_id=-1;
    NpcFloorDomainOwnerToken owner_token;
    std::array<std::uint8_t,44> bytes{};
    std::uint64_t known_bytes=0;
};
class NativeActorContactsProfile {
    bool ready_=false;
    friend bool prepare_native_actor_contacts(const std::filesystem::path&,NativeActorContactsProfile&,std::string&);
    friend struct NativeActorContactsAccess;
};
enum class NativeActorContactsStatus {
    Ok, UnqualifiedSource, UnsupportedQuery, UnqualifiedOldCollision,
    InvalidCurrentObservation, DynamicDomainRefusal, DynamicGeometryRequired,
    TerrainRefusal
};
enum class NativeActorFloorSourceClass { NormalFirst140, NpcFirstZero };
struct NativeActorFloorContactResult {
    NativeActorFloorSourceClass source_class=NativeActorFloorSourceClass::NormalFirst140;
    std::int32_t actor_id=-1;
    NpcFloorDomainOwnerToken owner_token;
    TerrainPosition probe{};
    std::uint32_t original_flags_9c=0, query_flags_9c=0, flags_a0=0;
    NativeActorCollisionSnapshot collision_after;
    TerrainVerticalContacts static_contacts;
    NpcFloorDomainResult dynamic_domain;
    std::int32_t floor_height=0, static_auxiliary_height=0, dynamic_auxiliary_height=0;
    std::uint8_t floor_surface=0, static_auxiliary_surface=0, dynamic_auxiliary_surface=0;
    std::uint16_t collision_flags=0;
    std::int16_t floor_piece=0, floor_face=0;
    bool floor_piece_known=false, floor_face_known=false;
    std::uint64_t written_bytes=0;
};
// Qualifies unchanged39934/42CC8 and normal constructor source; no camera entry,
// camera owner, sine table, floor height/radius or previous pose requirement.
bool prepare_native_actor_contacts(const std::filesystem::path& executable,
    NativeActorContactsProfile&,std::string& error);
// Admitted classes: normal9C140 (optionally40000), A0&100clear; and NPC
// first-query9C0 (optionally40000), exactA010004 from script6 BEFORE18D4.
// Both require known current oldflags0. Includes actor63's first8192 C0 query.
// The NPC class is a query capability, not proof of its startup execution.
// The query actor
// model is not a dynamic-domain bypass. Admission reruns against current complete
// normal observations; any geometry candidate refuses. Atomic output on refusal.
// No owner, pose, global, registry or actor mutation.
NativeActorContactsStatus query_native_actor_floor_contacts(
    const NativeActorContactsProfile&,const NpcFloorDomainProfile&,
    const TerrainCollision&,const ActorInstance& current_actor,
    const TerrainPosition& current_probe,const NpcFloorDomainPoolObservation&,
    const NativeActorCollisionSnapshot&,NativeActorFloorContactResult&,std::string& error);
} // namespace hp1native
