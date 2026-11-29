#pragma once
#include "actor4_door_startup.h"
#include <string>
namespace hp1native {
struct NormalActorDeletionProfile { bool ready=false; };
enum class NormalDeletionOwnership { Unobserved, ObservedOriginalService, NativeOwnedPolicy };
struct NormalDeletionNode {
    std::int32_t id=-1, previous=-1, next=-1, parent_d8=-1, last_child_dc=-1, field_e0=-1;
    std::uint32_t flags_9c=0,flags_a0=0;
};
struct NormalDeletionDomain {
    NormalDeletionOwnership ownership=NormalDeletionOwnership::Unobserved;
    bool complete_normal_links=false, dc_d8_owned=false, e0_owned=false;
    std::vector<NormalDeletionNode> nodes;
    std::int32_t normal_head=-1, preloaded_update_next_7b590=-1, global_78a2c=-1;
    // Empty native owned attachment domain is policy, not an original audio claim.
    NormalDeletionOwnership attachment_ownership=NormalDeletionOwnership::Unobserved;
    bool complete_attachment_domain=false;
    std::uint32_t attachment_count=0,global_7ba68=0;
};
struct NormalDeletionVisit {
    bool actual_flagged_visit=false, b8_observed=false;
    std::uint64_t source_quantum=0, request_identity=0;
    std::int32_t target_id=-1;
    std::uint32_t b8=0;
    // Final actor4 path additionally requires qualified current raw zeros.
    bool bc_context_observed=false, no_intervening_writers=false;
    std::uint32_t bc=0,context_144=0;
};
struct NormalDeletionReferenceClear {
    enum class Field { ParentD8, LastChildDC, FieldE0 };
    std::int32_t owner=-1;Field field=Field::ParentD8;std::int32_t expected_target=-1;
};
struct NormalActorDeletionPlan {
    std::uint64_t request_identity=0,source_quantum=0;
    std::int32_t target_id=-1, previous=-1, next=-1, normal_head_after=-1;
    std::int32_t update_next_7b590=-1,preserved_global_78a2c=-1;
    std::uint32_t flags_after_reference_cleanup=0,flags_a0_before=0,global_7ba68_after=0,normal_active_count_before=0;
    bool first_reference_cleanup=false,set_global_7ba68=false,deferred_by_b8=false,unlink=false;
    std::vector<NormalDeletionReferenceClear> reference_clears;
    std::uint32_t storage_words_release=0,normal_active_decrement=0;
    bool clear_target_flags=false,original_normal_free_prepend=false;
    NormalDeletionOwnership domain_ownership=NormalDeletionOwnership::Unobserved,attachment_ownership=NormalDeletionOwnership::Unobserved;
};
struct NormalActorDeletionState {
    enum class Phase { Fresh, Pending, Deferred, Retired };
    Phase phase=Phase::Fresh;NormalActorDeletionPlan pending;
};
enum class NormalActorDeletionStatus { Planned, AwaitingCommit, Deferred, Retired, InvalidProfile, InvalidDomain, InvalidVisit, UnsupportedOwnership, InvalidActor4Proof, InvalidCommit };
bool prepare_normal_actor_deletion(const std::filesystem::path&,const CastleHubLevelRecords&,NormalActorDeletionProfile&,std::string&);
// Source cleanup phase with complete explicitly owned normal references and empty
// attachment domain. Observed B8!=0 admits detachment/deferral ONLY. Unknown
// writer history never qualifies release/unlink; no recursive child destruction.
NormalActorDeletionStatus plan_normal_actor_deletion(const NormalActorDeletionProfile&,
    const NormalDeletionDomain&,const NormalDeletionVisit&,NormalActorDeletionState&,
    NormalActorDeletionPlan&,std::string&);
// Final release/unlink is restricted to stopped untouched actual actor4 prefix.
// Parent birth workflow must have acknowledged a real child. Current no-writer
// and BC/context/B8 zero ownership observations remain caller facts.
NormalActorDeletionStatus plan_untouched_actor4_deletion(const NormalActorDeletionProfile&,
    const CastleHubLevelRecords&,const ActorInstance&,const hp1_native::gameplay::ActorState&,
    const Actor4DoorStartupState&,const NormalDeletionDomain&,const NormalDeletionVisit&,
    NormalActorDeletionState&,NormalActorDeletionPlan&,std::string&);
// A plan alone changes no owner registry. Acknowledgement verifies the supplied
// post-commit domain and target flags before advancing Deferred/Retired guard.
NormalActorDeletionStatus acknowledge_normal_actor_deletion(std::uint64_t request_identity,
    bool owner_effects_committed,const NormalDeletionDomain& after,
    std::uint32_t target_flags_9c_after,std::uint32_t target_flags_a0_after,
    NormalActorDeletionState&,std::string&);
// Root owns tombstone retention and stable IDs. Original free prepend is evidence
// only; this module never frees original pointers or models, allocates/reuses IDs,
// mutates gameplay progression/audio, or executes a scheduler.
}
