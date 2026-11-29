#pragma once
#include "native_actor_contacts.h"

namespace hp1native {
class ActorCollisionContextProfile {
    bool ready_=false;
    friend struct ActorCollisionContextAccess;
    friend bool prepare_actor_collision_context(const std::filesystem::path&,
        ActorCollisionContextProfile&,std::string&);
};
struct ActorPrimaryCollisionObservation {
    std::int32_t actor_id=-1;
    std::uint64_t binding_generation=0;
    NpcFloorDomainOwnerToken owner_token;
    bool floor_known=false;
    std::int32_t floor_height=0;
};
struct ActorPrimaryFloorWriteReceipt {
    std::int32_t actor_id=-1;
    std::uint64_t binding_generation=0;
    NpcFloorDomainOwnerToken before_owner,after_owner;
    bool old_word_known=false;
    std::int32_t old_storage_word=0,new_word=0;
    std::uint32_t original_store_address=0;
    bool queried_terrain=false;
};
struct ActorPrimaryStaticFloorReceipt {
    std::int32_t actor_id=-1;
    NpcFloorDomainOwnerToken before_owner,after_owner;
    std::uint32_t piece=0,face=0,geometry_offset=0;
    std::int32_t height=0;
    std::uint8_t surface=0;
    std::uint64_t written_bytes=0;
    bool native_static_selection_committed=false;
};
bool prepare_actor_collision_context(const std::filesystem::path&,
    ActorCollisionContextProfile&,std::string&);
// Current typed self binding, established by the qualified normal constructor.
// Capturing an observation does not turn an unknown primary floor into zero.
bool observe_actor_primary_collision(const ActorInstance&,
    NpcFloorDomainOwnerToken current_owner,ActorPrimaryCollisionObservation&) noexcept;
// A future pointer reset/unported field writer must invalidate before execution.
void invalidate_actor_collision_context(ActorInstance&) noexcept;
// Recovered field2F/root-setter3E098 primitive. The caller owns the ASL call,
// update admission and current root identity. This is not a door callback.
// Write may replace an unknown word; it never performs C0 or changes pose.
// Raw byte0..3 and semantic floor alias commit together. A new owner generation
// invalidates earlier collision receipts even though geometry was not queried.
bool write_actor_primary_collision_floor(const ActorCollisionContextProfile&,
    const ActorPrimaryCollisionObservation&,NpcFloorDomainOwnerToken current_owner,
    NpcFloorDomainOwnerToken after_owner,std::int32_t value,ActorInstance&,
    NativeActorCollisionSnapshot&,ActorPrimaryFloorWriteReceipt&,std::string&);
// Sparse mirror of an ACTUAL selected static-floor result from the native
// terrain kernel. The caller supplies current ownership and commits this with
// its contact step. Only primary bytes0..4 become known; auxiliary28, flags,
// wall angle and other bytes retain their previous knownness. No query, pose
// change, missing-floor policy or full normal-C0 execution is inferred here.
bool commit_actor_primary_static_floor(const ActorCollisionContextProfile&,
    const ActorPrimaryCollisionObservation&,NpcFloorDomainOwnerToken after_owner,
    bool current_selection_observed,const TerrainContact& selected,
    ActorInstance&,NativeActorCollisionSnapshot&,ActorPrimaryStaticFloorReceipt&,std::string&);
}
