#pragma once
#include "native-front-end-title.h"
#include <filesystem>
#include <fstream>
#include <optional>
namespace hp1native {
class NativeTitleBackdropProfile {
    bool ready_=false;
    friend bool prepare_native_title_backdrop(const std::filesystem::path&,NativeTitleBackdropProfile&,std::string&);
public:bool ready()const noexcept{return ready_;}
};
inline bool prepare_native_title_backdrop(const std::filesystem::path& gam,NativeTitleBackdropProfile& out,std::string& error){
    std::ifstream file(gam,std::ios::binary);
    for(const auto& span:std::array<std::array<std::uint64_t,3>,2>{{{{0x12660,0x454,17172301621883291628ull}},{{0x6ac1c,44,9099119647201688640ull}}}}){
        file.seekg(span[0]-0xf800);std::uint64_t hash=14695981039346656037ull;
        for(unsigned n=0;n<span[1];++n){const int c=file.get();if(c<0){error="Title12660 source truncated";return false;}hash=(hash^std::uint8_t(c))*1099511628211ull;}
        if(hash!=span[2]){error="Title12660/flash table source differs";return false;}
    }
    NativeTitleBackdropProfile next;next.ready_=true;out=next;error.clear();return true;
}
struct NativeTitleBackdropPicture {std::uint32_t pc=0;std::array<std::uint32_t,13> arguments{};};
struct NativeTitleBackdropWord {std::uint32_t pc=0,value=0;};
struct NativeTitleBackdropPlan {
    bool returned=false;NativeFrontEndBackdrop before,after;
    std::uint32_t mode=0,callback=0,pressed=0;
    std::vector<std::uint32_t> random_values;
    std::vector<NativeTitleBackdropWord> words_7b584;
    std::vector<NativeTitleBackdropPicture> pictures;
};
// The scalar12660 kernel was already recovered and compared in r607.
// Reuse it unchanged. Its random/7B584 operations precede every picture child;
// qualified11D4C changes only packets/OT/cursor,not these control inputs.
// This adds the missing exact13-argument picture callers,not a PC overlay.
template<class Random>
inline bool plan_native_title_backdrop(const NativeTitleBackdropProfile& profile,const NativeFrontEndBackdrop& before,
    std::uint32_t mode,std::uint32_t callback,std::uint32_t pressed,Random&& random,
    NativeTitleBackdropPlan& out,std::string& error){
    if(!profile.ready()||!before.known){error="Title12660 needs qualified source and actual retained scalar preimage";return false;}
    try{
        NativeTitleBackdropPlan next;next.before=before;next.after=before;next.mode=mode;next.callback=callback;next.pressed=pressed;
        NativeFrontEndHooks hooks;
        hooks.random=[&](std::uint32_t& value){if(!random(value))return false;next.random_values.push_back(value);return true;};
        hooks.store_7b584=[&](std::uint32_t pc,std::uint32_t value){next.words_7b584.push_back({pc,value});return true;};
        if(!native_front_end_backdrop(next.after,mode,callback!=0,pressed,&hooks,error))return false;
        if(next.after.lightning)next.pictures.push_back({0x12898,{8,1022,218,128,576,122,
            std::uint32_t(next.after.x_7c820),std::uint32_t(next.after.y_7c824),0,512,255,2,128}});
        const auto fast=next.after.scroll_7ba54&511u,slow=(next.after.scroll_7ba54>>1)&511u;
        next.pictures.push_back({0x129c4,{8,1023,512-fast,256,768,256,fast,0,0,512,250,1,128}});
        next.pictures.push_back({0x129fc,{8,1023,fast,256,768,256,0,0,512-fast,512,250,1,128}});
        next.pictures.push_back({0x12a48,{8,1023,512-slow,256,768,0,slow,0,0,512,250,0,128}});
        next.pictures.push_back({0x12a80,{8,1023,slow,256,768,0,0,0,512-slow,512,250,0,128}});
        next.returned=true;out=std::move(next);error.clear();return true;
    }catch(const std::exception& ex){error=ex.what();return false;}
}
}
