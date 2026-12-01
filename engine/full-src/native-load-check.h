#pragma once
#include <cstdint>
#include <filesystem>
#include <fstream>
#include <optional>
#include <string>
namespace hp1native {
// The caller owns the returned 2777C frame, live mode/ordinal and commits children.
// A request to change 77600 during 24D34 leaves this frame's check result at zero.
inline bool qualify_native_load_post(const std::filesystem::path& gam,std::string& error){
    std::ifstream f(gam,std::ios::binary);
    const auto verified=[&](unsigned pc,unsigned count,std::uint64_t expected){
        f.seekg(pc-0xf800);std::uint64_t hash=14695981039346656037ull;
        for(unsigned j=0;j<count;++j){const auto v=f.get();if(v<0)return false;hash=(hash^std::uint8_t(v))*1099511628211ull;}
        return hash==expected;
    };
    if(!verified(0x25104,96,1019268920271354724ull)||!verified(0x28734,12,7303767697795949522ull)){
        error="Load25104 or 28734 original source differs";return false;
    }
    error.clear();return true;
}
enum class NativeLoadPostAction { Input24D34, WaitForFade, ApplyDisplay1120C };
struct NativeLoadPostPlan {
    NativeLoadPostAction action=NativeLoadPostAction::WaitForFade;
    std::uint32_t current=6,return_value=0;
};
inline bool plan_native_load_post(std::optional<std::uint32_t> callback,
    std::optional<std::uint32_t> fade_done,std::optional<std::uint32_t> requested,
    NativeLoadPostPlan& out,std::string& error){
    if(!callback){error="Load25104 requires actual 789CC";return false;}
    NativeLoadPostPlan next;
    if(!*callback)next.action=NativeLoadPostAction::Input24D34;
    else if(!fade_done){error="Load25118 requires actual 28734 result";return false;}
    else if(*fade_done){
        if(!requested){error="Load25134 requires actual requested mode 77600";return false;}
        next.action=NativeLoadPostAction::ApplyDisplay1120C;
        next.current=*requested;next.return_value=1;
    }
    out=next;error.clear();return true;
}
}
