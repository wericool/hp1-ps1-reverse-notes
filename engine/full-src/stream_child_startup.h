#pragma once
#include "cutscene_parent_completion.h"
#include "stream_program_site.h"
namespace hp1native {
struct StreamChildStartupState {
 bool registered=false;std::int32_t actor_id=-1,parent_id=-1;
 std::uint64_t owner=0,registration_generation=0,registration_quantum=0;
 std::uint64_t last_callback_quantum=0,consumed_enqueue_sequence=0;
 std::uint32_t source_word=0,metadata_dpsx=0;
};
struct StreamChildStartupResult {
 std::uint32_t source_byte=0,pending_consumed=0;
 bool registered=false,callback_returned=false,needs_camera_order=false;
 ActorScriptEntry callback,suspended_return;
};
// Caller-owned actual source suspension. These observations cannot be inferred
// from registration, rendering, wall-clock time or a blocked native provider.
struct StreamChildSuspensionObservation {
 bool source_observed=false,update_admitted=false;
 ActorScriptEntry suspended_source;
 std::uint32_t original_yield_byte=0;
 std::uint64_t yielded_quantum=0;
};
enum class StreamChildStartupStatus {
 RegisteredNeedsCameraOrder,CallbackReturned,InvalidProfile,InvalidChild,
 InvalidCommit,InvalidState,InvalidQuantum,StaleObservation,InvalidInbox,
 NoPending,ConcurrentPendingUnsupported,DispatchBlocked,UnknownSuspension,
 InvalidReturnStack,MissingQueueReceipt,ContinuationUnsupported
};
class StreamChildStartupProfile {
 bool ready_=false;StreamProgramSite site_;ActorScriptEntry callback_;
 std::array<std::array<std::uint32_t,4>,3> inbox_{};
 friend bool prepare_stream_child_startup(const std::filesystem::path&,const CastleHubLevelRecords&,StreamChildStartupProfile&,std::string&);
 friend StreamChildStartupStatus register_stream_child_startup(const StreamChildStartupProfile&,const ActorInstance&,ActorInstance&,const CutsceneParentSecondChildCommit&,const CutsceneParentDispatchObservation&,StreamChildStartupState&,StreamChildStartupResult&,std::string&);
 friend StreamChildStartupStatus dispatch_stream_child_stop_message(const StreamChildStartupProfile&,ActorInstance&,const CutsceneParentDispatchObservation&,const CutsceneParentCompletionQueueObservation&,const StreamChildSuspensionObservation&,CutsceneParentCompletionReturnStack&,StreamChildStartupState&,StreamChildStartupResult&,std::string&);
};
bool prepare_stream_child_startup(const std::filesystem::path&,const CastleHubLevelRecords&,StreamChildStartupProfile&,std::string& error);
// Map-owned literal D9 entry+414: CF plus three0C registrations only. No source
// yield has occurred at444;171/1E7 list ordering and audio-loop continuation are
// required in this same quantum before claiming startup/first yield complete.
// Child/parent IDs and parameter values come from the actual owner commit.
// Qualified call sites come from the map's own immediate B1/D9 operands.
StreamChildStartupStatus register_stream_child_startup(const StreamChildStartupProfile&,const ActorInstance& parent,ActorInstance& child,const CutsceneParentSecondChildCommit&,const CutsceneParentDispatchObservation&,StreamChildStartupState&,StreamChildStartupResult&,std::string& error);
// Actual slot1/type8/44E000 pending1. Supports proven171 retry at444 (depth0)
// or2EC yield to298 inside1C0 (depth1 return49C), real enqueue ack and admitted
// scheduler. Actual local2&&local4 selects local5=12288; two nested B2 returns
// preserve the suspended typed stack. Other callback branches/audio refuse.
StreamChildStartupStatus dispatch_stream_child_stop_message(const StreamChildStartupProfile&,ActorInstance& child,const CutsceneParentDispatchObservation&,const CutsceneParentCompletionQueueObservation&,const StreamChildSuspensionObservation&,CutsceneParentCompletionReturnStack&,StreamChildStartupState&,StreamChildStartupResult&,std::string& error);
} // namespace hp1native
