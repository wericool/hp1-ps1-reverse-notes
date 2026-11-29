#pragma once
#include "native-finu-glyph.h"
namespace hp1native {
class NativeLoadingTextProfile {
    bool ready_=false;
    friend bool prepare_native_loading_text(const std::filesystem::path&,NativeLoadingTextProfile&,std::string&);
public:bool ready()const noexcept{return ready_;}
};
inline bool prepare_native_loading_text(const std::filesystem::path& gam,NativeLoadingTextProfile& out,std::string& error){
    std::ifstream f(gam,std::ios::binary);if(!f){error="Loading text original unavailable";return false;}
    const std::array<std::array<std::uint64_t,3>,2> spans{{
        {{0x53cf8,0x53d70,11473538658375852859ull}},{{0x53d70,0x53e3c,18149770742877224557ull}}}};
    for(const auto& s:spans){f.seekg(std::streamoff(s[0]-0xf800));std::uint64_t h=14695981039346656037ull;
        for(auto at=s[0];at<s[1];++at){const auto c=f.get();if(c<0){error="Loading text source truncated";return false;}h=(h^std::uint8_t(c))*1099511628211ull;}
        if(h!=s[2]){error="Loading text source differs";return false;}}
    NativeLoadingTextProfile next;next.ready_=true;out=next;error.clear();return true;
}
namespace native_loading_text_detail {
inline bool append(const NativeFinuGlyphProfile& profile,NativeFinuGlyphInput input,NativeFinuStringPlan& p,std::uint32_t glyph,std::uint32_t x,std::uint32_t y,std::uint32_t colour,std::string& error){
    input.font=&p.font;input.cursor=p.cursor;input.head=p.head;input.glyph=glyph;input.x=x;input.y=y;input.colour=colour;
    NativeFinuGlyphPlan next;if(!plan_native_finu_glyph(profile,input,next,error))return false;
    if(next.emitted)p.glyph_commands.push_back(input.cursor+4);
    p.font=std::move(next.font);p.cursor=next.cursor;p.head=next.head;p.final_x=x+next.advance;
    ++p.glyphs;p.emitted+=next.emitted;p.hits+=next.cache_hit;p.misses+=next.cache_miss;p.full+=next.cache_full;
    p.writes.insert(p.writes.end(),next.writes.begin(),next.writes.end());return true;
}
inline bool label(const NativeFinuGlyphProfile& profile,NativeFinuGlyphInput input,const std::vector<std::uint16_t>& text,NativeFinuStringPlan& p,std::string& error){
    std::uint32_t width=0;if(!measure_native_finu_string(profile,p.font,text,width,error))return false;
    //19704 handles '#',but53CF8's draw loop visits EVERY raw UTF16 code unit.
    // Signed SRA1 and SUBU match the source even when the width wraps.
    p.final_x=input.x-native_finu_detail::sar(width,1);
    for(unsigned n=0;n<4096;++n){
        if(n>=text.size()){error="Loading label lacks bounded terminator";return false;}
        if(!text[n])return true;
        if(!append(profile,input,p,text[n],p.final_x,input.y,0x808080,error))return false;
    }
    error="Loading label source budget exceeded";return false;
}
inline bool bar(const NativeFinuGlyphProfile& profile,NativeFinuGlyphInput input,std::uint32_t progress,NativeFinuStringPlan& p,std::string& error){
    if(!append(profile,input,p,124,168,214,0x808080,error)||!append(profile,input,p,124,336,214,0x808080,error))return false;
    // MULTU CCCCCCCD;HI>>2 is exact unsigned division by5,not a signed percent
    // or a clamped host progress value. Counts beyond100 light all20segments.
    const auto lit=std::uint32_t((std::uint64_t(progress)*0xcccccccdull)>>34);
    for(unsigned i=0;i<20;++i)if(!append(profile,input,p,92,176+8*i,214,i<lit?0x808080:0x404040,error))return false;
    return true;
}
}
inline bool plan_native_loading_label(const NativeLoadingTextProfile& loading,const NativeFinuGlyphProfile& glyph,NativeFinuGlyphInput input,const std::vector<std::uint16_t>& text,NativeFinuStringPlan& out,std::string& error){
    if(!loading.ready()||!glyph.ready()||!input.font){error="Loading label source/font unavailable";return false;}
    try{NativeFinuStringPlan p;p.font=*input.font;p.cursor=input.cursor;p.head=input.head;
        if(!native_loading_text_detail::label(glyph,input,text,p,error))return false;
        p.known=true;out=std::move(p);error.clear();return true;
    }catch(const std::exception& ex){error=std::string("Loading53CF8: ")+ex.what();return false;}
}
inline bool plan_native_loading_bar(const NativeLoadingTextProfile& loading,const NativeFinuGlyphProfile& glyph,NativeFinuGlyphInput input,std::uint32_t progress,bool progress_known,NativeFinuStringPlan& out,std::string& error){
    if(!loading.ready()||!glyph.ready()||!input.font||!progress_known){error="Loading bar source/font/progress7918C unavailable";return false;}
    try{NativeFinuStringPlan p;p.font=*input.font;p.cursor=input.cursor;p.head=input.head;
        if(!native_loading_text_detail::bar(glyph,input,progress,p,error))return false;
        p.known=true;out=std::move(p);error.clear();return true;
    }catch(const std::exception& ex){error=std::string("Loading53D70: ")+ex.what();return false;}
}
// Exact53E3C text subsequence:53D70 then53CF8(string82,256,200). The caller
// must still own and execute140F0,11630 and141C4;this function does not invent
// a loading IRQ,arena lifetime,source percentage or completed GPU frame.
inline bool plan_native_loading_text(const NativeLoadingTextProfile& loading,const NativeFinuGlyphProfile& glyph,NativeFinuGlyphInput input,std::uint32_t progress,bool progress_known,const std::vector<std::uint16_t>& label82,NativeFinuStringPlan& out,std::string& error){
    if(!loading.ready()||!glyph.ready()||!input.font||!progress_known){error="Loading text source/font/progress unavailable";return false;}
    try{NativeFinuStringPlan p;p.font=*input.font;p.cursor=input.cursor;p.head=input.head;
        if(!native_loading_text_detail::bar(glyph,input,progress,p,error))return false;
        input.x=256;input.y=200;
        if(!native_loading_text_detail::label(glyph,input,label82,p,error))return false;
        p.known=true;out=std::move(p);error.clear();return true;
    }catch(const std::exception& ex){error=std::string("Loading text composition: ")+ex.what();return false;}
}
}
