#pragma once
#include "native-hud-sprite.h"
#include <charconv>
namespace hp1native {
class NativeHudNumbersProfile {
    bool ready_=false;
    friend bool prepare_native_hud_numbers(const std::filesystem::path&,NativeHudNumbersProfile&,std::string&);
public:bool ready()const noexcept{return ready_;}
};
inline bool prepare_native_hud_numbers(const std::filesystem::path& gam,NativeHudNumbersProfile& out,std::string& error){
    std::ifstream f(gam,std::ios::binary);if(!f){error="HUD number source unavailable";return false;}
    const std::array<std::array<std::uint64_t,3>,7> spans{{{{0x2d4ec,0x64,14218533546211668075ull}},{{0x2d5cc,0x11c,18353438638009305595ull}},{{0x34430,0x7c,7468377952631145144ull}},{{0x783b0,19,7427939048999075035ull}},{{0x19a14,0x2a0,16780481446160315868ull}},{{0x19e98,0x34,8333666670847307988ull}},{{0x1a044,0x2c,5896668420654523687ull}}}};
    for(const auto& s:spans){f.seekg(std::streamoff(s[0]-0xf800));std::uint64_t h=14695981039346656037ull;for(unsigned n=0;n<s[1];++n){const auto v=f.get();if(v<0){error="HUD number source truncated";return false;}h=(h^std::uint8_t(v))*1099511628211ull;}if(h!=s[2]){error="HUD number source differs";return false;}}
    NativeHudNumbersProfile next;next.ready_=true;out=next;error.clear();return true;
}
namespace native_hud_numbers_detail {
inline std::string decimal(std::uint32_t raw,unsigned width=0){
    const auto signedValue=raw<0x80000000u?std::int32_t(raw):std::int32_t(std::int64_t(raw)-0x100000000ll);
    std::array<char,16> buffer{};const auto result=std::to_chars(buffer.data(),buffer.data()+buffer.size(),signedValue);if(result.ec!=std::errc{})throw std::runtime_error("HUD bounded decimal conversion failed");
    std::string text(buffer.data(),result.ptr);if(text.size()<width)text.insert(text.begin(),width-text.size(),'0');return text;
}
// Preserve the source unsigned fixed-point operations and wrap BEFORE the
// format. Dividing a host duration into minutes/seconds is not equivalent.
inline std::string time(std::uint32_t value){
    std::uint32_t remainder=value<<12;const auto hi=[](std::uint32_t a,std::uint32_t b){return std::uint32_t((std::uint64_t(a)*b)>>32);};
    auto minutes=hi(remainder,0x91a2b3c5u)>>22;remainder-=(((minutes*7u)<<5)+minutes)<<15;
    auto seconds=hi(remainder,0x88888889u)>>16;remainder-=(seconds*15u)<<13;
    const auto fraction=hi(remainder,0x88888889u)>>4;auto hundredths=(fraction*100u)>>12;
    if(std::int32_t(minutes)>=100){minutes=99;seconds=59;hundredths=99;}
    return decimal(minutes,2)+":"+decimal(seconds,2)+":"+decimal(hundredths,2);
}
inline std::vector<std::uint16_t> translate(const FinuLoadPrefixSnapshot& font,const std::string& bytes){
    std::vector<std::uint16_t> glyphs;glyphs.reserve(bytes.size()+1);for(const unsigned char c:bytes)glyphs.push_back(std::uint16_t(native_finu_detail::read(font.payload,std::uint64_t(font.opaque_table)-font.payload.coordinate+2u*c,2)));glyphs.push_back(0);return glyphs;
}
}
//1A044 ->19E98 ->whole19A14: center raw glyphs in512 pixels.
//Only the LAST backslash splits the run into two baselines16 pixels apart.
//Unlike1A070, this routine does not interpret/skip colour marker35.
inline bool plan_native_hud_centered(const NativeHudNumbersProfile& profile,const NativeFinuGlyphProfile& glyphProfile,
    NativeFinuGlyphInput input,const std::vector<std::uint16_t>& text,NativeFinuStringPlan& out,std::string& error,std::uint32_t colour=0x808080){
    if(!profile.ready()||!glyphProfile.ready()||!input.font){error="HUD centered text needs qualified source and FINU owner";return false;}
    try{NativeFinuStringPlan next;next.font=*input.font;next.cursor=input.cursor;next.head=input.head;
        unsigned end=0,split=0;bool haveSplit=false;for(;end<text.size()&&end<=4096&&text[end];++end)if(text[end]==92){split=end;haveSplit=true;}
        if(end>=text.size()||end>4096)throw std::runtime_error("HUD centered text lacks bounded terminator");
        const auto line=[&](unsigned begin,unsigned count,std::uint32_t y){std::uint32_t width=0;for(unsigned n=0;n<count;++n)width+=native_finu_detail::read(next.font.payload,16ull+8ull*text[begin+n],1);std::uint32_t x=256u-(width>>1);
            for(unsigned n=0;n<count;++n){input.font=&next.font;input.cursor=next.cursor;input.head=next.head;input.x=x;input.y=y;input.colour=colour;input.glyph=text[begin+n];NativeFinuGlyphPlan glyph;if(!plan_native_finu_glyph(glyphProfile,input,glyph,error))throw std::runtime_error(error);if(glyph.emitted)next.glyph_commands.push_back(input.cursor+4);next.font=std::move(glyph.font);next.cursor=glyph.cursor;next.head=glyph.head;x+=glyph.advance;++next.glyphs;next.emitted+=glyph.emitted;next.hits+=glyph.cache_hit;next.misses+=glyph.cache_miss;next.full+=glyph.cache_full;next.writes.insert(next.writes.end(),glyph.writes.begin(),glyph.writes.end());}next.final_x=x;
        };
        if(haveSplit){line(0,split,input.y);line(split+1,end-split-1,input.y+16);}else line(0,end,input.y);
        next.known=true;out=std::move(next);error.clear();return true;
    }catch(const std::exception& ex){error=std::string("HUD centered text transaction: ")+ex.what();return false;}
}
struct NativeHudNumberPlan {
    std::string text;std::vector<std::uint16_t> converted;
    NativeFinuStringPlan finu;NativeHudSpritePlan sprites;
    bool known=false,uses_finu=false;
};
inline bool plan_native_hud_number(const NativeHudNumbersProfile& profile,const NativeFinuGlyphProfile& glyphProfile,
    NativeFinuGlyphInput input,std::uint32_t value,NativeHudNumberPlan& out,std::string& error){
    if(!profile.ready()||!input.font){error="HUD number needs qualified source and actual FINU owner";return false;}
    try{NativeHudNumberPlan next;next.text=native_hud_numbers_detail::decimal(value);next.converted=native_hud_numbers_detail::translate(*input.font,next.text);
        if(!plan_native_finu_string(glyphProfile,input,next.converted,next.finu,error))return false;
        next.known=next.uses_finu=true;out=std::move(next);error.clear();return true;
    }catch(const std::exception& ex){error=std::string("HUD number transaction: ")+ex.what();return false;}
}
inline bool plan_native_hud_time(const NativeHudNumbersProfile& profile,const NativeFinuGlyphProfile& glyphProfile,
    NativeFinuGlyphInput fontInput,const NativeHudSpriteProfile& spriteProfile,NativeHudSpriteInput spriteInput,
    std::uint32_t value,std::uint32_t mode,bool mode_known,NativeHudNumberPlan& out,std::string& error){
    if(!profile.ready()||!mode_known){error="HUD time needs qualified source and actual mode775F8";return false;}
    try{NativeHudNumberPlan next;next.text=native_hud_numbers_detail::time(value);next.uses_finu=mode==12;
        if(next.uses_finu){if(!fontInput.font){error="HUD time mode12 needs actual FINU owner";return false;}next.converted=native_hud_numbers_detail::translate(*fontInput.font,next.text);if(!plan_native_finu_string(glyphProfile,fontInput,next.converted,next.finu,error))return false;}
        else{std::vector<std::uint8_t> bytes(next.text.begin(),next.text.end());bytes.push_back(0);if(!plan_native_hud_digits(spriteProfile,spriteInput,bytes,fontInput.x,fontInput.y,next.sprites,error))return false;}
        next.known=true;out=std::move(next);error.clear();return true;
    }catch(const std::exception& ex){error=std::string("HUD time transaction: ")+ex.what();return false;}
}
}
