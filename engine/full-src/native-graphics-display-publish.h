#pragma once
#include "native-graphics-first-draw.h"
#include "native-display-env.h"
namespace hp1native {
struct NativeGraphicsDisplayPublishProfile {NativeDisplayEnvProfile display;bool ready=false;};
inline bool prepare_native_graphics_display_publish(const std::filesystem::path& gam,NativeGraphicsDisplayPublishProfile& out,std::string& error){
    NativeGraphicsDisplayPublishProfile next;if(!prepare_native_display_env(gam,next.display,error))return false;
    std::ifstream f(gam,std::ios::binary);f.seekg(0x11468-0xf800);std::uint64_t hash=14695981039346656037ull;
    for(unsigned i=0;i<28;++i){const auto b=f.get();if(b<0){error="First display caller truncated";return false;}hash=(hash^std::uint8_t(b))*1099511628211ull;}
    if(hash!=17567300640289573131ull){error="First display caller differs";return false;}
    next.ready=true;out=next;error.clear();return true;
}
struct NativeGraphicsDisplayPublishPlan {
    NativeDisplayEnvPlan source;
    NativeGraphicsLayoutState before;
    // Native scanout cbuffer:region(x,y,w,h),source(w,h,enable,video),
    // timing(left,right,top,bottom),mode(command,interlace,rgb24,reverse).
    std::array<std::uint32_t,16> parameters{};
    std::array<std::uint32_t,4> controls{};
    std::uint64_t device=0,prior_fence=0,prior_revision=0;
    bool ready=false;
};
struct NativeGraphicsDisplayReceipt {
    std::uint64_t device=0,fence=0;
    unsigned controls_consumed=0,parameter_words_checked=0,masked_pixels_checked=0;
    bool gpu_completed=false,parameters_match=false,masked_output_black=false;
};
struct NativeGraphicsDisplaySnapshot {
    std::array<std::uint32_t,16> parameters{};
    std::array<std::uint32_t,4> controls{};
    std::uint64_t device=0,fence=0;
    unsigned width=0,height=0,output_known_pixels=0;
    bool initialized=false;
};
inline bool plan_native_graphics_display_publish(const NativeGraphicsDisplayPublishProfile& profile,const NativeGraphicsLiveLayoutSnapshot& layout,const NativeGraphicsSdkSnapshot& sdk,NativeGraphicsDisplayPublishPlan& out,std::string& error){
    if(!profile.ready||!layout.initialized||!layout.layout.known.all()||layout.next_source_address!=0x11468||!layout.revision||layout.revision==UINT64_MAX||
       layout.colour_calls!=1||layout.scene_colour_commits||!layout.display_index_known||layout.display_index!=0||
       !sdk.prefix_ready||!sdk.first_draw_published||sdk.first_display_published||!sdk.known.all()||
       !sdk.device_identity||sdk.device_identity!=layout.device_identity||!sdk.fence_sequence||sdk.fence_sequence==UINT64_MAX||
       sdk.source_display_enabled||sdk.pixels_initialized||sdk.full_startup_completed||sdk.source_known_pixels!=131072){error="First display requires current cold post-DRAWENV masked device owners";return false;}
    try{
        NativeGraphicsDisplayPublishPlan next;next.before=layout.layout;next.device=sdk.device_identity;next.prior_fence=sdk.fence_sequence;next.prior_revision=layout.revision;
        NativeDisplayEnvInput input;input.environment=0x78bd0;
        const auto offset=input.environment-NativeGraphicsLayoutState::base;
        for(unsigned i=0;i<20;++i){input.bytes[i]=layout.layout.bytes[offset+i];input.cache[i]=sdk.bytes[108+i];}
        input.known.set();input.cache_known.set();input.video_mode=sdk.video_mode;input.driver_table=sdk.driver;input.control_callback=sdk.control_callback;
        input.sdk_debug=sdk.bytes[2];input.reverse=sdk.bytes[3];input.video_known=input.driver_known=input.sdk_debug_known=input.reverse_known=input.quiescent_known=input.quiescent=true;
        if(!plan_native_display_env(profile.display,input,next.source,error))return false;
        if(next.source.controls.size()!=4||!next.source.mode_changed||!next.source.ranges_changed){error="First display lacks complete original mode/range controls";return false;}
        const unsigned operations[]{5,8,6,7};for(unsigned i=0;i<4;++i){next.controls[i]=next.source.controls[i].command;if(next.controls[i]>>24!=operations[i]){error="First display control ordering differs";return false;}}
        const auto half=[&](unsigned at){return unsigned(input.bytes[at])|(unsigned(input.bytes[at+1])<<8);};
        if(half(0)!=0||half(2)!=256||half(4)!=512||half(6)!=256||sdk.video_mode!=1||input.bytes[16]||input.bytes[17]||input.reverse||next.controls[1]!=0x0800000a){error="Native first display supports the actual masked PAL512x256 noninterlaced RGB15 origin0,256";return false;}
        next.parameters={half(0),half(2),half(4),half(6),1024,512,0,sdk.video_mode,
            next.controls[2]&4095u,(next.controls[2]>>12)&4095u,next.controls[3]&1023u,(next.controls[3]>>10)&1023u,next.controls[1],0,0,0};
        next.ready=true;out=std::move(next);error.clear();return true;
    }catch(const std::bad_alloc&){error="Native display preparation allocation refused";return false;}
}
inline bool publish_native_graphics_display(const NativeGraphicsDisplayPublishPlan& plan,const NativeGraphicsDisplayReceipt& receipt,OwnedNativeGraphicsLayout& layout,OwnedNativeGraphicsSdk& sdk,std::string& error){
    const auto& before=layout.state_;const auto& device=sdk.state_;
    if(!plan.ready||!receipt.gpu_completed||!receipt.parameters_match||!receipt.masked_output_black||receipt.device!=plan.device||
       receipt.fence!=plan.prior_fence+1||receipt.controls_consumed!=4||receipt.parameter_words_checked!=16||receipt.masked_pixels_checked!=131072||
       before.revision!=plan.prior_revision||before.revision==UINT64_MAX||before.next_source_address!=0x11468||before.colour_calls!=1||before.scene_colour_commits||
       before.layout.bytes!=plan.before.bytes||before.layout.known!=plan.before.known||device.device_identity!=plan.device||device.fence_sequence!=plan.prior_fence||
       !device.first_draw_published||device.first_display_published||device.source_display_enabled||!plan.source.cache_known.all()){
        error="Native display publication lacks matching completed GPU resources/current owner revision";return false;}
    auto next=before;auto nextSdk=device;
    // Quiescent normal control callbacks cannot reenter CPU owners. The
    // transient source18-byte stores are planned in original event order;
    // publish their final values only with the accepted output resource.
    for(const auto& w:plan.source.writes){const auto at=w.address-NativeGraphicsLayoutState::base;if(w.width!=1||at>=next.layout.bytes.size()){error="Display store outside owned bank";return false;}next.layout.bytes[at]=std::uint8_t(w.value);}
    for(unsigned i=0;i<20;++i)nextSdk.bytes[108+i]=plan.source.cache[i];
    ++next.revision;next.next_source_address=0x11484;next.applied_source_stores+=unsigned(plan.source.writes.size());
    nextSdk.first_display_published=true;nextSdk.fence_sequence=receipt.fence;
    layout.state_=next;sdk.state_=nextSdk;error.clear();return true;
}
}
