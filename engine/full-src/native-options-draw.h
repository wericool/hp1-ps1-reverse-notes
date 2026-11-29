#pragma once
#include "native-menu-text.h"
#include "native-hud-sprite.h"
#include <cstring>
namespace hp1native {
class NativeOptionsDrawProfile {
 bool ready_=false;
 friend bool prepare_native_options_draw(const std::filesystem::path&,NativeOptionsDrawProfile&,std::string&);
public:bool ready()const noexcept{return ready_;}
};
inline bool prepare_native_options_draw(const std::filesystem::path& gam,NativeOptionsDrawProfile& out,std::string& error){
 std::ifstream f(gam,std::ios::binary);if(!f){error="Options draw source unavailable";return false;}
 const std::array<std::array<std::uint64_t,3>,2> spans{{{{0x2b354,0x184,207721018751050702ull}},{{0x2c744,0xb0,11704596225908047892ull}}}};
 for(const auto& s:spans){f.seekg(std::streamoff(s[0]-0xf800));std::uint64_t h=14695981039346656037ull;for(unsigned n=0;n<s[1];++n){const auto c=f.get();if(c<0){error="Options draw source truncated";return false;}h=(h^std::uint8_t(c))*1099511628211ull;}if(h!=s[2]){error="Options draw source differs";return false;}}
 NativeOptionsDrawProfile next;next.ready_=true;out=next;error.clear();return true;
}
//2B488 reads every raw16-bit glyph until NUL, including35/backslash.
inline bool measure_native_options_text(const NativeOptionsDrawProfile& profile,const FinuLoadPrefixSnapshot& font,const std::vector<std::uint16_t>& glyphs,std::uint32_t& out,std::string& error){
 if(!profile.ready()||!font.known){error="Options width needs actual qualified font";return false;}
 try{std::uint32_t width=0;for(unsigned n=0;n<glyphs.size()&&n<4096;++n){if(!glyphs[n]){out=width;error.clear();return true;}width+=native_finu_detail::read(font.payload,16ull+8ull*glyphs[n],1);}error="Options width lacks bounded terminator";return false;}catch(const std::exception& ex){error=ex.what();return false;}
}
//2B354 draw suffix AFTER native_options_frame has applied its scalar/repeat
//part. Eight19780 calls; every x step uses196E4(36), even for filled glyph38.
inline bool plan_native_options_slider(const NativeOptionsDrawProfile& profile,const NativeFinuGlyphProfile& glyph,NativeFinuGlyphInput input,std::uint32_t value,NativeFinuStringPlan& out,std::string& error){
 if(!profile.ready()||!input.font){error="Options slider needs qualified source/font";return false;}
 try{NativeFinuStringPlan next;next.font=*input.font;next.cursor=input.cursor;next.head=input.head;std::int16_t signedValue;const auto bits=std::uint16_t(value);std::memcpy(&signedValue,&bits,2);const auto cutoff=std::uint32_t((9*std::int32_t(signedValue))/128);const auto stride=native_finu_detail::read(next.font.payload,16ull+8ull*36,1);input.x=248;input.colour=0x808080;
  for(unsigned i=0;i<8;++i){input.font=&next.font;input.cursor=next.cursor;input.head=next.head;input.glyph=i<cutoff?38:36;NativeFinuGlyphPlan part;if(!plan_native_finu_glyph(glyph,input,part,error))return false;if(part.emitted)next.glyph_commands.push_back(input.cursor+4);next.font=std::move(part.font);next.cursor=part.cursor;next.head=part.head;next.writes.insert(next.writes.end(),part.writes.begin(),part.writes.end());++next.glyphs;next.emitted+=part.emitted;next.hits+=part.cache_hit;next.misses+=part.cache_miss;next.full+=part.cache_full;input.x+=stride;}
  next.final_x=input.x;next.known=true;out=std::move(next);error.clear();return true;
 }catch(const std::exception& ex){error=std::string("Options slider transaction: ")+ex.what();return false;}
}
struct NativeOptionsDrawCallsPlan {
 NativeMenuTextPlan rendered;std::vector<NativeSaveMenuCall> effects;unsigned labels=0,sprites=0;
 FinuRegion widget,descriptors,packet;
};
//One private FINU/widget/packet owner across ordered text,sliders and corners.
inline bool plan_native_options_draw_calls(const NativeOptionsDrawProfile& profile,const NativeMenuTextProfile& menu,const NativeFinuGlyphProfile& glyph,const NativeHudSpriteProfile& sprite,
 NativeFinuGlyphInput input,NativeHudSpriteInput sprites,const NativeSaveMenuResult& calls,const hp1_native::text::GameStrings& common,const NativeMenuPulseState& pulse,NativeOptionsDrawCallsPlan& out,std::string& error){
 if(!profile.ready()||!input.font||calls.calls.size()>4096||sprites.cursor!=input.cursor||sprites.head!=input.head||sprites.index!=input.index||sprites.table_coordinate!=input.table_coordinate){error="Options draw needs shared current source owners";return false;}
 try{NativeOptionsDrawCallsPlan next;next.rendered.pulse=pulse;next.rendered.text.font=*input.font;next.rendered.text.cursor=input.cursor;next.rendered.text.head=input.head;next.widget=sprites.widget;next.descriptors=sprites.descriptors;next.packet=sprites.packet;
  const auto append=[&](const std::vector<FinuWrite>& writes){next.rendered.writes.insert(next.rendered.writes.end(),writes.begin(),writes.end());for(const auto& w:writes)if(w.coordinate>=next.packet.coordinate&&std::uint64_t(w.coordinate)+w.width<=std::uint64_t(next.packet.coordinate)+next.packet.bytes.size())for(unsigned j=0;j<w.width;++j){next.packet.bytes[w.coordinate-next.packet.coordinate+j]=std::uint8_t(w.value>>(8*j));next.packet.known[w.coordinate-next.packet.coordinate+j]=1;}};
  for(const auto& call:calls.calls){auto& text=next.rendered.text;input.font=&text.font;input.cursor=text.cursor;input.head=text.head;NativeFinuStringPlan part;
   if(call.pc==native_options_corner){sprites.widget=next.widget;sprites.descriptors=next.descriptors;sprites.packet=next.packet;sprites.cursor=text.cursor;sprites.head=text.head;NativeHudSpritePlan corner;
    if(!plan_native_hud_sprite(sprite,sprites,{call.a[0],call.a[1],call.a[2],call.a[3],call.a[4],call.a[5],call.arg6},corner,error))return false;
    append(corner.writes);next.widget=std::move(corner.widget);next.descriptors=std::move(corner.descriptors);next.packet=std::move(corner.packet);text.cursor=corner.cursor;text.head=corner.head;next.sprites+=corner.emitted;continue;
   }
   if(call.pc==native_options_slider){input.y=call.a[1];if(!plan_native_options_slider(profile,glyph,input,call.a[2],part,error))return false;append(part.writes);}
   else{NativeSaveMenuResult single;single.calls.push_back(call);NativeMenuTextCallsPlan label;if(!plan_native_menu_text_calls(menu,glyph,input,single,common,next.rendered.pulse,label,error))return false;append(label.rendered.writes);next.rendered.pulse=label.rendered.pulse;next.rendered.shade=label.rendered.shade;next.labels+=label.labels;next.effects.insert(next.effects.end(),label.effects.begin(),label.effects.end());part=std::move(label.rendered.text);}
   text.writes.insert(text.writes.end(),part.writes.begin(),part.writes.end());text.glyph_commands.insert(text.glyph_commands.end(),part.glyph_commands.begin(),part.glyph_commands.end());text.cursor=part.cursor;text.head=part.head;text.final_x=part.final_x;text.glyphs+=part.glyphs;text.emitted+=part.emitted;text.hits+=part.hits;text.misses+=part.misses;text.full+=part.full;text.font=std::move(part.font);
  }
  next.rendered.text.known=true;out=std::move(next);error.clear();return true;
 }catch(const std::exception& ex){error=std::string("Options draw transaction: ")+ex.what();return false;}
}
}
