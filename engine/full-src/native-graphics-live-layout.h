#pragma once
#include "native-graphics-colour.h"
#include "native-graphics-sdk-prefix.h"
namespace hp1native {
class NativeGraphicsColdLayoutProfile {
    NativeGraphicsLayoutProfile layout_;NativeGraphicsColourProfile colour_;
    std::array<std::uint8_t,64> data_{};bool ready_=false;
    friend bool prepare_native_graphics_cold_layout(const std::filesystem::path&,NativeGraphicsColdLayoutProfile&,std::string&);
    friend bool initialize_native_graphics_live_layout(const NativeGraphicsColdLayoutProfile&,const NativeGraphicsSdkSnapshot&,class OwnedNativeGraphicsLayout&,std::string&);
public:const NativeGraphicsColourProfile& colour()const noexcept{return colour_;}
};
inline bool prepare_native_graphics_cold_layout(const std::filesystem::path& gam,NativeGraphicsColdLayoutProfile& out,std::string& error){
    NativeGraphicsColdLayoutProfile next;
    if(!prepare_native_graphics_layout(gam,next.layout_,error)||!prepare_native_graphics_colour(gam,next.colour_,error))return false;
    std::ifstream f(gam,std::ios::binary);
    // Actual entry order1001C->10604->106A8, not the later10458 call.
    // The CRT clear5B2D0..5B2F4 produces [78AD4,88744),including layout.
    for(const auto& span:std::array<std::array<std::uint64_t,3>,4>{{
        {{0x10000,56,6968811054767434731ull}},{{0x10604,176,10209619015831131396ull}},
        {{0x5b2d0,36,3360497519753114328ull}},{{0x77808,64,16182051491352616452ull}}}}){
        f.seekg(std::streamoff(span[0]-0xf800));std::uint64_t hash=14695981039346656037ull;
        for(unsigned i=0;i<span[1];++i){const auto c=f.get();if(c<0){error="Cold graphics layout source truncated";return false;}const auto b=std::uint8_t(c);hash=(hash^b)*1099511628211ull;if(span[0]==0x77808)next.data_[i]=b;}
        if(hash!=span[2]){error="Cold graphics layout producer/caller/data differs";return false;}
    }
    next.ready_=true;out=next;error.clear();return true;
}
struct NativeGraphicsLiveLayoutSnapshot {
    NativeGraphicsLayoutState layout;
    std::uint64_t device_identity=0,prefix_fence_sequence=0;
    std::uint32_t next_source_address=0;
    unsigned applied_source_stores=0;
    std::uint32_t colour_pointer=0;
    std::array<std::uint32_t,2> display_offset{}; // original words 77814/77818
    unsigned display_index=0;bool display_index_known=false;
    std::uint64_t colour_calls=0,scene_colour_commits=0;
    std::uint64_t revision=0;
    bool colour_pointer_known=false;
    bool initialized=false;
};
class OwnedNativeGraphicsLayout {
    friend class RendererD3D11;
    NativeGraphicsLiveLayoutSnapshot state_;
    friend bool initialize_native_graphics_live_layout(const NativeGraphicsColdLayoutProfile&,const NativeGraphicsSdkSnapshot&,OwnedNativeGraphicsLayout&,std::string&);
    friend bool commit_native_graphics_colour_journal(const NativeGraphicsColourProfile&,const std::vector<NativeDrawEnvPacketWrite>&,OwnedNativeGraphicsLayout&,std::string&);
    friend bool publish_native_graphics_first_draw(const NativeGraphicsFirstDrawPlan&,const NativeGraphicsDrawReceipt&,OwnedNativeGraphicsLayout&,OwnedNativeGraphicsSdk&,std::string&);
    friend bool publish_native_graphics_display(const NativeGraphicsDisplayPublishPlan&,const NativeGraphicsDisplayReceipt&,OwnedNativeGraphicsLayout&,OwnedNativeGraphicsSdk&,std::string&);
    friend bool initialize_native_graphics_ordering(const NativeGraphicsOrderingBootProfile&,const NativeGraphicsSdkSnapshot&,OwnedNativeGraphicsLayout&,OwnedNativeGraphicsOrdering&,std::string&);
    friend bool publish_native_graphics_tail(const NativeGraphicsTailPlan&,const NativeGraphicsTailReceipt&,const OwnedNativeGraphicsOrdering&,OwnedNativeGraphicsLayout&,OwnedNativeGraphicsSdk&,std::string&);
    friend bool publish_native_graphics_submit(const NativeGraphicsSubmitPlan&,const NativeGraphicsSubmitReceipt&,OwnedNativeGraphicsLayout&,OwnedNativeGraphicsOrdering&,OwnedNativeGraphicsSdk&,std::string&);
    friend bool publish_native_graphics_first_frame(const NativeGraphicsFirstFramePlan&,const NativeGraphicsFrameReceipt&,OwnedNativeGraphicsLayout&,OwnedNativeGraphicsOrdering&,OwnedNativeGraphicsSdk&,std::string&);
public:const NativeGraphicsLiveLayoutSnapshot& snapshot()const noexcept{return state_;}
};
// Fresh cold path only. SDK state is borrowed from its sole device owner.
// No SDK cache is copied into a second persistent owner. No GPU submission,
// display-index flip or OT clear is claimed by this CPU segment.
inline bool initialize_native_graphics_live_layout(const NativeGraphicsColdLayoutProfile& profile,const NativeGraphicsSdkSnapshot& sdk,OwnedNativeGraphicsLayout& out,std::string& error){
    if(!profile.ready_||out.state_.initialized||!sdk.prefix_ready||sdk.next_source_address!=0x11288||
       !sdk.device_identity||!sdk.fence_sequence||!sdk.known.all()||sdk.video_mode!=1||
       sdk.source_display_enabled||sdk.pixels_initialized||sdk.full_startup_completed){
        error="Live graphics layout requires this fresh observed SDK prefix";return false;
    }
    NativeGraphicsLayoutInput input;
    // Source CRT's executed BSS-zero producer. Predecessor game routines use
    // stack environments or disjoint banks; do not use image BSS file bytes.
    input.before.known.set();input.width=512;input.height=256;input.dimensions_known=true;
    input.video_mode=sdk.video_mode;input.video_mode_known=true;
    const auto word=[&](unsigned at){return std::uint32_t(profile.data_[at])|std::uint32_t(profile.data_[at+1])<<8|std::uint32_t(profile.data_[at+2])<<16|std::uint32_t(profile.data_[at+3])<<24;};
    input.display_x=word(12);input.display_y=word(16);input.rgb24=profile.data_[24];input.display_known=true;
    const unsigned offsets[]{44,52,28,36};
    for(unsigned i=0;i<4;++i)for(unsigned j=0;j<8;++j)input.rectangles[8*i+j]=profile.data_[offsets[i]+j];
    input.rectangle_known.set();input.width_limit=std::uint16_t(sdk.bytes[4])|std::uint16_t(sdk.bytes[5])<<8;
    input.height_limit=std::uint16_t(sdk.bytes[6])|std::uint16_t(sdk.bytes[7])<<8;input.width_limit_known=input.height_limit_known=true;
    NativeGraphicsLayoutPlan plan;if(!plan_native_graphics_layout(profile.layout_,input,plan,error))return false;
    NativeGraphicsColourInput colour;colour.before=plan.after;colour.argument=0x77808;colour.argument_known=true;
    colour.pointer_known=true; // Same CRT clear owns78D10.
    for(unsigned i=0;i<3;++i){colour.source[i]=profile.data_[i];}colour.source_known.set();
    NativeGraphicsColourPlan cp;if(!plan_native_graphics_colour(profile.colour_,colour,cp,error))return false;
    NativeGraphicsLiveLayoutSnapshot next;next.layout=cp.after;next.device_identity=sdk.device_identity;
    next.prefix_fence_sequence=sdk.fence_sequence;next.next_source_address=0x11444;
    next.colour_pointer=cp.pointer;next.colour_pointer_known=cp.pointer_known;next.colour_calls=1;
    next.display_offset={word(12),word(16)};next.display_index=word(20);next.display_index_known=true;
    next.applied_source_stores=unsigned(plan.writes.size()+cp.writes.size());next.initialized=true;next.revision=1;
    out.state_=next;error.clear();return true;
}
// Consume actual successful loader journals in source order. Other addresses
// remain owned by their existing subsystems. Any unqualified layout writer or
// malformed colour group refuses the ENTIRE publication. This is a transient
// transaction into the one bank,not another persistent process-global copy.
inline bool commit_native_graphics_colour_journal(const NativeGraphicsColourProfile& profile,const std::vector<NativeDrawEnvPacketWrite>& journal,OwnedNativeGraphicsLayout& out,std::string& error){
    if(!out.state_.initialized||!out.state_.colour_pointer_known||(out.state_.next_source_address!=0x11444&&out.state_.next_source_address!=0x11468&&out.state_.next_source_address!=0x11484&&out.state_.next_source_address!=0x1148c&&out.state_.next_source_address!=0x11494&&out.state_.next_source_address!=0x114a4&&out.state_.next_source_address!=0x106b0)){error="Scene colour journal requires initialized shared graphics bank";return false;}
    try{
        auto next=out.state_;std::vector<NativeDrawEnvPacketWrite> colour;
        for(const auto& w:journal){
            const bool named=w.pc>=0x11178&&w.pc<0x1120c;
            const auto end=std::uint64_t(w.address)+w.width;
            const bool owned=(w.address<0x78cf8&&end>0x78b88)||(w.address<0x78d14&&end>0x78d10);
            if(owned&&!named){error="Scene journal has an unqualified shared graphics writer";return false;}
            if(named)colour.push_back(w);
        }
        if(colour.empty()){error="Scene journal lacks original colour calls";return false;}
        for(std::size_t at=0;at<colour.size();){
            const bool nonnull=colour[at].pc==0x111dc;const auto count=nonnull?9u:2u;
            if((!nonnull&&colour[at].pc!=0x111f4)||colour.size()-at<count){error="Scene colour journal call group truncated or unordered";return false;}
            NativeGraphicsColourInput input;input.before=next.layout;input.pointer=next.colour_pointer;input.pointer_known=next.colour_pointer_known;input.argument_known=true;
            if(nonnull){input.argument=colour[at+2].value;if(!input.argument){error="Scene nonnull colour journal contains null pointer";return false;}
                for(unsigned j=0;j<3;++j){input.source[j]=std::uint8_t(colour[at+3+j].value);}input.source_known.set();}
            NativeGraphicsColourPlan plan;if(!plan_native_graphics_colour(profile,input,plan,error))return false;
            if(plan.writes.size()!=count){error="Scene colour kernel/journal extent differs";return false;}
            for(unsigned j=0;j<count;++j){const auto& a=plan.writes[j];const auto& b=colour[at+j];if(a.pc!=b.pc||a.address!=b.address||a.value!=b.value||a.width!=b.width){error="Scene colour journal differs from original ordered kernel";return false;}}
            if(next.colour_calls==UINT64_MAX){error="Shared colour call ordinal exhausted";return false;}
            next.layout=plan.after;next.colour_pointer=plan.pointer;next.colour_pointer_known=plan.pointer_known;++next.colour_calls;at+=count;
        }
        if(next.scene_colour_commits==UINT64_MAX||next.revision==UINT64_MAX){error="Scene colour commit/revision ordinal exhausted";return false;}
        ++next.scene_colour_commits;++next.revision;out.state_=next;error.clear();return true;
    }catch(const std::bad_alloc&){error="Scene colour journal allocation refused before publication";return false;}
}
}
