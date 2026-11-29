#pragma once
#include "native-actor-camera-bind.h"
namespace hp1native {
// Original3BB84 consumes three words, storing ONLY middle low16 at bound+26.
// Caller authenticates actor membership/lifetime. Only own E8 binding supported.
inline bool native_store_collision14c(const NativeActorCameraBindProfile& source,std::uint32_t slot,
    std::uint32_t value,ActorPoolBootstrapSnapshot& pools,std::string& error){
    error.clear();
    if(!source.ready()||!pools.known||pools.normal.stride!=364||slot<pools.normal.base||(slot-pools.normal.base)%364||
       std::uint64_t(slot-pools.normal.base)+364>pools.normal.bytes.size()||pools.normal.byte_known.size()!=pools.normal.bytes.size()){
        error="Collision14C current source/slot unavailable";return false;
    }
    const auto at=std::size_t(slot-pools.normal.base);std::uint32_t binding=0;
    for(unsigned b=0;b<4;++b){
        if(pools.normal.byte_known[at+0xe4+b]!=1){error="Collision14C binding unknown";return false;}
        binding|=std::uint32_t(pools.normal.bytes[at+0xe4+b])<<(8*b);
    }
    if(binding!=slot+0xe8){error="Collision14C external binding unsupported";return false;}
    for(unsigned b=0;b<2;++b){pools.normal.bytes[at+0x10e + b]=std::uint8_t(value>>(8*b));pools.normal.byte_known[at+0x10e + b]=1;}
    return true;
}
}

