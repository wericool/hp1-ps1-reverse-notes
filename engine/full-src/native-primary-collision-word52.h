#pragma once
#include "native-actor-camera-bind.h"
#include <cstring>
namespace hp1native {
// Europe table76750[52]=3CD90. LW actorE4; LW collision+10; push raw bits.
// Normal constructor binds its inline primary record at actor+E8. A foreign
// binding is outside this admitted path. No height constant or Q12 shift.
// Caller ALSO qualifies the current executing actor lease/membership.
inline bool native_primary_collision_word52(const NativeActorCameraBindProfile& source,
    std::uint64_t generation,std::uint32_t slot,const ActorPoolBootstrapSnapshot& pools,std::int32_t& out){
    const auto& r=pools.normal;
    if(!source.ready()||!pools.known||!generation||generation!=pools.generation||r.stride!=364||
       slot<r.base||slot>UINT32_MAX-0xe8||(slot-r.base)%364||(slot-r.base)/364>=r.count||
       std::uint64_t(slot-r.base)+364>r.bytes.size()||r.bytes.size()!=r.byte_known.size())return false;
    const auto at=std::size_t(slot-r.base);std::uint32_t binding=0,value=0;
    for(unsigned b=0;b<4;++b){if(r.byte_known[at+0xe4+b]!=1)return false;binding|=std::uint32_t(r.bytes[at+0xe4+b])<<(8*b);}
    if(binding!=slot+0xe8)return false;
    for(unsigned b=0;b<4;++b){if(r.byte_known[at+0xf8+b]!=1)return false;value|=std::uint32_t(r.bytes[at+0xf8+b])<<(8*b);}
    std::memcpy(&out,&value,4);return true;
}
}
