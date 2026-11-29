#pragma once
#include "native-actor-camera-bind.h"
namespace hp1native {
// Full3BF24 SW current actor ->78A2C. No flags/local/stack effect.
inline bool apply_native_dialogue_owner(const NativeActorCameraBindProfile& profile,std::uint32_t slot,
    std::uint64_t generation,std::uint64_t sequence,OwnedActorPoolBootstrap& pools,std::string& error){
    const auto& p=pools.snapshot();bool owned=false;
    for(const auto* region:{&p.normal,&p.special}){
        if(region->stride&&slot>=region->base&&(slot-region->base)%region->stride==0&&
           std::uint64_t(slot-region->base)+region->stride<=region->bytes.size()){owned=true;}
    }
    if(!profile.ready()||!p.known||!generation||generation!=p.generation||sequence<=p.last_sequence||
       p.shared_words[8][0]!=0x78a2c||!owned){error="Dialogue109 current canonical actor/source/order unavailable";return false;}
    NativeActorFramePrefixAccess::pools(pools).shared_words[8][1]=slot;error.clear();return true;
}
}
