#pragma once
#include "audio_manager_dispatch.h"
#include "audio_kind1_irq.h"
namespace hp1native {
class AudioBankPhysicalProfile {
    bool ready_=false;
    friend struct AudioResourceManagerAccess;
    friend bool prepare_audio_bank_physical(const std::filesystem::path&,AudioBankPhysicalProfile&,std::string&);
};
struct AudioBankPhysicalReceipt {
    bool known=false,acquired=false,handler_returned=false,bank_keyon_requested=false;
    bool priority_known=false;
    std::uint32_t allocator_return_value=0,physical_coordinate=0,physical_index=0,physical_mask=0;
    std::uint32_t logical_coordinate=0,next_source_address=0,next_channel_index=0;
};
bool prepare_audio_bank_physical(const std::filesystem::path&,AudioBankPhysicalProfile&,std::string&);
// Original command2 first singleton acquire47F28. Source unknown priority is
// carried opaquely on its pass-through SB, never guessed-zero. Stops before
// active gain488C4 (or before retry485B8 on actual empty pool). No bank key-on.
bool prepare_first_audio_bank_physical(const AudioBankPhysicalProfile&,std::uint64_t sequence,
    OwnedAudioResourceManager&,const OwnedAudioBankGroup&,OwnedAudioServiceTail&,OwnedAudioStreamingServices&,
    OwnedAudioKind1Voice&,OwnedAudioKind1Prefix&,OwnedAudioKind1IRQ&,AudioBankPhysicalReceipt&,std::string&);
}
