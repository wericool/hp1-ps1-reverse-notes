#pragma once
#include "native-scene-transition.h"
#include <cstring>
namespace hp1native {
class NativeSceneFadeProfile {
    bool ready_=false;
public:
    bool ready()const noexcept{return ready_;}
    friend bool prepare_native_scene_fade(const std::filesystem::path&,NativeSceneFadeProfile&,std::string&);
};
inline bool prepare_native_scene_fade(const std::filesystem::path& gam,NativeSceneFadeProfile& out,std::string& error){
    std::ifstream file(gam,std::ios::binary);
    if(!file){error="Scene fade original source unavailable";return false;}
    const std::array<std::array<std::uint64_t,3>,6> spans{{
        {{0x28c9c,0x2945c,5618614388446299678ull}}, // circular iris close/open callbacks
        {{0x5d138,0x5d1d8,13336057173350408620ull}}, // original DR_MODE writer
        {{0x2a0c0,0x2a128,1427361639800057733ull}}, // door fade callback 789CC=0x2A0C0: same scalar flow as 2879C, draw 29AE0 instead of 284F4
        {{0x2879c,0x28804,2862791343118431441ull}},
        {{0x28760,0x28778,10122130994649999157ull}},
        {{0x284f4,0x28734,2763460121849743685ull}}}};
    for(const auto& span:spans){
        file.seekg(std::streamoff(span[0]-0xf800));std::uint64_t hash=14695981039346656037ull;
        for(auto at=span[0];at<span[1];++at){char b;if(!file.get(b)){error="Scene fade source truncated";return false;}hash=(hash^std::uint8_t(b))*1099511628211ull;}
        if(hash!=span[2]){error="Scene fade source differs";return false;}
    }
    NativeSceneFadeProfile next;next.ready_=true;out=next;error.clear();return true;
}
struct NativeSceneFadeReceipt {
    bool known=false,native_draw_policy=false,native_projection_policy=false;
    bool source_complete=false,projection_restored=false;
    std::uint64_t sequence=0;
    std::uint32_t draw_phase=0,phase_after=0,restored_projection_h=0;
    // Presentation suggestion only: negative phase draws nothing; >=256 opaque
    // black. Exact PS1 primitive/ordering-table blending is replaced by D3D.
    bool overlay_visible=false;
    std::uint16_t native_alpha256=0;
};
// Entire2879C callback scalar flow +28760 completion. The284F4 draw is an
// explicit native backend adapter: it touches GPU primitives/ordering tables,
// not gameplay or the BD8/BDC/BE0/BE4 state consumed here. No frame time or
// source completion is invented. One call means one original callback tick.
inline bool step_native_scene_fade(const NativeSceneFadeProfile& profile,
    std::uint64_t generation,std::uint64_t sequence,const NativeSceneTransitionGlobals& before,
    bool native_draw_policy,bool native_projection_policy,NativeSceneTransitionGlobals& after,
    NativeSceneFadeReceipt& receipt,std::string& error){
    const auto refuse=[&](const char* why){error=why;return false;};
    if(!profile.ready()||!generation||before.generation!=generation||sequence<=before.last_sequence||
       !before.callback_known||(before.callback_789cc!=0x2879c&&before.callback_789cc!=0x2a0c0&&before.callback_789cc!=0x28c9c))return refuse("Scene fade source/owner/order/callback differs");
    if(!native_draw_policy)return refuse("Source284F4 GPU draw requires the native presentation backend");
    for(unsigned i=0;i<3;++i)if(before.fade_known[i]!=1)return refuse("Scene fade consumed process field unknown");
    const auto signed32=[](std::uint32_t value){std::int32_t out;std::memcpy(&out,&value,4);return out;};
    auto next=before;NativeSceneFadeReceipt result;result.known=result.native_draw_policy=true;result.sequence=sequence;
    result.draw_phase=before.fade[1];const auto draw=signed32(result.draw_phase);
    result.overlay_visible=draw>=0;result.native_alpha256=std::uint16_t(draw<0?0:draw>=256?256:draw);
    if(!next.fade[0])next.fade[1]+=next.fade[2]; // ADDU wrap, not host signed overflow
    const auto threshold=(next.fade[2]<<1)+256u;
    if(signed32(threshold)<signed32(next.fade[1])){
        if(!native_projection_policy&&before.fade_known[3]!=1)return refuse("Scene fade completion needs the saved source GTE H");
        next.fade[0]=1;next.fade_known[0]=1;
        if(native_projection_policy)result.native_projection_policy=true;
        else{result.projection_restored=true;result.restored_projection_h=before.fade[3];}
        //28760 does NOT clear789CC. The callback keeps drawing black until its
        // owning coordinator replaces it;28740 is a different completion leaf.
    }
    next.last_sequence=sequence;result.phase_after=next.fade[1];result.source_complete=next.fade[0]!=0;
    after=next;receipt=result;error.clear();return true;
}
}
