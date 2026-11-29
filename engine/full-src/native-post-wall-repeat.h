#pragma once
#include "native-actor-reference.h"
namespace hp1native {
// Original360DC..36120: ONLY the actual current camera can receive a second
// wall query. The collision halfword is not read for any other normal actor.
inline bool native_post_repeat_wall(const NativeActorCameraBindProfile& source,
    const ActorPoolBootstrapSnapshot& pools,std::uint32_t slot,bool& repeat,std::string& error){
    std::uint32_t camera=0;
    if(!source.ready()||!pools.known||!pools.generation||!read_native_shared_actor_slot(pools,0x78a28,camera)){
        error="Post wall current camera binding unavailable";return false;
    }
    if(camera!=slot){repeat=false;return true;}
    const auto& r=pools.normal;
    if(r.stride!=364||r.bytes.size()!=r.byte_known.size()||slot<r.base||(slot-r.base)%364||std::uint64_t(slot-r.base)+364>r.bytes.size()){
        error="Post wall camera normal slot unavailable";return false;
    }
    const auto at=std::size_t(slot-r.base);
    if(!callback_bytes_known(r.bytes,r.byte_known,at+0xe4,4)||callback_read(r.bytes,at+0xe4,4)!=slot+0xe8||
       !callback_bytes_known(r.bytes,r.byte_known,at+0x10c,2)){
        error="Post wall camera collision binding/angle unknown";return false;
    }
    repeat=callback_read(r.bytes,at+0x10c,2)!=0xffffu;error.clear();return true;
}
}
