#pragma once
#include "native-draw-env-packet.h"
namespace hp1native {
class NativeGraphicsLayoutProfile {
    bool ready_=false;NativeDrawEnvPacketProfile packet_;
    friend bool prepare_native_graphics_layout(const std::filesystem::path&,NativeGraphicsLayoutProfile&,std::string&);
public:bool ready()const noexcept{return ready_;}
};
inline bool prepare_native_graphics_layout(const std::filesystem::path& gam,NativeGraphicsLayoutProfile& out,std::string& error){
    NativeGraphicsLayoutProfile next;if(!prepare_native_draw_env_packet(gam,next.packet_,error)){return false;}
    std::ifstream f(gam,std::ios::binary);
    for(const auto& span:std::array<std::array<std::uint64_t,3>,5>{{
        {{0x11230,524,15215580029679581248ull}},{{0x5b538,180,7466599719776593088ull}},
        {{0x5d238,60,16748320029851554240ull}},{{0x598d0,192,16999246936942778534ull}},{{0x5d1fc,16,1277168279681012648ull}}}}){
        f.seekg(std::streamoff(span[0]-0xf800));std::uint64_t hash=14695981039346656037ull;
        for(unsigned i=0;i<span[1];++i){const auto b=f.get();if(b<0){error="Graphics layout source truncated";return false;}hash=(hash^std::uint8_t(b))*1099511628211ull;}
        if(hash!=span[2]){error="Graphics layout source differs";return false;}
    }
    next.ready_=true;out=next;error.clear();return true;
}
struct NativeGraphicsLayoutState {
    static constexpr std::uint32_t base=0x78b88;
    std::array<std::uint8_t,0x170> bytes{};std::bitset<0x170> known;
};
struct NativeGraphicsLayoutInput {
    NativeGraphicsLayoutState before;
    std::uint32_t width=0,height=0,video_mode=0,display_x=0,display_y=0;
    std::uint8_t rgb24=0;
    bool dimensions_known=false,video_mode_known=false,display_known=false;
    // Current source rectangles77834,7783C,77824,7782C, in that order.
    // They are caller-owned current values, NOT repeatedly reloaded image defaults.
    std::array<std::uint8_t,32> rectangles{};std::bitset<32> rectangle_known;
    std::uint16_t width_limit=0,height_limit=0;
    bool width_limit_known=false,height_limit_known=false;
};
struct NativeGraphicsLayoutPlan {
    NativeGraphicsLayoutState after;
    std::vector<NativeDrawEnvPacketWrite> writes;
    bool width_limit_read=false,height_limit_read=false;
    unsigned next_source_address=0x1143c; // Before existing111CC colour helper.
};
// Pure CPU layout11288..1143C, using original11230 argument truncation and
// double-buffer separation arithmetic; SDK598D0/59950/5B538/5D238 included.
// Platform reset/video setup BEFORE11288 must already be authenticated. Stops
// BEFORE111CC,59318,display/frame flips and submission; no startup receipt is
// manufactured. Preserves unknown packet links/padding and all unowned globals.
inline bool plan_native_graphics_layout(const NativeGraphicsLayoutProfile& profile,const NativeGraphicsLayoutInput& in,
    NativeGraphicsLayoutPlan& out,std::string& error){
    const auto fail=[&](const char* s){error=s;return false;};
    if(!profile.ready()||!in.dimensions_known||!in.video_mode_known||!in.display_known){return fail("Graphics layout requires proved source and current arguments/video/display");}
    try {
        NativeGraphicsLayoutPlan next;next.after=in.before;
        const auto read=[&](std::uint32_t address,unsigned n){const auto at=address-NativeGraphicsLayoutState::base;std::uint32_t v=0;
            for(unsigned i=0;i<n;++i){if(at+i>=next.after.bytes.size()||!next.after.known.test(at+i)){throw "Graphics layout consumed current owned byte unknown";}v|=std::uint32_t(next.after.bytes[at+i])<<(8*i);}return v;};
        const auto emit=[&](std::uint32_t pc,std::uint32_t address,unsigned n,std::uint32_t value){
            const auto at=address-NativeGraphicsLayoutState::base;if(at+n>next.after.bytes.size()){throw "Graphics layout store outside owner";}
            next.writes.push_back({pc,address,value,n});for(unsigned i=0;i<n;++i){next.after.bytes[at+i]=std::uint8_t(value>>(8*i));next.after.known.set(at+i);}
        };
        const auto axis=[&](std::uint32_t raw,bool width){return width?
            native_draw_env_detail::clamp_axis(raw,in.width_limit,in.width_limit_known,next.width_limit_read):
            native_draw_env_detail::clamp_axis(raw,in.height_limit,in.height_limit_known,next.height_limit_read);};
        const auto area=[&](std::uint32_t target,const std::array<std::uint32_t,4>& r){
            emit(0x598ec,target+3,1,2);
            emit(0x59900,target+4,4,0xe3000000u|(axis(r[0],true)&1023u)|((axis(r[1],false)&1023u)<<10));
            emit(0x59938,target+8,4,0xe4000000u|(axis((r[0]+r[2]-1)&65535u,true)&1023u)|((axis((r[1]+r[3]-1)&65535u,false)&1023u)<<10));
        };
        for(unsigned i=0;i<4;++i){std::array<std::uint32_t,4> r{};
            for(unsigned j=0;j<8;++j){const auto at=8*i+j;if(!in.rectangle_known.test(at)){throw "Graphics layout current source rectangle unknown";}r[j/2]|=std::uint32_t(in.rectangles[at])<<(8*(j%2));}
            area(0x78b88+12*i,r);
        }
        const auto width=in.width&65535u,height=in.height&65535u,separation=height==512?0u:256u;
        const auto draw=[&](std::uint32_t target,std::uint32_t y){
            emit(0x5b570,target,2,0);emit(0x5b574,target+2,2,y);emit(0x5b578,target+4,2,width);
            for(unsigned i=0;i<4;++i){emit(0x5b57c+4*i,target+12+2*i,2,0);}
            for(unsigned i=0;i<3;++i){emit(0x5b58c+4*i,target+25+i,1,0);}
            emit(0x5b598,target+22,1,1);emit(0x5b5a0,target+6,2,height);
            emit(0x5b5b0,target+23,1,height<(in.video_mode?289u:257u));
            emit(0x5b5bc,target+8,2,0);emit(0x5b5c0,target+10,2,y);
            emit(0x5b5c4,target+20,2,10);emit(0x5b5c8,target+24,1,0);
        };
        const auto display=[&](std::uint32_t target,std::uint32_t y){
            emit(0x5d240,target,2,0);emit(0x5d244,target+2,2,y);emit(0x5d248,target+4,2,width);
            for(unsigned i=0;i<4;++i){emit(0x5d24c+4*i,target+8+2*i,2,0);}
            emit(0x5d25c,target+17,1,0);emit(0x5d260,target+16,1,0);
            emit(0x5d264,target+19,1,0);emit(0x5d268,target+18,1,0);emit(0x5d270,target+6,2,height);
        };
        draw(0x78c10,0);display(0x78bd0,separation);draw(0x78c6c,separation);display(0x78be4,0);
        const std::uint32_t targets[]{0x78bf8,0x78c04,0x78cc8,0x78cd4,0x78ce0,0x78cec};
        for(unsigned i=0;i<6;++i){const auto source=0x78c10+(i%2)*92;std::array<std::uint32_t,4> r{};
            for(unsigned j=0;j<4;++j){r[j]=read(source+2*j,2);}area(targets[i],r);
        }
        for(unsigned i=0;i<2;++i){const auto target=0x78bb8+12*i,source=0x78c18+92*i;
            emit(0x59964,target+3,1,2);const auto x=read(source,2),y=read(source+2,2);
            emit(0x59978,target+4,4,native_draw_env_detail::offset_command(x,y));emit(0x5997c,target+8,4,0);
        }
        emit(0x11408,0x78bf0,2,256);emit(0x1140c,0x78bdc,2,256);
        emit(0x11410,0x78bf2,2,256);emit(0x11414,0x78bde,2,256);
        emit(0x1141c,0x78bec,2,in.display_x&65535u);emit(0x11420,0x78bd8,2,in.display_x&65535u);
        emit(0x1142c,0x78bee,2,(in.display_y+18)&65535u);emit(0x11430,0x78bda,2,(in.display_y+18)&65535u);
        emit(0x11434,0x78bf5,1,in.rgb24);emit(0x11438,0x78be1,1,in.rgb24);
        static_assert(std::is_nothrow_move_assignable_v<NativeGraphicsLayoutPlan>);
        out=std::move(next);error.clear();return true;
    }catch(const char* s){return fail(s);}catch(const std::bad_alloc&){return fail("Graphics layout planning allocation refused before publication");}
}
}
