#pragma once
#include "native-scene-fade.h"
namespace hp1native {
class NativeSceneEntryFadeProfile {
    bool ready_=false;
public:
    bool ready()const noexcept{return ready_;}
    friend bool prepare_native_scene_entry_fade(const std::filesystem::path&,NativeSceneEntryFadeProfile&,std::string&);
};
inline bool prepare_native_scene_entry_fade(const std::filesystem::path& gam,NativeSceneEntryFadeProfile& out,std::string& error){
    std::ifstream file(gam,std::ios::binary);
    if(!file){error="Scene entry fade source unavailable";return false;}
    const std::array<std::array<std::uint64_t,3>,5> spans{{
        {{0x2a230,0x2a280,1514623275742089998ull}},{{0x28740,0x28760,4501765183488102691ull}},
        // r607: the other 2A2C8 fade-in callbacks (ASL 0xFA): same BDC -= BE0 / 28740 flow, only the draw differs (29AE0, 2945C, wipe).
        {{0x2a128,0x2a178,1271778265324728066ull}},{{0x2a1e0,0x2a230,5522591226916553508ull}},{{0x29088,0x2945c,7137024411497140147ull}}}};
    for(const auto& span:spans){
        file.seekg(std::streamoff(span[0]-0xf800));std::uint64_t hash=14695981039346656037ull;
        for(auto at=span[0];at<span[1];++at){char b;if(!file.get(b)){error="Scene entry fade source truncated";return false;}hash=(hash^std::uint8_t(b))*1099511628211ull;}
        if(hash!=span[2]){error="Scene entry fade source differs";return false;}
    }
    NativeSceneEntryFadeProfile next;next.ready_=true;out=next;error.clear();return true;
}
// r607: 789CC values whose callback is a 2A230-shaped fade-in (BDC -= BE0, completion 28740 when BDC <= -2*BE0). Their draws
// (284F4 black, 29AE0, 2945C, the 29088 wipe) are all replaced by the same native black-alpha adapter (cosmetic hybrid policy).
inline bool native_scene_fade_in_callback(std::uint32_t callback)noexcept{
    return callback==0x2a230||callback==0x2a128||callback==0x2a1e0||callback==0x29088;
}
// Whole2A230 callback, including28740's callback clear.284F4 draw and saved
// GTE-H are explicit D3D/native projection adapters, as in the outgoing fade.
inline bool step_native_scene_entry_fade(const NativeSceneEntryFadeProfile& profile,
    std::uint64_t generation,std::uint64_t sequence,const NativeSceneTransitionGlobals& before,
    bool nativeDraw,bool nativeProjection,NativeSceneTransitionGlobals& after,NativeSceneFadeReceipt& receipt,std::string& error){
    const auto fail=[&](const char* why){error=why;return false;};
    if(!profile.ready()||!generation||before.generation!=generation||sequence<=before.last_sequence||
       !before.callback_known||!native_scene_fade_in_callback(before.callback_789cc))return fail("Scene entry fade source/owner/order/callback differs");
    if(!nativeDraw)return fail("Scene entry fade needs explicit native GPU draw policy");
    if(before.fade_known[1]!=1||before.fade_known[2]!=1)return fail("Scene entry fade consumed phase/step unknown");
    const auto signed32=[](std::uint32_t v){std::int32_t x;std::memcpy(&x,&v,4);return x;};
    auto next=before;NativeSceneFadeReceipt result;result.known=result.native_draw_policy=true;result.sequence=sequence;
    result.draw_phase=before.fade[1];const auto draw=signed32(result.draw_phase);
    result.overlay_visible=draw>=0;result.native_alpha256=std::uint16_t(draw<0?0:draw>=256?256:draw);
    next.fade[1]-=next.fade[2]; // source SUBU, not signed host overflow
    if(signed32(0u-(next.fade[2]<<1))>=signed32(next.fade[1])){
        if(!nativeProjection&&before.fade_known[3]!=1)return fail("Scene entry completion needs source saved GTE H");
        next.fade[0]=1;next.fade_known[0]=1;next.callback_789cc=0;result.source_complete=true;
        if(nativeProjection)result.native_projection_policy=true;
        else {result.projection_restored=true;result.restored_projection_h=before.fade[3];}
    }
    next.last_sequence=sequence;result.phase_after=next.fade[1];after=next;receipt=result;error.clear();return true;
}
}
