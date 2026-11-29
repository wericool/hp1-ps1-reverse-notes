#pragma once
#include "native-actor-camera-bind.h"
namespace hp1native {
// Exact38554 store. Semantics of fields11C/11E/120 remain unspecified.
// Caller authenticates runtime membership/lifetime before applying this leaf.
inline bool native_store_actor_half_triple(const NativeActorCameraBindProfile& source,std::uint32_t slot,
    const std::array<std::uint32_t,3>& values,ActorPoolBootstrapSnapshot& pools,std::string& error){
    error.clear();
    if(!source.ready()||!pools.known||pools.normal.stride!=364||slot<pools.normal.base||(slot-pools.normal.base)%364||
       std::uint64_t(slot-pools.normal.base)+364>pools.normal.bytes.size()||pools.normal.byte_known.size()!=pools.normal.bytes.size()){
        error="Actor half triple source/slot/extent unavailable";return false;
    }
    const auto at=std::size_t(slot-pools.normal.base)+0x11c;
    for(unsigned i=0;i<3;++i)for(unsigned b=0;b<2;++b){pools.normal.bytes[at+2*i+b]=std::uint8_t(values[i]>>(8*b));pools.normal.byte_known[at+2*i+b]=1;}
    return true; // Outer quantum owns publication revision.
}
}
