#pragma once
#include "audio_bank_group.h"
#include "audio_manager_queue.h"
#include "audio_bank_load_prefix.h"
namespace hp1native {
class AudioDiscReadProfile {
 bool ready_=false;
 friend bool prepare_audio_disc_read(const std::filesystem::path&,AudioDiscReadProfile&,std::string&);
public:bool ready()const noexcept{return ready_;}
};
struct AudioDiscQueueSnapshot {
 bool known=false,returned=false,pending_start=false;
 std::uint64_t generation=0,bootstrap_generation=0,tail_generation=0,last_sequence=0,call_sequence=0,active_start_sequence=0;
 std::uint32_t return_value=0,pending_node=0,next_source_address=0;
 std::uint32_t service=0,offset=0,buffer_offset=0,length=0;
 AudioEngineRegion engine,ring;
 std::vector<AudioResourceManagerWrite> writes;
};
class OwnedAudioDiscQueue {
 AudioDiscQueueSnapshot state_;
 friend struct AudioResourceManagerAccess;
 friend class NativeAudioStartupContext;
public:const AudioDiscQueueSnapshot& snapshot()const noexcept{return state_;}
};
bool prepare_audio_disc_read(const std::filesystem::path&,AudioDiscReadProfile&,std::string&);
// First binding of the ORIGINAL constructor disc ring, not tail.ring (sample DMA).
// Refuses reseeding a used ring or replacing a live opaque owner.
bool bind_audio_disc_queue(const AudioDiscReadProfile&,std::uint64_t generation,std::uint64_t sequence,
 const OwnedAudioEngineBootstrap&,const OwnedAudioServiceTail&,OwnedAudioDiscQueue&,std::string&);
// Original47694. Busy/inactive/deferred source returns are raw0. Empty queue
// enters actual47358 and stays pending; no SDK read/data/event is synthesized.
bool enqueue_audio_disc_read(const AudioDiscReadProfile&,std::uint64_t sequence,
 const OwnedAudioStreamingServices&,std::uint32_t service,std::uint32_t offset,std::uint32_t buffer_offset,
 std::uint32_t length,OwnedAudioDiscQueue&,std::string&);
// A retained decoded WAD image is a native platform boundary, not an SDK/CD acknowledgement.
struct AudioDiscFileSnapshot {
 bool known=false;std::uint64_t native_owner=0,image_generation=0;
 std::uint32_t slot=0,identity=0;
 std::shared_ptr<const std::vector<std::uint8_t>> image;
};
class OwnedAudioDiscFile {
 AudioDiscFileSnapshot state_;
 friend struct AudioResourceManagerAccess;
 friend class NativeAudioStartupContext;
public:const AudioDiscFileSnapshot& snapshot()const noexcept{return state_;}
};
struct NativeAudioDiscReadSnapshot {
 bool known=false,active=false,source_rejected=false,native_file_policy=false;
 std::shared_ptr<const std::vector<std::uint8_t>> image;
 AudioEngineRegion engine_before,engine_after;std::uint64_t manager_bridge_sequence=0;
 std::uint64_t queue_generation=0,call_sequence=0,last_sequence=0,native_owner=0,image_generation=0,active_start_sequence=0;
 std::uint32_t node=0,service=0,slot=0,identity=0,sectors_copied=0,next_source_address=0;
};
class OwnedNativeAudioDiscRead {
 NativeAudioDiscReadSnapshot state_;
 friend struct AudioResourceManagerAccess;
public:const NativeAudioDiscReadSnapshot& snapshot()const noexcept{return state_;}
};
// Source47358 slot/identity guard and normal-file branch effects; the existing
// Windows retained-file policy replaces physical CD SDK calls explicitly.
// Real source range/buffer/image identity required. No original CD timing claim.
bool begin_native_audio_disc_read(const AudioDiscReadProfile&,std::uint64_t sequence,
 const OwnedAudioDiscFile&,OwnedAudioStreamingServices&,OwnedAudioDiscQueue&,
 OwnedNativeAudioDiscRead&,std::string&);
// One actual2048-byte owned WAD sector -> source4744C matching-position event.
// Preserves source marker rewrites/identity cancellation/46CA0 queue scan.
// Mismatch/retry CD hardware branches are outside the native file adapter domain.
bool consume_native_audio_disc_sector(const AudioDiscReadProfile&,std::uint64_t sequence,
 const OwnedAudioDiscFile&,OwnedAudioStreamingServices&,OwnedAudioDiscQueue&,
 OwnedNativeAudioDiscRead&,std::string&);
// Apply ONLY an actual native-file source span's engine receipt to its manager alias.
bool reconcile_manager_after_native_disc_read(std::uint64_t sequence,const OwnedAudioDiscQueue&,
 OwnedNativeAudioDiscRead&,OwnedAudioResourceManager&,OwnedAudioStreamingServices&,std::string&,OwnedAudioStreamQueue* current_sample=nullptr);
struct AudioDiscTickSnapshot {
 bool known=false,returned=false,native_file_policy=false,pause_requested=false;
 std::uint64_t queue_generation=0,tail_generation=0,last_sequence=0,manager_bridge_sequence=0;
 std::uint32_t control=0,attempts=0,rejected_heads=0,status_polls=0;
 AudioEngineRegion engine_before,engine_after;
};
class OwnedAudioDiscTick {
 AudioDiscTickSnapshot state_;
 friend struct AudioResourceManagerAccess;
public:const AudioDiscTickSnapshot& snapshot()const noexcept{return state_;}
};
// Whole46FE8 under the explicit retained-native-file SDK policy: status flags0
// because no physical drive/seek is used. Calls real47358 adapter for each head.
// Latest47694 caller metadata is preserved; this tick has its own opaque receipt.
bool tick_native_audio_disc_queue(const AudioDiscReadProfile&,std::uint64_t sequence,
 const std::vector<OwnedAudioDiscFile>&,OwnedAudioStreamingServices&,OwnedAudioDiscQueue&,
 OwnedNativeAudioDiscRead&,OwnedAudioDiscTick&,std::string&);
bool reconcile_manager_after_native_disc_tick(std::uint64_t sequence,const OwnedAudioDiscQueue&,
 OwnedAudioDiscTick&,OwnedAudioResourceManager&,OwnedAudioStreamingServices&,std::string&,
 OwnedAudioStreamQueue* current_sample=nullptr);
enum class AudioStreamReadPhase {Entry,Chunk,AwaitDisc,Complete};
struct AudioStreamReadSnapshot {
 bool known=false;
 AudioStreamReadPhase phase=AudioStreamReadPhase::Entry;
 std::uint64_t last_sequence=0,manager_generation=0,services_generation=0,queue_generation=0,disc_call_sequence=0;
 std::uint32_t manager=0,member=0,service=0,remaining=0,amount=0,calls=0;
 AudioEngineRegion engine_before,engine_after;
 std::uint64_t bridge_sequence=0;
};
class OwnedAudioStreamRead {
 AudioStreamReadSnapshot state_;
 friend struct AudioResourceManagerAccess;
public:const AudioStreamReadSnapshot& snapshot()const noexcept{return state_;}
};
struct AudioStreamReadReceipt {
 bool known=false,complete=false,call_submitted=false,call_returned=false,pending_start=false;
 std::uint32_t source_pc=0,raw_return=0;
};
bool begin_audio_stream_read(const AudioDiscReadProfile&,std::uint64_t sequence,
 const OwnedAudioResourceManager&,const OwnedAudioStreamingServices&,const OwnedAudioDiscQueue&,
 OwnedAudioStreamRead&,std::string&);
// Complete497D4 algorithm, at most ONE actual47694 call per step. Pending47358
// prevents caller post-call cursor writes until the real child returns.
bool step_audio_stream_read(const AudioDiscReadProfile&,const AudioResourceManagerProfile&,std::uint64_t sequence,
 const OwnedAudioBankLoadPrefix&,OwnedAudioResourceManager&,OwnedAudioStreamingServices&,
 OwnedAudioDiscQueue&,OwnedAudioStreamRead&,AudioStreamReadReceipt&,std::string&);
// Genuine completed whole497D4 before/after span -> same live sample/disc
// engine aliases. No ring renewal, fake return or caller-supplied raw value.
bool reconcile_stream_read_engines(std::uint64_t sequence,const OwnedAudioResourceManager&,const OwnedAudioStreamingServices&,
 OwnedAudioDiscQueue&,OwnedAudioStreamQueue&,OwnedAudioStreamRead&,std::string&);
}
