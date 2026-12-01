#pragma once
#include "native-menu-text.h"
namespace hp1native {
class NativeTitleOptionProfile {
    bool ready_=false;
    friend bool prepare_native_title_option(const std::filesystem::path&,NativeTitleOptionProfile&,std::string&);
public:bool ready()const noexcept{return ready_;}
};
inline bool prepare_native_title_option(const std::filesystem::path& gam,NativeTitleOptionProfile& out,std::string& error){
    std::ifstream file(gam,std::ios::binary);
    for(const auto& span:std::array<std::array<std::uint64_t,3>,2>{{{{0x19f04,0x40,4817838929220220259ull}},{{0x19cb4,0xe4,924148404061148806ull}}}}){
        file.seekg(span[0]-0xf800);std::uint64_t hash=14695981039346656037ull;
        for(unsigned n=0;n<span[1];++n){const int c=file.get();if(c<0){error="Title option source truncated";return false;}hash=(hash^std::uint8_t(c))*1099511628211ull;}
        if(hash!=span[2]){error="Title19F04/19CB4 source differs";return false;}
    }
    NativeTitleOptionProfile next;next.ready_=true;out=next;error.clear();return true;
}
struct NativeTitleOptionLayout {std::uint32_t width=0,x=0,colour=0;};
inline bool plan_native_title_option_layout(const NativeTitleOptionProfile& profile,const FinuRegion& payload,
    const std::vector<std::uint16_t>& text,std::uint32_t value,std::uint32_t current,std::uint32_t center,
    NativeTitleOptionLayout& out,std::string& error){
    if(!profile.ready()){error="Title option source unavailable";return false;}
    try{
        NativeTitleOptionLayout next;unsigned n=0;
        for(;n<text.size()&&n<=4096&&text[n];++n){const auto at=16ull+8ull*text[n];
            if(at>=payload.known.size()||!payload.known[at]){error="Title19CB4 consumed unknown glyph width";return false;}
            next.width+=native_finu_detail::read(payload,at,1);
        }
        if(n>=text.size()||n>4096){error="Title option lacks bounded terminator";return false;}
        const auto shade=value==current?128u:64u;next.colour=shade*0x010101u;next.x=center-(next.width>>1);
        out=next;error.clear();return true;
    }catch(const std::exception& ex){error=ex.what();return false;}
}
//19F04 shades its selected option128,other64.19CB4 centers the SINGLE raw
// glyph run about its fifth argument (400 here),not the512px screen center.
inline bool plan_native_title_option(const NativeTitleOptionProfile& profile,const NativeMenuTextProfile& menu,
    const NativeFinuGlyphProfile& glyph,NativeFinuGlyphInput input,const std::vector<std::uint16_t>& text,
    std::uint32_t value,std::uint32_t current,std::uint32_t center,const NativeMenuPulseState& pulse,
    NativeMenuTextPlan& out,std::string& error){
    if(!profile.ready()||!input.font){error="Title19F04 requires qualified19CB4 and existing FINU owner";return false;}
    try{
        NativeTitleOptionLayout layout;
        if(!plan_native_title_option_layout(profile,input.font->payload,text,value,current,center,layout,error))return false;
        const auto shade=layout.colour&255u;
        NativeMenuTextRequest raw;raw.callee=0x19d98;raw.value=raw.current=raw.blue=shade;raw.x=layout.x;
        return plan_native_menu_text(menu,glyph,input,text,raw,pulse,out,error);
    }catch(const std::exception& ex){error=ex.what();return false;}
}
}
