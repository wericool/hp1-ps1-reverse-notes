#pragma once
#include <cstdint>
#include <string>
#include <vector>
namespace hp1native {
// r607: the 0x93 / 0x1E8 list insertion of constructor 346B0 (record flag +0x14 = 0 / 2), source 34C18..34CF4. Pure plan: link
// words are read through `read(node, offset, value)` (false = unknown, refuse) and the result is the ordered word writes, the new
// 78A34 head and what happens to the frame cursor 7B590 (0 untouched, 2 = child only if it is 0). Flag 1 (D9, after the parent)
// is the separate verified path. Empty list: child+C := 0, head := child (either flag), cursor untouched.
// Flag 0: child+C := head, head+10 := child, head := child; child+10 is NOT written. Flag 2: walk +C from the head to the tail,
// tail+C := child, child+C := 0, child+10 := tail. Neither flag consults the parent.
struct NativeSpawnListWrite{std::uint32_t node=0;unsigned offset=0;std::uint32_t value=0;};
struct NativeSpawnListPlan{std::vector<NativeSpawnListWrite> writes;std::uint32_t head=0;std::uint8_t cursor_mode=0;};
template<class Read>
inline bool plan_native_spawn_list_insert(std::uint16_t placement,std::uint32_t child,std::uint32_t head,unsigned maxNodes,
    Read&& read,NativeSpawnListPlan& out,std::string& error){
    if(placement!=0&&placement!=2){error="Spawn placement outside the 34C34 branches";return false;}
    if(!child||head==child){error="Spawn child/list head malformed";return false;}
    NativeSpawnListPlan plan;
    if(!head){plan.writes.push_back({child,0xc,0});plan.head=child;out=std::move(plan);error.clear();return true;}
    if(placement==0){plan.writes={{child,0xc,head},{head,0x10,child}};plan.head=child;out=std::move(plan);error.clear();return true;}
    std::uint32_t tail=head;
    for(unsigned visited=0;;){std::uint32_t next=0;if(!read(tail,0xcu,next)){error="Spawn list link unknown";return false;}
        if(!next){break;}
        if(next==child||++visited>maxNodes){error="Spawn list malformed";return false;}
        tail=next;}
    plan.writes={{tail,0xc,child},{child,0xc,0},{child,0x10,tail}};plan.head=head;plan.cursor_mode=2;
    out=std::move(plan);error.clear();return true;
}
}
