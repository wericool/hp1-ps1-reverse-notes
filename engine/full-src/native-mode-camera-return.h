#pragma once
#include "source_audio_spatial.h"
#include <fstream>
namespace hp1native {
class NativeModeCameraReturnProfile {
    bool ready_=false;
    friend bool prepare_native_mode_camera_return(const std::filesystem::path&,NativeModeCameraReturnProfile&,std::string&);
public:bool ready()const noexcept{return ready_;}
};
inline bool prepare_native_mode_camera_return(const std::filesystem::path& gam,NativeModeCameraReturnProfile& out,std::string& error){
    std::ifstream f(gam,std::ios::binary);f.seekg(0x2772c-0xf800);std::uint64_t hash=14695981039346656037ull;
    for(unsigned n=0;n<8;++n){const auto c=f.get();if(c<0){error="Mode camera call source truncated";return false;}hash=(hash^std::uint8_t(c))*1099511628211ull;}
    if(hash!=756137401719349636ull){error="Mode camera call source differs";return false;}
    NativeModeCameraReturnProfile next;next.ready_=true;out=next;error.clear();return true;
}
struct NativeModeCameraReturnReceipt {
    bool returned=false,actor_path=false,camera_present=false,no_actor_path=false;
    std::uint64_t ordinal=0,total_calls=0,actor_calls=0,modal_calls=0,pool_generation=0,actor_quantum=0;
    std::uint64_t no_actor_calls=0;
    std::uint32_t scene=0,camera_slot=0,source_call=0x2772c,source_return=0x27734;
    ActorInstance camera;
    SourceAudioListener before,after;
};
// Reuses the existing literal240D4 implementation. A mode-call receipt is
// independent of actor quanta:pausing never manufactures an actor epoch.
inline bool plan_native_mode_camera_return(const NativeModeCameraReturnProfile& profile,const SourceAudioSpatialProfile& spatial,
    const ActorInstance* camera,std::uint64_t owner,std::uint64_t lifetime,std::uint64_t actor_quantum,
    const SourceAudioListener& before,NativeModeCameraReturnReceipt& out,std::string& error){
    if(!profile.ready()){error="Mode camera return requires qualified2772C";return false;}
    NativeModeCameraReturnReceipt next;next.before=next.after=before;next.actor_quantum=actor_quantum;next.camera_present=camera!=nullptr;
    if(camera)next.camera=*camera;
    if(!update_source_audio_listener(spatial,camera,owner,lifetime,actor_quantum,next.after,error))return false;
    // Null240D4 makes no source stores, including no invented actor stamp.
    // The actual caller still establishes the process-global cache contract.
    next.after.process_cache=true;
    if(next.after.known)next.after.yaw_known=true;
    next.returned=true;out=std::move(next);error.clear();return true;
}
}
