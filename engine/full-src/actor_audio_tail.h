#pragma once
#include "source_audio_queue.h"
#include "source_audio_spatial.h"
#include "source_angles.h"
namespace hp1native {
struct AudioTailToken {std::uint64_t owner=0,generation=0,quantum=0;};
struct AudioTailActor {ActorInstance actor;SourceAudioActorContext audio;AudioTailToken current;bool fields_owned=false;};
struct AudioTailVoice {SourceAudioVoiceObservation query;bool fields_owned=false;std::uint16_t kind_40=1;std::uint8_t state_3a=0;};
struct AudioTailGroup {SourceAudioGroupId group;std::uint64_t head_voice=0;bool head_alias_owned=false;};
struct AudioTailManager {AudioTailToken current;bool engine_known=false,engine_present=false,manager_known=false,manager_present=false,complete_voice_pool=false;std::uint64_t owner=0,generation=0;std::uint8_t af=2;std::vector<AudioTailVoice> voices;std::vector<std::uint64_t> busy,free;std::vector<AudioTailGroup> groups;SourceAudioQueue queue;};
struct AudioTailRequest {std::array<std::uint32_t,10> words{};std::uint64_t known_bytes=0;SourceAudioGroupId group;bool group_known=false;};
struct AudioTailScratch {SourceAudioCommand command;unsigned known_words=0;bool target_known=false;};
struct AudioTailObservation {AudioTailToken current;bool frame_tail_admitted=false,normal_complete=false,special_complete=false,snapshot_current=false;std::vector<int> normal_order,special_order;bool listener_cache_owned=false,listener_before_current_240d4=false;SourceAudioListener listener;std::uint64_t listener_receipt_generation=0,listener_receipt_quantum=0;bool mode_mask_owned=false,mode_index_owned=false;std::uint32_t mode_mask=0,mode_index=0;};
struct AudioTailWrite {int actor_id=-1;unsigned source_pc=0,offset=0,width=0;std::uint32_t value=0;SourceAudioGroupId group;};
struct AudioTailAttempt {int actor_id=-1;SourceAudioCommand command;SourceAudioQueueEnqueueResult result;};
struct AudioTailPlan {std::vector<AudioTailActor> actors;AudioTailManager manager;AudioTailRequest request;AudioTailScratch scratch;std::vector<AudioTailWrite> writes;std::vector<AudioTailAttempt> attempts;std::vector<int> visited_actors;};
class AudioTailProfile {bool ready_=false;SourceAudioSpatialProfile spatial_;SourceAngleTable angles_;SourceAudioQueueProfile queue_;friend bool prepare_actor_audio_tail_service(const std::filesystem::path&,AudioTailProfile&,std::string&);friend bool plan_actor_audio_tail(const AudioTailProfile&,const AudioTailObservation&,const std::vector<AudioTailActor>&,const AudioTailManager&,const AudioTailRequest&,const AudioTailScratch&,AudioTailPlan&,std::string&);};
// Shared executable service; selected WAD resources are qualified independently.
// Source-qualified pure copy/plan. No backend, heapfree, callback, actorupdate,
// listener recapture, MIPS execution, or synthesized cadence.
bool prepare_actor_audio_tail_service(const std::filesystem::path& gam,AudioTailProfile&,std::string&);
bool plan_actor_audio_tail(const AudioTailProfile&,const AudioTailObservation&,const std::vector<AudioTailActor>&,const AudioTailManager&,const AudioTailRequest&,const AudioTailScratch&,AudioTailPlan&,std::string&);
}
