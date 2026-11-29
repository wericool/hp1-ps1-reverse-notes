#pragma once
#include "audio_resource_manager.h"
#include <array>
namespace hp1native {
struct NativeAudioCommandCapture {std::array<std::uint8_t,16> bytes{},known{};};
struct AudioManagerQueueReceipt {
    bool known=false,queued=false,found=false;
    std::uint64_t sequence=0;
    std::uint32_t node=0,relative_delay=0,source_return_instruction=0;
    NativeAudioCommandCapture command;
};
// Embedded first-manager512-node478E4/47860 transport. Partial payload bytes
// are carried without claiming unknown preimages zero. Input capture is a
// native adapter input, not a game/caller writer or handler/key-on receipt.
bool enqueue_audio_manager_command(const AudioResourceManagerProfile&,std::uint64_t sequence,
    const NativeAudioCommandCapture&,std::uint32_t delay,OwnedAudioResourceManager&,AudioManagerQueueReceipt&,std::string&);
bool pop_audio_manager_command(const AudioResourceManagerProfile&,std::uint64_t sequence,
    OwnedAudioResourceManager&,AudioManagerQueueReceipt&,std::string&);
struct AudioSoundRequestCapture {std::array<std::uint8_t,44> bytes{},known{};};
struct AudioSoundParameterReceipt {unsigned attempted=0,queued=0,dropped=0;std::array<AudioManagerQueueReceipt,3> commands{};};
struct NativeSoundDescriptorSelection;
// Source4BD44..4BE68; parameter commands only, not source request/apply/start return.
bool enqueue_audio_sound_parameters(const AudioResourceManagerProfile&,std::uint64_t sequence,std::uint32_t member,
    const NativeSoundDescriptorSelection&,const AudioSoundRequestCapture&,OwnedAudioResourceManager&,
    AudioSoundParameterReceipt&,std::string&);
// Source4BE68..4BEC0, AFTER admitted parameter production. Distance changes
// retain the reservation and queue command12 for source physical detach/restart.
bool enqueue_audio_sound_distance_transition(const AudioResourceManagerProfile&,std::uint64_t sequence,
    std::uint32_t member,const AudioSoundRequestCapture&,OwnedAudioResourceManager&,
    AudioManagerQueueReceipt&,std::string&);

struct AudioSoundStartReceipt {std::uint32_t member_return=0;std::uint16_t opcode=0;AudioManagerQueueReceipt queue;};
// Source4BF7C..4C03C AFTER admitted4BB2C success/binding; not full request wrapper.
bool apply_audio_sound_start(const AudioResourceManagerProfile&,std::uint64_t sequence,const OwnedAudioBankGroup&,
    std::uint32_t member,const AudioSoundRequestCapture&,OwnedAudioResourceManager&,AudioSoundStartReceipt&,std::string&);

struct AudioSoundAdmissionReceipt {bool known=false,admitted=false,closed=false;std::uint32_t service=0;};
// Source4BCD4..4BD44, preserves source close effects and descriptor44.
bool admit_audio_sound_parameters(const AudioResourceManagerProfile&,std::uint64_t sequence,std::uint32_t member,
    const AudioSoundRequestCapture&,OwnedAudioResourceManager&,OwnedAudioStreamingServices&,
    AudioSoundAdmissionReceipt&,std::string&);

struct AudioSoundEarlyReceipt {bool known=false,source_failed=false,needs_bind=false;std::uint32_t descriptor=0,offset=0;};
// Source4BBA0..4BCB4 after actual member/header/sample resolution.
bool prepare_audio_sound_early(const AudioResourceManagerProfile&,std::uint64_t sequence,std::uint32_t member,
    const AudioSoundRequestCapture&,const NativeSoundDescriptorSelection&,OwnedAudioResourceManager&,AudioSoundEarlyReceipt&,std::string&);

}
