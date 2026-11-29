#pragma once
#include "audio_manager_child_return.h"
namespace hp1native {
class AudioKind1ColdDispatchProfile {
    bool ready_=false;
    friend struct AudioResourceManagerAccess;
    friend bool prepare_audio_kind1_cold_dispatch(const std::filesystem::path&,AudioKind1ColdDispatchProfile&,std::string&);
};
struct AudioKind1ColdDispatchReceipt {
    bool known=false,callback_returned=false,native_limit_reached=false;
    unsigned handlers_executed=0,commands_popped=0;
    std::uint32_t capacity=0,callback_delay=0,counter=0,counter_delta=0,next_source_address=0;
    std::uint64_t last_sequence=0;
};
bool prepare_audio_kind1_cold_dispatch(const std::filesystem::path&,AudioKind1ColdDispatchProfile&,std::string&);
// Actual current second/third kind1 managers, empty active logical list only.
// Cached0 ->49F70/current auxC counter ->4A308 pop; no active stream update.
bool dispatch_cold_audio_kind1_manager(const AudioKind1ColdDispatchProfile&,std::uint64_t,
    const OwnedAudioServiceTail&,OwnedAudioResourceManager&,AudioKind1ColdDispatchReceipt&,std::string&);
bool bind_cold_audio_kind1_auxiliary(const OwnedAudioKind1Prefix&,OwnedAudioResourceManager&,std::string&);
bool reconcile_cold_audio_kind1_prefix(const OwnedAudioResourceManager&,const OwnedAudioServiceTail&,OwnedAudioKind1Prefix&,std::string&);
}
