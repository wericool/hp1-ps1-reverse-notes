#pragma once
#include "audio_streaming_services.h"
namespace hp1native {
class AudioResourceManagerProfile {
    FrontEndHeapProfile heap_;
    bool ready_=false;
    friend struct AudioResourceManagerAccess;
    friend bool prepare_audio_resource_manager(const std::filesystem::path&,AudioResourceManagerProfile&,std::string&);
};
struct AudioResourceManagerWrite {
    std::uint32_t source_address=0,coordinate=0,value=0;
    std::uint8_t width=4;
};
struct AudioResourceManagerSnapshot {
    bool known=false,returned=false,source_allocation_failed=false,published=false;
    std::uint64_t generation=0,tail_generation=0,heap_generation=0,last_sequence=0;
    std::uint32_t return_value=0,saved_heap_frontier=0,next_source_address=0;
    std::uint32_t published_coordinate=0,published_value=0;
    AudioEngineRegion manager,commands,logical_records,engine,scratch,auxiliary;
    std::vector<AudioResourceManagerWrite> writes;
};
class OwnedAudioResourceManager {
    friend class NativeAudioStartupContext;
    AudioResourceManagerSnapshot state_;
    friend struct AudioResourceManagerAccess;
public:const AudioResourceManagerSnapshot& snapshot()const noexcept{return state_;}
};
bool prepare_audio_resource_manager(const std::filesystem::path&,AudioResourceManagerProfile&,std::string&);
// Genuine private post-header phase -> shipped first [kind0,128] constructor,
// real 512-node queue / 128 logical records and caller publication78878.
// Shared scratch is an explicit current capture, never inferred zero from GAM.
// Only SH0 and final target SW0 become known without a preceding writer.
// Source coordinates are data; this executes native algorithms, no guest CPU.
// Next phase4C5E0 still requires the real kind1 producer/voice/IRQ initialization.
bool execute_first_audio_resource_manager(const AudioResourceManagerProfile&,std::uint64_t generation,
    std::uint64_t sequence,const AudioEngineRegion& current_scratch,OwnedAudioServiceTail&,
    OwnedFrontEndHeap&,OwnedAudioStreamingServices&,OwnedAudioResourceManager&,std::string&);
class OwnedAudioKind1IRQ;
class OwnedAudioKind1Prefix;
class OwnedAudioKind1Voice;
// Genuine private kind1 initializer return1 -> outer4AEA0 constructor finish,
// handler4A2B4, prepend, real initial enqueue/pop and caller7887C publication.
// Shared scratch comes from the actual earlier first-manager producer; no
// private-path operation in between writes it. Stops4C5FC before thirdmanager.
bool finish_second_audio_resource_manager(const AudioResourceManagerProfile&,std::uint64_t generation,
    std::uint64_t sequence,const OwnedAudioResourceManager& first,const OwnedFrontEndHeap&,
    OwnedAudioKind1IRQ&,OwnedAudioKind1Prefix&,OwnedAudioKind1Voice&,OwnedAudioServiceTail&,
    OwnedAudioStreamingServices&,OwnedAudioResourceManager& second,std::string&);
// Third shipped[1,16]: actual fresh64-command/16-logical common constructor,
// real40-byte already-initialized kind1 auxiliary branch; no new voice,
// reservation, producer or IRQ registration. Stops4C610 before final buffers.
bool execute_third_audio_resource_manager(const AudioResourceManagerProfile&,std::uint64_t generation,
    std::uint64_t sequence,const OwnedAudioResourceManager& first,const OwnedAudioResourceManager& second,
    OwnedFrontEndHeap&,OwnedAudioKind1IRQ&,OwnedAudioKind1Prefix&,OwnedAudioKind1Voice&,
    OwnedAudioServiceTail&,OwnedAudioStreamingServices&,OwnedAudioResourceManager& third,std::string&);
// Final original caller allocations. Buffers remain unknown until actual writers.
struct AudioCallerReturnSnapshot {
    bool known=false,returned=false;
    std::uint64_t generation=0,heap_generation=0,third_generation=0,last_sequence=0;
    std::uint32_t return_value=0,source_return_instruction=0;
    AudioEngineRegion small_buffer,large_buffer,engine,ring;
    std::uint32_t completed_heap_frontier=0;
    std::vector<AudioResourceManagerWrite> writes;
};
class OwnedAudioCallerReturn {
    AudioCallerReturnSnapshot state_;
    friend struct AudioResourceManagerAccess;
public: const AudioCallerReturnSnapshot& snapshot()const noexcept{return state_;}
};
bool finish_audio_resource_caller(const AudioResourceManagerProfile&,std::uint64_t generation,
    std::uint64_t sequence,const OwnedAudioResourceManager& first,const OwnedAudioResourceManager& second,
    const OwnedAudioResourceManager& third,OwnedFrontEndHeap&,OwnedAudioKind1IRQ&,OwnedAudioKind1Prefix&,
    OwnedAudioKind1Voice&,OwnedAudioServiceTail&,OwnedAudioStreamingServices&,OwnedAudioCallerReturn&,std::string&);
}
