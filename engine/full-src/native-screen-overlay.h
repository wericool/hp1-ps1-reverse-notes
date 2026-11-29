#pragma once
// r607 item 90: the screen overlay 2A594 (drawn by 2A280 after the 789CC fade callback while 789D0 != 0; ASL 0x150 switches it,
// 0x151 sets GP+BEC / BF0 / BF4 / BF8 = R / G / B / A, each >> 12). Two 512 x 256 TILEs (code 0x62) at (0, 0) on the OT head:
// first colour ~c with DR_MODE tpage 0x148 (semi-transparency 2: B - F), then c with tpage 0x128 (mode 1: B + F), where
// c = byte((channel * A) >> 8). Result per channel: min(255, max(c, B + 2c - 255)): A = 0 or c = 0 -> black, c = 255 -> white.
// NATIVE PC VIEW: the same two full-window quads with the renderer's subtractive / additive blends (RendererD3D11::set_text_blend).
#include "recovered_gameplay.h"
#include "renderer_d3d11.h"
#include <array>
#include <cstdint>
#include <string>
namespace hp1native {
inline std::array<std::uint8_t,3> native_screen_overlay_colour(const hp1_native::gameplay::Globals::ScreenOverlay& o){
    std::array<std::uint8_t,3> c{};
    for(unsigned i=0;i<3;++i)c[i]=std::uint8_t((o.words[i]*o.words[3])>>8);
    return c;
}
inline bool draw_native_screen_overlay(RendererD3D11& r,const hp1_native::gameplay::Globals::ScreenOverlay& o,std::string& error){
    if(!o.enabled){error.clear();return true;}
    const auto c=native_screen_overlay_colour(o);
    const std::uint8_t sub[4]={std::uint8_t(~c[0]),std::uint8_t(~c[1]),std::uint8_t(~c[2]),255},add[4]={c[0],c[1],c[2],255};
    const float w=float(r.width()),h=float(r.height());
    const bool ok=r.set_text_blend(2,error)&&r.draw_text_rgba(sub,1,1,4,0,0,w,h,1,error)&&
        r.set_text_blend(1,error)&&r.draw_text_rgba(add,1,1,4,0,0,w,h,1,error);
    std::string reset;const bool restored=r.set_text_blend(0,reset);
    if(!ok)return false;
    if(!restored){error=reset;return false;}
    return true;
}
}
