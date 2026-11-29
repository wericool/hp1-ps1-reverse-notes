#pragma once
#include "audio_engine_bootstrap.h"
#include "audio_voice_readback.h"
namespace hp1native {
class AudioServiceRecordsProfile {
    FrontEndHeapProfile heap_;
    AudioPitchConversionProfile pitch_;
    bool ready_=false;
    friend struct AudioServiceRecordsAccess;
    friend bool prepare_audio_service_records(const std::filesystem::path&,AudioServiceRecordsProfile&,std::string&);
};
struct AudioServiceRecordsInput {
    bool current_engine_binding_observed=false,config24_observed=false;
    bool keyoff608A8_return_observed=false,wait5B5F8_return_observed=false;
    bool stable_engine_storage_observed=false;
    std::uint64_t generation=0,heap_generation=0,sequence=0;
    AudioEngineRegion engine;
    std::array<AudioVoiceReadObservations,24> voice_reads{};
};
struct AudioServiceRecordsSnapshot {
    bool known=false,execution_stopped=false;
    std::uint64_t generation=0,heap_generation=0,last_sequence=0;
    std::uint32_t next_source_address=0,completed_records=0;
    AudioEngineRegion engine,records;
    AudioPitchConversionResult stopped_conversion;
};
class OwnedAudioServiceRecords {
    AudioServiceRecordsSnapshot state_;
    friend struct AudioServiceRecordsAccess;
public:const AudioServiceRecordsSnapshot& snapshot()const noexcept{return state_;}
};
bool prepare_audio_service_records(const std::filesystem::path&,AudioServiceRecordsProfile&,std::string&);
// Actual47ACC..47B60 plus24 complete60D28/4774C calls. Stops BEFORE47B64.
// Current engine/config/platform/ordered voice observations are explicit inputs.
// Private copied stable engine storage is a capture contract, not real shared
// engine/loader ownership. Unknown required inputs atomically refuse. Actual
// conversion BREAK commits earlier writes/allocation and stops the continuation.
// Six unwritten bytes per returned84-byte record remain unknown. No MMIO/MIPS
// execution, platform no-op, original heap clearing or whole service readiness.
bool execute_audio_service_records(const AudioServiceRecordsProfile&,const AudioServiceRecordsInput&,
    OwnedFrontEndHeap&,OwnedAudioServiceRecords&,std::string&);
}
