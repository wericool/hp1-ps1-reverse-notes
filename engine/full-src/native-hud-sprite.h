#pragma once
#include "native-finu-glyph.h"
namespace hp1native {
// Whole2A9FC/2B044/2B10C. Native bounded data plans only; no guest execution.
class NativeHudSpriteProfile {
    bool ready_=false;
    friend bool prepare_native_hud_sprite(const std::filesystem::path&,NativeHudSpriteProfile&,std::string&);
public:bool ready()const noexcept{return ready_;}
};
inline bool prepare_native_hud_sprite(const std::filesystem::path& gam,NativeHudSpriteProfile& out,std::string& error){
    std::ifstream f(gam,std::ios::binary);if(!f){error="HUD sprite source unavailable";return false;}
    const std::array<std::array<std::uint64_t,3>,2> spans{{{{0x2a9fc,0x810,12810654712497263125ull}},{{0x2d550,0x7c,3063250429801020617ull}}}};
    for(const auto& s:spans){f.seekg(std::streamoff(s[0]-0xf800));std::uint64_t h=14695981039346656037ull;for(unsigned n=0;n<s[1];++n){const auto c=f.get();if(c<0){error="HUD sprite source truncated";return false;}h=(h^std::uint8_t(c))*1099511628211ull;}if(h!=s[2]){error="HUD sprite source differs";return false;}}
    NativeHudSpriteProfile next;next.ready_=true;out=next;error.clear();return true;
}
struct NativeHudSpriteControls {
    bool crop_known=false,extent_known=false,colour_known=false;
    std::uint32_t crop=0,extent=0,colour=0;
    std::array<std::uint32_t,4> crop_values{};
    std::array<bool,4> crop_values_known{};
    std::array<std::uint32_t,2> extent_values{};
    std::array<bool,2> extent_values_known{};
    std::array<std::uint32_t,3> colour_values{};
    std::array<bool,3> colour_values_known{};
};
struct NativeHudSpriteInput {
    FinuRegion widget,descriptors,packet;
    NativeHudSpriteControls controls;
    std::uint32_t cursor=0,head=0,table_coordinate=0,descriptor_selector=0;
    unsigned index=0;bool frame_known=false,descriptor_selector_known=false;
};
struct NativeHudSpriteCall {std::uint32_t x=0,y=0,descriptor=0,shade=0,secondary=0,blend=0,flags=0;};
struct NativeHudSpritePlan {
    FinuRegion widget,descriptors,packet;
    std::vector<FinuWrite> writes;
    std::uint32_t cursor=0,head=0;unsigned emitted=0;bool known=false;
};
namespace native_hud_sprite_detail {
inline void emit(const NativeHudSpriteInput& in,NativeHudSpritePlan& next,unsigned pass,unsigned semi){
    using namespace native_finu_detail;
    auto& widget=next.widget;auto& descriptors=next.descriptors;auto& packet=next.packet;const auto p=std::uint64_t(next.cursor)-packet.coordinate;
    if(!in.frame_known||in.index>1||in.table_coordinate!=0x7f1a0+4096*in.index||(next.cursor&3u)||next.cursor<packet.coordinate||std::uint64_t(next.cursor)+40>std::uint64_t(packet.coordinate)+packet.bytes.size()||std::uint64_t(packet.coordinate)+packet.bytes.size()>0x200000u)throw std::runtime_error("HUD sprite packet backing/OT unavailable");
    if(!in.descriptor_selector_known)throw std::runtime_error("HUD sprite descriptor selector79198 unknown");
    const auto shade=std::uint32_t(std::int32_t(std::int16_t(read(widget,0,2))));auto grey=shade<<(pass&31u);
    const auto descriptor=read(widget,12,4);const auto animation=read(widget,0x34,1);const auto frame=read(widget,5,1);
    const auto slot=animation?read(widget,0x37ull+frame,1):frame;
    //2AA14..2AA6C uses32-bit SLL/ADDU. Scene-relative descriptors may
    //legitimately be negative (e.g.GP+D10==-6 with selector1530).
    //Wrap the original address arithmetic before checking the owned region.
    const auto d=std::uint64_t(12u*(in.descriptor_selector+descriptor+slot));
    const auto dr=[&](unsigned offset,unsigned width=1){return read(descriptors,d+offset,width);};
    const auto dw=[&](unsigned pc,unsigned offset,std::uint32_t value){put(descriptors,d+offset,value,1,pc,next.writes);};
    const auto wp=[&](unsigned pc,unsigned offset,std::uint32_t value,unsigned width){put(widget,offset,value,width,pc,next.writes);};
    const auto pp=[&](unsigned pc,unsigned offset,std::uint32_t value,unsigned width){put(packet,p+offset,value,width,pc,next.writes);};
    const auto global=[&](unsigned pc,unsigned address,std::uint32_t value){next.writes.push_back({pc,address,value,4});};
    const auto& c=in.controls;if(!c.crop_known)throw std::runtime_error("HUD sprite crop gate unknown");
    if(c.crop){for(bool known:c.crop_values_known)if(!known)throw std::runtime_error("HUD sprite consumed crop value unknown");
        const auto& v=c.crop_values;
        dw(0x2aa98,10,dr(10)+std::uint8_t(v[0]));dw(0x2aaac,4,dr(4)+std::uint8_t(v[0]));dw(0x2aac0,11,dr(11)+std::uint8_t(v[1]));dw(0x2aad4,9,dr(9)+std::uint8_t(v[1]));
        dw(0x2aae8,8,dr(8)-std::uint8_t(v[2]));dw(0x2aafc,0,dr(0)-std::uint8_t(v[2]));dw(0x2ab10,5,dr(5)-std::uint8_t(v[3]));dw(0x2ab24,1,dr(1)-std::uint8_t(v[3]));
        wp(0x2ab40,20,read(widget,20,4)+v[0],4);wp(0x2ab44,24,read(widget,24,4)+v[1],4);
    }
    pp(0x2ab54,24,read(widget,20,2),2);pp(0x2ab58,8,read(widget,20,2),2);pp(0x2ab68,18,read(widget,24,2),2);pp(0x2ab70,10,read(widget,24,2),2);
    if(!c.extent_known)throw std::runtime_error("HUD sprite extent gate unknown");
    std::uint32_t dx=0,dy=0;
    if(c.extent){for(bool known:c.extent_values_known)if(!known)throw std::runtime_error("HUD sprite consumed extent value unknown");dx=std::uint16_t(c.extent_values[0]);dy=std::uint16_t(c.extent_values[1]);}
    else{dx=dr(8)-dr(10);dy=dr(5)-dr(11);}
    pp(c.extent?0x2ab84:0x2abb8,32,read(widget,20,2)+dx,2);pp(c.extent?0x2ab88:0x2abbc,16,read(widget,20,2)+dx,2);
    pp(0x2abdc,34,read(widget,24,2)+dy,2);pp(0x2abe0,26,read(widget,24,2)+dy,2);
    if(read(widget,0x1d,1)){pp(0x2ac00,4,read(widget,32,4)<<(pass&31u),1);pp(0x2ac10,5,read(widget,36,4)<<(pass&31u),1);pp(0x2ac24,6,read(widget,40,4)<<(pass&31u),1);}
    else{if(pass&&std::int32_t(shade)>=128)grey=255;pp(0x2ac50,6,grey,1);pp(0x2ac54,5,grey,1);pp(0x2ac58,4,grey,1);}
    if(read(widget,0x2e,1)){
        pp(0x2ac78,12,dr(8),1);pp(0x2ac88,20,dr(10),1);pp(0x2ac98,28,dr(0),1);pp(0x2aca8,36,dr(4),1);
        const unsigned pcs[]={0x2acc4,0x2ace0,0x2acfc,0x2ad1c};for(unsigned j=0;j<4;++j){const auto at=12+8*j,v=read(packet,p+at,1);if(v)pp(pcs[j],at,v-1,1);}
    }else{pp(0x2ad2c,12,dr(10),1);pp(0x2ad3c,20,dr(8),1);pp(0x2ad4c,28,dr(4),1);pp(0x2ad5c,36,dr(0),1);}
    if(read(widget,0x2f,1)){
        pp(0x2ad7c,13,dr(5),1);pp(0x2ad8c,21,dr(1),1);pp(0x2ad9c,29,dr(11),1);pp(0x2adac,37,dr(9),1);
        const unsigned pcs[]={0x2adc8,0x2ade4,0x2ae00,0x2ae20};for(unsigned j=0;j<4;++j){const auto at=13+8*j,v=read(packet,p+at,1);if(v)pp(pcs[j],at,v-1,1);}
    }else{pp(0x2ae30,13,dr(11),1);pp(0x2ae40,21,dr(9),1);pp(0x2ae50,29,dr(5),1);pp(0x2ae60,37,dr(1),1);}
    if(c.extent){pp(0x2ae88,20,read(packet,p+20,1)-1,1);pp(0x2aea0,36,read(packet,p+36,1)-1,1);}
    pp(pass?0x2aeb4:0x2aed8,14,pass?0x3fe0:dr(2,2),2);
    pp(0x2aee8,22,pass?((dr(6,2)&0xff9fu)|0x40u):dr(6,2),2);
    pp(semi?0x2aef4:0x2af0c,3,9,1);pp(0x2af18,7,semi?0x2e:0x2c,1);
    pp(0x2af48,0,0x09000000u|(next.head&0xffffffu),4);next.head=(next.head&0xff000000u)|(next.cursor&0xffffffu);global(0x2af60,in.table_coordinate,next.head);
    next.cursor+=40;global(0x2af70,0x782a8,next.cursor);++next.emitted;
    if(c.crop){const auto& v=c.crop_values;
        dw(0x2af8c,10,dr(10)-std::uint8_t(v[0]));dw(0x2afa0,4,dr(4)-std::uint8_t(v[0]));dw(0x2afb4,11,dr(11)-std::uint8_t(v[1]));dw(0x2afc8,9,dr(9)-std::uint8_t(v[1]));
        dw(0x2afdc,8,dr(8)+std::uint8_t(v[2]));dw(0x2aff0,0,dr(0)+std::uint8_t(v[2]));dw(0x2b004,5,dr(5)+std::uint8_t(v[3]));dw(0x2b018,1,dr(1)+std::uint8_t(v[3]));
        // Both additions are in the original. Do not "fix" this into a subtract.
        wp(0x2b034,20,read(widget,20,4)+v[0],4);wp(0x2b038,24,read(widget,24,4)+v[1],4);
    }
}
inline void draw(const NativeHudSpriteInput& in,NativeHudSpritePlan& next,std::uint32_t blend){
    using namespace native_finu_detail;
    next.writes.push_back({0x2b078,0x782a8,next.cursor,4});
    if(!read(next.widget,0,2))return;
    // blend>>1 is passed by2B044 but never consumed by2A9FC.
    emit(in,next,0,blend&1u);next.writes.push_back({0x2b0b4,0x78e80+4*in.index,next.cursor,4});
    if(read(next.widget,8,1)){next.writes.push_back({0x2b0d0,0x782a8,next.cursor,4});emit(in,next,1,1);next.writes.push_back({0x2b0f0,0x78e80+4*in.index,next.cursor,4});}
}
}
inline bool plan_native_hud_sprite(const NativeHudSpriteProfile& profile,const NativeHudSpriteInput& in,const NativeHudSpriteCall& call,NativeHudSpritePlan& out,std::string& error){
    if(!profile.ready()){error="HUD sprite source unqualified";return false;}
    try{using namespace native_finu_detail;NativeHudSpritePlan next;next.widget=in.widget;next.descriptors=in.descriptors;next.packet=in.packet;next.cursor=in.cursor;next.head=in.head;
        if(call.shade){
            if(next.widget.coordinate!=0x782b8)throw std::runtime_error("HUD2B10C requires actual widget782B8");
            const auto putw=[&](unsigned pc,unsigned at,std::uint32_t value,unsigned width){put(next.widget,at,value,width,pc,next.writes);};
            putw(0x2b128,0,call.shade,2);putw(0x2b12c,8,call.secondary,1);putw((call.flags&1)?0x2b138:0x2b144,0x2e,call.flags&1,1);putw((call.flags&2)?0x2b154:0x2b160,0x2f,(call.flags&2)?1:0,1);
            if(!call.secondary){putw(0x2b170,0,255,2);putw(0x2b178,0x1d,1,1);putw(0x2b17c,32,call.shade,4);putw(0x2b180,36,call.shade,4);putw(0x2b184,40,call.shade,4);}
            else{putw(0x2b190,0x1d,0,1);putw(0x2b194,32,0,4);putw(0x2b198,36,0,4);putw(0x2b19c,40,0,4);}
            if(call.flags&4){putw(0x2b1a8,32,255,4);putw(0x2b1ac,36,255,4);putw(0x2b1b0,40,255,4);}
            if(!in.controls.colour_known)throw std::runtime_error("HUD sprite colour override gate unknown");
            if(in.controls.colour){for(bool known:in.controls.colour_values_known)if(!known)throw std::runtime_error("HUD sprite consumed colour override unknown");for(unsigned n=0;n<3;++n)putw(0x2b1d0+4*n,32+4*n,in.controls.colour_values[n],4);}
            putw(0x2b1dc,24,call.y,4);putw(0x2b1ec,12,call.descriptor,4);putw(0x2b1f0,20,call.x,4);
            native_hud_sprite_detail::draw(in,next,call.blend);
        }
        next.known=true;out=std::move(next);error.clear();return true;
    }catch(const std::exception& ex){error=std::string("HUD sprite transaction: ")+ex.what();return false;}
}
// Exact2D550 byte-string path used by the HUD time/counter callers. The
// original subtracts15 from each nonzero byte to select its sprite and advances
// x by8. It does not use FINU, a host font, or ASCII digit-only filtering.
inline bool plan_native_hud_digits(const NativeHudSpriteProfile& profile,NativeHudSpriteInput input,const std::vector<std::uint8_t>& text,std::uint32_t x,std::uint32_t y,NativeHudSpritePlan& out,std::string& error){
    if(!profile.ready()){error="HUD digits source unqualified";return false;}
    try{NativeHudSpritePlan next;next.widget=input.widget;next.descriptors=input.descriptors;next.packet=input.packet;next.cursor=input.cursor;next.head=input.head;
        for(unsigned n=0;n<text.size()&&n<=4096;++n){if(!text[n]){next.known=true;out=std::move(next);error.clear();return true;}
            input.widget=next.widget;input.descriptors=next.descriptors;input.packet=next.packet;input.cursor=next.cursor;input.head=next.head;
            NativeHudSpriteCall call;call.x=x;call.y=y;call.descriptor=std::uint32_t(text[n])-15u;call.shade=127;
            NativeHudSpritePlan part;if(!plan_native_hud_sprite(profile,input,call,part,error))return false;
            next.widget=std::move(part.widget);next.descriptors=std::move(part.descriptors);next.packet=std::move(part.packet);next.cursor=part.cursor;next.head=part.head;next.emitted+=part.emitted;next.writes.insert(next.writes.end(),part.writes.begin(),part.writes.end());x+=8;
        }
        error="HUD digits lacks bounded terminator";return false;
    }catch(const std::exception& ex){error=std::string("HUD digits transaction: ")+ex.what();return false;}
}
}
