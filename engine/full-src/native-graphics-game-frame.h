#pragma once
#include "native-menu-palette.h"
#include "native-graphics-first-frame.h"
#include "native-graphics-first-submit.h"
namespace hp1native {
// Whole12C50 is qualified independently from1150C. Its only dynamic menu
// paths are modes2/11; modes3/8 return without reading menu/list/packet words
// for every value (including an unknown value) of byte7D40C.
class NativeGraphicsEmptyMenuProfile {
    bool ready_=false;
    friend bool prepare_native_graphics_empty_menu(const std::filesystem::path&,NativeGraphicsEmptyMenuProfile&,std::string&);
public:bool ready()const noexcept{return ready_;}
};
inline bool prepare_native_graphics_empty_menu(const std::filesystem::path& gam,NativeGraphicsEmptyMenuProfile& out,std::string& error){
    std::ifstream f(gam,std::ios::binary);f.seekg(0x12c50-0xf800);std::uint64_t hash=14695981039346656037ull;
    for(unsigned j=0;j<292;++j){const auto b=f.get();if(b<0){error="Menu12C50 source truncated";return false;}hash=(hash^std::uint8_t(b))*1099511628211ull;}
    if(hash!=574944070538350522ull){error="Menu12C50 source differs";return false;}
    NativeGraphicsEmptyMenuProfile next;next.ready_=true;out=next;error.clear();return true;
}
inline bool native_graphics_menu_is_empty(const NativeGraphicsEmptyMenuProfile& profile,std::uint32_t mode,bool modeKnown)noexcept{
    // This qualification deliberately admits only the composed game/UI roles.
    // It does not stand in for caller ownership or for the font producer55B84.
    return profile.ready()&&modeKnown&&(mode==3||mode==8);
}
struct NativeGraphicsGameFrameProfile {
    NativeGraphicsFirstFrameProfile prefix;NativeGraphicsSubmitProfile submit;NativeGraphicsEmptyMenuProfile menu;bool ready=false;
};
inline bool prepare_native_graphics_game_frame(const std::filesystem::path& gam,NativeGraphicsGameFrameProfile& out,std::string& error){
    NativeGraphicsGameFrameProfile next;
    if(!prepare_native_graphics_first_frame(gam,next.prefix,error)||!prepare_native_graphics_submit(gam,next.submit,error)||!prepare_native_graphics_empty_menu(gam,next.menu,error))return false;
    next.ready=true;out=std::move(next);return true;
}
struct NativeGraphicsGameFramePlan {
    NativeGraphicsFramePlan source;NativeDisplayEnvPlan display;
    NativeGraphicsLayoutState after;
    std::array<std::uint8_t,128> sdk_after{};
    std::array<std::uint32_t,16> display_parameters{};
    std::array<std::uint32_t,4> controls{};
    std::array<std::uint32_t,14> scratch{};std::bitset<14> scratch_known;
    unsigned stores=0;bool clear=false,ready=false,alternate=false;
};
// General post-startup1150C/593D8 protocol for the actual game's PAL512x256
// buffers. No VBlank, clear, display or DMA completion is inferred here.
// Modes3/8 use qualified empty12C50,independent of7D40C. This CPU plan
// supplies no Main entry,actor/UI role or GPU publication receipt.
// The font producer55B84 and the native draw receipt remain caller obligations.
namespace native_graphics_game_frame_detail {
inline bool plan(const NativeGraphicsGameFrameProfile& profile,
    const NativeGraphicsLiveLayoutSnapshot& bank,const NativeGraphicsOrderingSnapshot& order,
    const NativeGraphicsSdkSnapshot& sdk,const NativeGraphicsDisplaySnapshot& display,
    const std::array<std::uint32_t,6>& draw,std::uint32_t mode,bool modeKnown,
    NativeGraphicsGameFramePlan& out,std::string& error,bool alternate,const NativeMenuPaletteFrame* menu=nullptr){
    const auto fail=[&](const char* why){error=why;return false;};
    const bool activeMenu=!alternate&&modeKnown&&(mode==2||mode==6||mode==13)&&menu&&menu->prepared&&!menu->failed&&menu->process&&menu->ordinal&&
        menu->scene==order.scene_owner&&menu->before.mode&&*menu->before.mode==mode;
    if(!profile.ready||(!native_graphics_menu_is_empty(profile.menu,mode,modeKnown)&&!activeMenu)||(alternate&&mode!=3)||!bank.initialized||!bank.layout.known.all()||!bank.display_index_known||bank.display_index>1||
       !bank.revision||bank.revision==UINT64_MAX||!order.initialized||!order.revision||order.revision==UINT64_MAX||!order.arena_bindings||
       !sdk.full_startup_completed||!sdk.first_ordering_submitted||!sdk.source_display_enabled||!sdk.known.all()||
       sdk.video_mode!=1||sdk.bytes[2]||sdk.bytes[3]||sdk.fence_sequence>UINT64_MAX-2||
       !sdk.device_identity||bank.device_identity!=sdk.device_identity||order.device!=sdk.device_identity||
       !display.initialized||display.device!=sdk.device_identity||display.width!=512||display.height!=256||
       display.parameters[4]!=1024||display.parameters[5]!=512||display.parameters[6]!=1||draw[5]!=0xe6000000)
        return fail("Game frame requires qualified mode3/8 PAL512x256 owners (loading remains mode3)");
    try{
        NativeGraphicsGameFramePlan next;next.alternate=alternate;
        if(!native_graphics_quiescent_queue_state(sdk,next.sdk_after,error))return false;
        //11630 never executes the ordinary wait/notification8 store.
        // Validate the quiescent contract,but preserve its actual preimage.
        if(alternate)next.sdk_after=sdk.bytes;
        NativeGraphicsFrameInput in;in.layout=bank.layout;in.ordering=order.frame;in.display_index=bank.display_index;
        in.display_index_known=in.platform_quiescent_known=in.platform_quiescent=true;in.alternate=alternate;
        if(!plan_native_graphics_frame(profile.prefix.frame,in,next.source,error))return false;
        next.after=bank.layout;next.display_parameters=display.parameters;next.controls=display.controls;
        next.scratch=sdk.clear_scratch;next.scratch_known=sdk.clear_scratch_known;
        bool waited=false,displayed=false;
        for(const auto& event:next.source.events){
            if(!event.first){const auto& w=next.source.writes.at(event.second);++next.stores;
                if(w.address==0x7781c||w.address==order.frame.current_table+4092)continue;
                if(w.address<NativeGraphicsLayoutState::base||std::uint64_t(w.address)+w.width>NativeGraphicsLayoutState::base+next.after.bytes.size())return fail("Game frame store outside actual layout");
                for(unsigned j=0;j<w.width;++j){next.after.bytes[w.address-NativeGraphicsLayoutState::base+j]=std::uint8_t(w.value>>(8*j));next.after.known.set(w.address-NativeGraphicsLayoutState::base+j);}
            }else{const auto& call=next.source.platform_calls.at(event.second);
                if(call.target==0x5b5f8){if(alternate||waited||displayed||call.arguments[0])return fail("Game frame wait order differs");waited=true;}
                else if(call.target==0x593d8){
                    if((!alternate&&!waited)||displayed)return fail("Game frame display order differs from source protocol");
                    NativeDisplayEnvInput d;d.environment=call.arguments[0];const auto at=d.environment-NativeGraphicsLayoutState::base;
                    if(at+20>next.after.bytes.size())return fail("Game frame display outside actual layout");
                    for(unsigned j=0;j<20;++j){d.bytes[j]=next.after.bytes[at+j];d.known[j]=next.after.known[at+j];d.cache[j]=next.sdk_after[108+j];d.cache_known[j]=sdk.known[108+j];}
                    d.video_mode=sdk.video_mode;d.driver_table=sdk.driver;d.control_callback=sdk.control_callback;d.sdk_debug=sdk.bytes[2];d.reverse=sdk.bytes[3];
                    d.video_known=d.driver_known=d.sdk_debug_known=d.reverse_known=d.quiescent_known=d.quiescent=true;
                    if(!plan_native_display_env(profile.prefix.display,d,next.display,error))return false;
                    for(const auto& w:next.display.writes){next.after.bytes[w.address-NativeGraphicsLayoutState::base]=std::uint8_t(w.value);++next.stores;}
                    for(unsigned j=0;j<20;++j)next.sdk_after[108+j]=next.display.cache[j];
                    for(const auto& c:next.display.controls){unsigned slot=0;switch(c.command>>24){case 5:slot=0;break;case 8:slot=1;break;case 6:slot=2;break;case 7:slot=3;break;default:return fail("Game frame unsupported native display control");}next.controls[slot]=c.command;}
                    const auto half=[&](unsigned j){return unsigned(next.display.bytes[j])|(unsigned(next.display.bytes[j+1])<<8);};
                    if(half(4)!=512||half(6)!=256||next.controls[1]!=0x0800000a)return fail("Game frame display format outside actual PAL512x256 path");
                    next.display_parameters={next.controls[0]&1023u,(next.controls[0]>>10)&1023u,half(4),half(6),1024,512,display.parameters[6],sdk.video_mode,
                        next.controls[2]&4095u,(next.controls[2]>>12)&4095u,next.controls[3]&1023u,(next.controls[3]>>10)&1023u,next.controls[1],0,0,0};
                    if(next.display_parameters[0]+512>1024||next.display_parameters[1]+256>512)return fail("Game frame scanout exceeds current source surface");
                    displayed=true;
                }else if(call.target==0x58f60){
                    if(alternate||!displayed||next.clear)return fail("Game frame clear must follow display exactly once");
                    const auto at=call.arguments[0]-NativeGraphicsLayoutState::base;
                    if(at+8>next.after.bytes.size())return fail("Game frame clear rectangle outside actual layout");
                    const auto half=[&](unsigned j){return unsigned(next.after.bytes[at+j])|(unsigned(next.after.bytes[at+j+1])<<8);};
                    if(half(0)%64||half(4)!=512||half(6)!=256||half(0)+half(4)>1024||half(2)+half(6)>512)return fail("Game frame clear requires actual aligned bounded buffer");
                    next.scratch[0]=0x05ffffff;next.scratch[1]=0xe6000000;next.scratch[2]=0xe1000000u|(draw[3]&0x7ffu);
                    next.scratch[3]=0x02000000u|(call.arguments[1]&255u)|((call.arguments[2]&255u)<<8)|((call.arguments[3]&255u)<<16);
                    next.scratch[4]=half(0)|(half(2)<<16);next.scratch[5]=512u|(256u<<16);
                    for(unsigned j=0;j<6;++j)next.scratch_known.set(j);
                    // Actual5A0DC writes the same admitted W/H back to RECT.
                    next.stores+=2;next.clear=true;
                }else return fail("Game frame platform request is unsupported");
            }
        }
        if(!displayed||(!alternate&&!waited)||(alternate&&waited))return fail("Game frame prefix wait/display protocol differs");
        next.ready=true;out=std::move(next);error.clear();return true;
    }catch(const std::exception& e){error=std::string("Game frame preparation: ")+e.what();return false;}
}
}
inline bool plan_native_graphics_game_frame(const NativeGraphicsGameFrameProfile& profile,
    const NativeGraphicsLiveLayoutSnapshot& bank,const NativeGraphicsOrderingSnapshot& order,
    const NativeGraphicsSdkSnapshot& sdk,const NativeGraphicsDisplaySnapshot& display,
    const std::array<std::uint32_t,6>& draw,std::uint32_t mode,bool modeKnown,
    NativeGraphicsGameFramePlan& out,std::string& error,const NativeMenuPaletteFrame* menu=nullptr){
    return native_graphics_game_frame_detail::plan(profile,bank,order,sdk,display,draw,mode,modeKnown,out,error,false,menu);
}
// Loading11630 has NO VSync or FillRect. Keep that protocol distinct from the
// ordinary1150C caller;12C50/55B84,loading IRQ and submission remain obligations.
inline bool plan_native_graphics_loading_frame(const NativeGraphicsGameFrameProfile& profile,
    const NativeGraphicsLiveLayoutSnapshot& bank,const NativeGraphicsOrderingSnapshot& order,
    const NativeGraphicsSdkSnapshot& sdk,const NativeGraphicsDisplaySnapshot& display,
    const std::array<std::uint32_t,6>& draw,std::uint32_t mode,bool modeKnown,
    NativeGraphicsGameFramePlan& out,std::string& error){
    return native_graphics_game_frame_detail::plan(profile,bank,order,sdk,display,draw,mode,modeKnown,out,error,true);
}
struct NativeGraphicsGameFrameSnapshot {
    std::uint64_t frames=0,cpu_ordinal=0,device=0,fence=0,host_wait_ns=0;
    unsigned display_index=0,ordering_index=0,display_pixels=0,framebuffer_known_pixels=0;
    bool display_completed=false,framebuffer_committed=false;
    bool split_phase=false;
    std::uint64_t prefix_id=0,font_before=0,font_sequence=0,ordering_revision=0,layout_revision=0;
    std::array<std::uint32_t,6> draw_after{};
    unsigned framebuffer_feedback=0,framebuffer_bit15_pixels=0;
};
struct NativeGraphicsGamePendingSnapshot {
    std::uint64_t id=0,cpu_ordinal=0,font_before=0,fence=0;
    std::uint32_t scene_owner=0;unsigned index=0;
    bool menu_required=false,menu_returned=false;
};
}
