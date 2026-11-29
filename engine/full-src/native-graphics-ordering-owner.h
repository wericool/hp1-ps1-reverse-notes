#pragma once
#include "native-graphics-display-publish.h"
#include "native-ordering-frame.h"
namespace hp1native {
struct NativeGraphicsOrderingBootProfile {NativeOrderingFrameProfile ordering;bool ready=false;};
inline bool prepare_native_graphics_ordering_boot(const std::filesystem::path& gam,NativeGraphicsOrderingBootProfile& out,std::string& error){
    NativeGraphicsOrderingBootProfile next;NativeGraphicsColdLayoutProfile crt;NativeGraphicsSdkPrefixProfile driver;
    if(!prepare_native_ordering_frame(gam,next.ordering,error)||!prepare_native_graphics_cold_layout(gam,crt,error)||!prepare_native_graphics_sdk_prefix(gam,driver,error))return false;
    std::ifstream f(gam,std::ios::binary);for(const auto& span:std::array<std::array<std::uint64_t,3>,2>{{{{0x7788c,4,5558979605539197941ull}},{{0x11484,8,2554295846173268077ull}}}}){
        f.seekg(std::streamoff(span[0]-0xf800));std::uint64_t h=14695981039346656037ull;for(unsigned i=0;i<span[1];++i){const auto b=f.get();if(b<0){error="Cold OT data truncated";return false;}h=(h^std::uint8_t(b))*1099511628211ull;}
        if(h!=span[2]){error="Cold OT index source differs";return false;}}
    next.ready=true;out=next;error.clear();return true;
}
struct NativeGraphicsOrderingSnapshot {
    bool loading_binding=false;std::uint64_t loading_archive=0;
    NativeOrderingFrameState frame;
    std::uint64_t device=0,revision=0,arena_bindings=0;
    std::uint32_t scene_owner=0;std::uint64_t heap_generation=0,allocation_sequence=0;
    bool initialized=false;
};
class OwnedNativeGraphicsOrdering {
    NativeGraphicsOrderingSnapshot state_;
    friend bool initialize_native_graphics_ordering(const NativeGraphicsOrderingBootProfile&,const NativeGraphicsSdkSnapshot&,OwnedNativeGraphicsLayout&,OwnedNativeGraphicsOrdering&,std::string&);
    friend class RendererD3D11;
    friend bool publish_native_graphics_submit(const NativeGraphicsSubmitPlan&,const NativeGraphicsSubmitReceipt&,OwnedNativeGraphicsLayout&,OwnedNativeGraphicsOrdering&,OwnedNativeGraphicsSdk&,std::string&);
    friend bool publish_native_graphics_first_frame(const NativeGraphicsFirstFramePlan&,const NativeGraphicsFrameReceipt&,OwnedNativeGraphicsLayout&,OwnedNativeGraphicsOrdering&,OwnedNativeGraphicsSdk&,std::string&);
public:const NativeGraphicsOrderingSnapshot& snapshot()const noexcept{return state_;}
};
// Sole process ordering owner. Source CRT gives table/cursor/base zero bytes;
// selected native OTC memory output and real SDK CPU suffix then replace them.
// Service payloads belong to the authenticated SDK owner;only the overwritten
//6FC70link belongs to this ordering owner.
inline bool initialize_native_graphics_ordering(const NativeGraphicsOrderingBootProfile& profile,const NativeGraphicsSdkSnapshot& sdk,OwnedNativeGraphicsLayout& layout,OwnedNativeGraphicsOrdering& out,std::string& error){
    const auto& bank=layout.state_;
    if(!profile.ready||out.state_.initialized||!bank.initialized||bank.next_source_address!=0x11484||!bank.revision||bank.revision==UINT64_MAX||bank.colour_calls!=1||bank.scene_colour_commits||
       !sdk.first_display_published||!sdk.prefix_ready||!sdk.known.all()||sdk.device_identity!=bank.device_identity||sdk.driver!=0x6fb68||sdk.bytes[2]>=2){error="Cold ordering requires current accepted first display/SDK/process owners";return false;}
    try{
        NativeOrderingFrameInput input;input.before.index_known=input.before.current_table_known=true;
        input.before.packet_bases_known.set();input.before.packet_cursors_known.set();
        for(auto& table:input.before.tables)table.known.set(); // Actual CRT[78AD4,88744) includes bothOTs.
        input.scene_gate_known=true;input.scene_gate=0;input.sdk_debug_known=true;input.sdk_debug_level=sdk.bytes[2];
        // render_flags/depth_cutoff remain unknown:the source's zero scene gate
        // does not consume them. No fake arena or service-payload zeroes.
        NativeOrderingFramePlan plan;if(!plan_native_ordering_frame(profile.ordering,input,plan,error))return false;
        if(!plan.native_clear_complete||plan.cleared_words!=1024||plan.after.index!=1||plan.after.current_table!=0x801a0){error="Native cold OTC contract differs";return false;}
        NativeGraphicsOrderingSnapshot next;next.frame=plan.after;next.device=sdk.device_identity;next.revision=1;next.initialized=true;
        auto nextBank=bank;nextBank.next_source_address=0x1148c;++nextBank.revision;nextBank.applied_source_stores+=unsigned(plan.cpu_writes.size());
        out.state_=next;layout.state_=nextBank;error.clear();return true;
    }catch(const std::bad_alloc&){error="Cold ordering planning allocation refused";return false;}
}
}
