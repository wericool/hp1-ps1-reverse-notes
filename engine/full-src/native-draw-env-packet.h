#pragma once
#include <array>
#include <bitset>
#include <cstdint>
#include <filesystem>
#include <fstream>
#include <new>
#include <string>
#include <type_traits>
#include <utility>
#include <vector>
namespace hp1native {
namespace native_draw_env_detail {
inline std::int32_t signed16(std::uint32_t v)noexcept{return(v&0x8000u)?std::int32_t(v&65535u)-65536:std::int32_t(v&65535u);}
inline std::uint32_t clamp_axis(std::uint32_t raw,std::uint16_t limit,bool known,bool& consumed){
    const auto v=signed16(raw);if(v<0){return 0;}
    if(!known){throw "Draw environment consumed SDK dimension unknown";}consumed=true;
    return v>signed16(limit)-1?std::uint32_t(limit)-1u:raw;
}
inline std::uint32_t offset_command(std::uint32_t x,std::uint32_t y)noexcept{return 0xe5000000u|(x&2047u)|((y&2047u)<<11);}
}
class NativeDrawEnvPacketProfile {
    bool ready_=false;
    friend bool prepare_native_draw_env_packet(const std::filesystem::path&,NativeDrawEnvPacketProfile&,std::string&);
public:bool ready()const noexcept{return ready_;}
};
inline bool prepare_native_draw_env_packet(const std::filesystem::path& gam,NativeDrawEnvPacketProfile& out,std::string& error){
    std::ifstream f(gam,std::ios::binary);f.seekg(0x59b88-0xf800);std::uint64_t hash=14695981039346656037ull;
    for(unsigned i=0;i<0x45c;++i){const auto b=f.get();if(b<0){error="Draw environment packet source truncated";return false;}hash=(hash^std::uint8_t(b))*1099511628211ull;}
    if(hash!=7348513440935532ull){error="Draw environment packet source differs";return false;}
    NativeDrawEnvPacketProfile next;next.ready_=true;out=next;error.clear();return true;
}
struct NativeDrawEnvPacketInput {
    std::uint32_t environment=0;
    std::array<std::uint8_t,92> bytes{};std::bitset<92> known;
    std::uint16_t width_limit=0,height_limit=0; // Actual SDK6FBB4/6FBB6, not window dimensions.
    bool width_limit_known=false,height_limit_known=false;
};
struct NativeDrawEnvPacketWrite {std::uint32_t pc=0,address=0,value=0;unsigned width=0;};
struct NativeDrawEnvPacketPlan {
    std::array<std::uint8_t,92> bytes{};std::bitset<92> known;
    std::vector<NativeDrawEnvPacketWrite> writes;
    unsigned command_words=0;bool width_limit_read=false,height_limit_read=false;
    bool background=false,tile_clear=false;
};
// Actual59B88..59DF8 with59DF8/59E18/59EB0/59F48/59F64 helpers.
// Admits the real PutDrawEnv in-place destination env+28 only. No hardware
// reset/display/submit, SDK-global publication or live frame history implied.
inline bool plan_native_draw_env_packet(const NativeDrawEnvPacketProfile& profile,const NativeDrawEnvPacketInput& in,
    NativeDrawEnvPacketPlan& out,std::string& error){
    const auto fail=[&](const char* s){error=s;return false;};
    if(!profile.ready()||!in.environment||(in.environment&3u)||std::uint64_t(in.environment)+92>0x200000u){
        return fail("Draw environment packet requires proved source and owned aligned native environment");
    }
    try {
        NativeDrawEnvPacketPlan next;next.bytes=in.bytes;next.known=in.known;
        const auto read=[&](unsigned at,unsigned n){std::uint32_t value=0;for(unsigned i=0;i<n;++i){
            if(!in.known.test(at+i)){throw "Draw environment consumed byte unknown";}value|=std::uint32_t(in.bytes[at+i])<<(8*i);
        }return value;};
        const auto clamp=[&](std::uint32_t raw,bool width){return width?
            native_draw_env_detail::clamp_axis(raw,in.width_limit,in.width_limit_known,next.width_limit_read):
            native_draw_env_detail::clamp_axis(raw,in.height_limit,in.height_limit_known,next.height_limit_read);};
        const auto emit=[&](std::uint32_t pc,unsigned at,unsigned n,std::uint32_t value){
            next.writes.push_back({pc,in.environment+28+at,value,n});
            for(unsigned i=0;i<n;++i){next.bytes[28+at+i]=std::uint8_t(value>>(8*i));next.known.set(28+at+i);}
        };
        const auto x=read(0,2),y=read(2,2),w=read(4,2),h=read(6,2);
        const auto left=clamp(x,true),top=clamp(y,false);
        emit(0x59bb0,4,4,0xe3000000u|(left&1023u)|((top&1023u)<<10));
        const auto right=clamp((x+w-1u)&65535u,true),bottom=clamp((y+h-1u)&65535u,false);
        emit(0x59be8,8,4,0xe4000000u|(right&1023u)|((bottom&1023u)<<10));
        const auto ox=read(8,2),oy=read(10,2);
        emit(0x59bfc,12,4,native_draw_env_detail::offset_command(ox,oy));
        const auto draw=read(0x17,1),dither=read(0x16,1),tpage=read(0x14,2);
        emit(0x59c1c,16,4,0xe1000000u|(dither?0x200u:0)|(draw?0x400u:0)|(tpage&0x9ffu));
        const auto tx=read(12,1)>>3,ty=read(14,1)>>3;
        const auto tw=((0u-read(16,2))&255u)>>3,th=((0u-read(18,2))&255u)>>3;
        emit(0x59c20,20,4,0xe2000000u|(ty<<15)|(tx<<10)|(th<<5)|tw);
        emit(0x59c28,24,4,0xe6000000u);
        next.background=read(0x18,1)!=0;next.command_words=6;
        if(next.background){
            const auto cw=std::uint16_t(clamp(w,true)),ch=std::uint16_t(clamp(h,false));
            next.tile_clear=(x&63u)||(cw&63u);
            const auto colour=read(0x19,1)|(read(0x1a,1)<<8)|(read(0x1b,1)<<16);
            if(next.tile_clear){
                emit(0x59d64,28,4,0x60000000u|colour);
                emit(0x59d70,32,4,((x-ox)&65535u)|(((y-oy)&65535u)<<16));
                emit(0x59d80,36,4,std::uint32_t(cw)|(std::uint32_t(ch)<<16));
            }else{
                emit(0x59dc0,28,4,0x02000000u|colour);emit(0x59dcc,32,4,x|(y<<16));
                emit(0x59dd8,36,4,std::uint32_t(cw)|(std::uint32_t(ch)<<16));
            }
            next.command_words=9;
        }
        emit(0x59de0,3,1,next.command_words);
        static_assert(std::is_nothrow_move_assignable_v<NativeDrawEnvPacketPlan>);
        out=std::move(next);error.clear();return true;
    }catch(const char* s){return fail(s);}catch(const std::bad_alloc&){return fail("Draw environment packet planning allocation refused before publication");}
}
class NativeDrawEnvPublishProfile {
    bool ready_=false;NativeDrawEnvPacketProfile packet_;
    friend bool prepare_native_draw_env_publish(const std::filesystem::path&,NativeDrawEnvPublishProfile&,std::string&);
public:
    bool ready()const noexcept{return ready_;}
    const NativeDrawEnvPacketProfile& packet()const noexcept{return packet_;}
};
inline bool prepare_native_draw_env_publish(const std::filesystem::path& gam,NativeDrawEnvPublishProfile& out,std::string& error){
    NativeDrawEnvPublishProfile next;if(!prepare_native_draw_env_packet(gam,next.packet_,error)){return false;}
    std::ifstream f(gam,std::ios::binary);
    for(const auto& span:std::array<std::array<std::uint64_t,3>,2>{{{{0x59318,192,8990719170574337615ull}},{{0x5fd48,12,386675028455052047ull}}}}){
        f.seekg(std::streamoff(span[0]-0xf800));std::uint64_t hash=14695981039346656037ull;
        for(unsigned i=0;i<span[1];++i){const auto b=f.get();if(b<0){error="Draw environment publisher source truncated";return false;}hash=(hash^std::uint8_t(b))*1099511628211ull;}
        if(hash!=span[2]){error="Draw environment publisher source differs";return false;}
    }
    next.ready_=true;out=next;error.clear();return true;
}
struct NativeDrawEnvPublishInput {
    NativeDrawEnvPacketInput environment;
    bool sdk_debug_known=false,normal_driver_known=false;
    unsigned sdk_debug=0;
    std::uint32_t driver_table=0,queue_callback=0,dma_callback=0;
};
struct NativeDrawEnvPublishPlan {
    NativeDrawEnvPacketPlan environment;
    std::array<std::uint8_t,92> cached_environment{};std::bitset<92> cached_known;
    std::uint32_t returned=0,submit_callback=0,submit_packet=0;
    unsigned submit_bytes=0,copy_bytes=0;
    std::uint32_t copy_source=0,copy_target=0;
};
// Complete normal-debug59318..593D8 CPU protocol. The native platform must
// consume the returned DMA submission REQUEST before the following memcpy
// publication. This plan is NOT proof that a GPU queue/DMA/BIOS ran or passed.
inline bool plan_native_draw_env_publish(const NativeDrawEnvPublishProfile& profile,const NativeDrawEnvPublishInput& in,
    NativeDrawEnvPublishPlan& out,std::string& error){
    const auto fail=[&](const char* s){error=s;return false;};const auto base=in.environment.environment;
    if(!profile.ready()||!in.sdk_debug_known||in.sdk_debug>=2||!in.normal_driver_known||
       in.driver_table!=0x6fb68||in.queue_callback!=0x5a8c0||in.dma_callback!=0x5a824){
        return fail("Draw environment publisher requires observed normal SDK debug/driver table; diagnostic printf is not admitted");
    }
    if(std::uint64_t(base)<0x6fc1cu&&std::uint64_t(base)+92>0x6fbc0u){return fail("Draw environment input aliases SDK cache owner");}
    try {
        NativeDrawEnvPublishPlan next;
        if(!plan_native_draw_env_packet(profile.packet(),in.environment,next.environment,error)){return false;}
        const auto tag=(next.environment.command_words<<24)|0xffffffu;
        next.environment.writes.push_back({0x59394,base+28,tag,4});
        for(unsigned i=0;i<4;++i){next.environment.bytes[28+i]=std::uint8_t(tag>>(8*i));next.environment.known.set(28+i);}
        next.returned=base;next.submit_callback=0x5a824;next.submit_packet=base+28;next.submit_bytes=64;
        next.copy_source=base;next.copy_target=0x6fbc0;next.copy_bytes=92;
        next.cached_environment=next.environment.bytes;next.cached_known=next.environment.known;
        static_assert(std::is_nothrow_move_assignable_v<NativeDrawEnvPublishPlan>);
        out=std::move(next);error.clear();return true;
    }catch(const std::bad_alloc&){return fail("Draw environment publish planning allocation refused before publication");}
}
}
