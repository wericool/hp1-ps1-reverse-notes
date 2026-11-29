#pragma once
#include "audio_stream_progress.h"
#include "audio_stream_enqueue.h"
#include "audio_transfer_completion.h"
namespace hp1native {
class AudioStreamRefillProfile {
 bool ready_=false;
 friend bool prepare_audio_stream_refill(const std::filesystem::path&,AudioStreamRefillProfile&,std::string&);
public:bool ready()const noexcept{return ready_;}
};
enum class AudioStreamRefillPhase {Select,Call,AfterCall,AwaitSdk,Finish,Complete};
struct AudioStreamRefillSnapshot {
 bool known=false,global_engine_bound=false;
 AudioStreamRefillPhase phase=AudioStreamRefillPhase::Select;
 std::uint64_t last_sequence=0,manager_generation=0,services_generation=0,queue_generation=0;
 std::uint32_t manager=0,member=0,service=0,engine=0;
 std::uint32_t source_cursor=0,target_cursor=0,remaining=0,amount=0,lane=0,calls=0;
 AudioStreamEnqueueInput call;
 AudioEngineRegion pending_engine,pending_ring;
};
class OwnedAudioStreamRefill {
 AudioStreamRefillSnapshot state_;
 friend struct AudioResourceManagerAccess;
public:const AudioStreamRefillSnapshot& snapshot()const noexcept{return state_;}
};
struct AudioStreamRefillReceipt {
 bool known=false,call_submitted=false,call_returned=false,pending_sdk=false,resumed_sdk=false,complete=false;
 std::uint32_t source_pc=0,raw_return=0;
 AudioStreamEnqueueInput call;
};
bool prepare_audio_stream_refill(const std::filesystem::path&,AudioStreamRefillProfile&,std::string&);
// Capture actual source49B78 entry locals. No source RAM/queue writes yet.
bool begin_audio_stream_refill(const AudioStreamRefillProfile&,std::uint64_t sequence,std::uint32_t member,
 bool current_global_engine_bound,const OwnedAudioResourceManager&,const OwnedAudioStreamingServices&,
 const OwnedAudioStreamQueue&,OwnedAudioStreamRefill&,std::string&);
// At most ONE actual46E14 submission per step. Immediate SDK work remains pending until
// the existing typed transfer+caller continuation returned; no success or event is invented.
bool step_audio_stream_refill(const AudioStreamRefillProfile&,const AudioStreamEnqueueProfile&,std::uint64_t sequence,
 OwnedAudioResourceManager&,OwnedAudioStreamingServices&,OwnedAudioStreamQueue&,OwnedAudioStreamRefill&,
 AudioStreamRefillReceipt&,std::string&);
class OwnedAudioDiscQueue;
// Canonical bridges around EXISTING typed byte transfer/caller/event kernels.
// Actual pending node identifies the owned service source; no supplied ready flag.
bool transfer_pending_stream_sample(const AudioSampleTransferProfile&,const AudioTransferContinuationProfile&,
 std::uint64_t sequence,OwnedAudioResourceManager&,OwnedAudioStreamingServices&,OwnedAudioStreamQueue&,
 OwnedAudioSampleBackend&,OwnedAudioSampleSource&,OwnedAudioSampleTransfer&,std::string&,OwnedAudioDiscQueue* current_disc=nullptr);
bool deliver_stream_sample_completion(const AudioTransferCompletionProfile&,std::uint64_t sequence,
 OwnedAudioResourceManager&,OwnedAudioStreamingServices&,OwnedAudioStreamQueue&,OwnedAudioSampleBackend&,
 OwnedAudioTransferServices&,AudioTransferCompletionResult&,std::string&,OwnedAudioDiscQueue* current_disc=nullptr);

}
