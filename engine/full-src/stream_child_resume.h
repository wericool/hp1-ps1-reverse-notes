#pragma once
#include "stream_child_startup.h"
#include "source_actor_frame_clock.h"
#include <optional>
namespace hp1native {
struct StreamChildResumeObservations {
 bool update_admitted=false,camera_binding_owned=false,camera_pose_owned=false;
 bool global55_owned=false,global55_provenance_owned=false,callback_returned_owned=false;
 // Registry dispatch and current pose snapshot, separate from audio lifetime.
 CutsceneParentOwnerToken owner,current_snapshot,camera_pose_snapshot;
 std::uint64_t snapshot_quantum=0,camera_pose_quantum=0;
 bool audio_lifetime_owned=false,audio_query_current_owned=false;
 CutsceneParentOwnerToken actor_audio_lifetime;
 SourceAudioGroupId actor_audio_group_binding;
 std::uint64_t audio_query_quantum=0;
 std::uint64_t quantum=0,prior_yield_quantum=0;
 std::uint32_t before_source_byte=0;
 std::int32_t current_global55=0;
 SourceActorFrameClock frame;
};
struct StreamChildResumeVolumeRequest {
 CutsceneParentOwnerToken owner;SourceAudioGroupId group;
 CutsceneParentOwnerToken context_lifetime;
 std::int32_t raw_index=-1,volume_q12=0;std::uint8_t manager_af=0;
};
struct StreamChildResumeStopRequest {
 CutsceneParentOwnerToken owner;SourceAudioGroupId group;
 CutsceneParentOwnerToken context_lifetime;
 std::int32_t raw_index=-1;std::uint8_t manager_af=0;
};
struct StreamChildResumeStackCell {
 enum class Kind { Value, SourceReturn };Kind kind=Kind::Value;
 std::int32_t value=0;ActorScriptEntry source_return;
};
struct StreamChildResumePlan {
 ActorInstance child;CutsceneParentCompletionReturnStack stack;
 // Inactive ReturnStack frames remain archival metadata. Original expression
 // storage overwrites these cells; sidecar explicitly types actual final writes.
 std::array<StreamChildResumeStackCell,3> written_stack_cells{};
 std::uint32_t stack_written_mask=0;
 SourceAudioQueryResult query;
 bool query_performed=false,frame_read=false,selector_update=false,yielded=false;
 bool global55_read=false,camera_copied=false,callback_return_owned=false;
 std::uint32_t source_byte=0,original_yield_byte=0,query_calls=0;
 std::uint64_t quantum=0;
 std::optional<StreamChildResumeVolumeRequest> e1;
 std::optional<StreamChildResumeStopRequest> stop98;
};
class StreamChildResumeProfile {
 bool ready_=false;SourceAudioQueryProfile query_;ActorScriptEntry camera_entry_;StreamProgramSite site_;
 friend bool prepare_stream_child_resume(const std::filesystem::path&,const CastleHubLevelRecords&,StreamChildResumeProfile&,std::string&);
 friend bool plan_stream_child_resume(const StreamChildResumeProfile&,const ActorInstance&,const ActorInstance&,const CutsceneParentCompletionReturnStack&,const SourceAudioActorContext&,const SourceAudioQueryObservation&,const StreamChildResumeObservations&,StreamChildResumePlan&,std::string&);
};
// Finite native translation. Source qualification is distinct
// from native ownership/admission policy. No command queue/backend calls.
bool prepare_stream_child_resume(const std::filesystem::path&,const CastleHubLevelRecords&,StreamChildResumeProfile&,std::string&);
// Refusals preserve output and all inputs. Publication of ASL state together
// with the source E1/98 consumer effects remains root integration work.
bool plan_stream_child_resume(const StreamChildResumeProfile&,const ActorInstance& child,const ActorInstance& camera,
 const CutsceneParentCompletionReturnStack&,const SourceAudioActorContext&,const SourceAudioQueryObservation&,
 const StreamChildResumeObservations&,StreamChildResumePlan&,std::string&);
}
