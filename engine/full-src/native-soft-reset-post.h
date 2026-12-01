#pragma once
#include <filesystem>
#include <fstream>
#include <cstdint>
#include <string>
namespace hp1native {
class NativeSoftResetPostProfile {
    bool ready_=false;
    friend bool prepare_native_soft_reset_post(const std::filesystem::path&,NativeSoftResetPostProfile&,std::string&);
public:bool ready()const noexcept{return ready_;}
};
inline bool prepare_native_soft_reset_post(const std::filesystem::path& gam,NativeSoftResetPostProfile& out,std::string& error){
    std::ifstream f(gam,std::ios::binary);f.seekg(0x24790-0xf800);std::uint64_t hash=14695981039346656037ull;
    for(unsigned n=0;n<0x27c;++n){const int c=f.get();if(c<0){error="Mode3 post source truncated";return false;}hash=(hash^std::uint8_t(c))*1099511628211ull;}
    if(hash!=321166832049751916ull){error="Mode3 post24790 source differs";return false;}
    f.seekg(0x2a55c-0xf800);
    for(const auto expected:{0x3c010008u,0xac2089d0u,0x03e00008u,0u}){
        std::uint32_t word=0;
        for(unsigned b=0;b<4;++b){const int c=f.get();if(c<0){error="Post cleanup source truncated";return false;}word|=std::uint32_t(std::uint8_t(c))<<(8*b);}
        if(word!=expected){error="Post2A55C cleanup source differs";return false;}
    }
    NativeSoftResetPostProfile next;next.ready_=true;out=next;error.clear();return true;
}
struct NativeSoftResetPostReceipt {
    bool returned=false,counter_written=false,fade_requested=false,fade_waiting=false,mode_returned=false;
    std::uint64_t ordinal=0,total_calls=0,actor_quantum=0;
    std::uint32_t callback=0,controller=0,direction=0,before=0,after=0;
    std::uint32_t next_mode=0,current_mode=3,source_entry=0x24790;
    std::uint32_t requested_mode=0;
};
//247A8 gates the whole counter path.24908 tests direction78D90, not held.
//An active callback leaves77614 untouched; unsupported controller resets it.
inline bool plan_native_soft_reset_counter(const NativeSoftResetPostProfile& profile,std::uint32_t callback,
    std::uint32_t controller,std::uint32_t direction,std::uint32_t before,NativeSoftResetPostReceipt& out,std::string& error){
    if(!profile.ready()){error="Soft reset requires qualified24790";return false;}
    NativeSoftResetPostReceipt next;next.callback=callback;next.controller=controller;next.direction=direction;next.before=next.after=before;
    if(!callback){next.counter_written=true;next.after=controller>=2&&(direction&9)==9?before+1u:0u;next.fade_requested=next.after==50;}
    next.returned=true;out=next;error.clear();return true;
}
}
