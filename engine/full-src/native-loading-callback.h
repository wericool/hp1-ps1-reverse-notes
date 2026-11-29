#pragma once
#include <array>
#include <cstdint>
#include <filesystem>
#include <fstream>
#include <string>
#include <vector>
#include <utility>
#include <exception>
namespace hp1native {
class NativeLoadingCallbackProfile {
    bool ready_=false;
    friend bool prepare_native_loading_callback(const std::filesystem::path&,NativeLoadingCallbackProfile&,std::string&);
public:bool ready()const noexcept{return ready_;}
};
inline bool prepare_native_loading_callback(const std::filesystem::path& gam,NativeLoadingCallbackProfile& out,std::string& error){
    std::ifstream f(gam,std::ios::binary);if(!f){error="Loading callback original unavailable";return false;}
    const std::array<std::array<std::uint64_t,3>,2> spans{{
        {{0x53e3c,0x53ec0,3254369009868547053ull}},{{0x53ec0,0x53f24,8373785281055063855ull}}}};
    for(const auto& s:spans){f.seekg(std::streamoff(s[0]-0xf800));std::uint64_t h=14695981039346656037ull;
        for(auto at=s[0];at<s[1];++at){const auto c=f.get();if(c<0){error="Loading callback source truncated";return false;}h=(h^std::uint8_t(c))*1099511628211ull;}
        if(h!=s[2]){error="Loading callback source differs";return false;}}
    NativeLoadingCallbackProfile next;next.ready_=true;out=next;error.clear();return true;
}
struct NativeLoadingCallbackWrite {std::uint32_t pc=0,address=0,value=0;};
struct NativeLoadingCallbackCall {
    std::uint32_t pc=0,target=0;std::array<std::uint32_t,3> arguments{};
    unsigned known_arguments=0;
};
struct NativeLoadingCallbackInput {
    std::uint32_t toggle_78a60=0,loading_after_140f0=0,string82_pointer=0;
    bool toggle_known=false,loading_after_140f0_known=false,string82_known=false;
};
struct NativeLoadingCallbackPlan {
    bool known=false,draw_requested=false,text_requested=false;
    std::uint32_t after_toggle=0;
    std::vector<NativeLoadingCallbackWrite> writes;
    std::vector<NativeLoadingCallbackCall> calls;
    // Exact interleaving:{is_call,index}. This is a private CPU/platform plan;
    // no call,renderer publication or live process write is performed here.
    std::vector<std::pair<bool,unsigned>> events;
};
// Whole53E3C CPU flow. The gate is loaded AFTER140F0,not from an assumed
// before-call copy. Only the active half consumes it and possibly string82.
inline bool plan_native_loading_callback(const NativeLoadingCallbackProfile& profile,const NativeLoadingCallbackInput& in,NativeLoadingCallbackPlan& out,std::string& error){
    if(!profile.ready()||!in.toggle_known){error="Loading callback source/toggle78A60 unknown";return false;}
    try{NativeLoadingCallbackPlan p;
        const auto store=[&](unsigned pc,unsigned value){p.writes.push_back({pc,0x78a60,value});p.events.emplace_back(false,unsigned(p.writes.size()-1));};
        const auto call=[&](unsigned pc,unsigned target){p.calls.push_back({pc,target,{0,0,0},0});p.events.emplace_back(true,unsigned(p.calls.size()-1));};
        if(!in.toggle_78a60){p.after_toggle=1;store(0x53eac,1);}
        else{
            if(!in.loading_after_140f0_known){error="Loading callback79190 after140F0 unknown";return false;}
            p.after_toggle=0;store(0x53e4c,0);call(0x53e50,0x140f0);p.draw_requested=true;
            if(in.loading_after_140f0>=4){
                if(!in.string82_known){error="Loading callback actual common string82 pointer unknown";return false;}
                call(0x53e70,0x53d70);call(0x53e88,0x53cf8);p.text_requested=true;
                p.calls.back().arguments={in.string82_pointer,256,200};p.calls.back().known_arguments=7;
            }
            call(0x53e90,0x11630);call(0x53e98,0x141c4);
        }
        p.known=true;out=std::move(p);error.clear();return true;
    }catch(const std::exception& ex){error=std::string("Loading53E3C plan: ")+ex.what();return false;}
}
struct NativeLoadingIrqSuffixPlan {
    bool known=false,callback_requested=false;
    std::uint32_t after_loading=0;
    std::vector<NativeLoadingCallbackWrite> writes;
    std::vector<NativeLoadingCallbackCall> calls;
    std::vector<std::pair<bool,unsigned>> events;
};
// Conditional53EC0 suffix ONLY. NativePresentationClock already owns the
// unconditional78AFC increment. Never add it a second time in this plan.
// The caller supplies the actual return79190 after53E3C. No frozen preimage,
// saturation of an unrelated percent7918C,or GPU completion is invented.
inline bool plan_native_loading_irq_suffix(const NativeLoadingCallbackProfile& profile,std::uint32_t entry_loading,bool entry_known,
    std::uint32_t return_loading,bool return_known,NativeLoadingIrqSuffixPlan& out,std::string& error){
    if(!profile.ready()||!entry_known){error="Loading IRQ source/entry79190 unknown";return false;}
    try{NativeLoadingIrqSuffixPlan p;p.after_loading=entry_loading;
        if(entry_loading){
            if(!return_known){error="Loading IRQ reloaded79190 after53E3C unknown";return false;}
            p.callback_requested=true;p.calls.push_back({0x53eec,0x53e3c,{0,0,0},0});p.events.emplace_back(true,0);
            p.after_loading=return_loading;
            if(return_loading<100){p.after_loading=return_loading+1;p.writes.push_back({0x53f10,0x79190,p.after_loading});p.events.emplace_back(false,0);}
        }
        p.known=true;out=std::move(p);error.clear();return true;
    }catch(const std::exception& ex){error=std::string("Loading53EC0 suffix: ")+ex.what();return false;}
}
}
