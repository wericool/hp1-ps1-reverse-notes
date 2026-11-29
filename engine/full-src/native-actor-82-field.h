#pragma once
#include "native-actor-camera-bind.h"
#include "levelsetup_prefix.h"
namespace hp1native {
inline bool native_store_actor82(const NativeActorCameraBindProfile& source,std::uint32_t slot,std::uint32_t value,
    hp1_native::gameplay::ActorState& actor,ActorPoolBootstrapSnapshot& pools,SelectedProgressImage& progress,std::string& error){
    error.clear();
    if(!source.ready()||!pools.known||!progress.observed||!progress.generation||pools.normal.stride!=364||
       slot<pools.normal.base||(slot-pools.normal.base)%364||std::uint64_t(slot-pools.normal.base)+364>pools.normal.bytes.size()||
       pools.normal.byte_known.size()!=pools.normal.bytes.size()){
        error="Actor82 current source/slot/progress owner unavailable";return false;
    }
    const auto flags=actor.flags_a0;const auto at=std::size_t(slot-pools.normal.base)+0x122;
    pools.normal.bytes[at]=std::uint8_t(value);pools.normal.bytes[at+1]=std::uint8_t(value>>8);
    pools.normal.byte_known[at]=pools.normal.byte_known[at+1]=1;
    actor.flags_a0=flags&~0x20u;
    if(!(flags&4u)){actor.flags_a0|=4u;progress.dirty_7ba68=1;progress.dirty_known=true;}
    return true; // No failure after mutation; outer quantum publishes revision.
}
}
