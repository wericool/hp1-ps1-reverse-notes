#pragma once
#include "native-actor-camera-bind.h"
namespace hp1native {
// Source3B624. Caller authenticates runtime membership and allocation lifetime.
// Input is the pending typed primary pose, including earlier writes in this quantum.
inline bool native_backup_actor_pose(const NativeActorCameraBindProfile& source,
    std::uint32_t slot,const hp1_native::gameplay::ActorState& actor,
    ActorPoolBootstrapSnapshot& pools,std::string& error,bool special=false){
    error.clear();
    // 0x3B624 only touches +0x24..+0x98, inside both the normal (364-byte) and the special (200-byte) actor record.
    const auto stride=special?200u:364u;
    const auto& base=special?pools.special:pools.normal;
    if(!source.ready()||!pools.known||base.stride!=stride||slot<base.base||
       (slot-base.base)%stride||std::uint64_t(slot-base.base)+stride>base.bytes.size()||
       base.byte_known.size()!=base.bytes.size()){
        error="Pose backup source/slot/extent unavailable";return false;
    }
    for(auto known:actor.rotation_known)if(known>1){error="Pose backup angular knowledge invalid";return false;}
    auto next=pools;const auto at=std::size_t(slot-base.base);auto& target=special?next.special:next.normal;
    for(unsigned i=0;i<3;++i)for(unsigned b=0;b<4;++b){
        target.bytes[at+0x84+4*i+b]=std::uint8_t(actor.rotation_words[i]>>(8*b));
        target.byte_known[at+0x84+4*i+b]=actor.rotation_known[4*i+b];
        target.bytes[at+0x90+4*i+b]=std::uint8_t(std::uint32_t(actor.position_q12[i])>>(8*b));
        target.byte_known[at+0x90+4*i+b]=1;
    }
    // The outer quantum owns the revision; this leaf is not a second publication.
    pools=std::move(next);return true;
}
}
