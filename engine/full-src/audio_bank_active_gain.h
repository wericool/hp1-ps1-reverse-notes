#pragma once
#include "audio_bank_physical.h"
#include "audio_bank_load_prefix.h"
namespace hp1native {
class AudioBankActiveGainProfile {
    bool ready_=false;
    friend struct AudioResourceManagerAccess;
    friend bool prepare_audio_bank_active_gain(const std::filesystem::path&,AudioBankActiveGainProfile&,std::string&);
};
struct AudioBankActiveGainReceipt {
    bool known=false,mode_known=false,equivalent_mode_outputs=false;
    bool gain_returned=false,handler_returned=false,bank_keyon_requested=false;
    std::uint16_t left=0,right=0;
    std::uint32_t physical_coordinate=0,next_source_address=0;
};
bool prepare_audio_bank_active_gain(const std::filesystem::path&,AudioBankActiveGainProfile&,std::string&);
bool apply_first_audio_bank_active_gain(const AudioBankActiveGainProfile&,std::uint64_t,
    const AudioBankPhysicalReceipt&,const OwnedAudioBankLoadPrefix&,OwnedAudioResourceManager&,
    const OwnedAudioBankGroup&,OwnedAudioServiceTail&,OwnedAudioStreamingServices&,
    OwnedAudioKind1Voice&,OwnedAudioKind1Prefix&,OwnedAudioKind1IRQ&,AudioBankActiveGainReceipt&,std::string&,const class OwnedAudioMenuBank* menu=nullptr);
}
