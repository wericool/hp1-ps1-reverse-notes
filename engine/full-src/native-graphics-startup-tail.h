#pragma once
#include "native-graphics-first-submit.h"
namespace hp1native {
struct NativeGraphicsTailProfile {bool ready=false;};
inline bool prepare_native_graphics_tail(const std::filesystem::path& gam,NativeGraphicsTailProfile& out,std::string& error){
    NativeGraphicsSubmitProfile submit;if(!prepare_native_graphics_submit(gam,submit,error))return false;
    std::ifstream f(gam,std::ios::binary);
    for(const auto& span:std::array<std::array<std::uint64_t,3>,5>{{{{0x114a4,104,5682722358672959633ull}},{{0x58ff0,152,8141616705878973281ull}},{{0x5a0dc,560,9163406272085577128ull}},{{0x58d44,152,17768165857935370344ull}},{{0x5a86c,48,8276660344792250585ull}}}}){
        f.seekg(std::streamoff(span[0]-0xf800));std::uint64_t h=14695981039346656037ull;
        for(unsigned i=0;i<span[1];++i){const auto b=f.get();if(b<0){error="Graphics final startup source truncated";return false;}h=(h^std::uint8_t(b))*1099511628211ull;}
        if(h!=span[2]){error="Graphics final startup source differs";return false;}
    }
    out.ready=true;error.clear();return true;
}
struct NativeGraphicsTailPlan {
    std::array<std::uint8_t,128> sdk_before{};
    std::array<std::uint32_t,14> scratch{};std::bitset<14> scratch_known;
    std::array<std::uint32_t,6> draw_before{},draw_after{};
    std::array<std::uint32_t,16> display_before{},display_after{};
    std::array<unsigned,4> rectangle{0,0,1023,511};
    std::uint64_t device=0,prior_fence=0,layout_revision=0,ordering_revision=0;
    std::uint32_t mask_command=0x03000000;
    bool ready=false;
};
struct NativeGraphicsTailReceipt {
    std::uint64_t device=0,clear_fence=0,enable_fence=0;
    unsigned clear_pixels=0,draw_parameter_words=0,display_parameter_words=0,display_pixels=0,known_source_pixels=0;
    bool initial_sync=false,clear_completed=false,final_sync=false,enabled_completed=false;
};
// Exact first11230 tail. The SDK clamps1024x512 to1023x511,then uses
// unaligned TILE60 and restores E3/E4/E5 through information queries3/4/5.
inline bool plan_native_graphics_tail(const NativeGraphicsTailProfile& profile,const NativeGraphicsLiveLayoutSnapshot& layout,const NativeGraphicsOrderingSnapshot& ordering,const NativeGraphicsSdkSnapshot& sdk,const NativeGraphicsDisplaySnapshot& display,const std::array<std::uint32_t,6>& draw,NativeGraphicsTailPlan& out,std::string& error){
    if(!profile.ready||!layout.initialized||layout.next_source_address!=0x114a4||layout.revision==UINT64_MAX||layout.colour_calls!=1||layout.scene_colour_commits||layout.display_index!=1||!layout.display_index_known||
       !ordering.initialized||ordering.arena_bindings||ordering.frame.index!=1||!sdk.first_ordering_submitted||sdk.full_startup_completed||sdk.source_display_enabled||sdk.pixels_initialized||sdk.source_known_pixels!=262144||!sdk.device_identity||sdk.fence_sequence>UINT64_MAX-2||
       layout.device_identity!=sdk.device_identity||ordering.device!=sdk.device_identity||!display.initialized||display.device!=sdk.device_identity||display.parameters[0]||display.parameters[1]||display.parameters[2]!=512||display.parameters[3]!=256||display.parameters[4]!=1024||display.parameters[5]!=512||display.parameters[6]||
       sdk.bytes[2]||sdk.bytes[4]||sdk.bytes[5]!=4||sdk.bytes[6]||sdk.bytes[7]!=2||draw[0]>>24!=0xe3||draw[1]>>24!=0xe4||draw[2]>>24!=0xe5||draw[3]>>24!=0xe1||draw[4]>>24!=0xe2||draw[5]!=0xe6000000){error="Graphics tail requires authentic first submitted cold native owners/mode";return false;}
    std::array<std::uint8_t,128> queued;if(!native_graphics_quiescent_queue_state(sdk,queued,error))return false;
    NativeGraphicsTailPlan next;next.device=sdk.device_identity;next.prior_fence=sdk.fence_sequence;next.layout_revision=layout.revision;next.ordering_revision=ordering.revision;
    next.sdk_before=sdk.bytes;next.draw_before=next.draw_after=draw;next.scratch=sdk.clear_scratch;next.scratch_known=sdk.clear_scratch_known;
    next.display_before=next.display_after=display.parameters;next.display_after[6]=1;
    const std::array<std::uint32_t,9> clear{0x0808436c,0xe3000000,0xe4ffffff,0xe5000000,0xe6000000,0xe1000400u|(draw[3]&0x7ffu),0x60000000,0,0x01ff03ff};
    for(unsigned i=0;i<9;++i){next.scratch[i]=clear[i];next.scratch_known.set(i);}
    // Word9 at84368 is not written or consumed. Preserve its unknownness.
    next.scratch[10]=0x03ffffff;next.scratch_known.set(10);
    for(unsigned i=0;i<3;++i){next.scratch[11+i]=draw[i];next.scratch_known.set(11+i);}
    next.draw_after[3]=clear[5];next.draw_after[5]=clear[4];
    next.ready=true;out=next;error.clear();return true;
}
inline bool publish_native_graphics_tail(const NativeGraphicsTailPlan& plan,const NativeGraphicsTailReceipt& receipt,const OwnedNativeGraphicsOrdering& ordering,OwnedNativeGraphicsLayout& layout,OwnedNativeGraphicsSdk& sdk,std::string& error){
    if(!plan.ready||receipt.device!=plan.device||receipt.clear_fence!=plan.prior_fence+1||receipt.enable_fence!=plan.prior_fence+2||!receipt.initial_sync||!receipt.clear_completed||!receipt.final_sync||!receipt.enabled_completed||receipt.clear_pixels!=1023*511||receipt.draw_parameter_words!=6||receipt.display_parameter_words!=16||receipt.display_pixels!=512*256||receipt.known_source_pixels!=523265||
       ordering.snapshot().device!=plan.device||ordering.snapshot().revision!=plan.ordering_revision||ordering.snapshot().arena_bindings||layout.state_.device_identity!=plan.device||layout.state_.revision!=plan.layout_revision||layout.state_.next_source_address!=0x114a4||sdk.state_.device_identity!=plan.device||sdk.state_.fence_sequence!=plan.prior_fence||sdk.state_.bytes!=plan.sdk_before||!sdk.state_.first_ordering_submitted||sdk.state_.full_startup_completed||sdk.state_.source_display_enabled){error="Graphics tail lacks matching native clear/sync/enable/pixel completion or current owners";return false;}
    auto bank=layout.state_;auto device=sdk.state_;bank.next_source_address=0x106b0;++bank.revision;
    device.clear_scratch=plan.scratch;device.clear_scratch_known=plan.scratch_known;device.source_known_pixels=receipt.known_source_pixels;device.source_display_enabled=true;
    device.fence_sequence=receipt.enable_fence;device.full_startup_completed=true;device.next_source_address=0x106b0;
    // SetDispMask1 skips the SDK20 cache invalidation (58D8C). Pixels on the
    // untouched right/bottom edges remain unknown;pixels_initialized=false.
    layout.state_=bank;sdk.state_=device;error.clear();return true;
}
}
