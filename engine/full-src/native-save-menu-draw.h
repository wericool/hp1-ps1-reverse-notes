#pragma once
#include "native-save-slot-draw.h"
namespace hp1native {
struct NativeSaveMenuDrawPlan {
    NativeMenuTextPlan rendered;FinuRegion widget,descriptors,packet;
    std::vector<NativeSaveMenuCall> effects;unsigned labels=0,sprites=0;
};
//318B8's actual typed call stream. One private font/packet/OT owner,including
//535A0's nested calls;storage,audio and resume effects remain caller-owned.
inline bool plan_native_save_menu_draw(const NativeSaveSlotDrawProfile& slotsProfile,const NativeMenuTextProfile& menu,
    const NativeFinuGlyphProfile& glyph,const NativeHudSpriteProfile& sprite,NativeFinuGlyphInput input,NativeHudSpriteInput sprites,
    const NativeSaveSlotDrawInput& slots,const NativeSaveMenuResult& calls,const hp1_native::text::GameStrings& common,
    const NativeMenuPulseState& pulse,NativeSaveMenuDrawPlan& out,std::string& error){
    if(!slotsProfile.ready()||!menu.ready()||!input.font||!common.source_bytes||calls.calls.size()>4096||sprites.cursor!=input.cursor||sprites.head!=input.head||sprites.index!=input.index||sprites.table_coordinate!=input.table_coordinate){error="Save menu draw needs the same qualified font,packet and OT owners";return false;}
    try{NativeSaveMenuDrawPlan next;next.rendered.pulse=pulse;auto& text=next.rendered.text;text.font=*input.font;text.cursor=input.cursor;text.head=input.head;next.widget=sprites.widget;next.descriptors=sprites.descriptors;next.packet=sprites.packet;
        const auto append=[&](const std::vector<FinuWrite>& writes){next.rendered.writes.insert(next.rendered.writes.end(),writes.begin(),writes.end());for(const auto& w:writes)if(w.coordinate>=next.packet.coordinate&&std::uint64_t(w.coordinate)+w.width<=std::uint64_t(next.packet.coordinate)+next.packet.bytes.size())for(unsigned j=0;j<w.width;++j){next.packet.bytes[w.coordinate-next.packet.coordinate+j]=std::uint8_t(w.value>>(8*j));next.packet.known[w.coordinate-next.packet.coordinate+j]=1;}};
        const auto merge=[&](NativeFinuStringPlan& part){text.writes.insert(text.writes.end(),part.writes.begin(),part.writes.end());text.glyph_commands.insert(text.glyph_commands.end(),part.glyph_commands.begin(),part.glyph_commands.end());text.cursor=part.cursor;text.head=part.head;text.final_x=part.final_x;text.glyphs+=part.glyphs;text.emitted+=part.emitted;text.hits+=part.hits;text.misses+=part.misses;text.full+=part.full;text.font=std::move(part.font);};
        for(const auto& call:calls.calls){input.font=&text.font;input.cursor=text.cursor;input.head=text.head;
            if(call.pc==native_menu_slot_list){sprites.widget=next.widget;sprites.descriptors=next.descriptors;sprites.packet=next.packet;sprites.cursor=text.cursor;sprites.head=text.head;NativeSaveSlotDrawPlan list;
                if(!plan_native_save_slot_draw(slotsProfile,glyph,sprite,input,sprites,slots,common,list,error))return false;
                append(list.writes);next.widget=std::move(list.widget);next.descriptors=std::move(list.descriptors);next.packet=std::move(list.packet);next.labels+=list.labels;next.sprites+=list.sprites;
                auto& part=list.text;text.glyph_commands.insert(text.glyph_commands.end(),part.glyph_commands.begin(),part.glyph_commands.end());text.writes.insert(text.writes.end(),part.writes.begin(),part.writes.end());text.font=std::move(part.font);text.cursor=part.cursor;text.head=part.head;text.glyphs+=part.glyphs;text.emitted+=part.emitted;text.hits+=part.hits;text.misses+=part.misses;text.full+=part.full;continue;
            }
            if(call.pc==native_menu_resume){next.effects.push_back(call);continue;}
            NativeFinuStringPlan part;
            if(call.pc==native_menu_line){if(call.a[0]>=common.entries.size()){error="Save menu line outside original common strings";return false;}input.y=call.a[1];const auto colour=(call.a[2]&255u)|((call.a[3]&255u)<<8)|((call.a[4]&255u)<<16);
                if(!plan_native_hud_centered(menu.centered,glyph,input,common.entries[call.a[0]].glyphs,part,error,colour))return false;
                append(part.writes);++next.labels;
            }else{NativeSaveMenuResult single;single.calls.push_back(call);NativeMenuTextCallsPlan label;if(!plan_native_menu_text_calls(menu,glyph,input,single,common,next.rendered.pulse,label,error))return false;
                append(label.rendered.writes);next.rendered.pulse=label.rendered.pulse;next.rendered.shade=label.rendered.shade;next.labels+=label.labels;next.effects.insert(next.effects.end(),label.effects.begin(),label.effects.end());part=std::move(label.rendered.text);
            }
            merge(part);
        }
        text.known=true;out=std::move(next);error.clear();return true;
    }catch(const std::exception& ex){error=std::string("Save menu draw transaction: ")+ex.what();return false;}
}
}
