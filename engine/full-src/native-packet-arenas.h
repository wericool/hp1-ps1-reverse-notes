#pragma once
#include "front_end_heap.h"
#include <array>
#include <filesystem>
#include <fstream>
#include <limits>
#include <new>
#include <string>
#include <type_traits>
#include <utility>
#include <vector>
namespace hp1native {
class NativePacketArenasProfile {
    bool ready_=false;
    FrontEndHeapProfile heap_;
    friend bool prepare_native_packet_arenas(const std::filesystem::path&,NativePacketArenasProfile&,std::string&);
public:
    bool ready()const noexcept{return ready_;}
    const FrontEndHeapProfile& heap()const noexcept{return heap_;}
};
inline bool prepare_native_packet_arenas(const std::filesystem::path& gam,NativePacketArenasProfile& out,std::string& error){
    NativePacketArenasProfile next;
    if(!prepare_front_end_heap(gam,next.heap_,error)){return false;}
    std::ifstream f(gam,std::ios::binary);f.seekg(0x13b50-0xf800);
    std::uint64_t hash=14695981039346656037ull;
    for(unsigned i=0;i<0x140;++i){const auto b=f.get();if(b<0){error="Packet arenas original source truncated";return false;}hash=(hash^std::uint8_t(b))*1099511628211ull;}
    if(hash!=2673812259810737888ull){error="Packet arenas original source differs";return false;}
    next.ready_=true;out=next;error.clear();return true;
}
struct NativePacketArenasInput {
    // Source13C1C selects the mode; direct13B50 consumes argument instead.
    bool select_mode=false,scene_gate_known=false,flags_known=false,argument_known=false;
    std::uint32_t scene_gate=0,flags=0,argument=0;
    // Actual current [78AE0], then its unsigned halfword+6. Consumed only
    // under flag20000; callers must bind these to their current WAD owner.
    bool header_known=false,header_size_known=false;
    std::uint32_t header=0;
    std::uint16_t header_kib=0;
    std::uint64_t generation=0,sequence=0;
};
struct NativePacketArenaWrite {std::uint32_t pc=0,address=0,value=0;};
struct NativePacketArenasReceipt {
    std::array<std::uint32_t,2> bases{};
    std::uint32_t bytes_each=0,mode=0;
    std::uint64_t heap_generation=0,last_sequence=0;
    bool selected_mode=false,mode_known=false,header_sized=false;
    std::vector<NativePacketArenaWrite> writes;
};
// Source13C1C..13C90 and13B50..13C1C, sharing the real107D4 heap owner.
// Stages both allocations before publication. This recovers scalar allocation
// receipts, not payload ownership/clearing, GPU order or Main render cadence.
// Original107D4 can wrap/exceed the heap upper bound; do not silently turn its
// result into a host allocation. A later owned-payload adapter must validate it.
inline bool execute_native_packet_arenas(const NativePacketArenasProfile& profile,const NativePacketArenasInput& in,
    OwnedFrontEndHeap& heap,NativePacketArenasReceipt& out,std::string& error){
    const auto fail=[&](const char* s){error=s;return false;};
    const auto& before=heap.snapshot();
    if(!profile.ready()||!before.known||before.execution_stopped||in.generation!=before.generation||
       !in.sequence||in.sequence<=before.last_sequence||in.sequence==std::numeric_limits<std::uint64_t>::max()){
        return fail("Packet arenas source/current heap/generation/order unavailable");
    }
    if(!in.flags_known){return fail("Packet arenas consumed source flags unknown");}
    std::uint32_t mode=in.argument;
    if(in.select_mode){
        if(!in.scene_gate_known){return fail("Packet arena selector consumed scene gate unknown");}
        mode=in.scene_gate?((in.flags&0x40u)?3u:1u):((in.flags&0x20u)?2u:((in.flags&0x40u)?1u:0u));
    }else if(!(in.flags&0x20000u)&&!in.argument_known){return fail("Packet arenas consumed mode unknown");}
    const bool header_sized=(in.flags&0x20000u)!=0;
    if(header_sized&&(!in.header_known||!in.header_size_known)){
        return fail("Packet arenas consumed current WAD header/size unknown");
    }
    const auto bytes=header_sized?(std::uint32_t(in.header_kib)<<10):
        (mode==1?0x14000u:mode==2?0x7000u:mode==3?0x20000u:0xa000u);
    try {
        auto staged=heap;NativePacketArenasReceipt next;
        next.bytes_each=bytes;next.mode=mode;next.selected_mode=in.select_mode;next.mode_known=in.select_mode||in.argument_known;next.header_sized=header_sized;
        next.heap_generation=before.generation;next.last_sequence=in.sequence+1;
        for(unsigned i=0;i<2;++i){
            FrontEndHeapCall call;call.observed=true;call.source_address=0x107d4;call.argument=bytes;
            call.generation=in.generation;call.sequence=in.sequence+i;FrontEndHeapResult allocation;
            if(!execute_front_end_heap(profile.heap(),call,staged,allocation,error)){return false;}
            next.bases[i]=allocation.value;
            next.writes.push_back({0x10790,0x78b0c,staged.snapshot().frontier});
            next.writes.push_back({i?0x13c08u:(header_sized?0x13b8cu:0x13bfcu),0x78e90+4*i,allocation.value});
        }
        static_assert(std::is_nothrow_move_assignable_v<NativePacketArenasReceipt>);
        out=std::move(next);heap=std::move(staged);error.clear();return true;
    }catch(const std::bad_alloc&){return fail("Packet arenas host receipt allocation refused before publication");}
}
}
