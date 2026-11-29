#pragma once
#include "native-graphics-ordering-owner.h"
#include "native-graphics-frame.h"
namespace hp1native {
struct NativeGraphicsFirstFrameProfile {NativeGraphicsFrameProfile frame;NativeDisplayEnvProfile display;bool ready=false;};
inline bool prepare_native_graphics_first_frame(const std::filesystem::path& gam,NativeGraphicsFirstFrameProfile& out,std::string& error){
    NativeGraphicsFirstFrameProfile next;if(!prepare_native_graphics_frame(gam,next.frame,error)||!prepare_native_display_env(gam,next.display,error))return false;
    std::ifstream f(gam,std::ios::binary);for(const auto& span:std::array<std::array<std::uint64_t,3>,4>{{{{0x1148c,8,8376522267832710921ull}},{{0x5b5f8,528,13876691997450240647ull}},{{0x58e44,428,7876448429440792026ull}},{{0x5a0dc,560,9163406272085577128ull}}}}){
        f.seekg(std::streamoff(span[0]-0xf800));std::uint64_t h=14695981039346656037ull;for(unsigned i=0;i<span[1];++i){const auto b=f.get();if(b<0){error="First frame source truncated";return false;}h=(h^std::uint8_t(b))*1099511628211ull;}
        if(h!=span[2]){error="First frame source differs";return false;}}
    next.ready=true;out=next;error.clear();return true;
}
struct NativeGraphicsFirstFramePlan {
    NativeGraphicsFramePlan source;
    NativeDisplayEnvPlan display;
    NativeGraphicsLayoutState before,after;
    NativeOrderingFrameState ordering;
    std::array<std::uint32_t,16> display_parameters{};
    std::array<std::uint32_t,4> controls{};
    std::array<std::uint32_t,6> clear_packet{};
    std::uint64_t device=0,prior_fence=0,layout_revision=0,ordering_revision=0;
    bool ready=false;
};
struct NativeGraphicsFrameReceipt {
    std::uint64_t device=0,display_fence=0,clear_fence=0;
    unsigned display_parameter_words=0,display_black_pixels=0,cleared_pixels=0;
    bool host_vblank_observed=false,display_completed=false,clear_completed=false;
};
inline bool plan_native_graphics_first_frame(const NativeGraphicsFirstFrameProfile& profile,const NativeGraphicsLiveLayoutSnapshot& layout,const NativeGraphicsOrderingSnapshot& ordering,const NativeGraphicsSdkSnapshot& sdk,const std::array<std::uint32_t,6>& draw_state,NativeGraphicsFirstFramePlan& out,std::string& error){
    if(!profile.ready||!layout.initialized||layout.next_source_address!=0x1148c||layout.colour_calls!=1||layout.scene_colour_commits||layout.revision==UINT64_MAX||
       !layout.layout.known.all()||!layout.display_index_known||layout.display_index!=0||!ordering.initialized||ordering.arena_bindings||ordering.revision==UINT64_MAX||
       ordering.device!=layout.device_identity||ordering.frame.index!=1||ordering.frame.packet_bases!=std::array<std::uint32_t,2>{0,0}||
       !sdk.first_display_published||sdk.first_frame_prepared||!sdk.known.all()||sdk.device_identity!=ordering.device||sdk.source_display_enabled||sdk.source_known_pixels!=131072||sdk.fence_sequence>UINT64_MAX-2||
       sdk.bytes[2]||sdk.bytes[3]||sdk.video_mode!=1||draw_state[3]>>24!=0xe1||draw_state[5]!=0xe6000000){error="First frame requires current cold masked display/OT/draw owners";return false;}
    try{
        NativeGraphicsFirstFramePlan next;next.before=layout.layout;next.after=layout.layout;next.ordering=ordering.frame;
        next.device=sdk.device_identity;next.prior_fence=sdk.fence_sequence;next.layout_revision=layout.revision;next.ordering_revision=ordering.revision;
        NativeGraphicsFrameInput input;input.layout=layout.layout;input.ordering=ordering.frame;input.display_index=0;input.display_index_known=input.platform_quiescent_known=input.platform_quiescent=true;
        if(!plan_native_graphics_frame(profile.frame,input,next.source,error))return false;
        if(next.source.display_index!=1||next.source.platform_calls.size()!=3||next.source.platform_calls[0].target!=0x5b5f8||next.source.platform_calls[0].arguments[0]||
           next.source.platform_calls[1].target!=0x593d8||next.source.platform_calls[1].arguments[0]!=0x78be4||next.source.platform_calls[2].target!=0x58f60||next.source.platform_calls[2].arguments!=std::array<std::uint32_t,4>{0x78c6c,0,0,0}){error="Actual cold frame wait/display/black-clear request protocol differs";return false;}
        bool display_seen=false,clear_seen=false;
        for(const auto& event:next.source.events){
            if(!event.first){const auto& w=next.source.writes.at(event.second);
                if(w.address==0x7781c)continue;
                if(w.address==ordering.frame.current_table+4092){next.ordering.tables[1].words[1023]=w.value;continue;}
                const auto at=w.address-NativeGraphicsLayoutState::base;if(w.width!=4||at+4>next.after.bytes.size()){error="First frame store outside owned bank";return false;}
                for(unsigned j=0;j<4;++j)next.after.bytes[at+j]=std::uint8_t(w.value>>(8*j));
            }else{
                const auto& call=next.source.platform_calls.at(event.second);
                if(call.target==0x5b5f8)continue;
                if(call.target==0x593d8){
                    NativeDisplayEnvInput d;d.environment=call.arguments[0];d.known.set();d.cache_known.set();const auto offset=d.environment-NativeGraphicsLayoutState::base;
                    for(unsigned i=0;i<20;++i){d.bytes[i]=next.after.bytes[offset+i];d.cache[i]=sdk.bytes[108+i];}
                    d.video_mode=sdk.video_mode;d.driver_table=sdk.driver;d.control_callback=sdk.control_callback;d.sdk_debug=sdk.bytes[2];d.reverse=sdk.bytes[3];
                    d.video_known=d.driver_known=d.sdk_debug_known=d.reverse_known=d.quiescent_known=d.quiescent=true;
                    if(!plan_native_display_env(profile.display,d,next.display,error))return false;
                    if(next.display.controls.size()!=4||next.display.controls[0].command!=0x05000000||next.display.controls[1].command!=0x0800000a){error="Second native display mode/origin differs";return false;}
                    for(unsigned i=0;i<4;++i)next.controls[i]=next.display.controls[i].command;
                    for(const auto& w:next.display.writes)next.after.bytes[w.address-NativeGraphicsLayoutState::base]=std::uint8_t(w.value);
                    next.display_parameters={0,0,512,256,1024,512,0,1,next.controls[2]&4095u,(next.controls[2]>>12)&4095u,next.controls[3]&1023u,(next.controls[3]>>10)&1023u,next.controls[1],0,0,0};display_seen=true;
                }else if(call.target==0x58f60){
                    const auto at=call.arguments[0]-NativeGraphicsLayoutState::base;const auto half=[&](unsigned p){return unsigned(next.after.bytes[at+p])|(unsigned(next.after.bytes[at+p+1])<<8);};
                    if(!display_seen||half(0)||half(2)!=256||half(4)!=512||half(6)!=256){error="Native first frame requires actual aligned bottom-buffer rectangle";return false;}
                    // Actual5A0DC aligned branch:identical clamped W/H stores,
                    // E6reset/E1current mode/Fill02,then native DMA replacement.
                    next.clear_packet={0x05ffffff,0xe6000000,0xe1000000u|(draw_state[3]&0x7ffu),0x02000000,0x01000000,0x01000200};clear_seen=true;
                }else{error="First frame platform request not implemented";return false;}
            }
        }
        if(!display_seen||!clear_seen){error="First frame lacks completed request plan";return false;}
        next.ready=true;out=std::move(next);error.clear();return true;
    }catch(const std::bad_alloc&){error="First frame planning allocation refused";return false;}
}
inline bool publish_native_graphics_first_frame(const NativeGraphicsFirstFramePlan& plan,const NativeGraphicsFrameReceipt& receipt,OwnedNativeGraphicsLayout& layout,OwnedNativeGraphicsOrdering& ordering,OwnedNativeGraphicsSdk& sdk,std::string& error){
    if(!plan.ready||!receipt.host_vblank_observed||!receipt.display_completed||!receipt.clear_completed||receipt.device!=plan.device||receipt.display_fence!=plan.prior_fence+1||receipt.clear_fence!=plan.prior_fence+2||
       receipt.display_parameter_words!=16||receipt.display_black_pixels!=131072||receipt.cleared_pixels!=131072||
       layout.state_.revision!=plan.layout_revision||layout.state_.layout.bytes!=plan.before.bytes||layout.state_.next_source_address!=0x1148c||layout.state_.scene_colour_commits||
       layout.state_.device_identity!=plan.device||ordering.state_.device!=plan.device||sdk.state_.device_identity!=plan.device||
       ordering.state_.revision!=plan.ordering_revision||ordering.state_.arena_bindings||sdk.state_.fence_sequence!=plan.prior_fence||sdk.state_.first_frame_prepared){error="First frame publication lacks actual ordered wait/display/clear completion or current owners";return false;}
    auto bank=layout.state_;auto table=ordering.state_;auto device=sdk.state_;
    bank.layout=plan.after;bank.display_index=1;bank.next_source_address=0x11494;++bank.revision;bank.applied_source_stores+=unsigned(plan.source.writes.size()+plan.display.writes.size()+2);
    table.frame=plan.ordering;++table.revision;
    for(unsigned i=0;i<20;++i){device.bytes[108+i]=plan.display.cache[i];}
    device.fence_sequence=receipt.clear_fence;device.first_frame_prepared=true;
    for(unsigned i=0;i<6;++i){device.clear_scratch[i]=plan.clear_packet[i];device.clear_scratch_known.set(i);}device.source_known_pixels=262144;
    layout.state_=bank;ordering.state_=table;sdk.state_=device;error.clear();return true;
}
}
