#pragma once
#include "audio_stream_enqueue.h"
#include <atomic>
#include <memory>
namespace hp1native {
class OwnedAudioStreamingServices;
class AudioSampleTransferProfile {
    bool ready_=false;
    friend struct AudioSampleTransferAccess;
    friend bool prepare_audio_sample_transfer(const std::filesystem::path&,AudioSampleTransferProfile&,std::string&);
};
struct AudioSampleSourceSnapshot {
    bool known=false;
    std::uint64_t generation=0,sequence=0;
    std::uint32_t coordinate=0,last_writer=0;
    std::vector<std::uint8_t> bytes,byte_known;
};
class OwnedAudioSampleSource {
    AudioSampleSourceSnapshot state_;
    std::shared_ptr<std::atomic_bool> borrow_lifetime_;
    friend struct AudioSampleTransferAccess;
    friend struct AudioGeneratedStreamAccess;
    friend struct AudioBankLoadPrefixAccess;
public:const AudioSampleSourceSnapshot& snapshot()const noexcept{return state_;}
    bool currently_valid()const noexcept{return state_.known&&(!borrow_lifetime_||borrow_lifetime_->load(std::memory_order_acquire));}
};
struct AudioInitialPatternCall {
    bool actual4A02C_first_block_observed=false,exclusive_stack_buffer_observed=false;
    std::uint64_t generation=0,sequence=0;
    std::uint32_t stack_buffer_coordinate=0;
};
// This capture selects a typed native, serialized RAM->sample-memory backend.
// Writable controls acknowledge immediately. No original hardware timing,
// timeout, PIO, zero-count DMA or PS1 hardware execution is implied.
struct AudioSampleBackendBinding {
    bool current_tail_observed=false,exclusive_stable_backend_observed=false;
    bool transfer_mode_known=false,alignment_enabled_known=false;
    bool alignment_unit_known=false,alignment_mask_known=false;
    bool transfer_address_known=false,bus_delay_known=false;
    std::uint32_t transfer_mode=0,alignment_enabled=0,alignment_unit=0,alignment_mask=0,bus_delay=0;
    std::uint16_t transfer_address=0;
    std::uint64_t generation=0,tail_generation=0,sequence=0;
};
struct AudioSampleWrite {
    // Exact original store PC, with a typed cache/control destination.
    std::uint32_t pc=0,value=0;
};
struct AudioSampleBackendSnapshot {
    bool known=false,event_pending=false,event_consumed=false,execution_stopped=false;
    std::uint64_t generation=0,last_sequence=0,tail_generation=0;
    AudioTailBackendState controls;
    bool transfer_address_known=false,alignment_unit_known=false,alignment_mask_known=false;
    std::uint16_t transfer_address=0;
    std::uint32_t alignment_enabled=0,alignment_unit=0,alignment_mask=0,bus_delay=0;
    std::uint32_t direction=0,dma_source=0,dma_blocks=0,dma_madr=0,dma_bcr=0,dma_chcr=0;
    bool sdk_pending_known=false;
    std::uint32_t sdk_pending=0;
    std::uint64_t event_identity=0,queue_generation=0,queue_sequence=0;
    std::uint32_t queue_engine=0,queue_ring=0,queue_node=0,sample_target=0,copied_bytes=0;
    std::vector<std::uint8_t> sample_bytes,sample_known;
    std::vector<AudioSampleWrite> writes;
};
class OwnedAudioSampleBackend {
    friend class NativeAudioStartupContext;
    AudioSampleBackendSnapshot state_;
    friend struct AudioSampleTransferAccess;
    friend struct AudioTransferCompletionAccess;
    friend struct AudioKind1IRQAccess;
public:const AudioSampleBackendSnapshot& snapshot()const noexcept{return state_;}
};
struct AudioSampleTransferSnapshot {
    bool known=false,returned=false,execution_stopped=false,bytes_copied=false;
    bool address_return_known=false,size_return_known=false;
    std::uint32_t address_return=0,size_return=0,next_source_address=0;
    std::uint64_t generation=0,sequence=0,queue_generation=0,queue_sequence=0,source_generation=0,event_identity=0;
    std::uint32_t queue_engine=0,queue_node=0,sample_target=0,copied_bytes=0;
};
class OwnedAudioSampleTransfer {
    AudioSampleTransferSnapshot state_;
    friend struct AudioSampleTransferAccess;
public:const AudioSampleTransferSnapshot& snapshot()const noexcept{return state_;}
};
struct AudioSampleTransferCall {
    bool current_queue_and_source_observed=false,exclusive_source_observed=false;
    std::uint64_t generation=0,queue_generation=0,queue_sequence=0;
    std::uint64_t source_generation=0,backend_generation=0,sequence=0;
};
bool prepare_audio_sample_transfer(const std::filesystem::path&,AudioSampleTransferProfile&,std::string&);
// Actual memset64 + four word stores at4A070/078/07C/080. Only first block.
bool produce_audio_initial_pattern(const AudioSampleTransferProfile&,const AudioInitialPatternCall&,OwnedAudioSampleSource&,std::string&);
bool bind_audio_sample_backend(const AudioSampleTransferProfile&,const AudioSampleBackendBinding&,const OwnedAudioServiceTail&,OwnedAudioSampleBackend&,std::string&);
// Complete5FDA8/60AB8 and selected697B4 DMA spine against owned sample bytes.
// Normal receipt stops at its actual caller46ED4/46FCC/46DC8; it does NOT consume queue critical counter or
// dispatch callback. A copied-byte event remains pending until a real consumer.
// Modern unknown/bounds/unsupported-domain refusals publish no state. Original
// DIVU BREAK publishes actual preceding effects and no source return value.
bool transfer_audio_sample(const AudioSampleTransferProfile&,const AudioSampleTransferCall&,
    const OwnedAudioStreamQueue&,const OwnedAudioSampleSource&,OwnedAudioSampleBackend&,OwnedAudioSampleTransfer&,std::string&);
// Read-only owned service-buffer capture. This proves current storage ownership, not a
// completed disc read; unknown bytes remain UNKNOWN and strict transfer still refuses them.
bool capture_audio_stream_sample_source(const AudioSampleTransferProfile&,std::uint64_t generation,std::uint64_t sequence,
    const OwnedAudioStreamingServices&,std::uint32_t service,std::uint32_t source,std::uint32_t rounded_bytes,
    OwnedAudioSampleSource&,std::string&);
//Native storage operation receipt. Unknown source tail has no fabricated value:
//its destination knownness is invalidated and its old byte value is left opaque.
//This is not evidence of original resident padding or PS1 hardware completion.
struct NativeAudioSampleKnownnessReceipt {
    bool known=false,returned=false,unknownness_preserved=false;
    std::uint64_t sequence=0,event_identity=0;
    std::uint32_t sample_target=0,range_bytes=0,known_bytes_copied=0,unknown_bytes=0,required_known_prefix=0;
};
//Same typed transfer/control ordering, with explicit native mask-preserving tail
//policy. All required logical prefix bytes must be known; unknown bytes only
//after it invalidate target knownness. Strict transfer_audio_sample is unchanged.
//Output receipt/backend/transfer unchanged on modern refusal.
bool transfer_audio_sample_preserving_knownness(const AudioSampleTransferProfile&,const AudioSampleTransferCall&,
    const OwnedAudioStreamQueue&,const OwnedAudioSampleSource&,std::uint32_t required_known_prefix,
    OwnedAudioSampleBackend&,OwnedAudioSampleTransfer&,NativeAudioSampleKnownnessReceipt&,std::string&);

}
