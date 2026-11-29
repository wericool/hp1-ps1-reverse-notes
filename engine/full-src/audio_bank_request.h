#pragma once
#include "audio_bank_group.h"
#include "audio_manager_queue.h"
#include <filesystem>
namespace hp1native {
class AudioBankRequestProfile {
    bool ready_=false;
    friend struct AudioResourceManagerAccess;
    friend bool prepare_audio_bank_request(const std::filesystem::path&,AudioBankRequestProfile&,std::string&);
};
// Typed native adaptation of the request fields read by the ordinary first
// single-member request. Does not prove the original actor/ASL producer.
struct NativeAudioBankRequest {
    unsigned bank=0;
    std::int16_t sample_index=0;
    std::uint32_t flags=0x0D,volume=0,pitch_factor=0x1000,frame=0;
    std::int32_t pan_left=0,pan_right=0;
};
struct AudioBankRequestReceipt {
    bool known=false,source_refused=false,native_adapter_input=true;
    std::uint32_t raw_return=0,apply_return=0,source_return_instruction=0x4C03C;
    unsigned attempts=0,enqueued=0,dropped=0;
    std::array<std::uint16_t,5> attempted_opcodes{};
    std::array<AudioManagerQueueReceipt,5> commands{};
};
struct AudioSourceBankRequestReceipt {
    bool known=false,source_refused=false;
    std::uint64_t last_sequence=0;
    std::uint32_t member=0,channel=0xffffffffu;
    std::int32_t raw_return=-1;
    AudioSoundParameterReceipt parameters;
    AudioSoundStartReceipt start;
};
// Original4CD3C/4BEEC for a qualified current kind0 group and selected
// retained descriptor. Enqueues source commands; never starts a host voice.
// D0/DE indexed flags (bind, pan, pitch, volume, offset and range high bit).
// Supports explicit channels and original channelFFFF selection, preserving
// the actual refusal result and any source effects preceding that refusal.
bool execute_audio_source_bank_request(const AudioResourceManagerProfile&,std::uint64_t sequence,
    const NativeSoundDescriptorSelection&,const AudioEngineRegion& retained_bank_metadata,AudioSoundRequestCapture&,const OwnedAudioServiceTail&,
    OwnedAudioStreamingServices&,OwnedAudioResourceManager&,const OwnedAudioBankGroup&,
    AudioSourceBankRequestReceipt&,std::string&);
bool prepare_audio_bank_request(const std::filesystem::path&,AudioBankRequestProfile&,std::string&);
bool execute_first_audio_bank_request(const AudioBankRequestProfile&,const AudioResourceManagerProfile&,std::uint64_t sequence,
    const NativeAudioBankRequest&,const OwnedAudioBankLoadPrefix&,const OwnedAudioBankHeaders&,const OwnedAudioSampleBackend&,
    const OwnedAudioBankUploadEntry&,OwnedAudioServiceTail&,OwnedAudioStreamingServices&,OwnedAudioResourceManager&,OwnedAudioBankGroup&,AudioBankRequestReceipt&,std::string&);
}
