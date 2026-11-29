#pragma once
#include "native-primary-input.h"
#include <filesystem>
#include <fstream>
namespace hp1native {
class NativeModePadEdgesProfile {
    bool ready_=false;
    friend bool prepare_native_mode_pad_edges(const std::filesystem::path&,NativeModePadEdgesProfile&,std::string&);
public:bool ready()const noexcept{return ready_;}
};
inline bool prepare_native_mode_pad_edges(const std::filesystem::path& gam,NativeModePadEdgesProfile& out,std::string& error){
    std::ifstream f(gam,std::ios::binary);
    constexpr std::array<std::array<std::uint64_t,3>,2> spans{{{{0x13a20,68,5122749134220160534ull}},{{0x27630,8,17022040328651507431ull}}}};
    for(const auto& s:spans){f.seekg(std::streamoff(s[0]-0xf800));std::uint64_t hash=14695981039346656037ull;
        for(unsigned n=0;n<s[1];++n){const auto c=f.get();if(c<0){error="Mode pad edge source truncated";return false;}hash=(hash^std::uint8_t(c))*1099511628211ull;}
        if(hash!=s[2]){error="Mode pad edge source differs";return false;}}
    NativeModePadEdgesProfile next;next.ready_=true;out=next;error.clear();return true;
}
struct NativeModePadEdgesReceipt {
    bool returned=false;
    std::uint64_t scene=0,ordinal=0,total_calls=0;
    std::uint32_t source_call=0x27630,source_return=0x27638;
    NativePadWords before,after;
    std::array<std::uint32_t,3> auxiliary_before{},auxiliary_after{}; // previous1834,pressed1840,released183C
    struct Store {std::uint32_t pc=0,address=0,value=0;};
    std::array<Store,5> writes{};
};
// Entire13A20.1798 is the poll's direction word,including analog threshold
// directions;it is NOT1818's actor-relative held bits or raw active-low input.
// The two final NORs are bitwise complements,not arithmetic negation.
inline bool plan_native_mode_pad_edges(const NativeModePadEdgesProfile& profile,
    const NativePrimaryInputState& input,const NativePadWords& pad,NativeModePadEdgesReceipt& out,std::string& error){
    if(!profile.ready()||!input.initialized||!input.owner||!input.lifetime||!input.auxiliary_reset_known){
        error="Mode13A20 requires qualified source and actual initialized auxiliary input words";return false;}
    NativeModePadEdgesReceipt next;next.before=next.after=pad;next.auxiliary_before=input.auxiliary_reset_words;
    const auto previous=input.auxiliary_reset_words[0];
    next.auxiliary_after={pad.direction,~previous&pad.direction,~pad.direction&previous};
    const auto x=~std::uint32_t(pad.axis_x),y=~std::uint32_t(pad.axis_y);
    std::memcpy(&next.after.axis_x,&x,4);std::memcpy(&next.after.axis_y,&y,4);
    next.writes={{{0x13a30,0x78e38,next.auxiliary_after[1]},{0x13a40,0x78e34,next.auxiliary_after[2]},
        {0x13a48,0x78e2c,next.auxiliary_after[0]},{0x13a54,0x78df4,x},{0x13a58,0x78df0,y}}};
    next.returned=true;out=next;error.clear();return true;
}
}
