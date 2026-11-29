#pragma once
#include "audio_bank_channel_launch.h"
namespace hp1native {
struct AudioManagerChildReturnReceipt {
    bool known=false,callback_returned=false,zero_delay_pending=false;
    std::uint32_t callback_delay=0,next_source_address=0,cached_opcode=0;
};
// Resume actual4974C POP, not cached command4 dispatch. Zero returns remain
// pending at4971C; no manufactured positive delay or handler execution.
bool resume_first_audio_manager_after_child(const AudioManagerDispatchProfile&,const AudioResourceManagerProfile&,
    std::uint64_t,const AudioBankChannelLaunchReceipt&,const OwnedAudioBankGroup&,
    OwnedAudioResourceManager&,AudioManagerChildReturnReceipt&,std::string&);
}
