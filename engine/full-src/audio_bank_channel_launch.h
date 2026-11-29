#pragma once
#include "audio_bank_active_rate.h"
namespace hp1native {
class AudioBankChannelLaunchProfile {
    bool ready_=false;
    friend struct AudioResourceManagerAccess;
    friend bool prepare_audio_bank_channel_launch(const std::filesystem::path&,AudioBankChannelLaunchProfile&,std::string&);
};
struct AudioBankChannelLaunchReceipt {
    bool known=false,handler_returned=false,source_keyon_requested=false,native_voice_started=false;
    bool completion_attempted=false,completion_queued=false,completion_dropped=false;
    bool allocation_failed=false,allocation_retry_attempted=false,allocation_retry_queued=false,allocation_cleanup=false;
    std::uint32_t failed_logical_coordinate=0,allocation_retry_count=0,allocation_removed_commands=0;
    std::uint32_t physical_coordinate=0,start=0,loop=0,completion_delay=0,next_source_address=0;
    std::uint16_t adsr1=0,adsr2=0;
};
// Original485B8..485E0 retry or fifth-attempt48450 inactive cleanup.
// Continues a real failed47F28 receipt; no KEYON/voice allocation is invented.
bool finish_failed_audio_bank_start(const AudioManagerDispatchProfile&,const AudioResourceManagerProfile&,std::uint64_t,
    const AudioBankPhysicalReceipt&,OwnedAudioResourceManager&,AudioBankChannelLaunchReceipt&,std::string&);
bool prepare_audio_bank_channel_launch(const std::filesystem::path&,AudioBankChannelLaunchProfile&,std::string&);
bool launch_first_audio_bank_channel(const AudioBankChannelLaunchProfile&,const AudioResourceManagerProfile&,std::uint64_t,
    const AudioBankPhysicalReceipt&,const AudioBankActiveRateReceipt&,const OwnedAudioBankLoadPrefix&,OwnedAudioResourceManager&,
    const OwnedAudioBankGroup&,OwnedAudioServiceTail&,OwnedAudioStreamingServices&,
    OwnedAudioKind1Voice&,OwnedAudioKind1Prefix&,OwnedAudioKind1IRQ&,AudioBankChannelLaunchReceipt&,std::string&,const class OwnedAudioMenuBank* menu=nullptr);
}
