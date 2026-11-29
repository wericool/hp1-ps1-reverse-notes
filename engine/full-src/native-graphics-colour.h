#pragma once
#include "native-graphics-layout.h"
namespace hp1native {
class NativeGraphicsColourProfile {
    bool ready_=false;
    friend bool prepare_native_graphics_colour(const std::filesystem::path&,NativeGraphicsColourProfile&,std::string&);
public:bool ready()const noexcept{return ready_;}
};
inline bool prepare_native_graphics_colour(const std::filesystem::path& gam,NativeGraphicsColourProfile& out,std::string& error){
    std::ifstream f(gam,std::ios::binary);f.seekg(0x11178-0xf800);std::uint64_t hash=14695981039346656037ull;
    for(unsigned i=0;i<184;++i){const auto v=f.get();if(v<0){error="Graphics colour source truncated";return false;}hash=(hash^std::uint8_t(v))*1099511628211ull;}
    if(hash!=12959489421044906722ull){error="Graphics colour source differs";return false;}
    NativeGraphicsColourProfile next;next.ready_=true;out=next;error.clear();return true;
}
struct NativeGraphicsColourInput {
    NativeGraphicsLayoutState before;
    std::uint32_t argument=0,pointer=0;bool argument_known=false,pointer_known=false;
    // Current owned bytes at argument, when outside the layout/pointer owners.
    std::array<std::uint8_t,3> source{};std::bitset<3> source_known;
};
struct NativeGraphicsColourPlan {
    NativeGraphicsLayoutState after;
    std::uint32_t pointer=0;bool pointer_known=false;
    std::vector<NativeDrawEnvPacketWrite> writes;
};
// Complete111CC/11178. Null only clears the two enable bytes: it does not
// consume RGB or overwrite the previous colour pointer. Source bytes are
// re-read in source order, including aliasing the flag/RGB/pointer owners.
inline bool plan_native_graphics_colour(const NativeGraphicsColourProfile& profile,const NativeGraphicsColourInput& in,NativeGraphicsColourPlan& out,std::string& error){
    if(!profile.ready()||!in.argument_known){error="Graphics colour source/argument unknown";return false;}
    try {
        NativeGraphicsColourPlan next;next.after=in.before;next.pointer=in.pointer;next.pointer_known=in.pointer_known;
        const auto store=[&](std::uint32_t pc,std::uint32_t at,std::uint32_t value,unsigned width){
            next.writes.push_back({pc,at,value,width});
            if(at==0x78d10){next.pointer=value;next.pointer_known=true;return;}
            const auto offset=at-NativeGraphicsLayoutState::base;
            if(std::uint64_t(offset)+width>next.after.bytes.size())throw "Graphics colour store outside owner";
            for(unsigned j=0;j<width;++j){next.after.bytes[offset+j]=std::uint8_t(value>>(8*j));next.after.known.set(offset+j);}
        };
        store(in.argument?0x111dcu:0x111f4u,0x78c84,in.argument?1:0,1);
        store(in.argument?0x111e0u:0x111f8u,0x78c28,in.argument?1:0,1);
        if(in.argument){
            store(0x11178,0x78d10,in.argument,4);
            const auto read=[&](unsigned channel){
                const auto at=std::uint64_t(in.argument)+channel;
                if(at>=NativeGraphicsLayoutState::base&&at<NativeGraphicsLayoutState::base+next.after.bytes.size()){
                    const auto offset=std::size_t(at-NativeGraphicsLayoutState::base);
                    if(!next.after.known.test(offset))throw "Graphics colour consumed layout RGB unknown";
                    return next.after.bytes[offset];
                }
                if(at>=0x78d10&&at<0x78d14)return std::uint8_t(next.pointer>>(8*(at-0x78d10)));
                if(at>0xffffffffull||!in.source_known.test(channel))throw "Graphics colour consumed external RGB unknown";
                return in.source[channel];
            };
            for(unsigned pass=0;pass<2;++pass)for(unsigned channel=0;channel<3;++channel){
                const auto value=read(channel);
                store(0x11184+36*pass+12*channel,(pass?0x78c85u:0x78c29u)+channel,value,1);
            }
        }
        out=std::move(next);error.clear();return true;
    }catch(const char* s){error=s;return false;}catch(const std::bad_alloc&){error="Graphics colour allocation refused before publication";return false;}
}
struct NativeGraphicsDisplayOffsetPlan {
    NativeGraphicsLayoutState after;
    std::vector<NativeDrawEnvPacketWrite> writes;
};
// Complete1120C: display offsets are truncated to16bits after Y+18.
// This operation owns no colour-pointer state.
inline bool plan_native_graphics_display_offset(const NativeGraphicsColourProfile& profile,const NativeGraphicsLayoutState& before,std::uint16_t x,std::uint16_t y,bool offsets_known,NativeGraphicsDisplayOffsetPlan& out,std::string& error){
    if(!profile.ready()||!offsets_known){error="Graphics display offset source/coordinates unknown";return false;}
    try {
        NativeGraphicsDisplayOffsetPlan next;next.after=before;
        const auto emit=[&](std::uint32_t pc,std::uint32_t at,std::uint16_t value){next.writes.push_back({pc,at,value,2});const auto offset=at-NativeGraphicsLayoutState::base;for(unsigned j=0;j<2;++j){next.after.bytes[offset+j]=std::uint8_t(value>>(8*j));next.after.known.set(offset+j);}};
        emit(0x11218,0x78bee,std::uint16_t(y+18));emit(0x1121c,0x78bda,std::uint16_t(y+18));
        emit(0x11220,0x78bec,x);emit(0x11224,0x78bd8,x);
        out=std::move(next);error.clear();return true;
    }catch(const std::bad_alloc&){error="Graphics display offset allocation refused before publication";return false;}
}
}
