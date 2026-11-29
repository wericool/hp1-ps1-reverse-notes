#pragma once
#include "native_audio_startup.h"
namespace hp1native {
// 3684C LBU actorAF ->4CEE0 loads78878+4*AF; preserve that owner selection.
inline bool native_actor_sound_manager_view(const NativeAudioStartupSnapshot& audio,unsigned index,
    const AudioEngineRegion*& out,std::string& error){
    if(!audio.known||index>=3){error="Actor sound current audio owner/index unavailable";return false;}
    const std::array<const AudioResourceManagerSnapshot*,3> managers{{&audio.first_manager,&audio.second_manager,&audio.third_manager}};
    const auto& manager=*managers[index];
    if(!manager.known||!manager.returned||!manager.published||!manager.return_value||
       manager.published_coordinate!=0x78878u+4*index||manager.published_value!=manager.return_value||
       manager.manager.coordinate!=manager.return_value||!manager.logical_records.coordinate||
       manager.logical_records.bytes.size()!=manager.logical_records.known.size()){
        error="Actor sound selected live manager publication/records unavailable";return false;
    }
    out=&manager.logical_records;error.clear();return true;
}
}
