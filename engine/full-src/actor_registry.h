#pragma once
#include "actor_instances.h"
#include "source_audio_query.h"
#include "normal_actor_deletion.h"
#include <string>

namespace hp1native {

// Actual normal-constructor companions, distinct from immutable birth parent
// metadata. Unknown/unported current reference writers must invalidate knownness.
struct NativeNormalActorContext {
    std::int32_t actor_id=-1,current_parent_d8=-1,current_e0=-1;
    std::uint64_t owner=0,lifetime=0,allocation_identity=0;
    std::uint32_t payload_words=0;
    bool references_known=false,allocated=false,constructor_null144_owned=false;
    bool constructor_null138_owned=false; //historical34928; not current absence after writers
};

// Owned actor pools. Static normal actors append in map order; special actors
// prepend, matching346B0's recovered list tail. Vector storage remains map order.
// This does not establish the original full startup scheduler or pool bootstrap.
// D9 insertion uses recovered effects; stable handles remain native policy.
struct NativeActorRegistry {
    ActorInstantiationProfile profile;
    SourceAudioQueryProfile audio_profile;
    // BC/B8 ownership begins at actual normal/special constructor commit.
    // Stable actor IDs disambiguate these native lifetime1 companions. AF is
    // unknown until an actual manager acquisition writes it.
    std::vector<SourceAudioActorContext> audio_contexts;
    std::vector<NativeNormalActorContext> normal_contexts;
    std::vector<ActorInstance> actors;
    std::vector<ActorInstance> special_actors;
    // Archival tombstones never participate in live lookup or list traversal.
    // IDs remain reserved; native retirement does not emulate guest heap reuse.
    std::vector<ActorInstance> retired_actors;
    std::vector<std::int32_t> last_child;
    std::int32_t head_actor_id = -1, new_actor_cursor = -1;
    std::int32_t special_head_actor_id = -1;
    std::uint32_t storage_limit_words = 0, storage_used_words = 0;
    std::uint32_t skipped_map_records = 0;
    // Explicit native registry/attachment policy, not observed guest globals.
    bool native_empty_auxiliary_policy=false;
    std::int32_t normal_free_head=-1,normal_global_78a2c=-1;
    std::uint32_t normal_global_7ba68=0;
};

ActorInstance* find_native_actor(NativeActorRegistry&, std::int32_t id) noexcept;
const ActorInstance* find_native_actor(const NativeActorRegistry&, std::int32_t id) noexcept;
const ActorInstance* find_archived_native_actor(const NativeActorRegistry&,std::int32_t id) noexcept;
bool snapshot_native_normal_deletion_domain(const NativeActorRegistry&,std::int32_t target,
    NormalDeletionDomain&,std::string&);
bool initialize_native_actor_registry(const std::filesystem::path& executable,
    const CastleHubLevelRecords&, NativeActorRegistry&, std::string& error);
bool spawn_native_actor(NativeActorRegistry&, const CastleHubLevelRecords&,
    const ActorD9Descriptor&, const ActorParentSnapshot&,
    const std::int32_t* parameters, std::size_t count,
    std::int32_t& new_id, std::string& error);

} // namespace hp1native
