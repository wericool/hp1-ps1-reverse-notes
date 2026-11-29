#pragma once
#include "audio_bank_active_gain.h"
namespace hp1native {
class AudioBankActiveRateProfile {
    bool ready_=false;
    friend struct AudioResourceManagerAccess;
    friend bool prepare_audio_bank_active_rate(const std::filesystem::path&,AudioBankActiveRateProfile&,std::string&);
};
struct AudioBankActiveRateReceipt {
    bool known=false,rate_returned=false,physical_rate_applied=false;
    bool handler_returned=false,bank_keyon_requested=false;
    std::uint32_t frequency=0,physical_frequency=0,physical_coordinate=0,next_source_address=0;
    std::uint16_t pitch=0;
};
bool prepare_audio_bank_active_rate(const std::filesystem::path&,AudioBankActiveRateProfile&,std::string&);
bool apply_first_audio_bank_active_rate(const AudioBankActiveRateProfile&,std::uint64_t,
    const AudioBankPhysicalReceipt&,const AudioBankActiveGainReceipt&,OwnedAudioResourceManager&,
    const OwnedAudioBankGroup&,OwnedAudioServiceTail&,OwnedAudioStreamingServices&,
    OwnedAudioKind1Voice&,OwnedAudioKind1Prefix&,OwnedAudioKind1IRQ&,AudioBankActiveRateReceipt&,std::string&);
}
