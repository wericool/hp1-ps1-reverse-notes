#pragma once
#include "stream_child_order.h"
#include "source_actor_frame_clock.h"
#include "source_audio_provider.h"

namespace hp1native {
struct StreamChildAudioEntryObservation {
    bool update_admitted=false,camera_binding_observed=false,camera_pose_observed=false;
    CutsceneParentOwnerToken owner;
    CameraServiceBindings bindings;
    SourceActorFrameClock frame_clock;
};
struct StreamChildAudioEntryPlan {
    ActorInstance child;
    CutsceneParentCompletionReturnStack stack;
    SourceAudioQueryResult query;
    std::uint32_t source_byte=0,original_yield_byte=0;
    bool yielded=false,acquire_required=false;
    std::int32_t pending_raw_operand=0;
};
class StreamChildAudioEntryProfile {
    bool ready_=false;
    SourceAudioQueryProfile query_;
    ActorScriptEntry child_entry_,camera_entry_;
    StreamProgramSite site_;
    friend bool prepare_stream_child_audio_entry(const std::filesystem::path&,const CastleHubLevelRecords&,StreamChildAudioEntryProfile&,std::string&);
    friend bool plan_stream_child_first_audio_entry(const StreamChildAudioEntryProfile&,std::uint64_t,const ActorInstance&,const ActorInstance&,const StreamChildStartupState&,const StreamChildOrderState&,const CutsceneParentCompletionReturnStack&,const SourceAudioActorContext&,const SourceAudioQueryObservation&,const StreamChildAudioEntryObservation&,StreamChildAudioEntryPlan&,std::string&);
    friend bool finish_stream_child_audio_acquire(const StreamChildAudioEntryProfile&,std::uint64_t,const ActorInstance&,const CutsceneParentCompletionReturnStack&,const SourceAudioActorContext&,const SourceAudioAcquireReceipt&,std::uint32_t,StreamChildAudioEntryPlan&,std::string&);
};
bool prepare_stream_child_audio_entry(const std::filesystem::path&,const CastleHubLevelRecords&,
    StreamChildAudioEntryProfile&,std::string&);
// Exact fresh44C→494 backup→498 call1C0→1AB camera-copy→first121.
// Query absent: execution stops BEFORE99/2C0 with real49C frame + raw32 operand;
// this is NOT a yield and no pending message may dispatch on its basis.
// Qualified positive121 skips99/2C4, retainslocal6−4096 and genuinely yields2EC→298.
// No99, E1, B2return49C, audio start, timer/completion or original full scheduler.
// Pure transactional plan, preserves input actors/stack and output on refusal.
bool plan_stream_child_first_audio_entry(const StreamChildAudioEntryProfile&,std::uint64_t quantum,
    const ActorInstance& child,const ActorInstance& camera,const StreamChildStartupState&,
    const StreamChildOrderState&,const CutsceneParentCompletionReturnStack&,
    const SourceAudioActorContext&,const SourceAudioQueryObservation&,
    const StreamChildAudioEntryObservation&,StreamChildAudioEntryPlan&,std::string&);
// Actual owned native source99 result at2C0, raw local6 store, then true2EC
// suspension298. -1 also yields. This does not dispatch callback408 or key-on.
bool finish_stream_child_audio_acquire(const StreamChildAudioEntryProfile&,std::uint64_t,
    const ActorInstance&,const CutsceneParentCompletionReturnStack&,const SourceAudioActorContext&,
    const SourceAudioAcquireReceipt&,std::uint32_t before_byte,StreamChildAudioEntryPlan&,std::string&);
}
