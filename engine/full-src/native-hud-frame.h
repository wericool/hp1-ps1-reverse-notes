#pragma once
#include "native-hud-leaves.h"
namespace hp1native {
class NativeHudFrameProfile {
    bool ready_=false;
    friend bool prepare_native_hud_frame(const std::filesystem::path&,NativeHudFrameProfile&,std::string&);
public:
    bool ready()const noexcept{return ready_;}
    NativeHudStateProfile state;NativeHudCountersProfile counters;NativeHudSpecialProfile special;
    NativeHudLeavesProfile leaves;NativeHudNumbersProfile numbers;NativeFinuGlyphProfile glyph;NativeHudSpriteProfile sprite;
};
inline bool prepare_native_hud_frame(const std::filesystem::path& gam,NativeHudFrameProfile& out,std::string& error){
    std::ifstream f(gam,std::ios::binary);if(!f){error="HUD frame source unavailable";return false;}
    const std::array<std::array<std::uint64_t,3>,3> spans{{{{0x2e520,0x1a70,12537571089067878672ull}},{{0x2b20c,0x4c,15075768006031475402ull}},{{0x76320,32,8011122346841282533ull}}}};
    for(const auto& s:spans){f.seekg(std::streamoff(s[0]-0xf800));std::uint64_t h=14695981039346656037ull;for(unsigned n=0;n<s[1];++n){const auto c=f.get();if(c<0){error="HUD frame source truncated";return false;}h=(h^std::uint8_t(c))*1099511628211ull;}if(h!=s[2]){error="HUD frame source differs";return false;}}
    NativeHudFrameProfile next;if(!prepare_native_hud_state(gam,next.state,error)||!prepare_native_hud_counters(gam,next.counters,error)||!prepare_native_hud_special(gam,next.special,error)||!prepare_native_hud_leaves(gam,next.leaves,error)||!prepare_native_hud_numbers(gam,next.numbers,error)||!prepare_native_finu_glyph(gam,next.glyph,error)||!prepare_native_hud_sprite(gam,next.sprite,error))return false;next.ready_=true;out=std::move(next);error.clear();return true;
}
struct NativeHudFrameInput {
    // Read-only snapshots of ACTUAL shared producers, not executable memory.
    // Only consumed bytes are required. Overlapping authorities are rejected.
    std::vector<FinuRegion> shared;
    const SelectedProgressImage* progress=nullptr;const hp1_native::text::GameStrings* common=nullptr;
    FinuRegion history; // Actual process-lifetime783F6(halfword),783F8(word).
    NativeHudRandomDraws random;
    NativeFinuGlyphInput font;NativeHudSpriteInput sprites;
};
struct NativeHudFramePlan {
    NativeHudSpecialRenderPlan render;SelectedProgressImage progress;FinuRegion history;
    unsigned random_consumed=0;bool known=false;
};
namespace native_hud_frame_detail {
struct Transaction: native_hud_leaves_detail::SpriteTransaction {
    const NativeHudFrameProfile& profiles;const NativeHudFrameInput& source;NativeFinuGlyphInput fontInput;
    SelectedProgressImage progress;FinuRegion history;unsigned random_consumed=0;
    Transaction(const NativeHudFrameProfile& p,const NativeHudFrameInput& in,const NativeHudStateSnapshot& state,const hp1_native::gameplay::Globals::HudPanel& panel):SpriteTransaction(state,panel,in.sprites,p.sprite),profiles(p),source(in),fontInput(in.font),history(in.history){if(in.progress)progress=*in.progress;if(in.font.font)plan.font=*in.font.font;}
    bool peek(unsigned address,unsigned width,std::uint32_t& value)const{
        const FinuRegion* owner=nullptr;for(const auto& r:source.shared)if(address>=r.coordinate&&std::uint64_t(address)+width<=std::uint64_t(r.coordinate)+r.bytes.size()){if(owner)throw std::runtime_error("HUD shared producer authority overlaps");owner=&r;}if(!owner)return false;
        try{value=native_finu_detail::read(*owner,address-owner->coordinate,width);return true;}catch(const std::exception&){return false;}
    }
    std::uint32_t shared(unsigned address,unsigned width=4)const{std::uint32_t value=0;if(!peek(address,width,value))throw std::runtime_error("HUD frame consumed shared producer unknown at "+std::to_string(address));return value;}
    std::uint32_t primary(unsigned address,unsigned width=4)const{if(!source.progress)throw std::runtime_error("HUD frame consumed progress owner unavailable");return native_hud_state_detail::progress(progress,address,width);}
    std::uint32_t r(unsigned offset,unsigned width=4)const{return native_hud_state_detail::read(plan.hud,offset,width);}
    std::uint32_t s16(unsigned offset)const{return std::uint32_t(std::int32_t(std::int16_t(r(offset,2))));}
    static std::uint32_t sar(std::uint32_t x,unsigned n=12){return native_finu_detail::sar(x,n);}
    void primary_put(unsigned pc,unsigned address,std::uint32_t value){if(!source.progress||address<0x82420||std::uint64_t(address)+4>0x82420ull+progress.primary.size())throw std::runtime_error("HUD frame progress store outside owner");for(unsigned j=0;j<4;++j){progress.primary[address-0x82420+j]=std::uint8_t(value>>(8*j));progress.primary_known.set(address-0x82420+j);}global(pc,address,value);}
    std::uint32_t history_read(unsigned address,unsigned width)const{return native_finu_detail::read(history,std::uint64_t(address)-history.coordinate,width);}
    void history_put(unsigned pc,unsigned address,std::uint32_t value,unsigned width){std::vector<FinuWrite> writes;native_finu_detail::put(history,std::uint64_t(address)-history.coordinate,value,width,pc,writes);plan.writes.insert(plan.writes.end(),writes.begin(),writes.end());plan.hud.writes.insert(plan.hud.writes.end(),writes.begin(),writes.end());}
    void apply(const std::vector<FinuWrite>& writes){for(const auto& w:writes){for(auto* region:{&plan.packet,&history})if(w.coordinate>=region->coordinate&&std::uint64_t(w.coordinate)+w.width<=std::uint64_t(region->coordinate)+region->bytes.size())for(unsigned j=0;j<w.width;++j){region->bytes[w.coordinate-region->coordinate+j]=std::uint8_t(w.value>>(8*j));region->known.at(w.coordinate-region->coordinate+j)=1;}plan.writes.push_back(w);}}
    void absorb(NativeHudSpecialRenderPlan&& result){auto writes=std::move(plan.hud.writes);writes.insert(writes.end(),result.hud.writes.begin(),result.hud.writes.end());plan.hud=std::move(result.hud);plan.hud.writes=std::move(writes);if(!result.font.payload.bytes.empty())plan.font=std::move(result.font);plan.widget=std::move(result.widget);plan.descriptors=std::move(result.descriptors);plan.cursor=result.cursor;plan.head=result.head;plan.glyphs+=result.glyphs;plan.sprites+=result.sprites;plan.glyph_commands.insert(plan.glyph_commands.end(),result.glyph_commands.begin(),result.glyph_commands.end());apply(result.writes);}
    void font_backing()const{const auto& backing=source.sprites;if(fontInput.index!=backing.index||fontInput.cursor!=backing.cursor||fontInput.head!=backing.head||fontInput.table_coordinate!=backing.table_coordinate||fontInput.buffer_base!=backing.packet.coordinate||fontInput.buffer_bytes!=backing.packet.bytes.size()||backing.packet.known.size()!=backing.packet.bytes.size())throw std::runtime_error("HUD frame font needs one selected packet/OT preimage");}
    NativeFinuGlyphInput font(unsigned x,unsigned y){auto in=fontInput;in.font=plan.font.payload.bytes.empty()?nullptr:&plan.font;in.x=x;in.y=y;in.cursor=plan.cursor;in.head=plan.head;return in;}

    NativeHudSpriteInput sprite(){auto in=input;in.controls=plan.hud.state.controls;in.widget=plan.widget;in.descriptors=plan.descriptors;in.packet=plan.packet;in.cursor=plan.cursor;in.head=plan.head;return in;}
    void accept_font(NativeFinuStringPlan&& result){plan.font=std::move(result.font);plan.cursor=result.cursor;plan.head=result.head;plan.glyphs+=result.emitted;plan.glyph_commands.insert(plan.glyph_commands.end(),result.glyph_commands.begin(),result.glyph_commands.end());apply(result.writes);}
    void text(unsigned id,unsigned x,unsigned y){font_backing();if(!source.common||!source.common->source_bytes)throw std::runtime_error("HUD frame common strings unavailable");NativeFinuStringPlan result;std::string error;if(!plan_native_finu_string(profiles.glyph,font(x,y),source.common->entries.at(id).glyphs,result,error))throw std::runtime_error(error);accept_font(std::move(result));}
    void number(unsigned x,unsigned y,std::uint32_t value){font_backing();NativeHudNumberPlan result;std::string error;if(!plan_native_hud_number(profiles.numbers,profiles.glyph,font(x,y),value,result,error))throw std::runtime_error(error);accept_font(std::move(result.finu));}
    void fraction(std::uint32_t a,std::uint32_t b,unsigned x,unsigned y,bool padded){font_backing();NativeHudNumberPlan result;std::string error;if(!plan_native_hud_fraction(profiles.leaves,profiles.glyph,font(x,y),a,b,padded,result,error))throw std::runtime_error(error);accept_font(std::move(result.finu));}
    void icon(unsigned x,unsigned y,unsigned descriptor,unsigned flags=0){NativeHudSpriteCall c;c.x=x;c.y=y;c.descriptor=descriptor;c.shade=127;c.flags=flags;draw(c);}
    void extent(unsigned x,unsigned y){auto& c=plan.hud.state.controls;c.extent_known=true;c.extent=1;c.extent_values={x,y};c.extent_values_known.fill(true);global(0x2a9b4,0x78334,x);global(0x2a9b8,0x78338,y);global(0x2a9bc,0x78330,1);}
    void extent_off(){plan.hud.state.controls.extent_known=true;plan.hud.state.controls.extent=0;global(0x2a9c8,0x78330,0);}
    unsigned height(unsigned descriptor){if(!input.descriptor_selector_known)throw std::runtime_error("HUD descriptor-height selector unknown");const auto at=12ull*(std::uint64_t(input.descriptor_selector)+descriptor);return native_finu_detail::read(plan.descriptors,at+5,1)-native_finu_detail::read(plan.descriptors,at+11,1)+1u;}
    void animate(unsigned pos,unsigned speed,bool retreat,unsigned pc){if(retreat){if(std::int16_t(r(pos,2))>=56)put(pc+0x28,speed,16,1);else{const auto v=r(speed,1);if(v>=3)put(pc+0x28,speed,v-1,1);}const auto v=r(pos,2)-(r(speed,1)>>1);put(pc+0x3c,pos,v,2);if(std::int16_t(v)<0)put(pc+0x4c,pos,0,2);}else{const auto v=r(speed,1);if(v<16)put(pc+0x14,speed,v+1,1);const auto v2=r(pos,2)+(r(speed,1)>>1);put(pc+0x28,pos,v2,2);if(std::int16_t(v2)>=81)put(pc+0x40,pos,80,2);}}
    void sync_hud_writes(unsigned from){for(unsigned n=from;n<plan.hud.writes.size();++n)plan.writes.push_back(plan.hud.writes[n]);}
    NativeHudSpecialInput special_input(){NativeHudSpecialInput in;in.control_known=peek(0x77610,4,in.control);in.letterbox_known=peek(0x789b0,4,in.letterbox);in.time_known=peek(0x7cb1c,4,in.time_7cb1c);in.progress=source.progress?&progress:nullptr;in.common=source.common;return in;}
    void special(){auto in=special_input();NativeHudSpecialRenderPlan result;std::string error;std::uint32_t mode=0;const bool known=peek(0x775f8,4,mode);if(!plan_native_hud_special_render(profiles.special,profiles.numbers,profiles.glyph,profiles.sprite,plan.hud.state,plan.hud.panel,in,font(0,0),sprite(),mode,known,result,error))throw std::runtime_error(error);absorb(std::move(result));}
    void counters(){NativeHudCountersInput in;in.special=special_input();if(in.special.control_known&&in.special.control)return;for(unsigned j=0;j<6;++j)in.runtime_known[j]=peek(0x7cb24+4*j,4,in.runtime[j]);NativeHudSpecialRenderPlan result;std::string error;std::uint32_t mode=0;const bool known=peek(0x775f8,4,mode);if(!plan_native_hud_counters_render(profiles.counters,profiles.special,profiles.numbers,profiles.glyph,profiles.sprite,plan.hud.state,plan.hud.panel,in,font(0,0),sprite(),mode,known,result,error))throw std::runtime_error(error);absorb(std::move(result));}
    void health(){NativeHudHealthInput in;in.progress=source.progress?&progress:nullptr;in.control_known=peek(0x77610,4,in.control);in.pulse_known=peek(0x7cb20,4,in.pulse_7cb20);in.status_known=peek(0x7ca14,4,in.status_7ca14);NativeHudSpecialRenderPlan result;std::string error;if(!plan_native_hud_health(profiles.leaves,profiles.sprite,plan.hud.state,plan.hud.panel,in,sprite(),result,error))throw std::runtime_error(error);absorb(std::move(result));}
    void flag_colour(unsigned bit){NativeHudStatePlan result;std::string error;if(!source.progress||!plan_native_hud_flag_colour(profiles.leaves,plan.hud.state,plan.hud.panel,progress,bit,result,error))throw std::runtime_error(error.empty()?"HUD flag colour progress missing":error);plan.hud.state.controls=result.state.controls;plan.hud.writes.insert(plan.hud.writes.end(),result.writes.begin(),result.writes.end());apply(result.writes);}
    void houses(){NativeHudHousesInput in;in.progress=source.progress?&progress:nullptr;in.common=source.common;in.toggle_known=true;in.toggle_783f6=std::uint16_t(history_read(0x783f6,2));in.random.values.assign(source.random.values.begin()+std::min<std::size_t>(random_consumed,source.random.values.size()),source.random.values.end());in.random.known.assign(source.random.known.begin()+std::min<std::size_t>(random_consumed,source.random.known.size()),source.random.known.end());in.random.next15=source.random.next15;in.random.user=source.random.user;NativeHudHousesPlan result;std::string error;if(!plan_native_hud_houses(profiles.leaves,profiles.glyph,profiles.sprite,plan.hud.state,plan.hud.panel,font(0,0),sprite(),in,result,error))throw std::runtime_error(error);random_consumed+=result.random_consumed;absorb(std::move(result.render));}
    void colour_icon(const std::array<unsigned,6>& colours,unsigned x){NativeHudSpecialRenderPlan result;std::string error;const auto runtime=shared(0x7cac4);if(!plan_native_hud_colour_icon(profiles.leaves,profiles.sprite,plan.hud.state,plan.hud.panel,sprite(),runtime,true,colours,x,result,error))throw std::runtime_error(error);absorb(std::move(result));}
    void points(unsigned pc){plan.hud.state.cached_points_7b57c=primary(0x827f8);global(pc,0x7b57c,plan.hud.state.cached_points_7b57c);}
    unsigned selected()const{return shared(0x7b584);}
    unsigned selected_count()const{return primary(0x82808u+4u*((selected()>>12)-1u));}
};
}
inline bool plan_native_hud_frame(const NativeHudFrameProfile& profile,const NativeHudStateSnapshot& state,
    const hp1_native::gameplay::Globals::HudPanel& panel,const NativeHudFrameInput& source,NativeHudFramePlan& out,std::string& error){
    if(!profile.ready()){error="HUD frame source unqualified";return false;}
    try{using namespace native_hud_frame_detail;Transaction t(profile,source,state,panel);const auto R=[&](unsigned at,unsigned width=4){return t.r(at,width);};const auto S=[&](unsigned at){return t.s16(at);};const auto P=[&](unsigned pc,unsigned at,unsigned value,unsigned width){t.put(pc,at,value,width);};const auto W=[&](unsigned at){return t.shared(at);};const auto G=[&](unsigned at,unsigned width=4){return t.primary(at,width);};
        const auto box=W(0x789b0);bool hidden=std::int32_t(box)>0;if(!hidden)hidden=W(0x789ac)!=0;if(!hidden)hidden=std::int8_t(t.shared(0x7c0e8,1))!=0;
        if(hidden){if(!t.history_read(0x783f8,4)){const auto n=t.plan.hud.writes.size();native_hud_state_detail::hide(t.plan.hud,1,t.plan.hud.panel.meter_7b554,t.plan.hud.panel.meter_7b554?0:W(0x7c874));t.sync_hud_writes(unsigned(n));}t.counters();t.history_put(0x2e58c,0x783f8,1,4);}
        else{
            t.history_put(0x2e5a0,0x783f8,0,4);const auto control=W(0x77610);
            if(control){P(0x2e5b8,0xd88,0,2);P(0x2e5bc,0xda0,0,1);P(0x2e5c0,0xd8a,0,2);P(0x2e5c4,0xda1,0,1);const auto points=G(0x827f8),count=t.selected_count(),beans=std::uint32_t(std::int32_t(std::int8_t(G(0x8249c,1))))<<12;
                P(0x2e5e8,0xd7c,0,2);P(0x2e5ec,0xd7e,0,2);P(0x2e5f0,0xd80,0,2);P(0x2e5f4,0xd8c,0,2);P(0x2e5f8,0xda2,0,1);t.plan.hud.state.cached_points_7b57c=points;t.global(0x2e600,0x7b57c,points);P(0x2e604,0xd8e,0,2);P(0x2e608,0xda3,0,1);P(0x2e60c,0xd90,0,2);P(0x2e610,0xda4,0,1);P(0x2e614,0xd96,80,2);P(0x2e618,0xd92,80,2);P(0x2e61c,0xd94,80,2);P(0x2e624,0xd68,beans,4);P(0x2e62c,0xda7,16,1);P(0x2e630,0xda5,16,1);P(0x2e634,0xda6,16,1);P(0x2e638,0xd64,count,4);
            }else{
                t.animate(0xd88,0xda0,true,0x2e644);
                if(R(0xd64)!=t.selected_count()){const auto n=t.plan.hud.writes.size();native_hud_state_detail::spell(t.plan.hud,t.progress,t.selected());t.sync_hud_writes(unsigned(n));if(!R(0xd6c))t.primary_put(0x2e6f8,0x82808u+4u*((t.selected()>>12)-1u),R(0xd64));}
                const auto spell=R(0xd6c);if(spell)P(0x2e718,0xd6c,spell-1,4);t.animate(0xd8a,0xda1,spell!=0,spell?0x2e710:0x2e768);
                P((panel.flags&0x200)?0x2e7cc:0x2e7c0,0xd70,(panel.flags&0x200)?4:0,4);const auto pointsTimer=R(0xd70);if(pointsTimer)P(0x2e7e4,0xd70,pointsTimer-1,4);t.animate(0xd8c,0xda2,pointsTimer!=0,pointsTimer?0x2e7e0:0x2e838);
                if(R(0xd68)!=(std::uint32_t(std::int32_t(std::int8_t(G(0x8249c,1))))<<12)){P(0x2e898,0xd74,64,4);}const auto beansTimer=R(0xd74);if(beansTimer)P(0x2e8b0,0xd74,beansTimer-1,4);t.animate(0xd8e,0xda3,beansTimer!=0,beansTimer?0x2e8ac:0x2e904);
                t.animate(0xd90,0xda4,true,0x2e948);t.animate(0xd92,0xda5,(panel.flags&1)!=0,(panel.flags&1)?0x2e9ac:0x2ea04);t.animate(0xd94,0xda6,std::int16_t(R(0xd5e,2))!=0,std::int16_t(R(0xd5e,2))?0x2ea58:0x2eab0);t.animate(0xd96,0xda7,(panel.flags&0x82)!=0,(panel.flags&0x82)?0x2eb08:0x2eb60);
                for(unsigned j=0;j<3;++j){const auto v=R(0xd7c+2*j,2);if(v)P(0x2ebb4+0x14*j,0xd7c+2*j,v-1,2);}
            }
            bool health=true;const auto flags=t.plan.hud.panel.flags;
            if(flags&0x82){if(flags&2){if(flags&0x40){if(!control){const auto index=Transaction::sar(W(0x7cac4));if(index<8)t.icon(Transaction::sar(W(0x7cac8)),Transaction::sar(W(0x7cacc)),28+index);health=false;}}else if(!control)health=false;}
                else if(!control){t.icon(32,16-S(0xd96),28);const auto raw=W(0x7cad4);t.crop(0,48-Transaction::sar(raw*48u),0,0);const auto descriptor=W(0x78304);if(descriptor)t.icon(40,20-S(0xd96),descriptor);t.crop_off();health=false;}}
            if(health)t.health();
            if(std::int32_t(S(0xd8a))<80){if(!control){const auto target=t.selected_count();auto cached=R(0xd64);if(target<cached){P(0x2ede8,0xd64,cached-0x1000,4);cached=R(0xd64);}if(cached<target)P(0x2ee2c,0xd64,cached+0x1000,4);}else P(0x2ee2c,0xd64,t.selected_count(),4);
                if(!control){const auto selected=t.selected()>>12;if(!(flags&0x82)&&selected){unsigned maximum=0;const std::array<std::array<unsigned,3>,4> colours{{{{235,210,0}},{{0,48,234}},{{0,128,0}},{{194,16,0}}}};if(selected<=4){const auto& c=colours[selected-1];t.colour(c[0],c[1],c[2]);maximum=W(0x7cae8+4*(selected-1))>>12;}t.number(96,34-S(0xd8a),std::uint32_t(native_hud_min16(Transaction::sar(t.selected_count()<<4,16),maximum)));t.icon(64,16-S(0xd8a),3);t.colour_off();}}
                else if(flags&0x100){constexpr std::array<unsigned,4> coords{{0x826a7,0x826a8,0x826a8,0x826a8}},masks{{128,1,2,4}},xs{{112,112,352,352}},ys{{76,104,76,104}},iconxs{{96,96,336,336}},iconys{{58,86,58,86}};const std::array<std::array<unsigned,3>,4> colours{{{{235,210,0}},{{0,48,234}},{{0,128,0}},{{194,16,0}}}};
                    for(unsigned j=0;j<4;++j){if(G(coords[j],1)&masks[j])t.text(33,xs[j]+16,ys[j]);else{const auto maximum=W(0x7cae8+4*j);const auto count=G(0x82808+4*j);t.fraction(std::uint32_t(native_hud_min16(Transaction::sar(count<<4,16),Transaction::sar(maximum<<4,16))),Transaction::sar(maximum<<4,16),xs[j],ys[j],true);}t.colour(colours[j][0],colours[j][1],colours[j][2]);t.icon(iconxs[j],iconys[j],3);}t.colour_off();}
            }
            t.special();
            if(std::int32_t(S(0xd8c))<80){t.points(0x2f2b4);if(!(flags&0x802)||control){t.number(316,34-S(0xd8c),t.plan.hud.state.cached_points_7b57c>>12);t.icon(280,16-S(0xd8c),2);}}
            if(std::int32_t(S(0xd8e))<80){const auto beans=std::uint32_t(std::int32_t(std::int8_t(G(0x8249c,1))))<<12;P(0x2f330,0xd68,beans,4);if(!(flags&0x802)||control){if(control)t.fraction(Transaction::sar(beans),17,228,34-S(0xd8e),false);else t.number(228,34-S(0xd8e),beans>>12);t.icon(192,16-S(0xd8e),27);}}
            bool skipControlReturn=false;
            if(std::int32_t(S(0xd90))<80&&(flags&0x100)){
                if(control){unsigned y=52;const auto bits=G(0x82696,1);if(bits&2){t.icon(438,y-S(0xd90),7);y=94;}if(bits&1)t.icon(438,y-S(0xd90),6);t.flag_colour(24);t.icon(32,88-S(0xd90),13);t.flag_colour(188);t.icon(32,130-S(0xd90),27);t.flag_colour(2);t.icon(32,168-S(0xd90),(bits&16)?15:14);if(std::int8_t(G(0x82492,1))>0)t.colour_off();else t.colour(10,10,10);t.icon(32,202-S(0xd90),16);t.colour_off();t.houses();}
                if(!(flags&2)||control){t.colour_off();unsigned x=438;constexpr std::array<unsigned,10> addresses{{0x82695,0x82695,0x82696,0x82697,0x82697,0x82697,0x82697,0x82698,0x82698,0x82698}},bits{{8,16,8,4,8,16,32,8,16,32}},descriptors{{4,5,8,9,10,11,12,18,18,18}};for(unsigned j=0;j<10;++j)if(G(addresses[j],1)&bits[j]){if(j==7)t.colour(102,56,6);if(j==9)t.colour(194,209,65);t.icon(x,16-S(0xd90),descriptors[j]);if(j!=9)x-=56;if(j==7||j==9)t.colour_off();}}
                else skipControlReturn=true;
            }
            if(control&&!skipControlReturn){P(0x2fe64,0xd5e,0,2);P(0x2fe68,0xd60,16,1);}
            else{
                const auto meter=W(0x7c874);if(meter){t.plan.hud.panel.meter_7b554=meter;t.global(0x2f870,0x7b554,meter);}unsigned xBase=0;if(!(flags&2)&&(flags&1))xBase=32;else if(!(flags&2))xBase=96;
                const auto mode=t.plan.hud.panel.mode[0];const unsigned blink=(mode&2)&&mode>=9&&!control?4:0;
                if(flags&2){t.icon(400,16-S(0xd96),20);t.crop(0,48-((t.plan.hud.panel.meter_7b554*48u)>>12),0,0);t.icon(404,20-S(0xd96),21);t.crop_off();const auto d=W(0x78300);if(d)t.icon(448,20-S(0xd96),d);}
                const auto value=t.plan.hud.panel.meter_7b554;P(value?0x2f9a0:0x2f9ac,0xd5e,value?256:0,2);
                if(std::int16_t(R(0xd5e,2))&&!(flags&2)){
                    const auto width=((value*31u)<<3)>>12;const auto y=216+S(0xd94);
                    if(flags&0x400){t.extent_off();if(width<82)t.colour_icon({64,64,255,0,0,128},xBase+40);if(width<164)t.colour_icon({255,0,0,width>=83?128u:255u,0,0},xBase+122);if(width<246)t.colour_icon({255,128,0,width>=165?128u:255u,width>=165?64u:128u,0},xBase+204);
                        t.icon(xBase+36,y,31,blink);t.icon(xBase|274,y,30,blink);t.extent(width,24);t.icon(xBase+40,y,20,blink);t.extent(82,24);t.icon(xBase+40,y,28,blink);t.icon(xBase+122,y,29,blink);t.icon(xBase+204,y,24,blink);
                    }else{const auto descriptor=W(0x79460);const bool doubleBar=W(0x79468)!=0&&(flags&8);
                        if(descriptor)t.icon(xBase,240+S(0xd94)-t.height(descriptor),descriptor,blink);
                        if(doubleBar){const auto d=W(0x79468);const auto offset=Transaction::sar(W(0x7ca38)*S(0xd5e));t.icon(xBase+offset+S(0xd94),240+S(0xd94)-t.height(d),d,blink);}
                        t.icon(xBase|(doubleBar?280u:282u),y,22,blink);t.icon(xBase+34,y,22,blink|1);t.extent(width,24);t.icon(xBase+40,y,20,blink);t.extent(doubleBar?82:248,24);t.icon(xBase+40,y,21,blink);if(doubleBar){t.icon(xBase+122,y,21,blink);t.icon(xBase+204,y,21,blink);}
                    }
                    t.extent_off();
                }
            }
            if(std::int32_t(S(0xd92))<80){if(!(flags&0x20))t.number(448,234+S(0xd92),std::uint32_t(std::int32_t(std::int8_t(G(0x82497,1)))));const auto mode=t.plan.hud.panel.mode[1];const unsigned blink=(mode&2)&&mode>=9&&!control?4:0;const auto d=W(0x79464);t.icon(400,240+S(0xd92)-t.height(d),d,blink);}
            if(control){P(0x2ff24,0xd96,80,2);P(0x2ff28,0xda7,16,1);P(0x2ff2c,0xd8a,80,2);P(0x2ff30,0xda1,16,1);P(0x2ff34,0xd6c,0,4);P(0x2ff38,0xd8c,80,2);P(0x2ff3c,0xda2,16,1);P(0x2ff40,0xd70,0,4);P(0x2ff44,0xd8e,80,2);P(0x2ff48,0xda3,16,1);P(0x2ff4c,0xd74,0,4);P(0x2ff50,0xd90,80,2);P(0x2ff54,0xda4,16,1);P(0x2ff58,0xd92,80,2);P(0x2ff5c,0xda5,16,1);P(0x2ff60,0xd94,80,2);P(0x2ff64,0xda6,16,1);}
            P(0x2ff74,0xd78,R(0xd78)+1,4);
        }
        t.plan.known=true;NativeHudFramePlan next;next.render=std::move(t.plan);next.progress=std::move(t.progress);next.history=std::move(t.history);next.random_consumed=t.random_consumed;next.known=true;out=std::move(next);error.clear();return true;
    }catch(const std::exception& ex){error=std::string("HUD frame transaction: ")+ex.what();return false;}
}
}
