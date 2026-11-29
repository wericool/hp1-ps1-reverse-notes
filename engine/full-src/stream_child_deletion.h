#pragma once
#include "normal_actor_deletion.h"
#include "stream_child_resume.h"
#include "actor_audio_tail.h"
namespace hp1native {
struct ChildDeletionAux {std::uint64_t identity=0,next=0;int owner_actor=-1;bool fields_owned=false;};
struct ChildHeapBlock {std::uint64_t identity=0,next=0,previous=0;std::uint16_t size_words=0,allocated=0;bool fields_owned=false,reachable=true;};
struct ChildStorageObservation {
 enum class Kind{Unobserved,ObservedSourceHeap,NativeOwnedPolicy};Kind kind=Kind::Unobserved;
 bool allocated_owned=false,complete_heap=false;AudioTailToken current;std::uint64_t lifetime_generation=0,allocation_identity=0,heap_head=0;
 std::uint32_t storage_words=0;std::vector<ChildHeapBlock> blocks;
};
struct ChildHeapWrite {std::uint64_t block=0;unsigned source_pc=0,offset=0,width=0;std::uint64_t value=0;};
struct ChildDeletionObservation {
 AudioTailToken current,domain_current,audio_current,aux_current,partial_stop_snapshot;std::uint64_t request_identity=0,partial_stop_quantum=0;
 bool actual_flagged_visit=false,partial_stop_owned=false,normal_free_head_owned=false,active_count_owned=false,animation_null_owned=false,aux_current_owned=false;
 std::uint32_t before_source_byte=0,normal_active_count=0;
 int normal_free_head=-1;
 std::vector<ChildDeletionAux> auxiliary;std::uint64_t auxiliary_head=0;
 std::array<StreamChildResumeStackCell,4> cells{};std::uint32_t cells_known_mask=0;
 bool callback_status_known=false,callback_active=false;
};
struct ChildDeletionPlan {
 ActorInstance tombstone;SourceAudioActorContext audio;CutsceneParentCompletionReturnStack stack;
 std::array<StreamChildResumeStackCell,4> cells{};std::uint32_t cells_known_mask=0;
 NormalDeletionDomain domain;NormalActorDeletionPlan effects;std::vector<ChildDeletionAux> auxiliary;
 AudioTailManager manager;AudioTailScratch scratch;std::vector<AudioTailAttempt> attempts;
 ChildStorageObservation storage;std::vector<ChildHeapWrite> heap_writes;
 bool deferred=false,retired=false,native_storage_retire=false,callback_status_known=false,callback_active=false;
 int normal_free_head=-1;std::uint32_t normal_active_count=0,preserved_source_byte=0;
};
class ChildDeletionProfile {bool ready_=false;SourceAudioQueueProfile queue_;StreamProgramSite site_;friend bool prepare_stream_child_deletion(const std::filesystem::path&,const std::filesystem::path&,ChildDeletionProfile&,std::string&);friend bool plan_stream_child_deletion(const ChildDeletionProfile&,const ActorInstance&,const SourceAudioActorContext&,const CutsceneParentCompletionReturnStack&,const NormalDeletionDomain&,const ChildStorageObservation&,const AudioTailManager&,const AudioTailScratch&,const ChildDeletionObservation&,ChildDeletionPlan&,std::string&);};
bool prepare_stream_child_deletion(const std::filesystem::path&,const std::filesystem::path&,ChildDeletionProfile&,std::string&);
// Pure original3515C conditional child45 transaction; no B2/ASL/audio backend,
// C++free, recursive destruction or stable-ID reuse. Root commits atomically.
bool plan_stream_child_deletion(const ChildDeletionProfile&,const ActorInstance&,const SourceAudioActorContext&,const CutsceneParentCompletionReturnStack&,const NormalDeletionDomain&,const ChildStorageObservation&,const AudioTailManager&,const AudioTailScratch&,const ChildDeletionObservation&,ChildDeletionPlan&,std::string&);
}
