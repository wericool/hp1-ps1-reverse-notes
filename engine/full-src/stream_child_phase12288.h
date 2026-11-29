#pragma once
#include "stream_child_resume.h"
namespace hp1native {
struct StreamChildPhaseObservations:StreamChildResumeObservations {
 bool mixed_cells_observed=false,callback_phase_returned=false,prior_yield_observed=false;
 std::uint32_t prior_yield_source_byte=0;
 std::uint32_t mixed_known_mask=0;
 std::array<StreamChildResumeStackCell,4> current_cells{};
};
struct StreamChildPhasePlan:StreamChildResumePlan {
 // Base carries cells0..2; fourth shared expression cell is explicit.
 StreamChildResumeStackCell written_stack_cell3;
 enum class RequestKind{Stop98,VolumeE1};
 std::array<RequestKind,2> request_order{};unsigned request_count=0;
 bool partial_stop=false,callback_returned=false,pending_cleanup=false;
 std::uint64_t consumed_enqueue_sequence=0;StreamChildStartupState startup;
};
class StreamChildPhaseProfile {
 bool ready_=false;SourceAudioQueryProfile query_;StreamProgramSite site_;ActorScriptEntry camera_entry_;
 friend bool prepare_stream_child_phase12288(const std::filesystem::path&,const CastleHubLevelRecords&,StreamChildPhaseProfile&,std::string&);
 friend bool plan_stream_child_phase12288(const StreamChildPhaseProfile&,const ActorInstance&,const ActorInstance&,const CutsceneParentCompletionReturnStack&,const SourceAudioActorContext&,const SourceAudioQueryObservation&,const StreamChildPhaseObservations&,StreamChildPhasePlan&,std::string&);
 friend bool plan_stream_child_later408(const StreamChildPhaseProfile&,const ActorInstance&,const CutsceneParentCompletionReturnStack&,const StreamChildStartupState&,const CutsceneParentCompletionQueueObservation&,const StreamChildPhaseObservations&,StreamChildPhasePlan&,std::string&);
};
bool prepare_stream_child_phase12288(const std::filesystem::path&,const CastleHubLevelRecords&,StreamChildPhaseProfile&,std::string&);
bool plan_stream_child_later408(const StreamChildPhaseProfile&,const ActorInstance&,const CutsceneParentCompletionReturnStack&,const StreamChildStartupState&,const CutsceneParentCompletionQueueObservation&,const StreamChildPhaseObservations&,StreamChildPhasePlan&,std::string&);
bool plan_stream_child_phase12288(const StreamChildPhaseProfile&,const ActorInstance&,const ActorInstance&,const CutsceneParentCompletionReturnStack&,const SourceAudioActorContext&,const SourceAudioQueryObservation&,const StreamChildPhaseObservations&,StreamChildPhasePlan&,std::string&);
} // Analysis candidate: no command/backend publication or actor freeing.

