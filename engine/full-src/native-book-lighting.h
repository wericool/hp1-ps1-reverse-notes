#pragma once
#include "native-distance12c.h"
#include <algorithm>
namespace hp1native {
// Immutable Europe source tables for14894; no guest execution or mutable globals.
class NativeBookLightingProfile {
    NativeDistance12CProfile sqrt_;
    std::array<std::uint32_t,3> light_{},axis_{};
    bool ready_=false;
    friend bool prepare_native_book_lighting(const std::filesystem::path&,NativeBookLightingProfile&,std::string&);
    friend bool light_native_book_grid(const NativeBookLightingProfile&,const std::vector<std::uint8_t>&,const std::vector<std::uint8_t>&,std::vector<std::uint8_t>&,std::vector<std::uint8_t>&,std::string&);
public:bool ready()const noexcept{return ready_;}
};
inline bool prepare_native_book_lighting(const std::filesystem::path& path,NativeBookLightingProfile& out,std::string& error){
    NativeBookLightingProfile next;
    if(!prepare_native_distance12c(path,next.sqrt_,error))return false;
    std::ifstream file(path,std::ios::binary);std::array<unsigned char,32> bytes{};
    file.seekg(0x778a8-0xf800);file.read(reinterpret_cast<char*>(bytes.data()),bytes.size());
    if(!file){error="Book14894 source vectors unavailable";return false;}
    for(unsigned i=0;i<3;++i)for(unsigned b=0;b<4;++b){next.light_[i]|=std::uint32_t(bytes[4*i+b])<<(8*b);next.axis_[i]|=std::uint32_t(bytes[16+4*i+b])<<(8*b);}
    next.ready_=true;out=next;error.clear();return true;
}
namespace book_lighting_detail {
inline std::int32_t s32(std::uint32_t v){std::int32_t result;std::memcpy(&result,&v,4);return result;}
inline std::uint32_t asr(std::uint32_t v,unsigned n){return n?((v>>n)|((v&0x80000000u)?(~std::uint32_t(0)<<(32-n)):0u)):v;}
inline bool normalize(const NativeDistance12CProfile& sqrt,std::array<std::uint32_t,3>& v,unsigned shift){
    std::uint32_t squared=0;for(auto& x:v){x<<=shift&31;squared+=x*x;}
    std::uint32_t root=0;if(!native_sqrt_5e2e4_word(sqrt,squared,root))return false;
    const auto divisor=s32(root+1);
    if(!divisor)return false;
    for(auto& x:v){const auto numerator=s32(x<<12);if(numerator==INT32_MIN&&divisor==-1)return false;x=std::uint32_t(numerator/divisor);}
    return true;
}
inline bool large(std::uint32_t x){return s32((x&0x80000000u)?0u-x:x)>4096;}
}
// Complete14894, including14688/145F4. Only first-row XYZ are consumed;
// padding and later rows stay unknown if unknown on entry. Both colour strips
// are committed together and every other primitive byte is retained.
inline bool light_native_book_grid(const NativeBookLightingProfile& profile,
    const std::vector<std::uint8_t>& grid,const std::vector<std::uint8_t>& known,
    std::vector<std::uint8_t>& primitives,std::vector<std::uint8_t>& primitiveKnown,std::string& error){
    using namespace book_lighting_detail;
    if(!profile.ready_||grid.size()!=3432||known.size()!=3432||primitives.size()!=5280||primitiveKnown.size()!=5280){error="Book14894 owned grid/primitive extent unavailable";return false;}
    for(unsigned col=0;col<33;++col)for(unsigned b=0;b<6;++b)if(!known[8*col+b]){error="Book14894 consumed first-row coordinate unknown";return false;}
    const auto coordinate=[&](unsigned col,unsigned axis){const auto at=8*col+2*axis;const auto value=std::uint32_t(grid[at])|(std::uint32_t(grid[at+1])<<8);return (value&0x8000u)?value|0xffff0000u:value;};
    std::array<std::uint32_t,33> intensity{};
    for(unsigned col=0;col<33;++col){
        std::array<std::uint32_t,3> tangent{},normal{};
        for(unsigned a=0;a<3;++a)tangent[a]=coordinate(col==32?32:col+1,a)-coordinate(col==32?31:col,a);
        if(!normalize(profile.sqrt_,tangent,8)){error="Book14688 tangent normalization unavailable";return false;}
        for(unsigned a=0;a<3;++a)normal[a]=tangent[(a+1)%3]*profile.axis_[(a+2)%3]-tangent[(a+2)%3]*profile.axis_[(a+1)%3];
        while(large(normal[0])||large(normal[1])||large(normal[2]))for(auto& x:normal)x=asr(x,1);
        if(!normalize(profile.sqrt_,normal,0)){error="Book14688 normal normalization unavailable";return false;}
        normal[1]=std::uint32_t(std::clamp(s32(normal[1]),-4096,4096));
        std::uint32_t dot=0;for(unsigned a=0;a<3;++a)dot+=normal[a]*profile.light_[a];
        auto shade=asr(dot,16);
        shade=s32(shade)>192?shade-128:s32(shade)<-192?shade+256:64u;
        intensity[col]=shade;
    }
    try{
        auto next=primitives,nextKnown=primitiveKnown;
        const auto put=[&](unsigned at,std::uint32_t value){for(unsigned b=0;b<4;++b){next[at+b]=std::uint8_t(value>>(8*b));nextKnown[at+b]=1;}};
        for(unsigned col=0;col<33;++col){
            const auto shade=col?asr(intensity[col]+intensity[col-1],1):intensity[0];
            const auto front=std::uint32_t(std::clamp(s32(shade),0,127)),back=std::uint32_t(std::clamp(s32(128u-shade),0,127));
            put(3432+4*col,front*0x010101u);put(5148+4*col,back*0x010101u);
        }
        primitives.swap(next);primitiveKnown.swap(nextKnown);error.clear();return true;
    }catch(const std::exception& e){error=e.what();return false;}
}
}
