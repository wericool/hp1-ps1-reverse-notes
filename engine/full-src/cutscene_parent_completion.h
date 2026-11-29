#pragma once
#include "cutscene_parent_continuation.h"
#include "actor_events.h"

namespace hp1native {
struct CutsceneParentSecondChildCommit {
    bool committed=false,child_not_dispatched=false;
    CutsceneParentOwnerToken owner;
    std::uint64_t quantum=0;
    CutsceneParentSecondSpawnRequest request;
    CutsceneParentActorReference current_dc;
};
struct CutsceneParentCompletionState {
    bool registered=false,callback_returned=false;
    std::int32_t parent_actor_id=-1,second_child_id=-1;
    std::uint64_t owner=0,registration_generation=0,registration_quantum=0;
    std::uint64_t last_quantum=0,consumed_enqueue_sequence=0;
    std::uint32_t source_word=0;
};
struct CutsceneParentCompletionReturnStack {
    bool source_observed=false;
    std::uint32_t depth=0;
    std::array<ActorScriptEntry,instance_stack_words> frames{};
};
struct CutsceneParentCompletionQueueObservation {
    bool pending_source_observed=false,update_admitted=false;
    bool suspended_source_observed=false,parent_yield_observed=false;
    std::uint32_t observed_pending_count=0,slot=0,type=0,raw_message=0;
    std::int32_t recipient_actor_id=-1;
    ActorScriptEntry suspended_source;
    std::uint64_t parent_yield_quantum=0,enqueue_sequence=0;
    CutsceneParentOwnerToken enqueue_owner;
    ActorEventResult enqueue_receipt; // actual enqueue, not registration/spawn
};
enum class CutsceneParentCompletionStatus {
    Registered,CallbackReturned,InvalidProfile,InvalidParent,InvalidState,
    InvalidSecondCommit,InvalidQuantum,StaleObservation,InvalidInbox,
    NoPending,ConcurrentPendingUnsupported,DispatchBlocked,MissingQueueReceipt,
    InvalidReturnStack,UnknownSchedulerObservation,ContinuationUnsupported
};
struct CutsceneParentCompletionResult {
    std::uint32_t source_byte=0,pending_consumed=0;
    bool registered=false,callback_started=false,callback_returned=false;
    ActorScriptEntry callback,suspended_return;
};
class CutsceneParentCompletionProfile {
    bool ready_=false;
    ActorScriptEntry parent_entry_,callback_,suspended_main_;
    ActorD9Descriptor second_spawn_;
    friend bool prepare_cutscene_parent_completion(const std::filesystem::path&,const CastleHubLevelRecords&,CutsceneParentCompletionProfile&,std::string&);
    friend CutsceneParentCompletionStatus register_cutscene_parent_completion(const CutsceneParentCompletionProfile&,const CutsceneParentContinuationState&,ActorInstance&,const ActorInstance&,const CutsceneParentSecondChildCommit&,const CutsceneParentDispatchObservation&,CutsceneParentCompletionState&,CutsceneParentCompletionResult&,std::string&);
    friend CutsceneParentCompletionStatus dispatch_cutscene_parent_completion(const CutsceneParentCompletionProfile&,ActorInstance&,const CutsceneParentDispatchObservation&,const CutsceneParentCompletionQueueObservation&,CutsceneParentCompletionReturnStack&,CutsceneParentCompletionState&,CutsceneParentCompletionResult&,std::string&);
};
bool prepare_cutscene_parent_completion(const std::filesystem::path&,
    const CastleHubLevelRecords&,CutsceneParentCompletionProfile&,std::string& error);
// Same quantum immediately after ACTUAL second D9 commit. Writes source0C
// slot0 and scalar local14=0 only; existing live registrations refuse atomically.
CutsceneParentCompletionStatus register_cutscene_parent_completion(
    const CutsceneParentCompletionProfile&,const CutsceneParentContinuationState&,
    ActorInstance& parent,const ActorInstance& second_child,
    const CutsceneParentSecondChildCommit&,const CutsceneParentDispatchObservation&,
    CutsceneParentCompletionState&,CutsceneParentCompletionResult&,std::string& error);
// Bounded type8 pending1 scheduler+120/B2 service. Requires genuine queue receipt,
// admitted later dispatch and observed real prior parent yield with main3DC.
// Typed ASL stack depth0 only; nested/multiple pending callbacks refuse. No
// camera pose copy, finalDC message, stop, child execution or audio is implied.
// Every refusal preserves actor, stack, state and result.
CutsceneParentCompletionStatus dispatch_cutscene_parent_completion(
    const CutsceneParentCompletionProfile&,ActorInstance& parent,
    const CutsceneParentDispatchObservation&,const CutsceneParentCompletionQueueObservation&,
    CutsceneParentCompletionReturnStack&,CutsceneParentCompletionState&,
    CutsceneParentCompletionResult&,std::string& error);
} // namespace hp1native
