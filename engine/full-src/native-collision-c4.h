#pragma once
#include <cstdint>
#include <functional>
#include <string>
#include <vector>
namespace hp1native {
// r607: source 0x3960C (ASL 0xC4). Pops value V (top) and key K; k = K >> 12 (LOGICAL). The actor's collision sphere table at +0x118
// (4-byte entries {u8 bone, u8 kept, s16 radius}) with count +0x116 is searched in order: the first entry whose bone BYTE equals the
// full k gets radius = V & 0xFFFF and the scan ends. Otherwise a new entry is appended at index count (bone = k & 0xFF, byte 1 kept)
// and count += 1. The source never checks the table capacity; the native refuses an append past `capacity` entries.
struct NativeCollisionC4Plan {
    std::uint32_t index=0,word=0;bool appended=false;std::uint16_t count=0;
};
// r607: source 0x39688 (ASL 0x136): pop K; key = (K >> 12) & 0xFFFF; the first entry whose bone BYTE equals key is removed: later
// entries move down one (4-byte copies), count -= 1. No match changes nothing. `writes` are (index, word) pairs.
struct NativeCollision136Plan {
    std::vector<std::pair<std::uint32_t,std::uint32_t>> writes;bool removed=false;std::uint16_t count=0;
};
inline bool plan_native_collision_136(std::uint16_t count,const std::function<bool(std::uint32_t,std::uint32_t&)>& read,
    std::uint32_t key,NativeCollision136Plan& out,std::string& error){
    const auto k=(key>>12)&0xffffu;NativeCollision136Plan plan;plan.count=count;
    std::uint32_t found=count;
    for(std::uint32_t i=0;i<count;++i){std::uint32_t word=0;if(!read(i,word)){error="Collision 136 table entry unknown";return false;}if((word&0xffu)==k){found=i;break;}}
    if(found==count){out=plan;error.clear();return true;}
    for(std::uint32_t i=found;i+1<count;++i){std::uint32_t next=0;if(!read(i+1,next)){error="Collision 136 moved entry unknown";return false;}plan.writes.emplace_back(i,next);}
    plan.removed=true;plan.count=std::uint16_t(count-1);out=std::move(plan);error.clear();return true;
}
inline bool plan_native_collision_c4(std::uint16_t count,std::uint32_t capacity,const std::function<bool(std::uint32_t,std::uint32_t&)>& read,
    std::uint32_t key,std::uint32_t value,NativeCollisionC4Plan& out,std::string& error){
    const auto k=key>>12;
    for(std::uint32_t i=0;i<count;++i){
        std::uint32_t word=0;if(!read(i,word)){error="Collision C4 table entry unknown";return false;}
        if((word&0xffu)==k){out={i,(word&0xffffu)|(value<<16),false,count};error.clear();return true;}
    }
    if(count>=capacity){error="Collision C4 append past the actor's collision table capacity";return false;}
    std::uint32_t old=0;if(!read(count,old)){error="Collision C4 append slot unknown";return false;}
    out={count,(old&0xff00u)|(k&0xffu)|(value<<16),true,std::uint16_t(count+1)};error.clear();return true;
}
}
