#pragma once
#include "audio_resource_manager.h"
namespace hp1native {
class AudioStreamProgressProfile {
    bool ready_=false;
    friend bool prepare_audio_stream_progress(const std::filesystem::path&,AudioStreamProgressProfile&,std::string&);
public:bool ready()const noexcept{return ready_;}
};
struct AudioStreamProgressReceipt {
    bool known=false,hardware_fast=false,warmup=false,advanced=false;
    std::uint64_t sequence=0;
    std::uint32_t member=0,hardware=0,service=0,raw_return=0,frames=0,bytes=0;
};
struct AudioStreamTickReceipt {
    bool known=false,periodic_queued=false;
    std::uint32_t clock=0,previous_clock=0,delta=0,visited=0,updated=0,null_terminals=0;
    std::uint64_t sequence=0;
};
bool prepare_audio_stream_progress(const std::filesystem::path&,AudioStreamProgressProfile&,std::string&);
// Exact49E5C leaf. delta is the CALLER's original audio heartbeat delta, never a game frame count.
// cached_hardware is the actual owned84-byte physical pool; no EOS/envelope status is guessed here.
// A successful staged call does not itself bind a source hardware voice or provide native audio progress.
bool advance_audio_stream_progress(const AudioStreamProgressProfile&,std::uint64_t sequence,
    std::uint32_t member,std::uint32_t delta,const AudioEngineRegion& cached_hardware,
    OwnedAudioResourceManager&,OwnedAudioStreamingServices&,AudioStreamProgressReceipt&,std::string&);
// Source49F70 command0 staging: original engine+48 heartbeat, manager auxiliary+C cache,
// and busy-list order. Scheduling this callback is the source engine caller's responsibility.
bool tick_audio_stream_manager(const AudioStreamProgressProfile&,const AudioResourceManagerProfile&,
    std::uint64_t sequence,const AudioEngineRegion& cached_hardware,
    OwnedAudioResourceManager&,OwnedAudioStreamingServices&,AudioStreamTickReceipt&,std::string&);

}
