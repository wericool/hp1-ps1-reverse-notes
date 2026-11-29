#pragma once
#include <cstring>
#include "native-actor-82-field.h"
namespace hp1native {
inline bool native_store_startup40(const NativeActorCameraBindProfile& source,std::uint32_t slot,unsigned selector,
    std::uint32_t value,hp1_native::gameplay::ActorState& actor,ActorPoolBootstrapSnapshot& pools,SelectedProgressImage& progress,std::string& error){
    error.clear();
    if(!source.ready()||!pools.known||pools.normal.stride!=364||slot<pools.normal.base||(slot-pools.normal.base)%364||
       std::uint64_t(slot-pools.normal.base)+364>pools.normal.bytes.size()||pools.normal.byte_known.size()!=pools.normal.bytes.size()){
        error="Startup40 source/current slot unavailable";return false;
    }
    const auto base=std::size_t(slot-pools.normal.base);unsigned offset=0;
    if(selector==0x34||selector==0x3d){
        std::uint32_t binding=0;
        for(unsigned b=0;b<4;++b){if(pools.normal.byte_known[base+0xe4+b]!=1){error="Startup40 collision binding unknown";return false;}binding|=std::uint32_t(pools.normal.bytes[base+0xe4+b])<<(8*b);}
        if(binding!=slot+0xe8){error="Startup40 external collision unsupported";return false;}
        offset=selector==0x34?0xf8:0x110;
    }else if(selector==0x1b||selector==0x1c){
        offset=selector==0x1b?0x160:0x15c;
    }else if(selector==0x1a||selector==0x85||selector==0x86){
        if(!progress.observed||!progress.generation){error="Startup40 progress owner unavailable";return false;}
        offset=selector==0x1a?0xa4:selector==0x85?0x164:0x168;
    }else{error="Startup40 selector unknown";return false;}
    if(selector==0x1a){std::memcpy(&actor.field_a4,&value,4);} // Common writeback owns typed A4.
    else for(unsigned b=0;b<4;++b){pools.normal.bytes[base+offset+b]=std::uint8_t(value>>(8*b));pools.normal.byte_known[base+offset+b]=1;}
    if(selector==0x1a||selector==0x85||selector==0x86){progress.dirty_7ba68=1;progress.dirty_known=true;}
    return true;
}
// r607: the same 0x3C770 store for a 200-byte SPECIAL actor. Only selector 0x1A (+0xA4, typed A4 owned by common writeback, plus the
// 0x7BA68 progress dirty flag) lies inside the special record; every other startup selector addresses +0xF8..+0x168 and refuses.
inline bool native_store_startup40_special(unsigned selector,std::uint32_t value,hp1_native::gameplay::ActorState& actor,
    SelectedProgressImage& progress,std::string& error){
    error.clear();
    if(selector!=0x1a){error="Startup40 selector outside the special actor record";return false;}
    if(!progress.observed||!progress.generation){error="Startup40 progress owner unavailable";return false;}
    // A full word store makes A4 known even when the special actor's construction left it unobserved.
    std::memcpy(&actor.field_a4,&value,4);actor.field_a4_known=true;progress.dirty_7ba68=1;progress.dirty_known=true;return true;
}
}
