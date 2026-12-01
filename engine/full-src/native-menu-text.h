#pragma once
#include "native-window-text-packets.h"
#include "native-hud-numbers.h"
#include "native-options-menu.h"
namespace hp1native {
struct NativeMenuPulseState {
    std::uint32_t direction=0,armed=0,value=0;
    bool direction_known=false,armed_known=false,value_known=false;
};
class NativeMenuTextProfile {
    bool ready_=false;NativeMenuPulseState initial_;
    friend bool prepare_native_menu_text(const std::filesystem::path&,NativeMenuTextProfile&,std::string&);
public:bool ready()const noexcept{return ready_;}
    const NativeMenuPulseState& initial()const noexcept{return initial_;}
    NativeHudNumbersProfile centered;
};
inline bool prepare_native_menu_text(const std::filesystem::path& gam,NativeMenuTextProfile& out,std::string& error){
    std::ifstream file(gam,std::ios::binary);if(!file){error="Menu text source unavailable";return false;}
    const std::array<std::array<std::uint64_t,3>,3> spans{{{{0x19d98,0x2ac,17541325567694473301ull}},{{0x1073c,12,18005476777571012460ull}},{{0x77a60,12,3657747514720740084ull}}}};
    NativeMenuTextProfile next;std::array<std::uint32_t,3> words{};
    for(const auto& span:spans){file.seekg(std::streamoff(span[0]-0xf800));std::uint64_t hash=14695981039346656037ull;
        for(unsigned j=0;j<span[1];++j){const auto byte=file.get();if(byte<0){error="Menu text source truncated";return false;}hash=(hash^std::uint8_t(byte))*1099511628211ull;if(span[0]==0x77a60)words[j/4]|=std::uint32_t(std::uint8_t(byte))<<(8*(j%4));}
        if(hash!=span[2]){error="Menu text source differs";return false;}}
    if(!prepare_native_hud_numbers(gam,next.centered,error))return false;
    next.initial_={words[0],words[1],words[2],true,true,true};next.ready_=true;out=next;error.clear();return true;
}
inline bool arm_native_menu_pulse(const NativeMenuTextProfile& profile,NativeMenuPulseState& pulse,std::string& error){
    if(!profile.ready()){error="Menu pulse10744 source unavailable";return false;}pulse.armed=1;pulse.armed_known=true;error.clear();return true;
}
struct NativeMenuTextRequest {
    std::uint32_t callee=0,value=0,current=0,flags=0,x=0;
    std::uint32_t blue=0,alignment=0; //19D98: red=value,green=current,blue;nonzero alignment=right.
};
struct NativeMenuTextPlan {NativeFinuStringPlan text;NativeMenuPulseState pulse;std::vector<FinuWrite> writes;unsigned shade=0;};
inline bool plan_native_menu_text(const NativeMenuTextProfile& profile,const NativeFinuGlyphProfile& glyphProfile,
    NativeFinuGlyphInput input,const std::vector<std::uint16_t>& text,const NativeMenuTextRequest& call,
    const NativeMenuPulseState& pulse,NativeMenuTextPlan& out,std::string& error){
    if(!profile.ready()){error="Menu text source unqualified";return false;}
    try{NativeMenuTextPlan next;next.pulse=pulse;bool centered=false,right=false;unsigned shade=128;
        if(call.callee==0x1a044)centered=true;
        else if(call.callee==0x19d98){right=call.alignment!=0;shade=call.value&255;}
        else if(call.callee==0x19ecc){centered=true;shade=call.value==call.current?140:80;}
        else if(call.callee==0x19f44){right=(call.flags&1)!=0;
            if(call.value!=call.current)shade=64;
            else if(call.flags&4)shade=128;
            else{auto& p=next.pulse;
                if(!p.armed_known||!p.value_known){error="Menu selected text consumed pulse77A64/68 unknown";return false;}
                const auto store=[&](unsigned pc,unsigned address,std::uint32_t value){next.writes.push_back({pc,address,value,4});};
                if(p.armed){if(!p.direction_known){error="Menu pulse consumed direction77A60 unknown";return false;}
                    if(!p.direction){p.value-=3;store(0x19f90,0x77a68,p.value);if(p.value<96){p.value=96;store(0x19fa0,0x77a68,96);p.direction=1;store(0x19fa8,0x77a60,1);}}
                    else{p.value+=3;store(0x19fc0,0x77a68,p.value);if(p.value>=145){p.value=144;store(0x19fd0,0x77a68,144);p.direction=0;store(0x19fd4,0x77a60,0);}}
                    p.armed=0;store(0x19fd8,0x77a64,0);
                }shade=p.value&255;
            }
        }else{error="Menu text callee has no qualified source route";return false;}
        next.shade=shade;
        if(centered){if(!plan_native_hud_centered(profile.centered,glyphProfile,input,text,next.text,error,shade*0x010101u))return false;}
        else{NativeWindowTextPlan raw;if(!input.font){error="Menu raw text needs actual FINU owner";return false;}raw.font=*input.font;raw.cursor=input.cursor;raw.head=input.head;
            const auto colour=call.callee==0x19d98?((call.value&255)|((call.current&255)<<8)|((call.blue&255)<<16)):(shade&255)*0x010101u;
            if(!append_native_window_colour_text(glyphProfile,input,text,call.x,input.y,colour,right,raw,error))return false;
            std::uint32_t width=0;for(const auto g:text){if(!g)break;width+=native_finu_detail::read(input.font->payload,16ull+8ull*g,1);}
            next.text.font=std::move(raw.font);next.text.writes=std::move(raw.writes);next.text.glyph_commands=std::move(raw.glyph_commands);next.text.cursor=raw.cursor;next.text.head=raw.head;next.text.final_x=right?call.x:call.x+width;next.text.glyphs=raw.glyphs;next.text.emitted=raw.emitted;next.text.hits=raw.hits;next.text.misses=raw.misses;next.text.full=raw.full;next.text.known=true;
        }
        next.writes.insert(next.writes.end(),next.text.writes.begin(),next.text.writes.end());out=std::move(next);error.clear();return true;
    }catch(const std::exception& ex){error=std::string("Menu text transaction: ")+ex.what();return false;}
}
struct NativeMenuTextCallsPlan {NativeMenuTextPlan rendered;std::vector<NativeSaveMenuCall> effects;unsigned labels=0;};
// Consume actual typed2B698 output,keeping shared FINU/cache/OT and pulse in
// source call order. Non-text side effects remain explicit caller obligations.
inline bool plan_native_menu_text_calls(const NativeMenuTextProfile& profile,const NativeFinuGlyphProfile& glyphProfile,
    NativeFinuGlyphInput input,const NativeSaveMenuResult& calls,const hp1_native::text::GameStrings& common,
    const NativeMenuPulseState& pulse,NativeMenuTextCallsPlan& out,std::string& error){
    if(!profile.ready()||!input.font||!common.source_bytes||calls.calls.size()>4096){error="Menu call stream needs qualified source/FINU/common text and bounded calls";return false;}
    try{NativeMenuTextCallsPlan next;next.rendered.pulse=pulse;next.rendered.text.font=*input.font;next.rendered.text.cursor=input.cursor;next.rendered.text.head=input.head;
        for(const auto& call:calls.calls){if(call.pc!=native_menu_text&&call.pc!=native_menu_option&&call.pc!=native_options_option4&&call.pc!=0x19d98){
                if(call.pc==native_menu_sound||call.pc==native_menu_sound_play||call.pc==native_options_volume||call.pc==native_options_sound_mode||call.pc==native_options_display){next.effects.push_back(call);continue;}
                error="Menu GPU text stream has remaining non-text draw/caller: "+std::to_string(call.pc);return false;
            }
            if(call.a[0]>=common.entries.size()){error="Menu common string id out of source bounds";return false;}
            NativeMenuTextRequest request{call.pc,call.a[2],call.a[3],call.a[4],call.a[5]};
            if(call.pc==0x19d98){request.blue=call.a[4];request.alignment=call.a[5];request.x=call.arg6;}
            input.font=&next.rendered.text.font;input.cursor=next.rendered.text.cursor;input.head=next.rendered.text.head;input.y=call.a[1];NativeMenuTextPlan label;
            if(!plan_native_menu_text(profile,glyphProfile,input,common.entries[call.a[0]].glyphs,request,next.rendered.pulse,label,error))return false;
            next.rendered.pulse=label.pulse;next.rendered.shade=label.shade;next.rendered.writes.insert(next.rendered.writes.end(),label.writes.begin(),label.writes.end());
            auto& target=next.rendered.text;const auto& source=label.text;target.writes.insert(target.writes.end(),source.writes.begin(),source.writes.end());target.glyph_commands.insert(target.glyph_commands.end(),source.glyph_commands.begin(),source.glyph_commands.end());
            target.cursor=source.cursor;target.head=source.head;target.final_x=source.final_x;target.glyphs+=source.glyphs;target.emitted+=source.emitted;target.hits+=source.hits;target.misses+=source.misses;target.full+=source.full;target.font=std::move(label.text.font);++next.labels;
        }
        next.rendered.text.known=true;out=std::move(next);error.clear();return true;
    }catch(const std::exception& ex){error=std::string("Menu call stream transaction: ")+ex.what();return false;}
}
}
