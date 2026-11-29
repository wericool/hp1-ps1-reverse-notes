#pragma once
#include "native-counter-effects.h"
#include "native-actor-normal-packets.h"
namespace hp1native {
class NativeCounterPacketProfile {
    bool ready_=false;
    friend bool prepare_native_counter_packets(const std::filesystem::path&,NativeCounterPacketProfile&,std::string&);
public:bool ready()const noexcept{return ready_;}
};
inline bool prepare_native_counter_packets(const std::filesystem::path& gam,NativeCounterPacketProfile& out,std::string& error){
    std::ifstream file(gam,std::ios::binary);
    for(const auto& span:std::array<std::array<std::uint64_t,3>,2>{{{{0x51d44,884,6881296214978713692ull}},{{0x5d138,164,17423710204039016962ull}}}}){
        file.seekg(std::streamoff(span[0]-0xf800));std::uint64_t h=14695981039346656037ull;
        for(unsigned j=0;j<span[1];++j){const auto v=file.get();if(v<0){error="Counter packet original code truncated";return false;}h=(h^std::uint8_t(v))*1099511628211ull;}
        if(h!=span[2]){error="Counter packet original code differs";return false;}
    }
    NativeCounterPacketProfile next;next.ready_=true;out=next;error.clear();return true;
}
struct NativeCounterPacketInput {bool cursor_known=false;std::uint32_t cursor=0,capacity=0;NativeOrderingTable table;};
struct NativeCounterPacketPlan {NativeActorNormalPacketPlan packets;NativeCounterEffectFrame source;unsigned quads=0,dma_nodes=0;};
// Consume the already projected/aged immutable51D44 receipt. Never age or
// project again here. Each G4 is followed by its source DR_MODE node,inserted
// ahead of that G4 in the SAME bucket so the GPU sees additive+dither first.
inline bool plan_native_counter_packets(const NativeCounterPacketProfile& profile,const NativeCounterEffectFrame& source,const NativeCounterPacketInput& in,NativeCounterPacketPlan& out,std::string& error){
    if(!profile.ready()||!source.known||!source.pool_generation||!in.cursor_known||(in.cursor&3u)||in.cursor<0x88744u||std::uint64_t(in.cursor)+in.capacity>0x200000u){error="Counter packets require known current source receipt and bounded arena";return false;}
    try{
        NativeCounterPacketPlan next;next.packets.cursor=in.cursor;next.packets.table=in.table;next.source=source;
        const auto emit=[&](unsigned off,unsigned width,std::uint32_t value){const auto at=std::uint64_t(next.packets.cursor-in.cursor)+off;if(at+width>in.capacity)throw std::runtime_error("Counter packet store exceeds SAME arena");next.packets.writes.push_back({std::uint32_t(at),value,width});next.packets.high_water=std::max(next.packets.high_water,std::uint32_t(at+width));};
        for(const auto& quad:source.quads){
            const auto bucket=(unsigned(quad.depth)>>5)<=256u?(unsigned(quad.depth)>>5):224u+(unsigned(quad.depth)>>8);
            if(!quad.source_colour_words_known||quad.counter>=4||quad.first_point<2||quad.first_point>16||(quad.first_point&1u)||quad.depth<256||quad.bucket!=bucket||bucket>=1024||!next.packets.table.known.test(bucket))throw std::runtime_error("Counter quad source colour/provenance/depth/OT unavailable");
            for(unsigned j=0;j<4;++j){for(unsigned c=0;c<3;++c)if(std::uint8_t(quad.source_colour_words[j]>>(8*c))!=quad.colour[j][c])throw std::runtime_error("Counter packed/RGB source aliases differ");emit(4+8*j,4,quad.source_colour_words[j]);}
            const auto xy=[&](unsigned j){return std::uint32_t(std::uint16_t(quad.xy[j][0]))|(std::uint32_t(std::uint16_t(quad.xy[j][1]))<<16);};
            for(unsigned j=0;j<3;++j){emit(8+8*j,4,xy(j));}emit(3,1,8);emit(7,1,0x3a);emit(32,4,xy(3));
            const auto packet=next.packets.cursor,old=next.packets.table.words[bucket];emit(0,4,0x08000000u|(old&0xffffffu));auto head=(old&0xff000000u)|(packet&0xffffffu);
            emit(39,1,2);emit(40,4,0xe1000220u);emit(44,4,0);emit(36,4,0x02000000u|(head&0xffffffu));head=(head&0xff000000u)|((packet+36)&0xffffffu);next.packets.table.words[bucket]=head;next.packets.cursor+=48;++next.quads;next.dma_nodes+=2;++next.packets.emitted;
        }
        out=std::move(next);error.clear();return true;
    }catch(const std::exception& ex){error=ex.what();return false;}
}
}
