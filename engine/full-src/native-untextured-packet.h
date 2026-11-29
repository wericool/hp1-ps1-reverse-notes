#pragma once
#include "particle_boot.h"
#include <fstream>
#include <string>
#include <vector>
namespace hp1native {
class NativeUntexturedPacketProfile {
    bool ready_=false;
    friend bool prepare_native_untextured_packet(const std::filesystem::path&,NativeUntexturedPacketProfile&,std::string&);
public:bool ready()const noexcept{return ready_;}
};
inline bool prepare_native_untextured_packet(const std::filesystem::path& gam,NativeUntexturedPacketProfile& out,std::string& error){
    std::ifstream f(gam,std::ios::binary);if(!f){error="Original untextured packet source unavailable";return false;}
    for(const auto& span:std::array<std::array<std::uint64_t,3>,2>{{{{0x5080c,972,10515223052240441729ull}},{{0x5d138,148,1918601466049144684ull}}}}){
        f.seekg(std::streamoff(span[0]-0xf800));std::uint64_t hash=14695981039346656037ull;
        for(unsigned i=0;i<span[1];++i){const auto c=f.get();if(c<0){error="Original particle packet source truncated";return false;}hash=(hash^std::uint8_t(c))*1099511628211ull;}
        if(hash!=span[2]){error="Original particle packet source differs";return false;}
    }
    NativeUntexturedPacketProfile next;next.ready_=true;out=next;error.clear();return true;
}
struct NativeUntexturedPacketWrite {std::uint32_t pc=0,address=0,value=0;unsigned width=0;};
struct NativeUntexturedPacketInput {
    // Current owned primitive-buffer and OT-head preimages. Projected XY/depth
    // are the actual post-cull inputs of5080C, not a manufactured camera pose.
    std::uint32_t packet=0,ordering_table=0,ordering_head=0,xy=0,depth=0;
    bool ordering_head_known=false;
    std::array<std::uint8_t,32> bytes{};std::bitset<32> known;
};
struct NativeUntexturedPacketPlan {
    std::array<std::uint8_t,32> bytes{};std::bitset<32> known;
    std::uint32_t ordering_head=0,ordering_address=0,next_packet=0;
    unsigned bucket=0,packet_bytes=0;bool writes_blend=false,inherits_blend=false;
    std::vector<NativeUntexturedPacketWrite> writes;
};
// Complete5080C..50BD8 packet/OT branch plus actual5D138(a1=0,a2=1,
// tpage128,windowNULL). Pure plan; no runtime GPU arena or order is invented.
inline bool plan_native_untextured_packet(const NativeUntexturedPacketProfile& profile,const ParticleLiveRecord& record,
    const NativeUntexturedPacketInput& in,NativeUntexturedPacketPlan& out,std::string& error){
    const auto fail=[&](const char* s){error=s;return false;};
    if(!profile.ready()||!in.ordering_head_known||!in.packet||(in.packet&3u)||(in.ordering_table&3u)||!in.ordering_table||in.packet>0xffffe0u||in.ordering_table>0xfff800u)return fail("Untextured packet needs owned aligned current arena/head");
    for(unsigned at:{0x14u,0x15u,0x16u,0x17u,0x31u,0x32u,0x33u,0x38u,0x39u})if(!record.known.test(at))return fail("Untextured packet consumed record byte unknown");
    const auto flags=std::uint32_t(record.bytes[0x14])|std::uint32_t(record.bytes[0x15])<<8|std::uint32_t(record.bytes[0x16])<<16|std::uint32_t(record.bytes[0x17])<<24;
    if(!(flags&0x4000u))return fail("Untextured packet branch not selected");
    const auto side=(unsigned(record.bytes[0x38])|unsigned(record.bytes[0x39])<<8)>>12;
    const bool screen=flags&0x10000u,semi=!(flags&0x1000000u),odd=side&1u;
    if(!screen&&in.depth>65535)return fail("Untextured packet post-GTE depth outsideSZ3");
    NativeUntexturedPacketPlan next;next.bytes=in.bytes;next.known=in.known;next.bucket=screen?1:(in.depth>>5)<=256?(in.depth>>5):224+(in.depth>>8);
    next.ordering_address=in.ordering_table+4*next.bucket;
    if(next.ordering_address>=in.packet&&next.ordering_address<in.packet+32)return fail("Untextured packet aliases its ordering head");
    next.ordering_head=in.ordering_head;next.packet_bytes=odd?24:semi?28:16;next.next_packet=in.packet+next.packet_bytes;
    next.writes_blend=!odd&&semi;next.inherits_blend=odd&&semi;
    const auto emit=[&](std::uint32_t pc,unsigned off,unsigned n,std::uint32_t v){next.writes.push_back({pc,in.packet+off,v,n});for(unsigned j=0;j<n;++j){next.bytes[off+j]=std::uint8_t(v>>(8*j));next.known.set(off+j);}};
    const auto link=[&](std::uint32_t pcTag,std::uint32_t pcHead,unsigned offset){
        emit(pcTag,offset,4,std::uint32_t(next.bytes[offset+3])<<24|(next.ordering_head&0xffffffu));
        next.ordering_head=(next.ordering_head&0xff000000u)|((in.packet+offset)&0xffffffu);
        next.writes.push_back({pcHead,next.ordering_address,next.ordering_head,4});
    };
    for(unsigned c=0;c<3;++c)emit((odd?0x50820u:0x50974u)+12*c,4+c,1,record.bytes[0x31+c]);
    if(odd){
        const auto x=in.xy&65535u,y=in.xy>>16;emit(0x50844,8,4,in.xy);
        emit(0x50850,16,2,x);emit(0x50858,14,2,y);emit(0x50860,20,2,x+side);emit(0x50864,12,2,x+side);emit(0x50868,22,2,y+side);emit(0x5086c,18,2,y+side);
        emit(0x508b0,3,1,5);emit(0x508b8,7,1,0x28);if(semi)emit(0x508d0,7,1,0x2a);
        link(screen?0x50904:0x50948,screen?0x5091c:0x5095c,0);
    }else{
        emit(0x50994,12,2,side);emit(0x50998,14,2,side);emit(0x5099c,8,4,in.xy);
        emit(semi?0x50a90:0x509ec,3,1,3);emit(semi?0x50a98:0x509f4,7,1,semi?0x62:0x60);
        link(screen?(semi?0x50acc:0x50a28):(semi?0x50b10:0x50a6c),screen?(semi?0x50ae4:0x50a40):(semi?0x50b24:0x50a80),0);
        if(semi){
            emit(0x5d14c,19,1,2);emit(0x5d168,20,4,0xe1000328);emit(0x5d1c0,24,4,0);
            link(screen?0x50b74:0x50bb8,screen?0x50b8c:0x50bcc,16);
        }
    }
    out=std::move(next);error.clear();return true;
}
}
