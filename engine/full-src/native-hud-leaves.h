#pragma once
#include "native-hud-counters.h"
namespace hp1native {
class NativeHudLeavesProfile {
    bool ready_=false;
    friend bool prepare_native_hud_leaves(const std::filesystem::path&,NativeHudLeavesProfile&,std::string&);
public:bool ready()const noexcept{return ready_;}
};
inline bool prepare_native_hud_leaves(const std::filesystem::path& gam,NativeHudLeavesProfile& out,std::string& error){
    std::ifstream f(gam,std::ios::binary);if(!f){error="HUD leaves source unavailable";return false;}
    const std::array<std::array<std::uint64_t,3>,6> spans{{{{0x2d858,0x388,4542247138483827445ull}},{{0x2e090,0xd0,2501423606528852659ull}},{{0x783c4,0x34,5060659484725001088ull}},{{0x2a984,0x78,12332354457222525600ull}},{{0x2e160,0x3c0,8566642642716299975ull}},{{0x2b488,0x50,6436163730306942355ull}}}};
    for(const auto& s:spans){f.seekg(std::streamoff(s[0]-0xf800));std::uint64_t h=14695981039346656037ull;for(unsigned n=0;n<s[1];++n){const auto c=f.get();if(c<0){error="HUD leaves source truncated";return false;}h=(h^std::uint8_t(c))*1099511628211ull;}if(h!=s[2]){error="HUD leaves source differs";return false;}}
    NativeHudLeavesProfile next;next.ready_=true;out=next;error.clear();return true;
}
inline std::int32_t native_hud_min16(std::uint32_t a,std::uint32_t b){return std::min(std::int32_t(std::int16_t(a)),std::int32_t(std::int16_t(b)));}
inline std::int32_t native_hud_max16(std::uint32_t a,std::uint32_t b){return std::max(std::int32_t(std::int16_t(a)),std::int32_t(std::int16_t(b)));}
// Whole2DA74/2DB14. Formatting chooses spaces from SIGNED truncated numerator,
// and all four arguments become signed halfwords before the original calls.
inline bool plan_native_hud_fraction(const NativeHudLeavesProfile& profile,const NativeFinuGlyphProfile& glyphProfile,
    NativeFinuGlyphInput input,std::uint32_t numerator,std::uint32_t denominator,bool padded,
    NativeHudNumberPlan& out,std::string& error){
    if(!profile.ready()||!input.font){error="HUD fraction needs source and FINU owner";return false;}
    try{NativeHudNumberPlan next;const auto a=std::int32_t(std::int16_t(numerator)),b=std::int32_t(std::int16_t(denominator));
        next.text=(padded?std::string(a>=100?1:a>=10?2:4,' '):std::string())+native_hud_numbers_detail::decimal(std::uint32_t(a))+"/"+native_hud_numbers_detail::decimal(std::uint32_t(b));
        next.converted=native_hud_numbers_detail::translate(*input.font,next.text);input.x=std::uint32_t(std::int32_t(std::int16_t(input.x)));input.y=std::uint32_t(std::int32_t(std::int16_t(input.y)));
        if(!plan_native_finu_string(glyphProfile,input,next.converted,next.finu,error)){return false;}next.known=next.uses_finu=true;out=std::move(next);error.clear();return true;
    }catch(const std::exception& ex){error=std::string("HUD fraction transaction: ")+ex.what();return false;}
}
namespace native_hud_leaves_detail {
struct SpriteTransaction {
    NativeHudSpecialRenderPlan plan;NativeHudSpriteInput input;const NativeHudSpriteProfile& profile;
    SpriteTransaction(const NativeHudStateSnapshot& state,const hp1_native::gameplay::Globals::HudPanel& panel,const NativeHudSpriteInput& in,const NativeHudSpriteProfile& p):input(in),profile(p){plan.hud.state=state;plan.hud.panel=panel;plan.packet=in.packet;plan.widget=in.widget;plan.descriptors=in.descriptors;plan.cursor=in.cursor;plan.head=in.head;}
    void global(unsigned pc,unsigned coordinate,std::uint32_t value){FinuWrite w{pc,coordinate,value,4};plan.writes.push_back(w);plan.hud.writes.push_back(w);}
    void colour(std::uint32_t r,std::uint32_t g,std::uint32_t b){auto& c=plan.hud.state.controls;c.colour_known=true;c.colour=1;c.colour_values={r,g,b};c.colour_values_known.fill(true);global(0x2a9d8,0x78340,r);global(0x2a9dc,0x78344,g);global(0x2a9e0,0x78348,b);global(0x2a9e4,0x7833c,1);}
    void colour_off(){auto& c=plan.hud.state.controls;c.colour_known=true;c.colour=0;global(0x2a9f0,0x7833c,0);}
    void crop(std::uint32_t a,std::uint32_t b,std::uint32_t c,std::uint32_t d){auto& t=plan.hud.state.controls;t.crop_known=true;t.crop=1;t.crop_values={a,b,c,d};t.crop_values_known.fill(true);global(0x2a988,0x78320,a);global(0x2a98c,0x78324,b);global(0x2a990,0x78328,c);global(0x2a994,0x7832c,d);global(0x2a998,0x7831c,1);}
    void crop_off(){auto& c=plan.hud.state.controls;c.crop_known=true;c.crop=0;global(0x2a9a4,0x7831c,0);}
    void draw(NativeHudSpriteCall call){input.controls=plan.hud.state.controls;input.packet=plan.packet;input.widget=plan.widget;input.descriptors=plan.descriptors;input.cursor=plan.cursor;input.head=plan.head;NativeHudSpritePlan result;std::string error;if(!plan_native_hud_sprite(profile,input,call,result,error))throw std::runtime_error(error);plan.packet=std::move(result.packet);plan.widget=std::move(result.widget);plan.descriptors=std::move(result.descriptors);plan.cursor=result.cursor;plan.head=result.head;plan.sprites+=result.emitted;plan.writes.insert(plan.writes.end(),result.writes.begin(),result.writes.end());}
    void put(unsigned pc,unsigned at,std::uint32_t value,unsigned width){const auto before=plan.hud.writes.size();native_hud_state_detail::put(plan.hud,pc,at,value,width);plan.writes.push_back(plan.hud.writes.at(before));}
};
}
struct NativeHudHealthInput {
    const SelectedProgressImage* progress=nullptr;
    bool control_known=false,pulse_known=false,status_known=false;
    std::uint32_t control=0,pulse_7cb20=0,status_7ca14=0;
};
inline bool plan_native_hud_health(const NativeHudLeavesProfile& profile,const NativeHudSpriteProfile& spriteProfile,
    const NativeHudStateSnapshot& state,const hp1_native::gameplay::Globals::HudPanel& panel,const NativeHudHealthInput& source,
    const NativeHudSpriteInput& sprite,NativeHudSpecialRenderPlan& out,std::string& error){
    if(!profile.ready()){error="HUD health source unqualified";return false;}
    try{using namespace native_hud_state_detail;native_hud_leaves_detail::SpriteTransaction tx(state,panel,sprite,spriteProfile);
        if((panel.flags&0x1000u)&&std::int16_t(read(tx.plan.hud,0xd88,2))<80){
            if(!source.progress){throw std::runtime_error("HUD health consumed primary unknown");}const auto health=progress(*source.progress,0x82980,4);const auto limited=std::int32_t(health)<0?0u:std::min(health,32768u);const auto target=1u+((32768u-limited)*52u>>15);auto value=read(tx.plan.hud,0xd5c,1);
            if(target<value){tx.put(0x2d8ec,0xd5c,value-1,1);value=read(tx.plan.hud,0xd5c,1);}if(value<target)tx.put(0x2d904,0xd5c,value+1,1);
            if(!source.control_known)throw std::runtime_error("HUD health consumed control unknown");
            if(source.control)tx.colour_off();else{
                if(!source.pulse_known)throw std::runtime_error("HUD health consumed pulse7CB20 unknown");
                if(source.pulse_7cb20){constexpr std::array<unsigned,16> pulse{{0,7,15,23,31,39,47,55,63,55,47,39,31,23,15,7}};const auto v=pulse[read(tx.plan.hud,0xd78,4)&15];tx.colour(128u-2u*v,128u+v,128u+2u*v);}
                else{bool white=(health>>12)<2&&(read(tx.plan.hud,0xd78,4)&4);if(!white){if(!source.status_known)throw std::runtime_error("HUD health consumed status7CA14 unknown");white=(source.status_7ca14&0x2000u)&&std::int32_t(source.status_7ca14)>32768;}if(!white){const auto v=panel.mode[2];white=(v&2u)&&v>=9;}if(white)tx.colour(255,255,255);}
            }
            NativeHudSpriteCall call;call.x=32;call.y=16u-std::uint32_t(std::int32_t(std::int16_t(read(tx.plan.hud,0xd88,2))));call.shade=127;tx.draw(call);tx.crop(0,read(tx.plan.hud,0xd5c,1),0,0);call.descriptor=1;tx.draw(call);tx.crop_off();tx.colour_off();
        }
        tx.plan.known=true;out=std::move(tx.plan);error.clear();return true;
    }catch(const std::exception& ex){error=std::string("HUD health transaction: ")+ex.what();return false;}
}
// Whole2E104: caller subsequently consumes this colour owner when drawing.
inline bool plan_native_hud_flag_colour(const NativeHudLeavesProfile& profile,const NativeHudStateSnapshot& state,
    const hp1_native::gameplay::Globals::HudPanel& panel,const SelectedProgressImage& progress,std::uint32_t bit,
    NativeHudStatePlan& out,std::string& error){
    if(!profile.ready()){error="HUD flag colour source unqualified";return false;}
    try{NativeHudSpriteInput unused;NativeHudSpriteProfile noSprites;native_hud_leaves_detail::SpriteTransaction tx(state,panel,unused,noSprites);const auto value=native_hud_state_detail::progress(progress,0x82695u+(bit>>3),1);if((value>>(bit&7))&1)tx.colour_off();else tx.colour(10,10,10);out=std::move(tx.plan.hud);error.clear();return true;
    }catch(const std::exception& ex){error=std::string("HUD flag colour transaction: ")+ex.what();return false;}
}
inline bool plan_native_hud_colour_icon(const NativeHudLeavesProfile& profile,const NativeHudSpriteProfile& spriteProfile,
    const NativeHudStateSnapshot& state,const hp1_native::gameplay::Globals::HudPanel& panel,const NativeHudSpriteInput& input,
    std::uint32_t runtime,bool runtime_known,const std::array<std::uint32_t,6>& colours,std::uint32_t x,
    NativeHudSpecialRenderPlan& out,std::string& error){
    if(!profile.ready()||!runtime_known){error="HUD colour icon needs actual7CAC4/source";return false;}
    try{native_hud_leaves_detail::SpriteTransaction tx(state,panel,input,spriteProfile);const auto base=native_finu_detail::sar(runtime,12)?3u:0u;tx.colour(colours[base],colours[base+1],colours[base+2]);NativeHudSpriteCall call;call.x=std::uint32_t(std::int32_t(std::int16_t(x)));call.y=212u+std::uint32_t(std::int32_t(std::int16_t(native_hud_state_detail::read(tx.plan.hud,0xd94,2))));call.descriptor=32;call.shade=127;tx.draw(call);tx.colour_off();tx.plan.known=true;out=std::move(tx.plan);error.clear();return true;}
    catch(const std::exception& ex){error=std::string("HUD colour icon transaction: ")+ex.what();return false;}
}
struct NativeHudSparkCall {std::array<std::uint32_t,3> colour{};std::uint32_t x=0,y=0,alternate=0;};
// These are actual BIOS rand return observations, in source call order. This
// kernel never generates an independent RNG stream or claims an A0 producer.
struct NativeHudRandomDraws {
    std::vector<std::uint32_t> values;std::vector<std::uint8_t> known;
    // Optional SAME-process producer, supplied only by a caller's private
    // transaction. No independent seed/sequence is created by the HUD.
    bool (*next15)(void*,std::uint32_t&)=nullptr;void* user=nullptr;
};
namespace native_hud_leaves_detail {
inline std::uint32_t draw(const NativeHudRandomDraws& rng,unsigned& index){
    std::uint32_t value=0;
    if(index<rng.values.size()){if(index>=rng.known.size()||!rng.known[index])throw std::runtime_error("HUD spark consumed actual15-bit RNG return unavailable");value=rng.values[index];}
    else if(!rng.next15||!rng.next15(rng.user,value))throw std::runtime_error("HUD spark consumed actual15-bit RNG return unavailable");
    if(value>32767)throw std::runtime_error("HUD spark consumed actual15-bit RNG return unavailable");
    ++index;return value;
}
inline void spark(SpriteTransaction& tx,const NativeHudSparkCall& call,const NativeHudRandomDraws& rng,unsigned& consumed){
    const auto flipX=draw(rng,consumed)&1u,flipY=draw(rng,consumed)&1u;const auto offset=std::int32_t(draw(rng,consumed)%100u)-50;auto colour=call.colour;
    for(auto& v:colour)if(v){const auto sum=std::int32_t(std::int16_t(v+std::uint32_t(offset)));v=std::uint32_t(std::max(0,std::min(255,sum)));}
    tx.colour(colour[0],colour[1],colour[2]);NativeHudSpriteCall c;c.x=call.x;c.y=call.y;c.descriptor=std::uint16_t(call.alternate)?17:19;c.shade=127;c.flags=flipX|(flipY<<1);tx.draw(c);
}
}
struct NativeHudSparkPlan {NativeHudSpecialRenderPlan render;unsigned random_consumed=0;};
inline bool plan_native_hud_spark(const NativeHudLeavesProfile& profile,const NativeHudSpriteProfile& spriteProfile,
    const NativeHudStateSnapshot& state,const hp1_native::gameplay::Globals::HudPanel& panel,const NativeHudSpriteInput& input,
    const NativeHudSparkCall& call,const NativeHudRandomDraws& rng,NativeHudSparkPlan& out,std::string& error){
    if(!profile.ready()){error="HUD spark source unqualified";return false;}
    try{native_hud_leaves_detail::SpriteTransaction tx(state,panel,input,spriteProfile);NativeHudSparkPlan next;native_hud_leaves_detail::spark(tx,call,rng,next.random_consumed);tx.plan.known=true;next.render=std::move(tx.plan);out=std::move(next);error.clear();return true;}
    catch(const std::exception& ex){error=std::string("HUD spark transaction: ")+ex.what();return false;}
}
struct NativeHudHousesInput {
    const SelectedProgressImage* progress=nullptr;const hp1_native::text::GameStrings* common=nullptr;
    bool toggle_known=false;std::uint16_t toggle_783f6=0;NativeHudRandomDraws random;
};
struct NativeHudHousesPlan {NativeHudSpecialRenderPlan render;std::uint16_t toggle_783f6=0;unsigned random_consumed=0;};
inline bool plan_native_hud_houses(const NativeHudLeavesProfile& profile,const NativeFinuGlyphProfile& glyphProfile,const NativeHudSpriteProfile& spriteProfile,
    const NativeHudStateSnapshot& state,const hp1_native::gameplay::Globals::HudPanel& panel,NativeFinuGlyphInput fontInput,const NativeHudSpriteInput& sprite,
    const NativeHudHousesInput& source,NativeHudHousesPlan& out,std::string& error){
    if(!profile.ready()||!source.toggle_known){error="HUD houses need actual process-lifetime toggle783F6/source";return false;}
    try{if(!source.common||!source.common->source_bytes||!source.progress||!fontInput.font)throw std::runtime_error("HUD houses consumed common/progress/FINU owner unavailable");
        if(sprite.index!=fontInput.index||sprite.cursor!=fontInput.cursor||sprite.head!=fontInput.head||sprite.table_coordinate!=fontInput.table_coordinate||sprite.packet.coordinate!=fontInput.buffer_base||sprite.packet.bytes.size()!=fontInput.buffer_bytes||sprite.packet.known.size()!=sprite.packet.bytes.size())throw std::runtime_error("HUD houses need one selected packet/OT preimage");
        native_hud_leaves_detail::SpriteTransaction tx(state,panel,sprite,spriteProfile);NativeHudHousesPlan next;next.toggle_783f6=source.toggle_783f6==0;FinuWrite toggle{0x2e31c,0x783f6,next.toggle_783f6,2};tx.plan.writes.push_back(toggle);tx.plan.hud.writes.push_back(toggle);
        const auto& text=source.common->entries.at(187).glyphs;std::uint32_t width=0;unsigned n=0;for(;n<text.size()&&n<=4096&&text[n];++n)width+=native_finu_detail::read(fontInput.font->payload,16ull+8ull*text[n],1);if(n>=text.size()||n>4096)throw std::runtime_error("HUD house heading lacks bounded terminator");
        const auto half=native_finu_detail::sar(width+(width>>31),1);fontInput.x=256u-half;fontInput.y=126;NativeFinuStringPlan heading;if(!plan_native_finu_string(glyphProfile,fontInput,text,heading,error))return false;tx.plan.font=std::move(heading.font);tx.plan.cursor=heading.cursor;tx.plan.head=heading.head;tx.plan.glyphs=heading.emitted;tx.plan.glyph_commands=std::move(heading.glyph_commands);tx.plan.writes.insert(tx.plan.writes.end(),heading.writes.begin(),heading.writes.end());for(const auto& w:heading.writes)if(w.coordinate>=tx.plan.packet.coordinate&&std::uint64_t(w.coordinate)+w.width<=std::uint64_t(tx.plan.packet.coordinate)+tx.plan.packet.bytes.size())for(unsigned j=0;j<w.width;++j){tx.plan.packet.bytes[w.coordinate-tx.plan.packet.coordinate+j]=std::uint8_t(w.value>>(8*j));tx.plan.packet.known[w.coordinate-tx.plan.packet.coordinate+j]=1;}
        const auto flags=native_hud_state_detail::progress(*source.progress,0x826a1,1);constexpr std::array<unsigned,4> bits{{0x10,0x80,0x40,0x20}},xs{{144,208,272,336}};constexpr std::array<std::array<std::uint32_t,3>,4> bright{{{{235,210,0}},{{0,128,0}},{{0,48,234}},{{200,100,0}}}},dim{{{{62,62,0}},{{0,26,0}},{{0,8,62}},{{50,25,0}}}};
        for(unsigned j=0;j<4;++j){if(flags&bits[j]){NativeHudSparkCall call;call.colour=bright[j];call.x=xs[j];call.y=132;call.alternate=next.toggle_783f6;native_hud_leaves_detail::spark(tx,call,source.random,next.random_consumed);}else{tx.colour(dim[j][0],dim[j][1],dim[j][2]);NativeHudSpriteCall call;call.x=xs[j];call.y=132;call.descriptor=17;call.shade=127;tx.draw(call);}}
        tx.colour_off();tx.plan.known=true;next.render=std::move(tx.plan);out=std::move(next);error.clear();return true;
    }catch(const std::exception& ex){error=std::string("HUD houses transaction: ")+ex.what();return false;}
}
}
