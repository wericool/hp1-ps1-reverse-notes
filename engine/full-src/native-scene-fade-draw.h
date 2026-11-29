#pragma once
#include "native-scene-fade.h"
#include "renderer_d3d11.h"
namespace hp1native {
// Modern D3D presentation of the source fade phase. Alpha black overlay is a
// declared cosmetic backend policy, not exact PS1 subtractive blending/VRAM.
// The caller has already drawn its current scene and owns this open frame.
inline bool draw_native_scene_fade(RendererD3D11& renderer,const NativeSceneFadeReceipt& fade,std::string& error){
    if(!fade.known||!fade.native_draw_policy||fade.native_alpha256>256){error="Native fade draw requires a qualified source-phase receipt";return false;}
    if(!fade.overlay_visible||!fade.native_alpha256){error.clear();return true;}
    const std::uint8_t black[]{0,0,0,255};
    return renderer.draw_text_rgba(black,1,1,4,0,0,float(renderer.width()),float(renderer.height()),float(fade.native_alpha256)/256.0f,error);
}
}
