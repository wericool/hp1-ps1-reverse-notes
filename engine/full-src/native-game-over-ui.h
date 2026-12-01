#pragma once
#include "native-game-over-check.h"
#include "native-menu-text.h"
#include "native-source-picture.h"
#include "language_string_heap.h"
namespace hp1native {
struct NativeGameOverUiPlan {
    NativeGameOverCheckPlan control;
    NativeMenuTextCallsPlan text;
    NativeSourcePicturePlan picture;
    unsigned labels=0,glyphs=0;bool planned=false;
};
// Compose actual2516C text and picture on ONE incoming packet/cache/OT owner.
// This is unpublished preparation. Audio/fade effects, controller sampling,
// entry lifetime and GPU submission remain the live caller's obligations.
inline bool plan_native_game_over_ui(const NativeGameOverCheckProfile& control,const NativeMenuTextProfile& menu,
    const NativeFinuGlyphProfile& glyphs,const NativeSourcePictureProfile& picture,NativeGameOverCheckWords words,
    const LanguageStringHeapSnapshot& language,NativeFinuGlyphInput input,const FinuRegion& backing,
    const NativeMenuPulseState& pulse,NativeGameOverUiPlan& out,std::string& error){
    if(!language.known||!language.generation||!language.table_base||!language.strings.source_bytes||!input.font||!input.frame_known||!input.coordinates_known||
       backing.coordinate!=input.buffer_base||backing.bytes.size()!=input.buffer_bytes||backing.bytes.size()!=backing.known.size()){
        error="Game over UI needs actual language/font and same bounded incoming packet owner";return false;
    }
    try{
        NativeGameOverUiPlan next;constexpr std::array<unsigned,5> ids{{127,128,193,150,147}};
        for(unsigned j=0;j<ids.size();++j){words.strings[j]=language.pointers[ids[j]];words.strings_known.set(j);}
        if(!plan_native_game_over_check(control,words,next.control,error))return false;
        NativeSaveMenuResult calls;if(!native_game_over_text_calls(next.control,calls,error)||
           !plan_native_menu_text_calls(menu,glyphs,input,calls,language.strings,pulse,next.text,error))return false;
        auto packet=backing;
        for(const auto& w:next.text.rendered.text.writes)if(w.coordinate>=packet.coordinate&&std::uint64_t(w.coordinate)+w.width<=std::uint64_t(packet.coordinate)+packet.bytes.size()){
            for(unsigned j=0;j<w.width;++j){packet.bytes[w.coordinate-packet.coordinate+j]=std::uint8_t(w.value>>(8*j));packet.known[w.coordinate-packet.coordinate+j]=1;}
        }
        const NativeGameOverCheckEffect* draw=nullptr;
        for(const auto& e:next.control.effects)if(e.kind==NativeGameOverCheckEffect::Kind::Call&&e.address==0x11d4c){if(draw||e.argument_count!=13){error="Game over UI picture call is ambiguous";return false;}draw=&e;}
        if(!draw){error="Game over UI lacks its source picture call";return false;}
        const auto& a=draw->arguments;NativeSourcePictureInput image;image.arguments_known=true;image.frame_known=input.frame_known;
        image.depth=a[0];image.ordering_slot=a[1];image.width=a[2];image.height=a[3];image.source_x=a[4];image.source_y=a[5];image.screen_x=a[6];image.screen_y=a[7];image.u_offset=a[8];image.clut_x=a[9];image.clut_y=a[10];image.semi_mode=a[11];image.shade=a[12];
        image.index=input.index;image.table=input.table_coordinate;image.cursor=next.text.rendered.text.cursor;image.head=next.text.rendered.text.head;image.packet=std::move(packet);
        if(!plan_native_source_picture(picture,image,next.picture,error))return false;
        next.labels=next.text.labels;next.glyphs=next.text.rendered.text.emitted;next.planned=true;out=std::move(next);error.clear();return true;
    }catch(const std::exception& e){error=std::string("Game over UI preparation: ")+e.what();return false;}
}
}
