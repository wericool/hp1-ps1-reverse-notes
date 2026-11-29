#pragma once
#include "audio_bank_request.h"
namespace hp1native {
class OwnedProcessFrameBudget;
class AudioManagerDispatchProfile {
    bool ready_=false;
    std::array<std::uint32_t,37> repeat_pitch_{};
    friend struct AudioResourceManagerAccess;
    friend bool prepare_audio_manager_dispatch(const std::filesystem::path&,AudioManagerDispatchProfile&,std::string&);
};
struct AudioBankCompletionEvent {
    std::uint32_t logical=0,physical=0,previous_envelope=0,requested_delay=0;
    unsigned removed_commands=0;
    bool requeued=false,flag_skipped=false,detached=false;
};
struct AudioBankToggleDetach {
    std::uint32_t logical=0,physical=0,source_state=0;
    bool keyoff_queued=false,pending_keyon=false;
};
struct AudioBankToggleReceipt {
    bool known=false,skipped=false,needs_start=false;
    std::vector<AudioBankToggleDetach> detached;
};
struct AudioManagerDispatchReceipt {
    bool known=false,returned=false,handler_pending=false,native_limit_reached=false;
    unsigned handlers_executed=0,commands_popped=0;
    std::vector<AudioBankCompletionEvent> completion_events;
    std::vector<AudioBankToggleDetach> toggle_detached;
    std::uint32_t callback_delay=0,next_handler=0,cached_opcode=0;
};
// Original48EC0 toggle, stopped before its real48538 child when restarting.
bool execute_audio_bank_toggle(const AudioManagerDispatchProfile&,std::uint64_t,
    OwnedAudioResourceManager&,AudioEngineRegion&,AudioBankToggleReceipt&,std::string&);
bool prepare_audio_manager_dispatch(const std::filesystem::path&,AudioManagerDispatchProfile&,std::string&);
// Exact48D28/48DF4 member pause/resume, also shared by both dispatchers.
// Requires the current cached6/7 packet; never invents a request or pops it.
bool execute_audio_member_pause(const AudioManagerDispatchProfile&,std::uint64_t,
    OwnedAudioResourceManager&,AudioEngineRegion& current_physical_pool,
    const AudioEngineRegion* bank_descriptors,std::string&);
struct AudioManagerPauseReceipt {bool known=false,clock_changed=false;unsigned attempted=0,queued=0,dropped=0;std::uint64_t last_sequence=0;};
// Original4AF24/4AFFC: update special clock +engine flag and enqueue6/7 for
// every current busy member; source queue-full drops remain source drops.
bool enqueue_audio_manager_pause(const AudioManagerDispatchProfile&,const AudioResourceManagerProfile&,std::uint64_t,bool paused,
    OwnedAudioResourceManager&,AudioEngineRegion& current_clock_logical,AudioEngineRegion& current_physical_pool,
    AudioManagerPauseReceipt&,std::string&);
struct AudioGroupPauseReceipt {bool known=false;unsigned attempted=0,queued=0,dropped=0;std::uint64_t last_sequence=0;std::array<AudioManagerPauseReceipt,3> managers;};
struct AudioOptionsEntryCall {std::uint32_t source=0,channel=0,value=0,scale=128;};
struct AudioOptionsEntryReceipt {bool known=false;unsigned attempted=0,queued=0,dropped=0;std::uint32_t value=0;std::uint64_t last_sequence=0;};
//Actual4C770->4C458 gain refresh requests, or4C810->4C514 engine mode.
bool enqueue_audio_options_entry(const AudioManagerDispatchProfile&,const AudioResourceManagerProfile&,std::uint64_t,
    const AudioOptionsEntryCall&,std::array<OwnedAudioResourceManager,3>&,AudioEngineRegion& current_shared_scratch,AudioOptionsEntryReceipt&,std::string&);
// Original4C6AC/4C6F8, in published manager order0/1/2. Caller supplies the
// genuine shared command scratch; all aliases close on the last source writer.
bool enqueue_audio_group_pause(const AudioManagerDispatchProfile&,const AudioResourceManagerProfile&,std::uint64_t,bool paused,
    std::array<OwnedAudioResourceManager,3>&,AudioEngineRegion& current_clock_logical,AudioEngineRegion& current_physical_pool,
    AudioEngineRegion& current_shared_scratch,AudioGroupPauseReceipt&,std::string&);
// Resumable native prefix of496F8; cached0/48320, release/completion and9/8 execute.
// Active bank gain requires retained descriptor metadata; missing capability yields.
// Command2 remains at its actual source handler48538, not popped/completed.
// A bounded native yield does not manufacture an original return/delay.
bool dispatch_audio_manager_prefix(const AudioManagerDispatchProfile&,const AudioResourceManagerProfile&,std::uint64_t sequence,
    const OwnedAudioBankGroup&,OwnedAudioResourceManager&,AudioManagerDispatchReceipt&,std::string&,AudioEngineRegion* current_physical_pool=nullptr,const AudioEngineRegion* bank_descriptors=nullptr,OwnedProcessFrameBudget* current_process=nullptr);
}
