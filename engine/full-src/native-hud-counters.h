#pragma once
#include "native-hud-special.h"
namespace hp1native {
class NativeHudCountersProfile {
    bool ready_=false;
    friend bool prepare_native_hud_counters(const std::filesystem::path&,NativeHudCountersProfile&,std::string&);
public:bool ready()const noexcept{return ready_;}
};
inline bool prepare_native_hud_counters(const std::filesystem::path& gam,NativeHudCountersProfile& out,std::string& error){
    std::ifstream f(gam,std::ios::binary);if(!f){error="HUD counters source unavailable";return false;}f.seekg(0x2dbe0-0xf800);std::uint64_t h=14695981039346656037ull;
    for(unsigned n=0;n<0x4b0;++n){const auto v=f.get();if(v<0){error="HUD counters source truncated";return false;}h=(h^std::uint8_t(v))*1099511628211ull;}
    if(h!=11213371443511142797ull){error="HUD counters source differs";return false;}NativeHudCountersProfile next;next.ready_=true;out=next;error.clear();return true;
}
struct NativeHudCountersInput {
    NativeHudSpecialInput special;
    // Actual runtime words7CB24,28,2C,30,34,38; not derived from scene IDs.
    std::array<std::uint32_t,6> runtime{};
    std::array<bool,6> runtime_known{};
};
struct NativeHudCountersCall {
    enum Kind{Special,Decimal,Sprite}kind=Special;
    unsigned before_writes=0;
    std::uint32_t x=0,y=0,value=0;
};
struct NativeHudCountersPlan {NativeHudStatePlan hud;std::vector<NativeHudCountersCall> calls;bool known=false;};
// Whole2DBE0. Position halfword truncation, signed comparisons and byte speeds
// are deliberately retained, including the source's non-monotonic wrap edges.
inline bool plan_native_hud_counters(const NativeHudCountersProfile& profile,const NativeHudStateSnapshot& state,
    const hp1_native::gameplay::Globals::HudPanel& panel,const NativeHudCountersInput& in,NativeHudCountersPlan& out,std::string& error){
    if(!profile.ready()||!in.special.control_known){error="HUD counters need source and actual control77610";return false;}
    try{using namespace native_hud_state_detail;NativeHudCountersPlan next;next.hud.state=state;next.hud.panel=panel;
        if(!in.special.control){
            const auto rd=[&](unsigned at,unsigned width){return read(next.hud,at,width);};
            const auto putv=[&](unsigned pc,unsigned at,std::uint32_t value,unsigned width){put(next.hud,pc,at,value,width);};
            const auto signed16=[](std::uint32_t v){return std::int32_t(std::int16_t(v));};
            const auto runtime=[&](unsigned index){if(!in.runtime_known.at(index))throw std::runtime_error("HUD counter consumed runtime word unknown");return in.runtime[index];};
            const auto animate=[&](unsigned pos,unsigned speed,bool retreat,unsigned pc){
                if(retreat){if(signed16(rd(pos,2))>=56)putv(pc+0x28,speed,16,1);else{const auto v=rd(speed,1);if(v>=3)putv(pc+0x28,speed,v-1,1);}
                    const auto v=rd(pos,2)-(rd(speed,1)>>1);putv(pc+0x3c,pos,v,2);if(std::int16_t(v)<0)putv(pc+0x50,pos,0,2);
                }else{const auto v=rd(speed,1);if(v<16)putv(pc+0x14,speed,v+1,1);const auto p=rd(pos,2)+(rd(speed,1)>>1);putv(pc+0x28,pos,p,2);if(std::int16_t(p)>=81)putv(pc+0x40,pos,80,2);}
            };
            putv((panel.flags&0x200)?0x2dc14:0x2dc08,0xd70,(panel.flags&0x200)?4:0,4);
            const bool retreat=rd(0xd70,4)!=0;if(retreat)putv(0x2dc2c,0xd70,rd(0xd70,4)-1,4);
            animate(0xd8c,0xda2,retreat,retreat?0x2dc28:0x2dc80);
            animate(0xd9c,0xdaa,native_finu_detail::sar(runtime(3),12)!=0,native_finu_detail::sar(in.runtime[3],12)?0x2dcdc:0x2dd34);
            animate(0xd9a,0xda9,native_finu_detail::sar(runtime(5),12)!=0,native_finu_detail::sar(in.runtime[5],12)?0x2dd90:0x2dde8);
            animate(0xd98,0xda8,native_finu_detail::sar(runtime(4),12)!=0,native_finu_detail::sar(in.runtime[4],12)?0x2de44:0x2de9c);
            next.calls.push_back({NativeHudCountersCall::Special,unsigned(next.hud.writes.size()),0,0,0});
            const auto number=[&](unsigned position,unsigned runtimeIndex,unsigned x,unsigned spriteX,unsigned descriptor){const auto p=rd(position,2);if(signed16(p)>=80)return;if(!in.special.letterbox_known)throw std::runtime_error("HUD counters consumed letterbox789B0 unknown");const auto y=in.special.letterbox;
                next.calls.push_back({NativeHudCountersCall::Decimal,unsigned(next.hud.writes.size()),x,y-(std::uint32_t(signed16(p))-18u),native_finu_detail::sar(runtime(runtimeIndex),12)});
                next.calls.push_back({NativeHudCountersCall::Sprite,unsigned(next.hud.writes.size()),spriteX,y-std::uint32_t(signed16(p)),descriptor});};
            number(0xd9a,2,274,242,30);number(0xd98,1,274,242,29);number(0xd9c,0,256,224,28);
            const auto position=rd(0xd8c,2);if(signed16(position)<80){if(!in.special.progress)throw std::runtime_error("HUD points consumed progress unavailable");const auto points=progress(*in.special.progress,0x827f8,4);next.hud.state.cached_points_7b57c=points;next.hud.writes.push_back({0x2e030,0x7b57c,points,4});
                if(!(panel.flags&2)){if(!in.special.letterbox_known)throw std::runtime_error("HUD points consumed letterbox789B0 unknown");next.calls.push_back({NativeHudCountersCall::Decimal,unsigned(next.hud.writes.size()),256,in.special.letterbox-(std::uint32_t(signed16(position))-18u),points>>12});next.calls.push_back({NativeHudCountersCall::Sprite,unsigned(next.hud.writes.size()),224,in.special.letterbox-std::uint32_t(signed16(position)),2});}}
        }
        next.known=true;out=std::move(next);error.clear();return true;
    }catch(const std::exception& ex){error=std::string("HUD counters transaction: ")+ex.what();return false;}
}
inline bool plan_native_hud_counters_render(const NativeHudCountersProfile& profile,const NativeHudSpecialProfile& special,
    const NativeHudNumbersProfile& numbers,const NativeFinuGlyphProfile& glyphProfile,const NativeHudSpriteProfile& spriteProfile,
    const NativeHudStateSnapshot& state,const hp1_native::gameplay::Globals::HudPanel& panel,const NativeHudCountersInput& input,
    NativeFinuGlyphInput fontInput,NativeHudSpriteInput spriteInput,std::uint32_t mode,bool mode_known,NativeHudSpecialRenderPlan& out,std::string& error){
    try{NativeHudCountersPlan journal;if(!plan_native_hud_counters(profile,state,panel,input,journal,error))return false;
        NativeHudSpecialRenderPlan next;next.hud=journal.hud;next.hud.writes.clear();if(fontInput.font)next.font=*fontInput.font;next.packet=spriteInput.packet;next.widget=spriteInput.widget;next.descriptors=spriteInput.descriptors;next.cursor=fontInput.cursor;next.head=fontInput.head;unsigned emitted=0;
        if(!journal.calls.empty()&&(spriteInput.index!=fontInput.index||spriteInput.cursor!=fontInput.cursor||spriteInput.head!=fontInput.head||spriteInput.table_coordinate!=fontInput.table_coordinate||fontInput.buffer_base!=next.packet.coordinate||fontInput.buffer_bytes!=next.packet.bytes.size()||next.packet.known.size()!=next.packet.bytes.size()))throw std::runtime_error("HUD counters need one selected packet/OT preimage");
        const auto apply=[&](const std::vector<FinuWrite>& writes){for(const auto& w:writes){if(w.coordinate>=next.packet.coordinate&&std::uint64_t(w.coordinate)+w.width<=std::uint64_t(next.packet.coordinate)+next.packet.bytes.size())for(unsigned j=0;j<w.width;++j){next.packet.bytes[w.coordinate-next.packet.coordinate+j]=std::uint8_t(w.value>>(8*j));next.packet.known[w.coordinate-next.packet.coordinate+j]=1;}next.writes.push_back(w);}};
        const auto font=[&](NativeFinuStringPlan& plan){next.font=std::move(plan.font);next.cursor=plan.cursor;next.head=plan.head;next.glyphs+=plan.emitted;next.glyph_commands.insert(next.glyph_commands.end(),plan.glyph_commands.begin(),plan.glyph_commands.end());apply(plan.writes);};
        for(const auto& call:journal.calls){while(emitted<call.before_writes){const auto& w=journal.hud.writes.at(emitted++);next.writes.push_back(w);next.hud.writes.push_back(w);}
            fontInput.font=&next.font;fontInput.cursor=next.cursor;fontInput.head=next.head;fontInput.buffer_base=next.packet.coordinate;fontInput.buffer_bytes=unsigned(next.packet.bytes.size());fontInput.x=call.x;fontInput.y=call.y;
            spriteInput.packet=next.packet;spriteInput.widget=next.widget;spriteInput.descriptors=next.descriptors;spriteInput.cursor=next.cursor;spriteInput.head=next.head;
            if(call.kind==NativeHudCountersCall::Special){NativeHudSpecialRenderPlan plan;if(!plan_native_hud_special_render(special,numbers,glyphProfile,spriteProfile,next.hud.state,next.hud.panel,input.special,fontInput,spriteInput,mode,mode_known,plan,error))return false;
                next.hud.panel=plan.hud.panel;next.hud.writes.insert(next.hud.writes.end(),plan.hud.writes.begin(),plan.hud.writes.end());next.font=std::move(plan.font);next.widget=std::move(plan.widget);next.descriptors=std::move(plan.descriptors);next.cursor=plan.cursor;next.head=plan.head;next.glyphs+=plan.glyphs;next.sprites+=plan.sprites;next.glyph_commands.insert(next.glyph_commands.end(),plan.glyph_commands.begin(),plan.glyph_commands.end());apply(plan.writes);
            }else if(call.kind==NativeHudCountersCall::Decimal){NativeHudNumberPlan plan;if(!plan_native_hud_number(numbers,glyphProfile,fontInput,call.value,plan,error))return false;font(plan.finu);
            }else{NativeHudSpritePlan plan;NativeHudSpriteCall c;c.x=call.x;c.y=call.y;c.descriptor=call.value;c.shade=127;if(!plan_native_hud_sprite(spriteProfile,spriteInput,c,plan,error))return false;next.widget=std::move(plan.widget);next.descriptors=std::move(plan.descriptors);next.cursor=plan.cursor;next.head=plan.head;next.sprites+=plan.emitted;apply(plan.writes);}
        }
        while(emitted<journal.hud.writes.size()){const auto& w=journal.hud.writes[emitted++];next.writes.push_back(w);next.hud.writes.push_back(w);}next.known=true;out=std::move(next);error.clear();return true;
    }catch(const std::exception& ex){error=std::string("HUD counters render transaction: ")+ex.what();return false;}
}
}
