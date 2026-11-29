#pragma once
#include "native-graphics-live-layout.h"
namespace hp1native {
struct NativeGraphicsFirstDrawProfile {
    NativeDrawEnvPublishProfile publisher;bool ready=false;
};
inline bool prepare_native_graphics_first_draw(const std::filesystem::path& gam,NativeGraphicsFirstDrawProfile& out,std::string& error){
    NativeGraphicsFirstDrawProfile next;if(!prepare_native_draw_env_publish(gam,next.publisher,error))return false;
    std::ifstream f(gam,std::ios::binary);
    // Current display index is cold data7781C,not the unrelated OT index.
    // Cold vblank gate79190 was zeroed by CRT;53EC0 then leaves it unchanged.
    for(const auto& span:std::array<std::array<std::uint64_t,3>,3>{{{{0x53ec0,100,8373785281055063855ull}},{{0x11444,36,12304503905965971409ull}},{{0x7781c,4,5558979605539197941ull}}}}){
        f.seekg(std::streamoff(span[0]-0xf800));std::uint64_t h=14695981039346656037ull;
        for(unsigned i=0;i<span[1];++i){const auto b=f.get();if(b<0){error="First DRAWENV cold source truncated";return false;}h=(h^std::uint8_t(b))*1099511628211ull;}
        if(h!=span[2]){error="First DRAWENV cold source differs";return false;}
    }
    next.ready=true;out=next;error.clear();return true;
}
struct NativeGraphicsFirstDrawPlan {
    NativeDrawEnvPublishPlan source;
    NativeGraphicsLayoutState before;
    std::array<std::uint32_t,6> draw_state{};
    std::array<unsigned,4> rectangle{};
    std::uint64_t device=0,prior_fence=0,prior_revision=0;
    bool ready=false;
};
struct NativeGraphicsDrawReceipt {
    std::uint64_t device=0,fence=0;
    std::array<unsigned,4> rectangle{};
    unsigned draw_state_words=0,pixels_checked=0;
    bool gpu_completed=false,readback_matches=false;
};
// Actual first11444..11468/59318. The supported real caller is512x256,
// black aligned fill02. Other DRAWENV branches are recovered in the shared
// compiler but need their own native backend before this admission expands.
inline bool plan_native_graphics_first_draw(const NativeGraphicsFirstDrawProfile& profile,const NativeGraphicsLiveLayoutSnapshot& layout,const NativeGraphicsSdkSnapshot& sdk,NativeGraphicsFirstDrawPlan& out,std::string& error){
    if(!profile.ready||!layout.initialized||!layout.revision||layout.revision==UINT64_MAX||!layout.layout.known.all()||layout.next_source_address!=0x11444||layout.colour_calls!=1||layout.scene_colour_commits||
       !layout.display_index_known||layout.display_index!=0||!sdk.prefix_ready||sdk.first_draw_published||!sdk.known.all()||
       !sdk.device_identity||sdk.device_identity!=layout.device_identity||!sdk.fence_sequence||sdk.fence_sequence!=layout.prefix_fence_sequence||
       sdk.source_display_enabled||sdk.pixels_initialized||sdk.full_startup_completed||sdk.source_known_pixels){error="First DRAWENV requires current cold display/layout/device/SDK owners";return false;}
    std::array<std::uint8_t,128> queueState;if(!native_graphics_quiescent_queue_state(sdk,queueState,error))return false;
    try{
        NativeGraphicsFirstDrawPlan next;next.before=layout.layout;next.device=sdk.device_identity;next.prior_fence=sdk.fence_sequence;next.prior_revision=layout.revision;
        NativeDrawEnvPublishInput input;input.environment.environment=0x78c10;
        const auto offset=0x78c10-NativeGraphicsLayoutState::base;
        for(unsigned i=0;i<92;++i){input.environment.bytes[i]=layout.layout.bytes[offset+i];input.environment.known.set(i,layout.layout.known.test(offset+i));}
        input.environment.width_limit=std::uint16_t(sdk.bytes[4])|std::uint16_t(sdk.bytes[5])<<8;
        input.environment.height_limit=std::uint16_t(sdk.bytes[6])|std::uint16_t(sdk.bytes[7])<<8;
        input.environment.width_limit_known=input.environment.height_limit_known=true;input.sdk_debug=sdk.bytes[2];input.sdk_debug_known=true;
        input.normal_driver_known=true;input.driver_table=sdk.driver;input.queue_callback=sdk.queue_callback;input.dma_callback=sdk.dma_callback;
        if(!plan_native_draw_env_publish(profile.publisher,input,next.source,error))return false;
        const auto word=[&](unsigned at){std::uint32_t v=0;for(unsigned j=0;j<4;++j){if(!next.source.environment.known.test(at+j))throw "First DRAWENV packet byte unknown";v|=std::uint32_t(next.source.environment.bytes[at+j])<<(8*j);}return v;};
        for(unsigned i=0;i<6;++i)next.draw_state[i]=word(32+4*i);
        const std::uint32_t operations[]{0xe3,0xe4,0xe5,0xe1,0xe2,0xe6};
        for(unsigned i=0;i<6;++i)if(next.draw_state[i]>>24!=operations[i])throw "First DRAWENV typed state operation differs";
        if(!next.source.environment.background||next.source.environment.tile_clear||next.source.environment.command_words!=9||
           word(28)!=0x09ffffff||word(56)!=0x02000000||word(60)!=0||word(64)!=0x01000200||
           input.environment.width_limit!=1024||input.environment.height_limit!=512)throw "First DRAWENV native aligned black512x256 fill contract differs";
        next.rectangle={0,0,512,256};next.ready=true;out=std::move(next);error.clear();return true;
    }catch(const char* s){error=s;return false;}catch(const std::bad_alloc&){error="First DRAWENV planning allocation refused";return false;}
}
inline bool publish_native_graphics_first_draw(const NativeGraphicsFirstDrawPlan& plan,const NativeGraphicsDrawReceipt& receipt,OwnedNativeGraphicsLayout& layout,OwnedNativeGraphicsSdk& sdk,std::string& error){
    const auto& before=layout.state_;const auto& device=sdk.state_;
    if(!plan.ready||!receipt.gpu_completed||!receipt.readback_matches||receipt.device!=plan.device||receipt.rectangle!=plan.rectangle||
       receipt.draw_state_words!=6||receipt.pixels_checked!=512*256||plan.prior_fence==UINT64_MAX||receipt.fence!=plan.prior_fence+1||
       before.revision!=plan.prior_revision||before.revision==UINT64_MAX||!before.layout.known.all()||!device.known.all()||before.next_source_address!=0x11444||before.colour_calls!=1||before.scene_colour_commits||before.device_identity!=plan.device||
       before.layout.bytes!=plan.before.bytes||before.layout.known!=plan.before.known||device.device_identity!=plan.device||
       device.fence_sequence!=plan.prior_fence||device.first_draw_published||!plan.source.cached_known.all()){
        error="First DRAWENV publication lacks matching completed native execution or current owners";return false;
    }
    std::array<std::uint8_t,128> queueState;if(!native_graphics_quiescent_queue_state(device,queueState,error))return false;
    auto next=before;auto nextSdk=device;nextSdk.bytes=queueState;const auto offset=0x78c10-NativeGraphicsLayoutState::base;
    for(unsigned i=0;i<92;++i){next.layout.bytes[offset+i]=plan.source.environment.bytes[i];
        nextSdk.bytes[16+i]=plan.source.cached_environment[i];}
    next.next_source_address=0x11468;++next.revision;next.applied_source_stores+=unsigned(plan.source.environment.writes.size());
    nextSdk.fence_sequence=receipt.fence;nextSdk.first_draw_published=true;nextSdk.source_known_pixels=512*256;
    // Whole surface and full startup remain explicitly incomplete.
    layout.state_=next;sdk.state_=nextSdk;error.clear();return true;
}
}
