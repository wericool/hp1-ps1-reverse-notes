#pragma once
#include "native-finu-glyph.h"
#include "native-world-text-window.h"
#include "game_strings.h"
namespace hp1native {
inline bool qualify_native_window_text_source(const std::filesystem::path& gam,std::string& error){
    std::ifstream file(gam,std::ios::binary);if(!file){error="Window text original source unavailable";return false;}
    const std::array<std::array<std::uint64_t,3>,7> spans{{{{0x52804,1108,10315125281949458211ull}},{{0x52fa8,1020,6326148298598068966ull}},{{0x53568,56,15992723883710679951ull}},{{0x19d98,684,17541325567694473301ull}},{{0x533a8,448,10824437719377357893ull}},{{0x34430,124,7468377952631145144ull}},{{0x78980,2,579205166424181249ull}}}};
    for(const auto& span:spans){file.seekg(std::streamoff(span[0]-0xf800));std::uint64_t h=14695981039346656037ull;for(unsigned n=0;n<span[1];++n){const auto v=file.get();if(v<0){error="Window text source truncated";return false;}h=(h^std::uint8_t(v))*1099511628211ull;}if(h!=span[2]){error="Window text original source differs";return false;}}
    error.clear();return true;
}
struct NativeWindowTextPlan {
    std::vector<std::uint32_t> glyph_commands;
    FinuLoadPrefixSnapshot font;std::vector<FinuWrite> writes;
    std::uint32_t cursor=0,head=0;unsigned windows=0,lines=0,glyphs=0,emitted=0,hits=0,misses=0,full=0,pending_ui=0,prompt_glyphs=0;
};
inline bool append_native_window_colour_text(const NativeFinuGlyphProfile& profile,NativeFinuGlyphInput input,const std::vector<std::uint16_t>& text,unsigned x,unsigned y,unsigned colour,bool right,NativeWindowTextPlan& next,std::string& error){
    unsigned width=0,budget=0;bool ended=false;
    for(const auto glyph:text){if(!glyph){ended=true;break;}if(++budget>4096){error="Window raw text budget exceeded";return false;}if(right)width+=native_finu_detail::read(next.font.payload,16ull+8ull*glyph,1);}
    if(!ended){error="Window raw text lacks owned terminator";return false;}
    input.x=x-width;input.y=y;input.colour=colour&0xffffffu;
    for(const auto glyph:text){if(!glyph)break;input.font=&next.font;input.cursor=next.cursor;input.head=next.head;input.glyph=glyph;NativeFinuGlyphPlan plan;if(!plan_native_finu_glyph(profile,input,plan,error))return false;if(plan.emitted)next.glyph_commands.push_back(input.cursor+4);input.x+=plan.advance;next.font=std::move(plan.font);next.cursor=plan.cursor;next.head=plan.head;++next.glyphs;next.emitted+=plan.emitted;next.hits+=plan.cache_hit;next.misses+=plan.cache_miss;next.full+=plan.cache_full;next.writes.insert(next.writes.end(),plan.writes.begin(),plan.writes.end());}
    return true;
}
inline bool append_native_window_flat_text(const NativeFinuGlyphProfile& profile,NativeFinuGlyphInput input,const std::vector<std::uint16_t>& text,unsigned x,unsigned y,unsigned shade,bool right,NativeWindowTextPlan& next,std::string& error){
    return append_native_window_colour_text(profile,input,text,x,y,(shade&255u)*0x010101u,right,next,error);
}
inline bool plan_native_window_text_packets(const NativeFinuGlyphProfile& profile,NativeFinuGlyphInput input,
    const std::array<NativeTextDrawObservation,2>& windows,const hp1_native::text::GameStrings* common,NativeWindowTextPlan& out,std::string& error){
    if(!input.font){error="Window text requires actual FINU owner";return false;}
    try{NativeWindowTextPlan next;next.font=*input.font;next.cursor=input.cursor;next.head=input.head;
        for(const auto& window:windows){next.pending_ui+=window.prompt_unresolved;
            if(window.draw_prompt){const auto glyph=native_finu_detail::read(next.font.payload,std::uint64_t(next.font.opaque_table)-next.font.payload.coordinate+2u*0x3cu,2);const auto before=next.emitted;
                // Actual78980 byte string3C,00 ->34450/34430 -> actual FINU
                // translation table;5318C flags4 makes19F44 flat128, not pulse.
                if(!append_native_window_flat_text(profile,input,{std::uint16_t(glyph),0},477,234,128,false,next,error)){return false;}
                next.prompt_glyphs+=next.emitted-before;
            }
            if(!window.reached){continue;}
            if(!window.layout_known){error="Window text original52804 layout unavailable";return false;}++next.windows;
            for(unsigned n=0;n<window.lines.size();++n){input.font=&next.font;input.cursor=next.cursor;input.head=next.head;input.x=window.x;input.y=std::uint32_t(window.y)+15u*n;NativeFinuStringPlan line;if(!plan_native_finu_string(profile,input,window.lines[n],line,error))return false;next.glyph_commands.insert(next.glyph_commands.end(),line.glyph_commands.begin(),line.glyph_commands.end());next.font=std::move(line.font);next.cursor=line.cursor;next.head=line.head;++next.lines;next.glyphs+=line.glyphs;next.emitted+=line.emitted;next.hits+=line.hits;next.misses+=line.misses;next.full+=line.full;next.writes.insert(next.writes.end(),line.writes.begin(),line.writes.end());}
            // Exact533A8 calls:19F44 flags5/4 force flat128 selected/64 other,
            // so the process-global pulsing branch is genuinely unconsumed.
            if(window.choice){if(!common||!common->source_bytes){error="Window choice needs actual common-language string owner";return false;}
                for(unsigned option=0;option<2;++option){const auto& text=common->entries[option?126u:201u].glyphs;const unsigned shade=window.choice_index==(option?0u:1u)?128u:64u;
                    if(!append_native_window_flat_text(profile,input,text,option?288u:224u,236,shade,!option,next,error))return false;
                }
            }
        }out=std::move(next);error.clear();return true;
    }catch(const std::exception& ex){error=std::string("Window text packet transaction: ")+ex.what();return false;}
}
}
