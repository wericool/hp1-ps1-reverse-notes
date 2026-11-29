#pragma once
#include <cstring>
#include "levelsetup_firstyield.h"
#include "front_end_heap.h"
#include "dpsx_load_prefix.h"
namespace hp1native {
class SceneSharedStoreProfile {
    bool ready_=false;
    friend struct SceneSharedStoreAccess;
    friend bool prepare_scene_shared_store(const std::filesystem::path&,SceneSharedStoreProfile&,std::string&);
};
struct SceneSharedStoreAccess {
    static bool ready(const SceneSharedStoreProfile& p){return p.ready_;}
    static auto& state(OwnedLevelSetupSharedWords& p){return p.state_;}
};
struct SceneSharedStoreCall {std::uint64_t generation=0,sequence=0;std::uint32_t value=0;};
inline bool prepare_scene_shared_store(const std::filesystem::path& gam,SceneSharedStoreProfile& out,std::string& error){
    FrontEndHeapProfile source;if(!prepare_front_end_heap(gam,source,error))return false;
    SceneSharedStoreProfile next;next.ready_=true;out=next;return true;
}
// Hash-qualified original40/137:3C7B8 returns7C6E4,3EC6C stores raw word.
// Complete overwrite needs no known preimage. Unknown unrelated words remain unknown.
inline bool execute_scene_shared_store(const SceneSharedStoreProfile& profile,const SceneSharedStoreCall& call,
    OwnedLevelSetupSharedWords& owner,std::string& error){
    error.clear();const auto& old=owner.snapshot();
    if(!SceneSharedStoreAccess::ready(profile)||!call.generation||
        (old.generation&&old.generation!=call.generation)||!call.sequence||call.sequence<=old.last_sequence){
        error="Scene shared store requires qualified source/current world/order";return false;
    }
    auto next=old;next.generation=call.generation;next.field89_known=true;
    next.raw_7c6e4=call.value;next.last_sequence=call.sequence;
    SceneSharedStoreAccess::state(owner)=next;return true;
}
// Original07/137,3D704: raw LW7C6E4, no scaling; same generation/known owner.
inline bool read_scene_shared137(const SceneSharedStoreProfile& profile,const OwnedLevelSetupSharedWords& owner,std::uint64_t generation,std::int32_t& value){
    const auto& state=owner.snapshot();
    if(!SceneSharedStoreAccess::ready(profile)||!generation||state.generation!=generation||!state.field89_known){return false;}
    std::memcpy(&value,&state.raw_7c6e4,4);return true;
}
// 0x7BA88 (write/reference selector 135 -> 0x3C7A8; raw store/load by the +4096 / -4096 ASL ops): the same-world scalar zeroed at level setup.
inline bool read_scene_shared_ba88(const SceneSharedStoreProfile& profile,const OwnedLevelSetupSharedWords& owner,std::uint64_t generation,std::int32_t& value){
    const auto& state=owner.snapshot();
    if(!SceneSharedStoreAccess::ready(profile)||!generation||state.generation!=generation||(!state.ba88_known&&!state.e3_known)){return false;}
    // 0x2D440 zeroes 0x7BA88 in the same level-setup function that zeroes 0x7C874 (e3_known): before any script store the value is that source zero.
    const std::uint32_t raw=state.ba88_known?state.raw_7ba88:0u;std::memcpy(&value,&raw,4);return true;
}
inline bool execute_scene_shared_ba88_store(const SceneSharedStoreProfile& profile,const SceneSharedStoreCall& call,
    OwnedLevelSetupSharedWords& owner,std::string& error){
    error.clear();const auto& old=owner.snapshot();
    if(!SceneSharedStoreAccess::ready(profile)||!call.generation||(old.generation&&old.generation!=call.generation)||!call.sequence||call.sequence<=old.last_sequence){
        error="Scene 7BA88 store requires qualified source/current world/order";return false;
    }
    auto next=old;next.generation=call.generation;next.ba88_known=true;next.raw_7ba88=call.value;next.last_sequence=call.sequence;
    SceneSharedStoreAccess::state(owner)=next;return true;
}
// r607 item 156: 0x7BA74 (selector 161) / 0x7C844 (162): plain script scalars, only zeroed at level setup (0x2D4E0 / 0x2D4D8, the same
// linear function as 0x7BA88), read by 0x3DA50 / 0x3DA64 and written through 3C560 (0x3C814 / 0x3C824).
inline bool read_scene_shared_161(const SceneSharedStoreProfile& profile,const OwnedLevelSetupSharedWords& owner,std::uint64_t generation,unsigned selector,std::int32_t& value){
    const auto& state=owner.snapshot();
    if((selector!=161&&selector!=162)||!SceneSharedStoreAccess::ready(profile)||!generation||state.generation!=generation||(!state.w161_known&&!state.e3_known)){return false;}
    const std::uint32_t raw=state.w161_known?state.raw_161_162[selector-161]:0u;std::memcpy(&value,&raw,4);return true;
}
inline bool execute_scene_shared_161_store(const SceneSharedStoreProfile& profile,const SceneSharedStoreCall& call,unsigned selector,
    OwnedLevelSetupSharedWords& owner,std::string& error){
    error.clear();const auto& old=owner.snapshot();
    if((selector!=161&&selector!=162)||!SceneSharedStoreAccess::ready(profile)||!call.generation||(old.generation&&old.generation!=call.generation)||!call.sequence||call.sequence<=old.last_sequence){
        error="Scene 7BA74/7C844 store requires qualified source/current world/order";return false;
    }
    auto next=old;next.generation=call.generation;if(!next.w161_known){next.w161_known=true;next.raw_161_162={0,0};}
    next.raw_161_162[selector-161]=call.value;next.last_sequence=call.sequence;
    SceneSharedStoreAccess::state(owner)=next;return true;
}
inline constexpr std::array<std::uint32_t,7> scene_texture_relative_coordinates{{0x79460,0x79464,0x79468,0x7946c,0x78300,0x78304,0x78308}};
// Whole valid1FA/309BC path. Inputs are raw uint32; selector uses logical SRL12.
// Same current DPSX18438 publication is required, never a detached guessed value.
// Native atomic refusal replaces the original invalid-selector print call.
inline bool execute_scene_texture_relative_store(const SceneSharedStoreProfile& profile,
    const SceneSharedStoreCall& call,std::uint32_t rawSelector,const DpsxLoadPrefixSnapshot& scene,
    OwnedLevelSetupSharedWords& owner,std::string& error){
    error.clear();const auto& old=owner.snapshot();const auto index=(rawSelector>>12)-1u;
    if(!SceneSharedStoreAccess::ready(profile)||!call.generation||
       (old.generation&&old.generation!=call.generation)||!call.sequence||call.sequence<=old.last_sequence||
       index>=7||!scene.known||scene.heap_generation!=call.generation||scene.original_bytes.size()<8){
        error="Scene1FA requires current qualified owner/selector/DPSX/order";return false;
    }
    const auto& b=scene.original_bytes;
    const auto raw=std::uint32_t(b[4])|(std::uint32_t(b[5])<<8)|(std::uint32_t(b[6])<<16)|(std::uint32_t(b[7])<<24);
    bool published=false;
    for(const auto& w:scene.writes)if(w.coordinate==0x79198)
        published=w.pc==0x18438&&w.width==4&&w.value==scene.unique_textures;
    if(raw!=scene.unique_textures||!published){error="Scene1FA current18438 publication differs";return false;}
    auto next=old;next.generation=call.generation;next.last_sequence=call.sequence;
    next.texture_relative_words[index]=call.value-scene.unique_textures;
    next.texture_relative_known[index]=true;SceneSharedStoreAccess::state(owner)=next;return true;
}
// r607 item 174: raw [0x7C874] as the last E3 store of THIS level wrote it (0x2D438 zeroes it in the level-setup function; no other
// writer than 3ADB4). Refused until an E3 store of the current world is known.
inline bool read_scene_shared_e3(const SceneSharedStoreProfile& profile,const OwnedLevelSetupSharedWords& owner,std::uint64_t generation,std::uint32_t& value){
    const auto& state=owner.snapshot();
    if(!SceneSharedStoreAccess::ready(profile)||!generation||state.generation!=generation||!state.e3_known)return false;
    value=state.raw_7c874;return true;
}
// Original E3/3ADB4 consumes one raw word and overwrites7C874, independently of40/137.
inline bool execute_scene_e3_store(const SceneSharedStoreProfile& profile,const SceneSharedStoreCall& call,
    OwnedLevelSetupSharedWords& owner,std::string& error){
    error.clear();const auto& old=owner.snapshot();
    if(!SceneSharedStoreAccess::ready(profile)||!call.generation||
        (old.generation&&old.generation!=call.generation)||!call.sequence||call.sequence<=old.last_sequence){
        error="Scene E3 store requires qualified source/current world/order";return false;
    }
    auto next=old;next.generation=call.generation;next.e3_known=true;
    next.raw_7c874=call.value;next.last_sequence=call.sequence;
    SceneSharedStoreAccess::state(owner)=next;return true;
}

}
