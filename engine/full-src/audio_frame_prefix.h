#pragma once
#include "audio_kind1_cold_dispatch.h"
namespace hp1native {
class AudioFramePrefixProfile {
    bool ready_=false;
    friend struct AudioResourceManagerAccess;
    friend bool prepare_audio_frame_prefix(const std::filesystem::path&,AudioFramePrefixProfile&,std::string&);
public:
    AudioResourceManagerProfile manager;
    AudioManagerDispatchProfile dispatch;
    AudioKind1ColdDispatchProfile cold;
    AudioBankPhysicalProfile physical;
    AudioBankActiveGainProfile gain;
    AudioBankActiveRateProfile rate;
    AudioBankChannelLaunchProfile launch;
};
struct AudioFramePrefixReceipt {
    bool known=false,callbacks_completed=false,flush_pending=false,native_yield=false;
    std::uint32_t old_tick=0,tick=0,raw_step=0,next_source_address=0;
    unsigned callbacks=0;
    std::array<unsigned,3> manager_callbacks{}; // actual third,second,first order
    std::uint64_t last_sequence=0;
    std::vector<AudioResourceManagerWrite> writes;
    std::vector<AudioBankCompletionEvent> completion_events;
    AudioBankPhysicalReceipt physical;
    AudioBankActiveGainReceipt gain;
    AudioBankActiveRateReceipt rate;
    AudioBankChannelLaunchReceipt launch;
    AudioManagerChildReturnReceipt parent;
};
bool prepare_audio_frame_prefix(const std::filesystem::path&,AudioFramePrefixProfile&,std::string&);
// Genuine non-null engine and three published managers. Runs actual current
// idle46FE8 branches, due callbacks and sourceM54 additions, then stops BEFORE
//47D78. AC stays raw; this API does not complete a frame or start bank voices.
bool execute_audio_frame_prefix(const AudioFramePrefixProfile&,std::uint64_t,
    const OwnedAudioBankLoadPrefix&,const OwnedAudioBankGroup&,
    OwnedAudioResourceManager& first,OwnedAudioResourceManager& second,OwnedAudioResourceManager& third,
    OwnedAudioServiceTail&,OwnedAudioStreamingServices&,OwnedAudioKind1Voice&,
    OwnedAudioKind1Prefix&,OwnedAudioKind1IRQ&,AudioFramePrefixReceipt&,std::string&);
}
