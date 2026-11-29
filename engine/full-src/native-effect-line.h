#pragma once
#include <array>
#include <cstdint>
#include <vector>
namespace hp1native {
// Pure source-pixel line coverage, inclusive endpoints, matching the local
// software backend's sw_draw_line walk. No VRAM, GPU state or interpreter.
// Clip samples after the walk: clipping the endpoints changes tie decisions.
inline std::vector<std::array<std::int16_t,2>> native_effect_line_samples(
    const std::array<std::int16_t,2>& start,const std::array<std::int16_t,2>& end){
    // GP0 line vertices use signed11-bit coordinates before size rejection.
    const auto signed11=[](std::int16_t value){const int raw=std::uint16_t(value)&2047;return raw>=1024?raw-2048:raw;};
    int x=signed11(start[0]),y=signed11(start[1]);const int tx=signed11(end[0]),ty=signed11(end[1]);
    const int dx=tx>x?tx-x:x-tx,dy=-(ty>y?ty-y:y-ty),sx=x<tx?1:-1,sy=y<ty?1:-1;
    if(dx>1023||-dy>511)return {};
    int error=dx+dy;std::vector<std::array<std::int16_t,2>> pixels;
    for(;;){
        pixels.push_back({std::int16_t(x),std::int16_t(y)});
        if(x==tx&&y==ty)break;
        const auto twice=2*error;
        if(twice>=dy){error+=dy;x+=sx;}
        if(twice<=dx){error+=dx;y+=sy;}
    }
    return pixels;
}
inline std::vector<std::array<std::int16_t,2>> native_effect_line_pixels(const std::array<std::int16_t,2>& start,const std::array<std::int16_t,2>& end){
    auto samples=native_effect_line_samples(start,end);std::vector<std::array<std::int16_t,2>> pixels;for(const auto& p:samples)if(p[0]>=0&&p[0]<512&&p[1]>=0&&p[1]<256)pixels.push_back(p);return pixels;
}
}
