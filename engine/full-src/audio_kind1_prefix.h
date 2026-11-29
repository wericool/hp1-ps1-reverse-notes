#pragma once
#include "audio_resource_manager.h"
#include "audio_generated_stream.h"
namespace hp1native {
class AudioKind1PrefixProfile {
    FrontEndHeapProfile heap_;
    AudioAddressArenaProfile arena_;
    AudioStreamEnqueueProfile queue_;
    AudioSampleTransferProfile transfer_;
    AudioTransferCompletionProfile completion_;
    bool ready_=false;
    friend struct AudioKind1PrefixAccess;
    friend bool prepare_audio_kind1_prefix(const std::filesystem::path&,AudioKind1PrefixProfile&,std::string&);
};
struct AudioKind1PrefixSnapshot {
    bool known=false,producer_started=false,producer_completed=false,source_failed=false;
    std::uint64_t generation=0,first_manager_generation=0,tail_generation=0,heap_generation=0,arena_generation=0,last_sequence=0;
    std::uint64_t producer_generation=0,queue_generation=0,backend_generation=0;
    std::uint32_t next_source_address=0,sample_base=0,published_value=0,producer_source_coordinate=0;
    AudioResourceManagerSnapshot storage;
    AudioEngineRegion auxiliary;
};
class OwnedAudioKind1Prefix {
    friend class NativeAudioStartupContext;
    AudioKind1PrefixSnapshot state_;
    std::uint64_t producer_identity_=0;
    friend struct AudioKind1PrefixAccess;
    friend struct AudioKind1VoiceAccess;
    friend struct AudioKind1IRQAccess;
    friend struct AudioResourceManagerAccess;
public:const AudioKind1PrefixSnapshot& snapshot()const noexcept{return state_;}
};
bool prepare_audio_kind1_prefix(const std::filesystem::path&,AudioKind1PrefixProfile&,std::string&);
// Genuine private first manager4C5E0 -> shipped second[1,32] common
// constructor -> real4A148 allocation40 and46B88 reservation800.
// Success stops4A1BC before producer call; no voice/IRQ readiness minted.
// Failure preserves actual partial engine stores and actual caller rewind.
bool execute_audio_kind1_prefix(const AudioKind1PrefixProfile&,std::uint64_t generation,std::uint64_t sequence,
    const OwnedAudioResourceManager&,OwnedAudioServiceTail&,OwnedFrontEndHeap&,OwnedAudioAddressArena&,
    OwnedAudioStreamingServices&,OwnedAudioKind1Prefix&,std::string&);
// Actual private successful reserve -> generator entry, binding fresh current
// queue/backend. SDK transfer control preimages remain explicit captures.
bool begin_audio_kind1_generated_stream(const AudioKind1PrefixProfile&,const AudioGeneratedStreamProfile&,
    const AudioSampleBackendBinding&,std::uint32_t stack_buffer_coordinate,std::uint64_t sequence,
    const OwnedAudioServiceTail&,OwnedAudioKind1Prefix&,OwnedAudioStreamQueue&,OwnedAudioSampleBackend&,
    OwnedAudioTransferServices&,OwnedAudioGeneratedStream&,std::string&);
// Private successful full33-block producer receipt -> current tail/services
// engine+ring+backend reconciliation, stops4A1C8 before physical voice.
bool resume_audio_kind1_after_generated_stream(std::uint64_t sequence,OwnedAudioKind1Prefix&,
    const OwnedAudioGeneratedStream&,const OwnedAudioStreamQueue&,const OwnedAudioSampleBackend&,
    OwnedAudioServiceTail&,OwnedAudioStreamingServices&,std::string&);
}
