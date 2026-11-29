#pragma once
#include "cutscene_parent_completion.h"

namespace hp1native {
struct CutsceneParentWaitStopObservation {
    bool current_actors_observed=false,update_admitted=false;
    bool camera_binding_observed=false;
    bool camera_rotation_padding_observed=false,camera_position_padding_observed=false;
    CameraServiceBindings bindings;
    bool current_dc_observed=false;
    CutsceneParentActorReference current_dc;
};
struct CutsceneParentStopEventCommit {
    CutsceneParentOwnerToken owner;
    std::uint64_t quantum=0,operation_sequence=0;
    std::int32_t target_actor_id=-1;
    std::uint32_t raw_message=0;
    ActorEventResult receipt; // real1E5 operation; zero matches can be valid
};
struct CutsceneParentWaitStopState {
    bool initialized=false,yielded=false,awaiting_event=false,stopped=false;
    std::int32_t parent_actor_id=-1,event_target_id=-1;
    std::uint64_t owner=0,last_quantum=0,event_request_generation=0;
    std::uint32_t source_word=0,expected_matching_records=0;
    std::uint32_t target_flags_9c=0,target_trigger_count_raw=0;
    std::vector<std::array<std::uint32_t,4>> expected_target_records;
};
enum class CutsceneParentWaitStopStatus {
    Yielded,EventRequested,Stopped,AwaitingNextQuantum,AlreadyStopped,
    InvalidProfile,InvalidParent,InvalidState,InvalidQuantum,StaleObservation,
    DispatchBlocked,PendingCallbackRequired,UnknownCamera,UnknownCameraPadding,
    UnknownDc,NullDcUnsupported,MissingDcTarget,InvalidTargetInbox,
    MissingEventCommit,AllocationFailure
};
struct CutsceneParentWaitStopResult {
    std::uint32_t source_byte=0,expected_matching_records=0;
    bool camera_pose_copied=false,yielded=false,event_request_ready=false,stopped=false;
    ActorEventRequest event;
};
class CutsceneParentWaitStopProfile {
    bool ready_=false;
    ActorScriptEntry parent_entry_,camera_entry_;
    friend bool prepare_cutscene_parent_wait_stop(const std::filesystem::path&,const CastleHubLevelRecords&,CutsceneParentWaitStopProfile&,std::string&);
    friend CutsceneParentWaitStopStatus advance_cutscene_parent_wait_stop(const CutsceneParentWaitStopProfile&,const CutsceneParentCompletionState&,const CutsceneParentDispatchObservation&,const CutsceneParentWaitStopObservation&,const std::vector<ActorInstance>&,ActorInstance&,const CutsceneParentStopEventCommit&,CutsceneParentWaitStopState&,CutsceneParentWaitStopResult&,std::string&);
};
bool prepare_cutscene_parent_wait_stop(const std::filesystem::path&,
    const CastleHubLevelRecords&,CutsceneParentWaitStopProfile&,std::string& error);
// Waiting local14=0 copies actual bound camera's eight current pose words and
// source3E8 yields back3DC. Both pads require observed current native values, not known retail initialization.
// Blind1AB copies rotation_padding_known metadata unchanged (including false).
// Completion
// must be the real120/B2 return in THIS quantum. Reads actual typed currentDC,
// emits1E5/44E000 and stops only after actual matching enqueue acknowledgement.
// Observed nullDC refuses: original41A24 dereferences target+9C without a guard.
// All refusals preserve actor/state/result. No child body or audio is executed.
CutsceneParentWaitStopStatus advance_cutscene_parent_wait_stop(
    const CutsceneParentWaitStopProfile&,const CutsceneParentCompletionState&,
    const CutsceneParentDispatchObservation&,const CutsceneParentWaitStopObservation&,
    const std::vector<ActorInstance>& current_actors,ActorInstance& parent,
    const CutsceneParentStopEventCommit&,CutsceneParentWaitStopState&,
    CutsceneParentWaitStopResult&,std::string& error);
} // namespace hp1native
