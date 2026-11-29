#pragma once
#include <array>
#include <bitset>
#include <cstdint>
#include <filesystem>
#include <fstream>
#include <string>
#include <vector>
namespace hp1native {
class NativeOrderingFrameProfile {
    bool ready_=false;
    friend bool prepare_native_ordering_frame(const std::filesystem::path&,NativeOrderingFrameProfile&,std::string&);
public:bool ready()const noexcept{return ready_;}
};
inline bool prepare_native_ordering_frame(const std::filesystem::path& gam,NativeOrderingFrameProfile& out,std::string& error){
    std::ifstream f(gam,std::ios::binary);if(!f){error="Original ordering-frame source unavailable";return false;}
    for(const auto& span:std::array<std::array<std::uint64_t,3>,2>{{{{0x140f0,212,11738268406831780491ull}},{{0x591a0,172,3480416969193312013ull}}}}){
        f.seekg(std::streamoff(span[0]-0xf800));std::uint64_t hash=14695981039346656037ull;
        for(unsigned i=0;i<span[1];++i){const auto c=f.get();if(c<0){error="Ordering-frame source truncated";return false;}hash=(hash^std::uint8_t(c))*1099511628211ull;}
        if(hash!=span[2]){error="Ordering-frame source differs";return false;}
    }
    NativeOrderingFrameProfile next;next.ready_=true;out=next;error.clear();return true;
}
struct NativeOrderingTable {
    std::array<std::uint32_t,1024> words{};std::bitset<1024> known;
};
struct NativeOrderingFrameState {
    std::array<NativeOrderingTable,2> tables;
    std::array<std::uint32_t,2> packet_bases{},packet_cursors{};
    std::bitset<2> packet_bases_known,packet_cursors_known;
    std::uint32_t index=0,current_table=0,sdk_link=0;
    bool index_known=false,current_table_known=false,sdk_link_known=false;
};
struct NativeOrderingFrameInput {
    NativeOrderingFrameState before;
    std::uint32_t scene_gate=0,render_flags=0,depth_cutoff=0;
    unsigned sdk_debug_level=0;
    bool scene_gate_known=false,render_flags_known=false,depth_cutoff_known=false,sdk_debug_known=false;
};
struct NativeOrderingFrameWrite {std::uint32_t pc=0,address=0,value=0;};
struct NativeOrderingFramePlan {
    NativeOrderingFrameState after;
    std::vector<NativeOrderingFrameWrite> cpu_writes;
    std::uint32_t cleared_table=0;unsigned cleared_words=0,cutoff_bucket=0;
    bool native_clear_complete=false,cutoff_applied=false;
};
// Native replacement for OTC memory output only. No emulated DMA registers,
// busy-bit acknowledgement, PS1 execution or hardware return is published.
// The SDK CPU suffix below still replaces head0 with its real service chain.
inline void native_clear_reverse_ordering_table(std::uint32_t base,NativeOrderingTable& table)noexcept{
    for(unsigned i=1024;i-- >0;){table.words[i]=i?((base+4*(i-1))&0xffffffu):0xffffffu;table.known.set(i);}
}
// Complete game140F0..141C4 plus normal-debug CPU591A0..5924C suffix,
// under the explicit native OTC memory contract above. Pure atomic plan.
// Does not allocate a packet arena, invent draw-environment payloads, submit
// GPU packets or qualify current world render cadence/lifetime.
inline bool plan_native_ordering_frame(const NativeOrderingFrameProfile& profile,const NativeOrderingFrameInput& in,
    NativeOrderingFramePlan& out,std::string& error){
    const auto fail=[&](const char* s){error=s;return false;};
    if(!profile.ready()||!in.before.index_known||in.before.index>1)return fail("Ordering frame requires proved source and current double-buffer index");
    const unsigned index=in.before.index^1u;
    if(!in.before.packet_bases_known.test(index)||!in.scene_gate_known||!in.sdk_debug_known)return fail("Ordering frame consumed selected arena/gate/SDK debug unknown");
    if(in.sdk_debug_level>=2)return fail("SDK diagnostic printf branch is not admitted by normal-debug ordering plan");
    unsigned bucket=0;const bool flags_read=in.scene_gate!=0;
    if(flags_read&&!in.render_flags_known)return fail("Ordering frame consumed render flags unknown");
    const bool cutoff=flags_read&&!(in.render_flags&0x800u);
    if(cutoff){
        if(!in.depth_cutoff_known)return fail("Ordering frame consumed cutoff unknown");
        bucket=(in.depth_cutoff+0xc00u)>>5;
        if(bucket>=257)bucket=(bucket>>3)+224u;
        if(bucket>=1024)return fail("Ordering cutoff reads outside the owned source table");
    }
    NativeOrderingFramePlan next;next.after=in.before;next.after.index=index;next.after.index_known=true;
    const auto write=[&](std::uint32_t pc,std::uint32_t address,std::uint32_t value){next.cpu_writes.push_back({pc,address,value});};
    write(0x14110,0x7788c,index);
    next.cleared_table=0x7f1a0+4096*index;next.cleared_words=1024;
    native_clear_reverse_ordering_table(next.cleared_table,next.after.tables[index]);next.native_clear_complete=true;
    next.after.sdk_link=0x0406fc5c;next.after.sdk_link_known=true;write(0x5922c,0x6fc70,next.after.sdk_link);
    next.after.tables[index].words[0]=0x6fc70;write(0x59234,next.cleared_table,0x6fc70);
    next.after.current_table=next.cleared_table;next.after.current_table_known=true;write(0x14154,0x78e88,next.cleared_table);
    next.after.packet_cursors[index]=in.before.packet_bases[index];next.after.packet_cursors_known.set(index);
    write(0x1415c,0x78e80+4*index,next.after.packet_cursors[index]);
    if(cutoff){next.cutoff_applied=true;next.cutoff_bucket=bucket;next.after.tables[index].words[1022]=next.after.tables[index].words[bucket];write(0x141b0,next.cleared_table+0xff8,next.after.tables[index].words[1022]);}
    out=std::move(next);error.clear();return true;
}
}
