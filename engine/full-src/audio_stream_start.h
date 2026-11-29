#pragma once
#include "audio_bank_load_prefix.h"
#include "native-scene-sound-stop.h"
namespace hp1native {
class AudioStreamStartProfile {
 bool ready_=false;
 friend bool prepare_audio_stream_start(const std::filesystem::path&,AudioStreamStartProfile&,std::string&);
public: bool ready()const noexcept{return ready_;}
};
struct AudioStreamStartSnapshot {
 bool known=false,returned=false,awaiting_read_scheduler=false,engine_reconciled=false,allocation_failed=false;
 AudioKind1StreamCompletionReceipt allocation_cleanup;
 std::uint64_t disc_queue_generation=0,bridge_sequence=0;
 AudioEngineRegion engine_before,engine_after,engine_before_parent;
 std::uint64_t last_sequence=0,manager_generation=0,services_generation=0;
 std::uint32_t member=0,service=0,header=0,acquired_channels=0,next_source_address=0;
};
class OwnedAudioStreamStart {
 AudioStreamStartSnapshot state_;
 friend struct AudioResourceManagerAccess;
public:const AudioStreamStartSnapshot& snapshot()const noexcept{return state_;}
};
bool prepare_audio_stream_start(const std::filesystem::path&,AudioStreamStartProfile&,std::string&);
// Actual cached command2/4995C entry through the real497D4 child CALL boundary.
// Executes47F28 for every lane using the CURRENT physical pool, then source
// initialization stores. Does not execute/forge read scheduler497D4 return.
// Already-state2 follows the source early return. Allocation failure requires
// qualified cleanup profiles and returns through the original49778 branch.
class AudioManagerDispatchProfile;
bool begin_audio_stream_start(const AudioStreamStartProfile&,std::uint64_t sequence,
 OwnedAudioResourceManager&,OwnedAudioStreamingServices&,AudioEngineRegion& current_physical_pool,
 const OwnedAudioBankLoadPrefix&,OwnedAudioStreamStart&,std::string&,
 const AudioManagerDispatchProfile* cleanup_source=nullptr,const AudioResourceManagerProfile* cleanup_profile=nullptr);
class OwnedAudioDiscQueue;class OwnedAudioStreamQueue;
// Reconcile ONLY the opaque source span's exact engine before/after image.
// Preserves disc ring/pending SDK metadata; one bridge per actual source span.
bool reconcile_disc_engine_after_stream_start(std::uint64_t sequence,
 const OwnedAudioResourceManager&,const OwnedAudioStreamingServices&,
 OwnedAudioDiscQueue&,OwnedAudioStreamStart&,std::string&,OwnedAudioStreamQueue* current_sample=nullptr);
class OwnedAudioStreamRead;
// Genuine completed497D4 child -> full4995C tail, actual488C4/48820 and
// per-lane register caches, then original command4 enqueue. No key-on/3A2.
bool resume_audio_stream_start(const AudioStreamStartProfile&,const AudioResourceManagerProfile&,
 std::uint64_t sequence,const OwnedAudioStreamRead&,OwnedAudioResourceManager&,
 OwnedAudioStreamingServices&,AudioEngineRegion& current_physical_pool,OwnedAudioStreamStart&,
 std::string&);

class AudioStreamRefillProfile;
class OwnedAudioStreamRefill;
class OwnedAudioStreamQueue;
struct AudioStreamActivationSnapshot {
 bool known=false,returned=false,activated=false,engine_reconciled=false;std::uint32_t keyon_calls=0;
 std::uint64_t last_sequence=0,manager_generation=0,services_generation=0,sample_queue_generation=0;
 std::uint32_t manager=0,member=0,service=0;
 AudioEngineRegion engine_before,engine_after,engine_after_refill;
};
class OwnedAudioStreamActivation {
 AudioStreamActivationSnapshot state_;
 friend struct AudioResourceManagerAccess;
public:const AudioStreamActivationSnapshot& snapshot()const noexcept{return state_;}
};
// Whole49D8C parent with the existing opaque49B78 child; no duplicate refill.
bool begin_audio_stream_activation(const AudioStreamStartProfile&,const AudioStreamRefillProfile&,
 std::uint64_t sequence,const OwnedAudioResourceManager&,const OwnedAudioStreamingServices&,
 const OwnedAudioStreamQueue&,OwnedAudioStreamActivation&,OwnedAudioStreamRefill&,std::string&);
bool resume_audio_stream_activation(const AudioStreamStartProfile&,const AudioResourceManagerProfile&,
 std::uint64_t sequence,const OwnedAudioStreamRefill&,const OwnedAudioStreamQueue&,
 OwnedAudioResourceManager&,OwnedAudioStreamingServices&,AudioEngineRegion& current_physical_pool,
 OwnedAudioStreamActivation&,std::string&);

bool reconcile_stream_activation_engines(std::uint64_t sequence,
 const OwnedAudioResourceManager&,const OwnedAudioStreamingServices&,
 OwnedAudioDiscQueue&,OwnedAudioStreamQueue&,OwnedAudioStreamActivation&,std::string&);

}
