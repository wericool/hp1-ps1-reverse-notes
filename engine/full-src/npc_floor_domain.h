#pragma once
#include "level_records.h"
#include <string>

namespace hp1native {
struct NpcFloorDomainOwnerToken {
    // Both owner and generation must be nonzero for admitted observations.
    std::uint64_t owner=0, generation=0;
};
// These are current observations, not constructor defaults or map positions.
struct NpcFloorDomainActorObservation {
    std::int32_t actor_id=-1, previous_actor_id=-1, next_actor_id=-1;
    bool normal_member_observed=false, flags_observed=false;
    bool scales_observed=false, position_observed=false, model_observed=false;
    std::uint32_t flags_9c=0, flags_a0=0;
    std::array<std::int16_t,3> scale{};
    std::array<std::int32_t,3> position{};
    std::int32_t model_index=-1;
};
struct NpcFloorDomainPoolObservation {
    bool complete=false;
    NpcFloorDomainOwnerToken snapshot_token, current_owner_token;
    std::int32_t normal_head_actor_id=-1;
    std::vector<NpcFloorDomainActorObservation> normal_actors;
};
struct NpcFloorDomainQueryObservation {
    NpcFloorDomainOwnerToken owner_token;
    std::int32_t actor_id=-1;
    bool probe_observed=false, flags_observed=false;
    std::array<std::int32_t,3> probe{};
    // At39934's query call:40000 temporarily cleared. These must match the
    // query member in the current pool. Probe may override its saved position.
    std::uint32_t flags_9c=0, flags_a0=0;
};
enum class NpcFloorDomainStatus {
    NoDynamicCandidates, DynamicGeometryRequired, InvalidSourceOrModel,
    IncompleteNormalDomain, StaleSnapshot, InvalidQuery, MissingObservation
};
struct NpcFloorDomainCandidate {
    std::int32_t actor_id=-1, model_index=-1;
    std::uint32_t model_header_offset=0;
    std::array<std::uint16_t,3> collision_counts{};
};
struct NpcFloorDomainResult {
    bool complete_empty=false, dynamic_bypassed=false;
    NpcFloorDomainOwnerToken owner_token;
    std::size_t visited_actors=0;
    std::vector<NpcFloorDomainCandidate> geometry_candidates;
};
class NpcFloorDomainProfile {
    bool ready_=false;
    std::uint16_t max_actors_=0;
    // Per-map capacity: one entry per actor model of THIS map (measured 0..37
    // over the 59 shipped maps). The accepted scene's fixed 33/120/64 was that
    // one map's data and is not an asset invariant.
    std::vector<std::array<std::uint16_t,3>> counts_;
    std::vector<std::uint32_t> model_offsets_;
    friend bool prepare_npc_floor_domain(const std::filesystem::path&,const CastleHubLevelRecords&,NpcFloorDomainProfile&,std::string&);
    friend NpcFloorDomainStatus admit_npc_floor_domain(const NpcFloorDomainProfile&,const NpcFloorDomainPoolObservation&,const NpcFloorDomainQueryObservation&,NpcFloorDomainResult&,std::string&);
};
// Qualifies immutable original source and all33 model headers; refusal is atomic.
bool prepare_npc_floor_domain(const std::filesystem::path& executable,
    const CastleHubLevelRecords&,NpcFloorDomainProfile&,std::string& error);
// Pure admission only. No floor query/result, context Boolean writes or actor
// mutation. Invalid observations leave result unchanged. Valid geometry results
// contain every surviving ID/model, in actual normal-link traversal order.
NpcFloorDomainStatus admit_npc_floor_domain(const NpcFloorDomainProfile&,
    const NpcFloorDomainPoolObservation&,const NpcFloorDomainQueryObservation&,
    NpcFloorDomainResult&,std::string& error);
} // namespace hp1native
