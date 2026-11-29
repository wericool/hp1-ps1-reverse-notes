#pragma once
#include "trop_load.h"
#include <array>
#include <fstream>
namespace hp1native {
class NativeSceneReuseProfile {
    bool ready_=false;
public:
    bool ready()const noexcept{return ready_;}
    friend bool prepare_native_scene_reuse(const std::filesystem::path&,NativeSceneReuseProfile&,std::string&);
};
inline bool prepare_native_scene_reuse(const std::filesystem::path& gam,NativeSceneReuseProfile& out,std::string& error){
    std::ifstream file(gam,std::ios::binary);file.seekg(0x26048-0xf800);
    std::uint64_t hash=14695981039346656037ull;
    for(unsigned at=0x26048;at<0x26120;++at){char b;if(!file.get(b)){error="Scene reuse original source unavailable";return false;}hash=(hash^std::uint8_t(b))*1099511628211ull;}
    if(hash!=3960767868531045531ull){error="Scene reuse original source differs";return false;}
    NativeSceneReuseProfile next;next.ready_=true;out=next;error.clear();return true;
}
struct NativeSceneReuseState {
    bool mode_known=false,fresh_known=false,pause_wrapper_known=false;
    std::uint32_t mode=0,fresh_7d36c=0,pause_wrapper_gp584=0;
    std::array<std::uint32_t,4> loaded_keys{}; //7B604,7B5F8,7D354,7C81C
    std::array<std::uint8_t,4> keys_known{};
};
struct NativeSceneReuseReceipt {
    bool known=false,reuses_scene=false,resume_audio=false;
    std::vector<ScenePostloopWrite> writes;
};
// Read only the actual193C8..193E0 stores retained by the completed loader.
inline bool capture_native_scene_reuse_keys(const SceneFinishSnapshot& finish,NativeSceneReuseState& state,std::string& error){
    if(!finish.known||!finish.returned){error="Scene reuse needs actual returned scene finish";return false;}
    auto next=state;next.keys_known.fill(0);
    constexpr std::array<std::uint32_t,4> addresses{{0x7b604,0x7b5f8,0x7d354,0x7c81c}};
    constexpr std::array<std::uint32_t,4> pcs{{0x193c8,0x193d0,0x193d8,0x193e0}};
    for(const auto& w:finish.writes)for(unsigned i=0;i<4;++i)if(w.coordinate==addresses[i]){
        if(w.width!=4||w.pc!=pcs[i]){error="Scene reuse key source writer differs";return false;}
        next.loaded_keys[i]=w.value;next.keys_known[i]=1;
    }
    state=next;error.clear();return true;
}
//26084: unknown fields are required only if the original branch consumes them.
inline bool probe_native_scene_reuse(const NativeSceneReuseProfile& profile,const NativeSceneReuseState& before,
    NativeSceneReuseState& after,NativeSceneReuseReceipt& receipt,std::string& error){
    if(!profile.ready()||!before.mode_known){error="Scene reuse current mode unavailable";return false;}
    bool reuse=before.mode==2||before.mode==5||before.mode==6||before.mode==13;
    constexpr std::array<std::uint32_t,4> expected{{1,0,0,3}};
    for(unsigned i=0;reuse&&i<4;++i){if(before.keys_known[i]!=1){error="Scene reuse consumed loaded key unknown";return false;}reuse=before.loaded_keys[i]==expected[i];}
    auto next=before;NativeSceneReuseReceipt result;result.known=true;result.reuses_scene=reuse;
    if(reuse){next.fresh_known=true;next.fresh_7d36c=0;result.writes.push_back({0x26104,0x7d36c,0,4});}
    after=next;receipt=std::move(result);error.clear();return true;
}
//26048: clear GP+584, then call existing4C6F8 only when retained7D36C==0.
inline bool resume_native_retained_scene(const NativeSceneReuseProfile& profile,const NativeSceneReuseState& before,
    NativeSceneReuseState& after,NativeSceneReuseReceipt& receipt,std::string& error){
    if(!profile.ready()||!before.pause_wrapper_known||(before.pause_wrapper_gp584&&!before.fresh_known)){
        error="Scene resume consumed wrapper/fresh state unknown";return false;}
    auto next=before;NativeSceneReuseReceipt result;result.known=true;
    if(before.pause_wrapper_gp584){next.pause_wrapper_gp584=0;result.writes.push_back({0x26060,0x77b7c,0,4});result.resume_audio=before.fresh_7d36c==0;}
    after=next;receipt=std::move(result);error.clear();return true;
}
}
