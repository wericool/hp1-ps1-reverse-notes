#pragma once
#include "native-pad.h"
#include <algorithm>
#include <array>
#include <filesystem>
#include <fstream>
#include <vector>
namespace hp1native {
// Source5B3E8 controls which serial-pad records may be serviced. Electrical
// serial transfers/IRQ registration are replaced by the existing Windows pad
// adapter. This owner does not emulate those devices or advance78AFC.
struct NativeSdkPadProfile {bool ready=false;};
inline bool prepare_native_sdk_pad(const std::filesystem::path& gam,NativeSdkPadProfile& out,std::string& error){
    std::ifstream file(gam,std::ios::binary);
    constexpr std::array<std::array<std::uint64_t,3>,8> spans{{
        {{0x5b3e8,280,5279761027414790675ull}},{{0x66f64,240,18066327412351338255ull}},
        {{0x5d278,176,16743874967149211737ull}},{{0x5d4f8,204,1539761349064139087ull}},
        {{0x67054,104,11565058757007206636ull}},{{0x12d9c,168,11150002544803947768ull}},
        {{0x70e44,8,634246865027890484ull}},{{0x54098,32,6940874658675639510ull}}}};
    for(const auto& s:spans){file.seekg(std::streamoff(s[0]-0xf800));std::uint64_t hash=14695981039346656037ull;
        for(unsigned n=0;n<s[1];++n){const auto c=file.get();if(c<0){error="Pad SDK source truncated";return false;}hash=(hash^std::uint8_t(c))*1099511628211ull;}
        if(hash!=s[2]){error="Pad SDK source differs";return false;}}
    out.ready=true;error.clear();return true;
}
struct NativeSdkPadState {
    bool initialized=false;
    std::uint32_t first_port=0,last_port=1,gate=0;
    std::array<std::uint32_t,2> disabled_ticks{};
    //66F64 clears exactly480bytes before5D278 binds the two receive buffers.
    std::array<std::uint8_t,480> records{};
    std::array<std::array<std::uint8_t,2>,2> receive_prefix{};
};
struct NativeSdkPadStore {std::uint32_t pc=0,address=0,value=0;unsigned width=0;};
struct NativeSdkPadMaskPlan {
    NativeSdkPadState after;
    std::uint32_t previous_mask=0;
    unsigned reset_ports=0;
    std::vector<NativeSdkPadStore> stores;
};
inline NativeSdkPadState construct_native_sdk_pad_records(){
    NativeSdkPadState s;
    const auto word=[&](unsigned at,std::uint32_t value){for(unsigned b=0;b<4;++b)s.records[at+b]=std::uint8_t(value>>(8*b));};
    // Actual66F64 bzero and pointer stores; coordinates are provenance only.
    word(0x3c,0x882b0);word(0x40,0x882f8);word(240+0x3c,0x882d3);word(240+0x40,0x8831b);
    for(unsigned port=0;port<2;++port){const auto base=240*port;
        word(base+0x30,0x78d28+52*port);word(base+0x0c,0);word(base+0x10,0x880d0+base);
        std::fill_n(s.records.begin()+base+0x5d,6,std::uint8_t(255));s.receive_prefix[port]={255,0};}
    //5D4F8's two67054 calls see the actual zero +49 fields, hence no stores.
    //5D598..5D5B0 clears both counters and enables the dispatcher. The static
    //image supplies first=0,last=1. OS IRQ wiring is an explicit host boundary.
    s.disabled_ticks={0,0};s.gate=1;s.initialized=true;return s;
}
inline bool plan_native_sdk_pad_mask(const NativeSdkPadProfile& profile,const NativeSdkPadState& before,
    std::uint32_t mask,NativeSdkPadMaskPlan& out,std::string& error){
    if(!profile.ready||!before.initialized||before.first_port>1||before.last_port>1||mask>3){error="Pad mask requires qualified initialized two-port owner";return false;}
    NativeSdkPadMaskPlan p;p.after=before;p.previous_mask=(before.last_port<<1)|std::uint32_t(before.first_port==0);
    if(p.previous_mask==mask){out=std::move(p);error.clear();return true;}
    const auto store=[&](std::uint32_t pc,std::uint32_t address,unsigned width,std::uint32_t value){p.stores.push_back({pc,address,value,width});};
    p.after.gate=0;store(0x5b428,0x70e2c,4,0);
    const auto reset=[&](unsigned port){const auto base=240*port;
        // Original signed SLTI: high-bit counters do not enter67054.
        if((before.disabled_ticks[port]&0x80000000u)||before.disabled_ticks[port]<150)return;
        p.reset_ports|=1u<<port;
        if(!p.after.records[base+0x49])return;
        constexpr std::array<std::array<unsigned,3>,13> writes{{
            {{0x67070,0x49,1}},{{0x67074,0x46,1}},{{0x67078,0xe6,2}},{{0x6707c,0x14,4}},
            {{0x67080,0x18,4}},{{0x67084,0xe3,1}},{{0x67088,0xe4,1}},{{0x6708c,0xe6,2}},
            {{0x67090,0xe9,1}},{{0x67094,0xea,1}},{{0x67098,0,4}},{{0x6709c,4,4}},{{0x670a0,8,4}}}};
        for(const auto& w:writes){std::fill_n(p.after.records.begin()+base+w[1],w[2],std::uint8_t(0));store(w[0],0x880d0+base+w[1],w[2],0);}
        for(unsigned n=0;n<6;++n){p.after.records[base+0x5d+n]=255;store(0x670a4,0x880d0+base+0x5d+n,1,255);}
    };
    if(mask&1){p.after.first_port=0;store(0x5b444,0x70e44,4,0);reset(0);p.after.disabled_ticks[0]=0;store(0x5b474,0x880c8,4,0);}
    else{p.after.first_port=1;store(0x5b47c,0x70e44,4,1);}
    if(mask&2){p.after.last_port=1;store(0x5b49c,0x70e48,4,1);reset(1);p.after.disabled_ticks[1]=0;store(0x5b4cc,0x880cc,4,0);}
    else{p.after.last_port=0;store(0x5b4d4,0x70e48,4,0);}
    p.after.gate=1;store(0x5b4e0,0x70e2c,4,1);out=std::move(p);error.clear();return true;
}
struct NativeSdkPadWindowReceipt {
    bool opened=false,closed=false;
    bool mode_host_focus_filtered=false;
    std::uint64_t scene=0,ordinal=0,open_revision=0,close_revision=0,receive_generation=0,mode_receive_generation=0;
    std::uint32_t opening_previous_mask=0,closing_previous_mask=0;
};
struct NativeSdkPadWindowSnapshot {
    bool initialized=false,host_observed=false;
    bool host_focus_blocked=false;
    std::uint64_t device=0,revision=0,receive_generation=0,host_observations=0,completed_windows=0,loading_opens=0;
    NativeSdkPadState source;
    NativeRawPad received;
    NativeSdkPadWindowReceipt frame;
    NativeSdkPadWindowReceipt modal;
    std::uint64_t modal_iteration=0,completed_modal_windows=0;
};
class NativeSdkPadWindow {
    NativeSdkPadProfile profile_;
    NativeSdkPadWindowSnapshot state_;
    std::uint64_t loading_scene_=0,loading_ordinal_=0;
    bool select(std::uint32_t mask,std::uint32_t& previous,std::string& error){
        NativeSdkPadMaskPlan p;if(!plan_native_sdk_pad_mask(profile_,state_.source,mask,p,error))return false;
        state_.source=std::move(p.after);previous=p.previous_mask;++state_.revision;return true;
    }
public:
    const NativeSdkPadWindowSnapshot& snapshot()const noexcept{return state_;}
    bool start(const std::filesystem::path& gam,std::uint64_t device,std::string& error){
        if(!device||state_.initialized){error="Windows pad transport starts once on its actual device";return false;}
        if(!prepare_native_sdk_pad(gam,profile_,error))return false;
        NativeSdkPadWindowSnapshot next;next.initialized=true;next.device=device;next.revision=1;
        next.source=construct_native_sdk_pad_records();state_=std::move(next);error.clear();return true;
    }
    // Host-provided arrivals replace electrical serial completions. While the
    // source excludes port0, its received buffer remains unchanged. Repeated
    // host calls during a pending open window may update NEXT frame's buffer;
    // the already borrowed mode input stays immutable in NativePcSession.
    bool observe(const NativeRawPad& raw,std::string& error){
        if(!state_.initialized){error="Pad arrival has no initialized transport";return false;}
        if(!state_.source.gate||state_.source.first_port!=0){error.clear();return true;}
        if(raw.type!=0&&raw.type!=4&&raw.type!=7){error="Unsupported Windows pad arrival";return false;}
        state_.received=raw;state_.host_observed=true;state_.host_focus_blocked=false;++state_.receive_generation;++state_.host_observations;++state_.revision;error.clear();return true;
    }
    // PC focus policy filters the borrowed view, not the closed source buffer
    // or its mask/counters. A real following open-window arrival re-arms it.
    void reset_host_focus()noexcept{state_.host_focus_blocked=true;}
    bool borrow(NativeRawPad& raw,std::uint64_t& generation,std::string& error,bool* focus_filtered=nullptr)const{
        if(!state_.host_observed){error="Mode requires an actual received Windows pad sample";return false;}
        raw=state_.host_focus_blocked?NativeRawPad{}:state_.received;
        if(focus_filtered)*focus_filtered=state_.host_focus_blocked;
        generation=state_.receive_generation;error.clear();return true;
    }
    bool open(std::uint64_t scene,std::uint64_t ordinal,std::uint64_t mode_generation,const NativeRawPad& arrival,std::string& error,bool focus_filtered=false){
        if(state_.modal.opened&&!state_.modal.closed){error="Main tail cannot overlap an inner pause window";return false;}
        const auto& old=state_.frame;
        if(!scene||!ordinal||!mode_generation||mode_generation>state_.receive_generation||(old.opened&&!old.closed&&(old.scene!=scene||old.ordinal!=ordinal||old.mode_receive_generation!=mode_generation))||
           (old.closed&&old.scene==scene&&old.ordinal==ordinal)){error="Pad window belongs to another/already returned frame";return false;}
        if(old.opened&&!old.closed){error.clear();return true;}
        if(arrival.type!=0&&arrival.type!=4&&arrival.type!=7){error="Unsupported Windows pad window arrival";return false;}
        NativeSdkPadWindowReceipt next;next.scene=scene;next.ordinal=ordinal;next.mode_receive_generation=mode_generation;next.mode_host_focus_filtered=focus_filtered;
        if(!select(3,next.opening_previous_mask,error))return false;
        next.opened=true;next.open_revision=state_.revision;state_.frame=next;return observe(arrival,error);
    }
    bool close(std::uint64_t scene,std::uint64_t ordinal,std::string& error){
        auto& frame=state_.frame;
        if(!frame.opened||frame.scene!=scene||frame.ordinal!=ordinal){error="Pad close requires this actual open frame";return false;}
        if(frame.closed){error.clear();return true;}
        if(!select(0,frame.closing_previous_mask,error))return false;
        frame.closed=true;frame.close_revision=state_.revision;frame.receive_generation=state_.receive_generation;++state_.completed_windows;return true;
    }
    bool open_loading(std::uint64_t scene,std::uint64_t ordinal,std::string& error){
        if(!scene||!ordinal||(state_.frame.opened&&!state_.frame.closed)||(state_.modal.opened&&!state_.modal.closed)){error="Loading cannot retire a pending pad window";return false;}
        if(loading_scene_==scene&&loading_ordinal_==ordinal){error.clear();return true;}
        std::uint32_t previous=0;if(!select(3,previous,error))return false;
        loading_scene_=scene;loading_ordinal_=ordinal;++state_.loading_opens;return true;
    }
    //27520/27530 share the source mask/receiver with the outer Main tail,
    //but return several times within one CPU ordinal. They never retire frame.
    bool open_modal(std::uint64_t scene,std::uint64_t ordinal,std::uint64_t iteration,const NativeRawPad& arrival,std::string& error){
        const auto& old=state_.modal;
        if(!scene||!ordinal||!iteration||(state_.frame.opened&&!state_.frame.closed)||
           (old.opened&&!old.closed&&(old.scene!=scene||old.ordinal!=ordinal||state_.modal_iteration!=iteration))||
           (old.closed&&old.scene==scene&&old.ordinal==ordinal&&iteration<=state_.modal_iteration)){
            error="Pause input window belongs to another/already returned iteration";return false;}
        if(old.opened&&!old.closed){error.clear();return true;}
        if(arrival.type!=0&&arrival.type!=4&&arrival.type!=7){error="Unsupported Windows pause pad arrival";return false;}
        NativeSdkPadWindowReceipt next;next.scene=scene;next.ordinal=ordinal;
        if(!select(3,next.opening_previous_mask,error))return false;
        next.opened=true;next.open_revision=state_.revision;state_.modal=next;state_.modal_iteration=iteration;
        return observe(arrival,error);
    }
    bool close_modal(std::uint64_t scene,std::uint64_t ordinal,std::uint64_t iteration,std::string& error){
        auto& r=state_.modal;
        if(!r.opened||r.scene!=scene||r.ordinal!=ordinal||state_.modal_iteration!=iteration){error="Pause close requires this actual open iteration";return false;}
        if(r.closed){error.clear();return true;}
        if(!select(0,r.closing_previous_mask,error))return false;
        r.closed=true;r.close_revision=state_.revision;r.receive_generation=state_.receive_generation;++state_.completed_modal_windows;error.clear();return true;
    }
};
}
