#include "source_actor_frame_clock.h"
#include <limits>

namespace hp1native {
bool prepare_source_actor_frame_clock(const std::filesystem::path& path,SourceActorFrameClockProfile& out,std::string& error) {
    SourceAudioQueryProfile original;
    if(!prepare_source_audio_query(path,original,error))return false;
    SourceActorFrameClockProfile value;value.ready_=true;out=value;error.clear();return true;
}
bool initialize_source_actor_frame_clock(const SourceActorFrameClockProfile& profile,std::uint64_t owner,
    SourceActorFrameClock& out,std::string& error) {
    if(!profile.ready_||!owner){error="Source actor frame reset requires qualified executable/owner";return false;}
    SourceActorFrameClock value;value.initialized=true;value.owner=owner;out=value;error.clear();return true;
}
bool reset_source_actor_frame_clock(const SourceActorFrameClockProfile& profile,std::uint64_t owner,
    SourceActorFrameClock& clock,std::string& error) {
    if(!profile.ready_||!owner||!clock.initialized||clock.owner!=owner){
        error="Main actor clock reset requires qualified source and same initialized process owner";return false;
    }
    clock.value=0;error.clear();return true;
}
bool advance_source_actor_frame_clock(const SourceActorFrameClockProfile& profile,std::uint64_t quantum,
    SourceActorFrameClock& clock,std::string& error) {
    if(!profile.ready_||!clock.initialized||!clock.owner||(!clock.visited&&quantum!=0)
       ||(clock.visited&&(clock.last_quantum==std::numeric_limits<std::uint64_t>::max()
            ||quantum!=clock.last_quantum+1))) {
        error="Source actor frame counter requires next admitted native actor quantum";return false;
    }
    ++clock.value;clock.visited=true;clock.last_quantum=quantum;error.clear();return true;
}
}
