#pragma once
#include "native-draw-env-packet.h"
#include <algorithm>
namespace hp1native {
class NativeDisplayEnvProfile {
    bool ready_=false;
    std::array<std::uint16_t,20> ranges_{};std::array<std::uint8_t,5> steps_{};
    friend bool prepare_native_display_env(const std::filesystem::path&,NativeDisplayEnvProfile&,std::string&);
public:
    bool ready()const noexcept{return ready_;}
    std::uint16_t range(unsigned i)const noexcept{return ranges_[i];}
    unsigned step(unsigned i)const noexcept{return steps_[i];}
};
inline bool prepare_native_display_env(const std::filesystem::path& gam,NativeDisplayEnvProfile& out,std::string& error){
    std::ifstream f(gam,std::ios::binary);NativeDisplayEnvProfile next;
    for(const auto& span:std::array<std::array<std::uint64_t,3>,3>{{{{0x593d8,1272,5622075977082348549ull}},{{0x5d1fc,16,1277168279681012648ull}},{{0x6fc84,45,8721554267073519909ull}}}}){
        f.seekg(std::streamoff(span[0]-0xf800));std::uint64_t hash=14695981039346656037ull;
        for(unsigned i=0;i<span[1];++i){const auto c=f.get();if(c<0){error="Display environment source truncated";return false;}const auto b=std::uint8_t(c);hash=(hash^b)*1099511628211ull;
            if(span[0]==0x6fc84){if(i<40)next.ranges_[i/2]|=std::uint16_t(b)<<(8*(i%2));else next.steps_[i-40]=b;}}
        if(hash!=span[2]){error="Display environment source differs";return false;}
    }
    next.ready_=true;out=next;error.clear();return true;
}
struct NativeDisplayEnvInput {
    std::uint32_t environment=0;
    std::array<std::uint8_t,20> bytes{},cache{};std::bitset<20> known,cache_known;
    std::uint32_t video_mode=0,driver_table=0,control_callback=0;
    unsigned sdk_debug=0;std::uint8_t reverse=0;
    bool video_known=false,driver_known=false,sdk_debug_known=false,reverse_known=false;
    // Normal5A7C8 GPU-control leaf does not mutate/reenter these CPU owners.
    bool quiescent_known=false,quiescent=false;
};
struct NativeDisplayControlRequest {std::uint32_t pc=0,target=0,command=0;};
struct NativeDisplayEnvEvent {enum Kind{Store,Control,CacheCopy}kind=Store;unsigned index=0;};
struct NativeDisplayEnvPlan {
    std::array<std::uint8_t,20> bytes{},cache{};std::bitset<20> known,cache_known;
    std::vector<NativeDrawEnvPacketWrite> writes;std::vector<NativeDisplayControlRequest> controls;
    std::vector<NativeDisplayEnvEvent> events;
    bool mode_changed=false,ranges_changed=false;
    std::uint32_t returned=0,copy_source=0,copy_target=0;unsigned copy_bytes=0;
};
// Complete normal-debug SDK593D8..598D0 CPU protocol. Control requests must
// execute in event order before the final20-byte cache publication. This is
// not a GPU/backend acknowledgement. Display cache6FC1C is a distinct owner
// from DRAWENV6FBC0 and the service chain6FC5C/6FC70.
inline bool plan_native_display_env(const NativeDisplayEnvProfile& profile,const NativeDisplayEnvInput& in,NativeDisplayEnvPlan& out,std::string& error){
    const auto fail=[&](const char* s){error=s;return false;};
    if(!profile.ready()||!in.driver_known||in.driver_table!=0x6fb68||in.control_callback!=0x5a7c8||
       !in.sdk_debug_known||in.sdk_debug>=2||!in.quiescent_known||!in.quiescent)return fail("Display environment requires observed normal/quiescent SDK driver");
    if(!in.environment||(in.environment&3u)||std::uint64_t(in.environment)+20>0x100000000ull||
       (in.environment<0x6fc30u&&std::uint64_t(in.environment)+20>0x6fc1cu))return fail("Display environment native extent/cache alias not admitted");
    try {
        NativeDisplayEnvPlan next;next.bytes=in.bytes;next.known=in.known;next.cache=in.cache;next.cache_known=in.cache_known;
        const auto read=[&](bool cached,unsigned at,unsigned n){const auto& b=cached?next.cache:next.bytes;const auto& k=cached?next.cache_known:next.known;std::uint32_t v=0;
            for(unsigned j=0;j<n;++j){if(at+j>=20||!k.test(at+j))throw "Display environment consumed byte unknown";v|=std::uint32_t(b[at+j])<<(8*j);}return v;};
        const auto half=[&](unsigned at){return native_draw_env_detail::signed16(read(false,at,2));};
        const auto store=[&](std::uint32_t pc,unsigned at,std::uint8_t value){next.writes.push_back({pc,in.environment+at,value,1});next.bytes[at]=value;next.known.set(at);next.events.push_back({NativeDisplayEnvEvent::Store,unsigned(next.writes.size()-1)});};
        const auto control=[&](std::uint32_t pc,std::uint32_t command){next.controls.push_back({pc,in.control_callback,command});next.events.push_back({NativeDisplayEnvEvent::Control,unsigned(next.controls.size()-1)});};
        const auto video=[&](){if(!in.video_known)throw "Display environment consumed video mode unknown";const auto v=in.video_mode&255u;if(v>1)throw "Display environment video lookup outside owned two-mode table";return v;};
        const auto width_index=[&](){const auto w=half(4);return w<281?0u:w<353?1u:w<401?2u:w<561?3u:4u;};
        control(0x59454,0x05000000u|(read(false,0,2)&1023u)|((read(false,2,2)&1023u)<<10));
        bool same=read(true,16,4)==read(false,16,4);
        for(unsigned at=0;same&&at<8;at+=2)same=read(true,at,2)==read(false,at,2);
        if(!same){
            next.mode_changed=true;const auto v=video();store(0x594d8,18,std::uint8_t(v));
            std::uint32_t command=0x08000000u;if(v==1)command|=8;
            if(read(false,17,1)){command|=16;}if(read(false,16,1)){command|=32;}
            if(!in.reverse_known){throw "Display environment consumed reverse flag unknown";}if(in.reverse){command|=128;}
            const auto index=width_index();command|=index==2?64:index==3?2:index==4?3:index;
            if(half(6)>=(v?289:257))command|=0x24;
            control(0x595ac,command);store(0x595b8,18,8);
        }
        same=true;for(unsigned at=8;same&&at<16;at+=2)same=read(true,at,2)==read(false,at,2);
        if(!same||read(false,18,1)==8){
            next.ranges_changed=true;const auto v=video();store(0x5963c,18,std::uint8_t(v));
            const auto index=width_index(),step=profile.step(index);const auto table=(v*5+index)*2;
            const auto start=std::int32_t(profile.range(table)),delta=std::int32_t(profile.range(table+1))-start;
            auto left=start+half(8)*std::int32_t(step);const auto width=half(12);
            const auto product=delta*width;
            const auto scaled=width?(product>=0?product/256:-((-product+255)/256)):delta;
            auto right=left+scaled;auto top=half(10)+(v?19:16),bottom=top+(half(14)?half(14):240);
            // Signed comparisons reproduce the SDK's asymmetric clamp paths.
            left=std::max(v?540:500,std::min(v?3220:3250,left));
            right=right<left+4*std::int32_t(step)?left+4*std::int32_t(step):std::min(v?3260:3290,right);
            top=std::max(v?19:16,std::min(v?303:257,top));
            bottom=bottom<top+2?top+2:std::min(v?305:258,bottom);
            control(0x5986c,0x06000000u|(std::uint32_t(left)&4095u)|((std::uint32_t(right)&4095u)<<12));
            control(0x59898,0x07000000u|(std::uint32_t(top)&1023u)|((std::uint32_t(bottom)&1023u)<<10));
        }
        next.copy_source=in.environment;next.copy_target=0x6fc1c;next.copy_bytes=20;next.returned=in.environment;
        next.cache=next.bytes;next.cache_known=next.known;next.events.push_back({NativeDisplayEnvEvent::CacheCopy,0});
        out=std::move(next);error.clear();return true;
    }catch(const char* s){return fail(s);}catch(const std::bad_alloc&){return fail("Display environment allocation refused before publication");}
}
}
