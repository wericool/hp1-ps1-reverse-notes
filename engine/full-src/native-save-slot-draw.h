#pragma once
#include "native-menu-text.h"
namespace hp1native {
// Whole535A0,3426C and30A98 as bounded native plans. No guest execution.
class NativeSaveSlotDrawProfile {
    bool ready_=false;std::array<std::int32_t,64> pulse_{};
    friend bool prepare_native_save_slot_draw(const std::filesystem::path&,NativeSaveSlotDrawProfile&,std::string&);
public:
    bool ready()const noexcept{return ready_;}
    std::int32_t pulse(std::uint32_t tick)const noexcept{return pulse_[tick&63u];}
};
inline bool prepare_native_save_slot_draw(const std::filesystem::path& gam,NativeSaveSlotDrawProfile& out,std::string& error){
    std::ifstream f(gam,std::ios::binary);if(!f){error="Save slot draw source unavailable";return false;}
    const std::array<std::array<std::uint64_t,3>,6> spans{{{{0x535a0,432,6854923578774875344ull}},{{0x3426c,452,217627913724547060ull}},{{0x30a98,172,15631829882573824404ull}},{{0x6c940,8192,5964674496695772237ull}},{{0x784d4,44,18049205854940201491ull}},{{0x78984,5,6821773616713854686ull}}}};
    NativeSaveSlotDrawProfile next;
    for(const auto& s:spans){f.seekg(std::streamoff(s[0]-0xf800));std::uint64_t hash=14695981039346656037ull;unsigned low=0;
        for(unsigned n=0;n<s[1];++n){const auto c=f.get();if(c<0){error="Save slot draw source truncated";return false;}const auto b=std::uint8_t(c);hash=(hash^b)*1099511628211ull;
            if(s[0]==0x6c940){if(n%128==0)low=b;if(n%128==1){const unsigned raw=low+(unsigned(b)<<8);const auto v=raw<32768?std::int32_t(raw):std::int32_t(raw)-65536;next.pulse_[n/128]=v>=0?v/128:-((-v+127)/128);}}}
        if(hash!=s[2]){error="Save slot draw source differs";return false;}}
    next.ready_=true;out=next;error.clear();return true;
}
struct NativeSaveSlotDrawInput {
    const SelectedSaveSlots* slots=nullptr;
    std::int32_t selected=-1;bool selected_known=false;
    std::uint32_t clock_78afc=0,card_descriptor_78308=0;
    bool clock_known=false,card_descriptor_known=false;
};
struct NativeSaveSlotDrawPlan {
    NativeWindowTextPlan text;FinuRegion widget,descriptors,packet;
    std::vector<FinuWrite> writes;unsigned labels=0,sprites=0;bool known=false;
};
inline std::int32_t native_save_slot_percent(std::uint32_t word){
    //535A0 wraps the shifted value*100 in32 bits BEFORE signed division47.
    const auto shifted=(word>>12)|((word&0x80000000u)?0xfff00000u:0u);
    const auto bits=shifted*100u;const auto signedValue=bits<0x80000000u?std::int64_t(bits):std::int64_t(bits)-0x100000000ll;
    return std::int32_t(signedValue/47);
}
inline bool plan_native_save_slot_draw(const NativeSaveSlotDrawProfile& profile,const NativeFinuGlyphProfile& glyph,
    const NativeHudSpriteProfile& sprite,NativeFinuGlyphInput input,NativeHudSpriteInput sprites,
    const NativeSaveSlotDrawInput& source,const hp1_native::text::GameStrings& common,NativeSaveSlotDrawPlan& out,std::string& error){
    if(!profile.ready()||!glyph.ready()||!sprite.ready()||!input.font||!source.slots||!source.selected_known||!source.card_descriptor_known||!common.source_bytes||common.entries.size()<=34){error="Save slots need qualified source/current FINU,slot,descriptor and text owners";return false;}
    if(source.selected>=0&&source.selected<3&&!source.clock_known){error="Selected save slot pulse consumes unknown78AFC";return false;}
    try{if(sprites.widget.coordinate<=0x78308&&std::uint64_t(sprites.widget.coordinate)+sprites.widget.bytes.size()>=0x7830c&&native_finu_detail::read(sprites.widget,0x78308-sprites.widget.coordinate,4)!=source.card_descriptor_78308)throw std::runtime_error("Save card GP word disagrees with overlapping widget owner");
        NativeSaveSlotDrawPlan next;next.text.font=*input.font;next.text.cursor=input.cursor;next.text.head=input.head;next.widget=sprites.widget;next.descriptors=sprites.descriptors;next.packet=sprites.packet;
        const auto append=[&](const std::vector<FinuWrite>& writes){next.writes.insert(next.writes.end(),writes.begin(),writes.end());for(const auto& w:writes)if(w.coordinate>=next.packet.coordinate&&std::uint64_t(w.coordinate)+w.width<=std::uint64_t(next.packet.coordinate)+next.packet.bytes.size())for(unsigned j=0;j<w.width;++j){next.packet.bytes[w.coordinate-next.packet.coordinate+j]=std::uint8_t(w.value>>(8*j));next.packet.known[w.coordinate-next.packet.coordinate+j]=1;}};
        const auto text=[&](const std::vector<std::uint16_t>& value,unsigned x,unsigned y,unsigned shade){input.font=&next.text.font;const auto before=next.text.writes.size();if(!append_native_window_flat_text(glyph,input,value,x,y,shade,false,next.text,error))throw std::runtime_error(error);std::vector<FinuWrite> part(next.text.writes.begin()+before,next.text.writes.end());append(part);++next.labels;};
        const auto word=[&](unsigned slot,unsigned at){std::uint32_t v=0;for(unsigned j=0;j<4;++j){if(!source.slots->known[slot][at+j])throw std::runtime_error("Save slot consumed unknown detail word");v|=std::uint32_t(source.slots->bytes[slot][at+j])<<(8*j);}return v;};
        for(unsigned i=0;i<3;++i){if(!source.slots->known[i][0])throw std::runtime_error("Save slot used flag unknown");const unsigned shade=std::uint32_t(source.selected==std::int32_t(i)?128+profile.pulse(source.clock_78afc):64)&255u;
            if(source.slots->bytes[i][0]){const auto percent=native_save_slot_percent(word(i,0x3e4));text(native_hud_numbers_detail::translate(next.text.font,std::to_string(percent)+"%"),120+120*i,165,shade);
                const auto bits=word(i,0x56c);const auto frames=bits<0x80000000u?std::int32_t(bits):std::int32_t(std::int64_t(bits)-0x100000000ll);text(native_hud_numbers_detail::translate(next.text.font,native_slot_time_3426c(frames)),102+120*i,182,shade);
            }else text(common.entries[34].glyphs,110+120*i,165,shade);
        }
        for(unsigned i=0;i<3;++i){sprites.widget=next.widget;sprites.descriptors=next.descriptors;sprites.packet=next.packet;sprites.cursor=next.text.cursor;sprites.head=next.text.head;NativeHudSpritePlan card;
            const auto shade=std::uint32_t(source.selected==std::int32_t(i)?191+profile.pulse(source.clock_78afc):64);
            if(!plan_native_hud_sprite(sprite,sprites,{100+120*i,85,source.card_descriptor_78308,shade,0,0,0},card,error))return false;
            append(card.writes);next.widget=std::move(card.widget);next.descriptors=std::move(card.descriptors);next.packet=std::move(card.packet);next.text.cursor=card.cursor;next.text.head=card.head;next.sprites+=card.emitted;
        }
        next.known=true;out=std::move(next);error.clear();return true;
    }catch(const std::exception& ex){error=std::string("Save slot packet transaction: ")+ex.what();return false;}
}
}
