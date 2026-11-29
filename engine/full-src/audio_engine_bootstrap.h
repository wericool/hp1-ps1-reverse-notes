#pragma once
#include "front_end_heap.h"
#include <array>
#include <vector>
namespace hp1native {
class AudioEngineBootstrapProfile {
    FrontEndHeapProfile heap_;
    bool ready_=false;
    friend struct AudioEngineBootstrapAccess;
    friend bool prepare_audio_engine_bootstrap(const std::filesystem::path&,AudioEngineBootstrapProfile&,std::string&);
};
struct AudioEngineRegion {std::uint32_t coordinate=0;std::vector<std::uint8_t> bytes,known;};
struct AudioEngineBootstrapSnapshot {
    bool known=false;
    std::uint64_t generation=0,heap_generation=0,last_sequence=0;
    std::uint32_t engine_coordinate=0,next_source_address=0;
    std::uint32_t pending_caller_address=0,pending_delay_address=0,pending_return_address=0;
    std::array<std::uint32_t,3> pending_arguments{};
    AudioEngineRegion engine,ring;
};
class OwnedAudioEngineBootstrap {
    AudioEngineBootstrapSnapshot state_;
    friend struct AudioEngineBootstrapAccess;
public:const AudioEngineBootstrapSnapshot& snapshot() const noexcept{return state_;}
};
struct AudioEngineBootstrapCall {
    bool observed=false,platform_return_observed=false,engine_slot_null_observed=false;
    bool caller_config_producer_observed=false;
    std::uint32_t source_address=0,caller_address=0;
    std::uint64_t generation=0,heap_generation=0,sequence=0;
};
bool prepare_audio_engine_bootstrap(const std::filesystem::path&,AudioEngineBootstrapProfile&,std::string&);
//New-engine path4A5F0..4A6B4, after actual5D118 return and before46B6C.
//Caller4C560..4C584 produces config{24,1,80000000,2}; its preceding4C63C
//and platform5D118 remain explicit external boundaries. Two exact107D4
//allocations from current owned heap, sparse0x160 engine and64x1C ring.
//Unknown bytes stay unknown, including engine+7C/+80. Host RAM/NULL/atomic
//refusal is modern policy; no original allocation-failure branch invented.
//Private copied regions are bounded source state, not complete shared-memory
//allocation lifetime, exclusive backing or whole audio/main readiness.
bool execute_audio_engine_bootstrap(const AudioEngineBootstrapProfile&,const AudioEngineBootstrapCall&,
    OwnedFrontEndHeap&,OwnedAudioEngineBootstrap&,std::string&);
}
