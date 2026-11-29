#pragma once
#include "audio_pitch_conversion.h"
namespace hp1native {
struct AudioVoiceAttributeBytes {
    std::array<std::uint8_t,64> bytes{},known{};
};
struct AudioVoiceReadObservations {
    // Source read order: L/R volume,current L/R,pitch,cache before conversion,
    // cache after conversion,envelope,start,loop,ADSR1,ADSR2.
    std::array<std::uint16_t,12> values{};
    std::array<std::uint8_t,12> known{};
    bool ordered_reads_observed=false,shift_known=false;
    unsigned voice=0;
    std::uint32_t address_shift=0;
    AudioPitchConversionInput conversion;
};
struct AudioVoiceReadbackResult {
    AudioVoiceAttributeBytes attributes;
    AudioPitchConversionResult conversion;
    bool returned=false,division_break=false;
    std::uint32_t value=0;
    unsigned voice=0;
};
// Complete60D28 getter through source return or conversion BREAK. Typed ordered
// read observations, no MMIO/interpreter or default register/cache/heap data.
// No low24voice bit returnsFFFFFFFF with no attribute writes/platform reads.
// BREAK retains actual pre-conversion writes but never claims getter return.
// Unknown required input is modern atomic refusal; unused mask/heap bytes stay
// untouched. Does not establish current backend/heap/global/main ownership.
bool read_audio_voice_attributes(const AudioPitchConversionProfile&,const AudioVoiceAttributeBytes&,
    const AudioVoiceReadObservations&,AudioVoiceReadbackResult&,std::string&);
}
