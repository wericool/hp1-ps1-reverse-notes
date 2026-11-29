#pragma once
#include "cutscene_trigger.h"
#include "native_actor_selector.h"
#include <optional>

namespace hp1native {
// A disengaged optional is an observed source null reference. Actor ID0 is
// valid; original pointer-bearing local11/DC are never stored as numeric locals.
using CutsceneParentActorReference=std::optional<std::int32_t>;
struct CutsceneParentOwnerToken {std::uint64_t owner=0,generation=0;};
struct CutsceneParentDispatchObservation {
    CutsceneParentOwnerToken current_owner, selector_snapshot_owner;
    std::uint64_t quantum=0;
};
struct CutsceneParentFirstChildCommit {
    bool committed=false, child_not_dispatched=false;
    CutsceneParentOwnerToken owner;
    std::uint64_t quantum=0;
};
struct CutsceneParentSharedCounter {
    bool available=false;
    std::uint64_t owner=0;
    std::int32_t value=0; // source shared7C6E4, not Globals[137]
};
enum class CutsceneParentContinuationPhase {Unstarted,ZeroWait,AwaitingTargetCommit,AwaitingSecondChildCommit};
struct CutsceneParentContinuationState {
    CutsceneParentContinuationPhase phase=CutsceneParentContinuationPhase::Unstarted;
    std::int32_t parent_actor_id=-1,first_child_id=-1;
    std::uint64_t owner=0,zero_wait_quantum=0,last_quantum=0;
    std::uint32_t source_word=0;
    CutsceneParentActorReference selected_actor, selector_cursor;
    std::uint32_t expected_target_flags_after=0;
};
struct CutsceneParentTargetRequest {
    std::int32_t target_actor_id=-1;
    std::uint32_t flags_a0_before=0,flags_a0_after=0;
    std::uint32_t clear_source_byte=0x36c,message_source_byte=0x37c,raw_message=0x44d000;
};
struct CutsceneParentTargetCommit {
    bool enqueued=false;
    CutsceneParentOwnerToken owner;
    std::uint64_t quantum=0,queue_sequence=0;
    std::int32_t target_actor_id=-1;
    std::uint32_t raw_message=0;
};
struct CutsceneParentSecondSpawnRequest {
    ActorD9Descriptor descriptor;
    ActorParentSnapshot parent;
    std::array<std::int32_t,5> parameters{};
};
enum class CutsceneParentContinuationStatus {
    YieldedZeroWait,AwaitingNextQuantum,TargetActionRequired,SecondSpawnRequired,
    AwaitingSecondChildCommit,InvalidProfile,InvalidParent,InvalidState,
    InvalidQuantum,MissingFirstCommit,StaleObservation,SelectorRefused,
    MissingTarget,MissingTargetCommit,MissingSharedCounter
};
struct CutsceneParentContinuationResult {
    std::uint32_t source_byte=0;
    NativeActorSelectorResult selector;
    bool shared_counter_written=false,target_request_ready=false,second_spawn_ready=false;
    CutsceneParentTargetRequest target;
    CutsceneParentSecondSpawnRequest second_spawn;
};
// THE CUTSCENE-PARENT CONTINUATION SUBSYSTEM IS OPTIONAL (r68). Its presence is
// determined FROM THE MAP by SOURCE SHAPE: the original 0xCF debug header whose
// embedded string is "CutSceneTrigger", read at an entering actor's own entry
// byte with the map's OWN words. It is never a record index, an actor index, a
// payload offset or a whole-bank hash. MEASURED over all 59 shipped maps
// (analysis/native/parent-continuation-r68/parent_probe.exe): 13 maps carry it,
// each at bank word 0x12c/4 with 11 parameters and 15 locals; 10 identify exactly
// ONE entering actor and 3 (T1L2M006, T1L6M003, T1L6M005) identify TWO actors
// entering the same bank, which is an AMBIGUOUS OWNER and stays a HARD refusal.
// Absence is a NAMED and COUNTED event, never a silent skip, and no other map's
// values are substituted for it.
//
// UNVERIFIED BOUNDARY: we INFER from the corpus that a map with no such bank has
// no cutscene-parent continuation. We have NOT verified against the original
// disassembly that absence is the real gate - the original may gate it on the
// chapter type, a flag or a scheduler state instead.
enum class CutsceneParentSiteStatus {Present,Absent,Ambiguous,UnsupportedProgram,InvalidLevel};
struct CutsceneParentSite {
    CutsceneParentSiteStatus status=CutsceneParentSiteStatus::Absent;
    std::size_t script_index=0,actor_index=0;
    const char* reason=""; // static literal; remains valid after refusal
};
// Read-only map discovery: no executable, no profile, no allocation. Absence is
// NOT an error here; ambiguity is reported as its own status BY NAME.
CutsceneParentSiteStatus discover_cutscene_parent_continuation(
    const CastleHubLevelRecords&,CutsceneParentSite&,std::string& error);
class CutsceneParentContinuationProfile {
    bool ready_=false;
    // false when THIS map carries no identified cutscene-parent subsystem; the
    // consumer then refuses BY NAME (absent_reason_) instead of guessing.
    bool present_=false;
    const char* absent_reason_="";
    // Identity and map-read values, never T1L1M001's record numbers: the bank
    // index and parent actor index come from discovery, expected_local6_ is the
    // located actor's OWN parameter 6 (measured 32 ONLY in T1L1M001; 5, 9, 13 and
    // -4096 in other carriers), and it is CONSUMED, not asserted as a constant.
    std::size_t script_index_=0;
    std::int32_t parent_actor_id_=-1,expected_local6_=0;
    NativeActorSelectorProfile selector_;
    ActorScriptEntry parent_entry_;
    ActorD9Descriptor first_spawn_,second_spawn_;
    friend bool prepare_cutscene_parent_continuation(const std::filesystem::path&,const CastleHubLevelRecords&,CutsceneParentContinuationProfile&,std::string&);
    friend CutsceneParentContinuationStatus begin_cutscene_parent_continuation(const CutsceneParentContinuationProfile&,const CutsceneTriggerState&,ActorInstance&,const ActorInstance&,const CutsceneParentFirstChildCommit&,const CutsceneParentDispatchObservation&,const NativeActorSelectorObservation&,CutsceneParentSharedCounter&,CutsceneParentContinuationState&,CutsceneParentContinuationResult&,std::string&);
    friend CutsceneParentContinuationStatus request_cutscene_parent_next_phase(const CutsceneParentContinuationProfile&,const ActorInstance&,const std::vector<ActorInstance>&,const CutsceneParentDispatchObservation&,const CutsceneParentTargetCommit&,CutsceneParentContinuationState&,CutsceneParentContinuationResult&,std::string&);
};
bool prepare_cutscene_parent_continuation(const std::filesystem::path&,
    const CastleHubLevelRecords&,CutsceneParentContinuationProfile&,std::string& error);
// Call in the first actual D9 commit quantum, before dispatching that child.
// Valid completion atomically writes counter4096, scalar local12 iff selected,
// wait0/9C2 and typed local11/DC references. Numeric actor.locals[11] is untouched.
CutsceneParentContinuationStatus begin_cutscene_parent_continuation(
    const CutsceneParentContinuationProfile&,const CutsceneTriggerState&,
    ActorInstance& parent,const ActorInstance& first_child,
    const CutsceneParentFirstChildCommit&,const CutsceneParentDispatchObservation&,
    const NativeActorSelectorObservation&,CutsceneParentSharedCounter&,
    CutsceneParentContinuationState&,CutsceneParentContinuationResult&,std::string& error);
// Bounded next requests. Selected targets require actual flags-clear/enqueue
// commit evidence before a fresh-parent second D9 request. This does not apply
// target effects, allocate a child, register completion or execute script45.
CutsceneParentContinuationStatus request_cutscene_parent_next_phase(
    const CutsceneParentContinuationProfile&,const ActorInstance& parent,
    const std::vector<ActorInstance>& current_normal_actors,
    const CutsceneParentDispatchObservation&,const CutsceneParentTargetCommit&,
    CutsceneParentContinuationState&,CutsceneParentContinuationResult&,std::string& error);
} // namespace hp1native
