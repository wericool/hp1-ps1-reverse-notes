#pragma once
#include "audio_kind1_cold_dispatch.h"
#include "audio_stream_progress.h"
#include "audio_stream_start.h"
#include "native-scene-sound-stop.h"
namespace hp1native {
struct AudioStreamDispatchSnapshot {
    bool known=false,handler_pending=false,callback_returned=false,native_limit_reached=false;
    std::uint64_t manager_generation=0,services_generation=0,last_sequence=0;
    std::uint32_t manager=0,member=0,cached_opcode=0,next_source_address=0,callback_delay=0;
    unsigned handlers_executed=0,commands_popped=0;
    std::vector<AudioKind1StreamCompletionReceipt> completions;
};
class OwnedAudioStreamDispatch {
    AudioStreamDispatchSnapshot state_;
    friend struct AudioResourceManagerAccess;
public:const AudioStreamDispatchSnapshot& snapshot()const noexcept{return state_;}
};
// Source4A2B4: execute real command0 and shared48820/488C4 parameters,
// pop through47860, stop BEFORE another valid handler. A zero-delay pop continues dispatch; it is never a return.
// No game/host clock or externally supplied scheduling budget is used here.
bool begin_audio_stream_dispatch(const AudioKind1ColdDispatchProfile&,const AudioManagerDispatchProfile&,const AudioStreamStartProfile&,const AudioStreamProgressProfile&,
    const AudioResourceManagerProfile&,std::uint64_t,AudioEngineRegion& current_physical_pool,
    OwnedAudioResourceManager&,OwnedAudioStreamingServices&,OwnedAudioStreamDispatch&,std::string&);
// Resume4A308 only after the SAME opaque4995C actually returned. The child's
// cached packet may now be4: the parent must POP before selecting its next handler.
bool resume_audio_stream_dispatch_after_start(const AudioKind1ColdDispatchProfile&,
    const AudioManagerDispatchProfile&,const AudioStreamStartProfile&,const AudioStreamProgressProfile&,const AudioResourceManagerProfile&,std::uint64_t,
    const OwnedAudioStreamStart&,AudioEngineRegion& current_physical_pool,
    OwnedAudioResourceManager&,OwnedAudioStreamingServices&,OwnedAudioStreamDispatch&,std::string&);
bool resume_audio_stream_dispatch_after_read(const AudioKind1ColdDispatchProfile&,
    const AudioManagerDispatchProfile&,const AudioStreamStartProfile&,const AudioStreamProgressProfile&,const AudioResourceManagerProfile&,std::uint64_t,
    const OwnedAudioStreamRead&,AudioEngineRegion& current_physical_pool,
    OwnedAudioResourceManager&,OwnedAudioStreamingServices&,OwnedAudioStreamDispatch&,std::string&);
bool resume_audio_stream_dispatch_after_activation(const AudioKind1ColdDispatchProfile&,
    const AudioManagerDispatchProfile&,const AudioStreamStartProfile&,const AudioStreamProgressProfile&,const AudioResourceManagerProfile&,std::uint64_t,
    const OwnedAudioStreamActivation&,AudioEngineRegion& current_physical_pool,
    OwnedAudioResourceManager&,OwnedAudioStreamingServices&,OwnedAudioStreamDispatch&,std::string&);
}
