#pragma once
#include "native-actor-light.h"
#include <array>
#include <cmath>
#include <cstdint>
namespace hp1native {
// r607: 0x1E368, the 0x152 light renderer. Each frame it undoes its previous edits (1E2FC), then for every active entry of
// 0x7C6F4 (in table order) and every map model vertex of the visible cells it adds to the vertex colour bytes in place:
//   d2 = squared source distance vertex - light; only d2 < r * r (r = +0x10 radius word);
//   s = 5E2E4 isqrt(d2); shift t0 = 1 when r == 0x800, else 2; t1 = +0x20 count byte (1..8);
//   delta = sine_q12[((s >> t0) + 0x400) & 0xFFF] >> t1 (0x6C940 table = Q12 sine, i.e. a cosine falloff, 0 at r for t0 1);
//   byte = min(byte + delta, 255) for the channels of the mode bytes (+1D 1: channel +1E; 2: +1E and +1F; else R, G and B).
// The PS1 then modulates the texture by vertex colour / 128.
// NATIVE POLICY (cosmetic, hybrid): the Windows map has no per-vertex colours (it draws texel * 1), so the base byte is the
// neutral 128 and the same per-vertex sum is evaluated by the D3D map shader (RendererD3D11::MapLight) instead of rewriting
// map bytes. This header is the exact integer reference for one vertex.
struct NativeMapLightParameters {
    std::array<float,3> position_world{}; // source / 1024 (source_world_point)
    float radius_source=0;
    float shift_distance=2,shift_intensity=1;
    std::array<float,3> channels{};       // 1 = channel receives the delta
};
// 5E2E4: integer square root (floor) of an unsigned 32-bit value.
inline std::uint32_t native_isqrt_5e2e4(std::uint32_t v)noexcept{
    std::uint32_t r=std::uint32_t(std::sqrt(double(v)));
    while(std::uint64_t(r)*r>v)--r;
    while(std::uint64_t(r+1)*(r+1)<=v)++r;
    return r;
}
inline std::int32_t native_sine_q12(std::uint32_t index)noexcept{
    return std::int32_t(std::lround(4096.0*std::sin(double(index&0xfff)*6.283185307179586/4096.0)));
}
inline bool native_map_light_channels(const NativeActorLight& light,std::array<bool,3>& out)noexcept{
    out={false,false,false};
    if(light.mode[0]==1){if(light.mode[1]>2)return false;out[light.mode[1]]=true;}
    else if(light.mode[0]==2){if(light.mode[1]>2||light.mode[2]>2)return false;out[light.mode[1]]=out[light.mode[2]]=true;}
    else out={true,true,true};
    return true;
}
// One vertex at source position v (already rotated + placed), base colour bytes in/out.
inline void native_map_light_vertex(const NativeActorLightTable& table,const std::array<std::int32_t,3>& v,
    std::array<std::int32_t,3>& colour)noexcept{
    for(const auto& light:table){
        if(!light.active)continue;
        std::array<bool,3> channels{};if(!native_map_light_channels(light,channels))continue;
        const std::int64_t dx=std::int64_t(v[0])-light.position[0],dy=std::int64_t(v[1])-light.position[1],dz=std::int64_t(v[2])-light.position[2];
        const std::int64_t d2=dx*dx+dy*dy+dz*dz,limit=std::int64_t(light.radius_raw)*light.radius_raw;
        if(d2>=limit||d2>0xffffffffll)continue;
        const unsigned t0=light.radius_raw==0x800?1u:2u,t1=light.count;
        const auto s=native_isqrt_5e2e4(std::uint32_t(d2));
        const std::int32_t delta=native_sine_q12((s>>t0)+0x400)>>t1;
        for(unsigned c=0;c<3;++c)if(channels[c]){colour[c]+=delta;if(colour[c]>255)colour[c]=255;}
    }
}
inline unsigned native_map_light_parameters(const NativeActorLightTable& table,std::array<NativeMapLightParameters,4>& out)noexcept{
    unsigned n=0;
    for(const auto& light:table){
        std::array<bool,3> channels{};
        if(!light.active||!light.radius_raw||!native_map_light_channels(light,channels))continue;
        auto& p=out[n++];
        for(unsigned i=0;i<3;++i){p.position_world[i]=float(light.position[i])/1024.0f;p.channels[i]=channels[i]?1.0f:0.0f;}
        p.radius_source=float(light.radius_raw);p.shift_distance=light.radius_raw==0x800?1.0f:2.0f;p.shift_intensity=float(light.count);
    }
    return n;
}
}
