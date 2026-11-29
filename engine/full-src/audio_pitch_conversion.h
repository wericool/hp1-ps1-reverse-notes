#pragma once
#include <array>
#include <cstdint>
#include <filesystem>
#include <string>
namespace hp1native {
class AudioPitchConversionProfile {
    bool ready_=false;
    std::array<std::uint16_t,12> semitone_{};
    std::array<std::uint16_t,128> fine_{};
    friend struct AudioPitchConversionAccess;
    friend bool prepare_audio_pitch_conversion(const std::filesystem::path&,AudioPitchConversionProfile&,std::string&);
};
struct AudioPitchConversionInput {
    std::uint32_t base_note=0,fine_note=0,pitch=0;
    bool current_tables_match_shipped_observed=false;
    // Only zero pitch consumes incoming T1/T2 and a denominator outside the
    // proved12-entry positive-pitch domain. These are actual raw preimages.
    bool zero_temporaries_known=false,zero_denominator_known=false;
    std::uint32_t incoming_t1=0,incoming_t2=0;
    std::uint16_t zero_denominator=0;
};
struct AudioPitchConversionResult {
    bool returned=false,division_break=false;
    std::uint32_t value=0,t1=0,t2=0,stop_source_address=0;
    std::uint32_t zero_denominator_coordinate=0;
};
bool prepare_audio_pitch_conversion(const std::filesystem::path&,AudioPitchConversionProfile&,std::string&);
// Complete6A540..6A66C arithmetic, source-qualified shipped tables, raw32carry.
// No interpreter/MMIO/backend synthesis. Zero needs its actual denominator;
// BREAK is execution-stopped, never a fabricated normal/failure note return.
// Unknown input failure leaves output unchanged. This pure kernel establishes
// no current register/cache/table writer history or whole audio/main readiness.
bool convert_audio_pitch(const AudioPitchConversionProfile&,const AudioPitchConversionInput&,
    AudioPitchConversionResult&,std::string&);
}
