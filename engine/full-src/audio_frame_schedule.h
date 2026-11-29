#pragma once
#include "audio_frame_prefix.h"
#include "audio_stream_dispatch.h"
namespace hp1native {
struct AudioFrameTickSnapshot {
    bool known=false;
    std::uint64_t tail_generation=0,last_sequence=0;
    std::uint32_t old_tick=0,tick=0,raw_step=0,manager_head=0,next_source_address=0;
    AudioEngineRegion engine_before,engine_after;
    std::vector<AudioResourceManagerWrite> writes;
};
class OwnedAudioFrameTick {
    AudioFrameTickSnapshot state_;
    friend struct AudioResourceManagerAccess;
public:const AudioFrameTickSnapshot& snapshot()const noexcept{return state_;}
};
// Same source4A334 prelude as execute_audio_frame_prefix. Stops BEFORE46FE8;
// no frame/callback/IRQ completion or runtime publication is implied.
bool plan_audio_frame_tick(const AudioFramePrefixProfile&,std::uint64_t,
    const OwnedAudioServiceTail&,OwnedAudioFrameTick&,std::string&);
struct AudioManagerScheduleSnapshot {
    bool known=false,eligible=false,resumed=false,callback_due_again=false;
    std::uint64_t manager_generation=0,entry_manager_sequence=0,last_sequence=0;
    std::uint32_t manager=0,tick=0,old_due=0,next_due=0,returned_delay=0,next_source_address=0;
};
class OwnedAudioManagerSchedule {
    AudioManagerScheduleSnapshot state_;
    friend struct AudioResourceManagerAccess;
public:const AudioManagerScheduleSnapshot& snapshot()const noexcept{return state_;}
};
// Original unsigned4A3EC gate, using only the current source A8/M54 words.
// This does not advance A8 or choose a manager ahead of the outer list traversal.
bool capture_audio_manager_schedule(const AudioFramePrefixProfile&,std::uint64_t,
    const OwnedAudioResourceManager&,OwnedAudioManagerSchedule&,std::string&);
// Genuine eligible4A410 call -> returned4A2B4 -> source4A418/4A424.
// Reads M54 AFTER the callback; zero-delay native yields cannot mint a return.
bool resume_audio_manager_schedule_after_stream(const AudioFramePrefixProfile&,std::uint64_t,
    const OwnedAudioStreamDispatch&,OwnedAudioResourceManager&,OwnedAudioManagerSchedule&,std::string&);
// Kind0 sibling: execute the EXISTING native callback internally, then consume
// its actual returned delay. No externally supplied/fabricated return value.
bool dispatch_scheduled_audio_bank(const AudioFramePrefixProfile&,std::uint64_t,
    const OwnedAudioBankGroup&,AudioEngineRegion& current_physical_pool,
    OwnedAudioResourceManager&,OwnedAudioManagerSchedule&,AudioManagerDispatchReceipt&,std::string&,const AudioEngineRegion* bank_descriptors=nullptr,OwnedProcessFrameBudget* current_process=nullptr);
bool resume_scheduled_audio_bank_child(const AudioFramePrefixProfile&,std::uint64_t,
    const AudioBankChannelLaunchReceipt&,const OwnedAudioBankGroup&,AudioEngineRegion& current_physical_pool,
    OwnedAudioResourceManager&,OwnedAudioManagerSchedule&,AudioManagerDispatchReceipt&,std::string&,const AudioEngineRegion* bank_descriptors=nullptr,OwnedProcessFrameBudget* current_process=nullptr);
}
