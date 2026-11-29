#pragma once
#include <array>
#include <cstdint>
namespace hp1native {
// r607: the four per-frame actor lights at 0x7C6F4 (36-byte entries): +0/+4/+8 position, +10 raw radius word, +18 owner actor, +1C
// +14/+15/+16 coefficient bytes, active, +1D/+1E/+1F colour mode bytes, +20 count.
// ASL 0x152 adds one; 0x1E0B4 clears only active/owner. The native full 1E368
// reference is separate from the hybrid renderer. CRT-cleared at cold boot.
struct NativeActorLight {
    std::array<std::int32_t,3> position{};
    std::int32_t radius_raw=0;
    std::uint32_t owner=0;
    std::uint8_t active=0,count=0;
    std::array<std::uint8_t,3> mode{};
    std::array<std::uint8_t,3> coefficient{}; // source +0x14..+0x16; not mode +0x1d..+0x1f
};
using NativeActorLightTable=std::array<NativeActorLight,4>;
// 0x1E0E0: scan entries in order; an entry already owned by `owner` ends the call unchanged; the FIRST inactive entry is taken
// (owners after it are not checked); a full table changes nothing. count byte 0 -> 1, >= 9 -> 8. type 1..7 selects the mode
// bytes (1: 1,0,- 2: 1,1,- 3: 2,0,1 4: 1,2,- 5: 2,0,2 6: 2,1,2 7: 3,-,-; '-' keeps the old byte); other types keep all three.
inline void add_native_actor_light(NativeActorLightTable& table,std::uint32_t owner,const std::array<std::int32_t,3>& position,
    std::uint32_t type,std::int32_t radius_raw,std::uint32_t count)noexcept{
    unsigned chosen=4;
    for(unsigned i=0;i<4;++i){
        if(table[i].owner==owner)return;
        if(!table[i].active){chosen=i;break;}
    }
    if(chosen==4)return;
    auto& e=table[chosen];
    e.position=position;e.radius_raw=radius_raw;e.active=1;e.owner=owner;
    e.count=std::uint8_t(count);if(!e.count)e.count=1;if(e.count>=9)e.count=8;
    switch(type){
    case 1:e.mode[0]=1;e.mode[1]=0;break;
    case 2:e.mode[0]=1;e.mode[1]=1;break;
    case 3:e.mode[0]=2;e.mode[1]=0;e.mode[2]=1;break;
    case 4:e.mode[0]=1;e.mode[1]=2;break;
    case 5:e.mode[0]=2;e.mode[1]=0;e.mode[2]=2;break;
    case 6:e.mode[0]=2;e.mode[1]=1;e.mode[2]=2;break;
    case 7:e.mode[0]=3;break;
    default:break;
    }
}
// 0x1E0B4 after the render: active and owner of all four entries := 0.
inline void clear_native_actor_lights(NativeActorLightTable& table)noexcept{for(auto& e:table){e.active=0;e.owner=0;}}
}
