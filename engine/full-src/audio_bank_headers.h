#pragma once
#include "audio_engine_bootstrap.h"
namespace hp1native {
class AudioBankHeadersProfile {
    FrontEndHeapProfile heap_;
    bool ready_=false;
    friend struct AudioBankHeadersAccess;
    friend struct AudioBankLoadPrefixAccess;
    friend bool prepare_audio_bank_headers(const std::filesystem::path&,AudioBankHeadersProfile&,std::string&);
};
struct AudioBankHeadersCall {
    bool actual4C588_entry_observed=false,caller4C580_return_observed=false;
    bool exclusive_current_heap_and_table_observed=false;
    std::uint64_t generation=0,heap_generation=0,sequence=0;
};
struct AudioBankHeadersSnapshot {
    bool known=false;
    std::uint64_t generation=0,heap_generation=0,last_sequence=0;
    std::uint32_t next_source_address=0;
    AudioEngineRegion table;
    std::array<AudioEngineRegion,5> headers;
};
class OwnedAudioBankHeaders {
    friend class NativeAudioStartupContext;
    AudioBankHeadersSnapshot state_;
    friend struct AudioBankHeadersAccess;
    friend struct AudioBankLoadPrefixAccess;
public:const AudioBankHeadersSnapshot& snapshot()const noexcept{return state_;}
};
bool prepare_audio_bank_headers(const std::filesystem::path&,AudioBankHeadersProfile&,std::string&);
// Actual4C588..4C5BC: five107D4(16), pointer stores78884..78894,
// actual native16-byte memset corresponding to BIOS5FBC8/A0:2B.
// Entry after4C580 return is explicitly observed, not inferred from a tail
// receipt. No4AD0C resource constructor, loader read/upload or voice claim.
// Private storage/RAM bounds/atomic refusal are modern ownership policy.
bool execute_audio_bank_headers(const AudioBankHeadersProfile&,const AudioBankHeadersCall&,
    OwnedFrontEndHeap&,OwnedAudioBankHeaders&,std::string&);
}
