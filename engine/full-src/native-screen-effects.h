#pragma once
#include "native-finu-glyph.h"
namespace hp1native {
struct NativeScreenEffectsState {
    bool initialized=false,cooldown_known=false;
    std::uint8_t cooldown=0;
    std::uint32_t latch=0,e04=0,e08=0;
    std::uint32_t options_callback=0;bool options_known=false;
};
class NativeScreenEffectsProfile {
    bool ready_=false;NativeScreenEffectsState initial_;
    friend bool prepare_native_screen_effects(const std::filesystem::path&,NativeScreenEffectsProfile&,std::string&);
public:bool ready()const noexcept{return ready_;}
    const NativeScreenEffectsState& initial()const noexcept{return initial_;}
};
inline bool prepare_native_screen_effects(const std::filesystem::path& gam,NativeScreenEffectsProfile& out,std::string& error){
    std::ifstream f(gam,std::ios::binary);if(!f){error="Screen effects source unavailable";return false;}
    const std::array<std::array<std::uint64_t,3>,9> spans{{
        {{0x28388,0x16c,3775057498013336800ull}},{{0x300e4,0x1cc,17033125322855457686ull}},
        {{0x302b0,0xe4,10549337290699050609ull}},{{0x30394,0x104,8479606631349326416ull}},
        {{0x26678,8,13329254101333320574ull}},{{0x5d138,0xa0,13336057173350408620ull}},
        {{0x782b4,4,5558979605539197941ull}},{{0x783fc,8,12161962213042174405ull}},{{0x789c4,4,5558979605539197941ull}}}};
    NativeScreenEffectsProfile next;
    for(const auto& span:spans){f.seekg(std::streamoff(span[0]-0xf800));std::uint64_t h=14695981039346656037ull;std::uint32_t value=0;
        for(unsigned j=0;j<span[1];++j){const auto c=f.get();if(c<0){error="Screen effects source truncated";return false;}h=(h^std::uint8_t(c))*1099511628211ull;
            if(span[0]==0x782b4)value|=std::uint32_t(std::uint8_t(c))<<(8*j);
            if(span[0]==0x789c4)next.initial_.options_callback|=std::uint32_t(std::uint8_t(c))<<(8*j);
            if(span[0]==0x783fc){if(j<4)next.initial_.e04|=std::uint32_t(std::uint8_t(c))<<(8*j);else next.initial_.e08|=std::uint32_t(std::uint8_t(c))<<(8*(j-4));}}
        if(h!=span[2]){error="Screen effects source differs";return false;}if(span[0]==0x782b4)next.initial_.latch=value;
    }
    next.initial_.initialized=next.initial_.options_known=true;next.ready_=true;out=next;error.clear();return true;
}
// Only the real fresh-level caller2667C may establish the BSS cooldown.
// Process CBC/E04/E08 remain live across scene loads.
inline bool enter_native_screen_effects_level(const NativeScreenEffectsProfile& profile,bool fresh_level_returned,NativeScreenEffectsState& state,std::string& error){
    if(!profile.ready()||!fresh_level_returned||!state.initialized){error="Screen effects entry requires actual fresh source level return";return false;}
    state.cooldown=0;state.cooldown_known=true;error.clear();return true;
}
struct NativeScreenEffectsInput {
    NativeScreenEffectsState state;
    std::uint32_t mode=0,control=0,ba88=0,flags_77620=0,fade_callback=0,options_callback=0,framebuffer_select=0;
    bool mode_known=false,control_known=false,ba88_known=false,flags_known=false,fade_known=false,options_known=false,framebuffer_known=false;
    // 30394's prefix and HUD are separate, already composed owners.
    bool include_after_hud=false;
    FinuRegion packet;
    unsigned index=0;std::uint32_t table=0,cursor=0,head0=0,head3=0;
};
struct NativeScreenEffectsPlan {
    NativeScreenEffectsState state;FinuRegion packet;std::vector<FinuWrite> writes;
    std::uint32_t cursor=0,head0=0,head3=0,scratch_gp_be8=0;
    unsigned packets=0;bool options_call=false,tint=false,feedback=false,e04_e08_cleared=false;
    std::array<std::uint32_t,2> feedback_commands{};unsigned feedback_index=0;
};
namespace native_screen_effects_detail {
inline void scalar(NativeScreenEffectsPlan& p,unsigned pc,unsigned address,std::uint32_t value,unsigned width){p.writes.push_back({pc,address,value,width});}
inline void put(NativeScreenEffectsPlan& p,unsigned pc,unsigned address,std::uint32_t value,unsigned width){
    native_finu_detail::put(p.packet,address-p.packet.coordinate,value,width,pc,p.writes);
}
inline bool backing(const NativeScreenEffectsInput& in,unsigned count,std::string& error){
    if(in.index>1||in.table!=0x7f1a0+4096*in.index||in.cursor%4||in.packet.coordinate%4||in.cursor<in.packet.coordinate||in.packet.bytes.size()!=in.packet.known.size()||
       std::uint64_t(in.cursor)+count>std::uint64_t(in.packet.coordinate)+in.packet.bytes.size()||std::uint64_t(in.packet.coordinate)+in.packet.bytes.size()>0x200000){error="Screen effects actual packet/OT backing unavailable";return false;}return true;
}
inline void tint(NativeScreenEffectsPlan& p,const NativeScreenEffectsInput& in){
    const auto a=p.cursor;const auto put=[&](unsigned pc,unsigned at,unsigned value,unsigned width){native_screen_effects_detail::put(p,pc,a+at,value,width);};
    scalar(p,0x283bc,0x781e0,a,4);put(0x283c0,3,3,1);put(0x283cc,7,0x62,1);
    put(0x283d8,8,0,2);put(0x283e4,10,0,2);put(0x283f0,12,512,2);put(0x283fc,14,256,2);
    put(0x28408,4,160,1);put(0x28414,5,160,1);put(0x28420,6,96,1);
    put(0x28448,0,0x03000000|(p.head0&0xffffff),4);p.head0=(p.head0&0xff000000)|(a&0xffffff);scalar(p,0x28460,in.table,p.head0,4);
    scalar(p,0x28474,0x781e0,a+16,4);
    put(0x5d14c,19,2,1);put(0x5d168,20,0xe1000348,4);put(0x5d1c0,24,0,4);
    put(0x284a0,16,0x02000000|(p.head0&0xffffff),4);p.head0=(p.head0&0xff000000)|((a+16)&0xffffff);scalar(p,0x284b8,in.table,p.head0,4);
    p.cursor+=28;p.scratch_gp_be8=p.cursor;scalar(p,0x284d4,0x781e0,p.cursor,4);scalar(p,0x284d8,0x78e80+in.index*4,p.cursor,4);p.packets+=2;p.tint=true;
}
inline void feedback(NativeScreenEffectsPlan& p,const NativeScreenEffectsInput& in){
    const auto a=p.cursor;const auto put=[&](unsigned pc,unsigned at,unsigned value,unsigned width){native_screen_effects_detail::put(p,pc,a+at,value,width);};
    // Exact signed SRA then byte stores; arithmetic must retain wraparound.
    auto amount=std::uint32_t(std::int32_t(in.ba88)>>12);if((in.flags_77620&16)&&!amount)amount=4;
    const auto opposite=~amount;const unsigned page=in.framebuffer_select?0x110:0x100;
    put(0x30174,20,255,1);put(0x30178,36,255,1);put(0x30184,3,9,1);put(0x30190,7,0x2e,1);
    put(0x30194,12,amount,1);put(0x30198,13,amount,1);put(0x3019c,21,amount,1);put(0x301a0,28,amount,1);put(0x301a4,29,opposite,1);put(0x301a8,37,opposite,1);
    put(0x301ac,8,0,2);put(0x301b0,10,0,2);put(0x301b4,16,256,2);put(0x301b8,18,0,2);put(0x301bc,24,0,2);put(0x301c0,26,255,2);put(0x301c4,32,256,2);put(0x301c8,34,255,2);
    put(0x301cc,6,128,1);put(0x301d0,5,128,1);put(0x301d4,4,128,1);put(0x301d8,14,0,2);put(0x301dc,22,page,2);
    put(0x301f0,0,0x09000000|(p.head3&0xffffff),4);p.head3=(p.head3&0xff000000)|(a&0xffffff);scalar(p,0x30204,in.table+12,p.head3,4);
    put(0x30208,43,9,1);put(0x3020c,47,0x2e,1);put(0x30210,52,0,1);put(0x30214,53,amount,1);put(0x30220,60,opposite,1);put(0x30224,61,amount,1);put(0x30228,68,0,1);put(0x3022c,69,opposite,1);put(0x30230,76,opposite,1);put(0x30234,77,opposite,1);
    put(0x30238,48,256,2);put(0x3023c,50,0,2);put(0x30240,56,511,2);put(0x30244,58,0,2);put(0x30248,64,256,2);put(0x3024c,66,255,2);put(0x30250,72,511,2);put(0x30254,74,255,2);
    put(0x30258,46,128,1);put(0x3025c,45,128,1);put(0x30260,44,128,1);put(0x30264,54,0,2);put(0x30268,62,page|4,2);
    put(0x30284,40,0x09000000|(p.head3&0xffffff),4);p.head3=(p.head3&0xff000000)|((a+40)&0xffffff);scalar(p,0x302a4,in.table+12,p.head3,4);
    p.cursor+=80;scalar(p,0x302ac,0x78e80+in.index*4,p.cursor,4);p.packets+=2;p.feedback=true;
    p.feedback_commands={a+4,a+44};p.feedback_index=in.framebuffer_select?1:0;
}
}
inline bool plan_native_screen_effects(const NativeScreenEffectsProfile& profile,const NativeScreenEffectsInput& in,NativeScreenEffectsPlan& out,std::string& error){
    if(!profile.ready()||!in.state.initialized||!in.state.cooldown_known||!in.mode_known||!in.control_known){error="Screen effects source/state/mode/control unknown";return false;}
    try{NativeScreenEffectsPlan p;p.state=in.state;p.packet=in.packet;p.cursor=in.cursor;p.head0=in.head0;p.head3=in.head3;
        using namespace native_screen_effects_detail;
        if(in.include_after_hud&&in.mode==3){if(!in.control){p.state.e04=p.state.e08=0;p.e04_e08_cleared=true;scalar(p,0x30478,0x783fc,0,4);scalar(p,0x3047c,0x78400,0,4);}
            else if(in.control!=2){if(!in.options_known){error="30394 options callback789C4 unknown";return false;}p.options_call=in.options_callback==0;if(!backing(in,28,error))return false;tint(p,in);}}
        if(p.state.cooldown){--p.state.cooldown;scalar(p,0x302cc,0x7d2d8,p.state.cooldown,1);}
        if(in.control){p.state.cooldown=2;scalar(p,0x302e8,0x7d2d8,2,1);}
        if(in.mode==3){if(!in.ba88_known){error="302B0 consumed BA88 unknown";return false;}
            bool enabled=in.ba88!=0;if(!enabled){if(!in.flags_known){error="302B0 consumed77620 unknown";return false;}enabled=(in.flags_77620&16)!=0;}
            if(enabled){if(!in.fade_known){error="302B0 consumed789CC unknown";return false;}
                if(in.fade_callback){p.state.latch=0;scalar(p,0x30380,0x782b4,0,4);}
                else if(!p.state.cooldown){if(!p.state.latch){p.state.latch=1;scalar(p,0x30374,0x782b4,1,4);}
                    else{if(!in.flags_known||!in.framebuffer_known){error="300E4 consumed image flags/framebuffer select unknown";return false;}
                        auto source=in;source.cursor=p.cursor;if(!backing(source,80,error))return false;feedback(p,in);}}}}
        out=std::move(p);error.clear();return true;
    }catch(const std::exception& ex){error=std::string("Screen effects: ")+ex.what();return false;}
}
}
