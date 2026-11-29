#pragma once
#include "native-hud-state.h"
#include "native-hud-numbers.h"
#include "game_strings.h"
namespace hp1native {
class NativeHudSpecialProfile {
    bool ready_=false;
    friend bool prepare_native_hud_special(const std::filesystem::path&,NativeHudSpecialProfile&,std::string&);
public:bool ready()const noexcept{return ready_;}
};
inline bool prepare_native_hud_special(const std::filesystem::path& gam,NativeHudSpecialProfile& out,std::string& error){
    std::ifstream f(gam,std::ios::binary);if(!f){error="HUD special source unavailable";return false;}f.seekg(0x2d6e8-0xf800);std::uint64_t h=14695981039346656037ull;
    for(unsigned n=0;n<0x170;++n){const auto v=f.get();if(v<0){error="HUD special source truncated";return false;}h=(h^std::uint8_t(v))*1099511628211ull;}if(h!=16522817517829388435ull){error="HUD special source differs";return false;}NativeHudSpecialProfile next;next.ready_=true;out=next;error.clear();return true;
}
struct NativeHudSpecialInput {
    bool control_known=false,letterbox_known=false,time_known=false;
    std::uint32_t control=0,letterbox=0,time_7cb1c=0;
    const SelectedProgressImage* progress=nullptr;
    const hp1_native::text::GameStrings* common=nullptr;
};
struct NativeHudUiCall {
    enum Kind{CenteredCommon,Time}kind=CenteredCommon;
    std::uint32_t source_pc=0,string_index=0,x=0,y=0,value=0;unsigned before_writes=0;
};
struct NativeHudSpecialPlan {NativeHudStatePlan hud;std::vector<NativeHudUiCall> calls;bool known=false;};
// Whole2D6E8 caller: exact VM timer-byte updates and ordered calls. Rendering
// its common-string calls still requires the actual1A044/19A14 producer.
inline bool plan_native_hud_special(const NativeHudSpecialProfile& profile,const NativeHudStateSnapshot& state,
    const hp1_native::gameplay::Globals::HudPanel& panel,const NativeHudSpecialInput& in,NativeHudSpecialPlan& out,std::string& error){
    if(!profile.ready()||!in.control_known){error="HUD special needs actual control77610";return false;}
    try{NativeHudSpecialPlan next;next.hud.state=state;next.hud.panel=panel;
        if(!in.control&&(panel.flags&0x800u)){
            const auto label=[&](unsigned pc,unsigned index,std::uint32_t y){if(!in.common||!in.common->source_bytes)throw std::runtime_error("HUD special consumed common string table unavailable");next.calls.push_back({NativeHudUiCall::CenteredCommon,pc,index,0,y,0,unsigned(next.hud.writes.size())});};
            const auto time=[&](unsigned pc,std::uint32_t y,std::uint32_t raw){next.calls.push_back({NativeHudUiCall::Time,pc,0,224,y,native_finu_detail::sar(raw,12),unsigned(next.hud.writes.size())});};
            if(panel.bytes[1]){if(!in.letterbox_known||!in.time_known)throw std::runtime_error("HUD special consumed letterbox/runtime unknown");const auto y=std::int32_t(in.letterbox)<16?16u:in.letterbox;label(0x2d750,25,y+18);time(0x2d768,y+20,in.time_7cb1c);}
            const auto popup=[&](unsigned byte,unsigned labelIndex,unsigned storePC,unsigned labelPC,unsigned timePC){if(!next.hud.panel.bytes[byte])return;native_hud_state_detail::put(next.hud,storePC,0xd82+byte,unsigned(next.hud.panel.bytes[byte])-1,1);label(labelPC,labelIndex,198);
                if(next.hud.panel.bytes[byte]&8u){if(!in.progress)throw std::runtime_error("HUD popup consumed primary progress unavailable");const auto episode=native_hud_state_detail::progress(*in.progress,0x82424,2);const auto address=std::uint32_t(0x82964u+4u*(episode-1u));time(timePC,200,native_hud_state_detail::progress(*in.progress,address,4));}
            };
            popup(0,6,0x2d794,0x2d798,0x2d7d4);popup(2,196,0x2d800,0x2d804,0x2d840);
        }
        next.known=true;out=std::move(next);error.clear();return true;
    }catch(const std::exception& ex){error=std::string("HUD special transaction: ")+ex.what();return false;}
}
struct NativeHudSpecialRenderPlan {
    NativeHudStatePlan hud;FinuLoadPrefixSnapshot font;
    FinuRegion packet,widget,descriptors;std::vector<FinuWrite> writes;std::vector<std::uint32_t> glyph_commands;
    std::uint32_t cursor=0,head=0;unsigned glyphs=0,sprites=0;bool known=false;
};
// Compose the exact ordered state stores AND all actual rendering callees.
// This is a private native plan; normal HUD2E520 still owns its admission/phase.
inline bool plan_native_hud_special_render(const NativeHudSpecialProfile& profile,const NativeHudNumbersProfile& numbers,
    const NativeFinuGlyphProfile& glyphProfile,const NativeHudSpriteProfile& spriteProfile,
    const NativeHudStateSnapshot& state,const hp1_native::gameplay::Globals::HudPanel& panel,const NativeHudSpecialInput& input,
    NativeFinuGlyphInput fontInput,NativeHudSpriteInput spriteInput,std::uint32_t mode,bool mode_known,
    NativeHudSpecialRenderPlan& out,std::string& error){
    try{NativeHudSpecialPlan journal;if(!plan_native_hud_special(profile,state,panel,input,journal,error))return false;
        NativeHudSpecialRenderPlan next;next.hud=std::move(journal.hud);if(fontInput.font)next.font=*fontInput.font;next.packet=spriteInput.packet;next.widget=spriteInput.widget;next.descriptors=spriteInput.descriptors;next.cursor=fontInput.cursor;next.head=fontInput.head;unsigned emittedWrites=0;
        if(!journal.calls.empty()&&(spriteInput.index!=fontInput.index||spriteInput.cursor!=fontInput.cursor||spriteInput.head!=fontInput.head||spriteInput.table_coordinate!=fontInput.table_coordinate||fontInput.buffer_base!=next.packet.coordinate||fontInput.buffer_bytes!=next.packet.bytes.size()||next.packet.known.size()!=next.packet.bytes.size())){error="HUD special rendering needs one shared selected packet/OT preimage";return false;}
        const auto apply=[&](const std::vector<FinuWrite>& writes){for(const auto& w:writes){if(w.coordinate>=next.packet.coordinate&&std::uint64_t(w.coordinate)+w.width<=std::uint64_t(next.packet.coordinate)+next.packet.bytes.size())for(unsigned j=0;j<w.width;++j){next.packet.bytes[w.coordinate-next.packet.coordinate+j]=std::uint8_t(w.value>>(8*j));next.packet.known[w.coordinate-next.packet.coordinate+j]=1;}next.writes.push_back(w);}};
        const auto font=[&](NativeFinuStringPlan& plan){next.font=std::move(plan.font);next.cursor=plan.cursor;next.head=plan.head;next.glyphs+=plan.emitted;next.glyph_commands.insert(next.glyph_commands.end(),plan.glyph_commands.begin(),plan.glyph_commands.end());apply(plan.writes);};
        for(const auto& call:journal.calls){while(emittedWrites<call.before_writes)next.writes.push_back(next.hud.writes.at(emittedWrites++));
            fontInput.font=&next.font;fontInput.cursor=next.cursor;fontInput.head=next.head;fontInput.buffer_base=next.packet.coordinate;fontInput.buffer_bytes=unsigned(next.packet.bytes.size());fontInput.x=call.x;fontInput.y=call.y;
            if(call.kind==NativeHudUiCall::CenteredCommon){NativeFinuStringPlan plan;if(!plan_native_hud_centered(numbers,glyphProfile,fontInput,input.common->entries.at(call.string_index).glyphs,plan,error))return false;font(plan);}
            else{spriteInput.widget=next.widget;spriteInput.descriptors=next.descriptors;spriteInput.packet=next.packet;spriteInput.cursor=next.cursor;spriteInput.head=next.head;NativeHudNumberPlan plan;if(!plan_native_hud_time(numbers,glyphProfile,fontInput,spriteProfile,spriteInput,call.value,mode,mode_known,plan,error))return false;
                if(plan.uses_finu)font(plan.finu);else{next.widget=std::move(plan.sprites.widget);next.descriptors=std::move(plan.sprites.descriptors);next.cursor=plan.sprites.cursor;next.head=plan.sprites.head;next.sprites+=plan.sprites.emitted;apply(plan.sprites.writes);}
            }
        }
        while(emittedWrites<next.hud.writes.size())next.writes.push_back(next.hud.writes[emittedWrites++]);
        next.known=true;out=std::move(next);error.clear();return true;
    }catch(const std::exception& ex){error=std::string("HUD special render transaction: ")+ex.what();return false;}
}

}
