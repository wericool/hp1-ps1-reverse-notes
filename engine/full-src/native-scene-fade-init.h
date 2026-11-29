#pragma once
#include "native-scene-entry-order.h"
#include "native-process-projection.h"
#include "native-scene-transition.h"
#include <optional>
namespace hp1native {
struct NativeSceneFadeInitStore {std::uint32_t pc=0,address=0,value=0;unsigned width=4;};
struct NativeSceneFadeInitPlan {
    NativeSceneTransitionGlobals globals;
    bool audio_update=false;
    std::uint32_t audio_target=0,audio_slew=0,return_value=0;
    std::array<NativeSceneFadeInitStore,7> writes{};
    unsigned write_count=0;
};
// Whole2A2C8(2), actual5FBB8 H read and4C744->4C2CC. The audio setter
// masks its signed16 target with1FFF;7000 therefore stores1000,not7000.
// A known null engine skips its two stores, as in the original.
inline bool plan_native_scene_fade_in(const NativeSceneEntryOrderProfile& source,
    const NativeProcessProjection& projection,const NativeSceneTransitionGlobals& before,
    std::optional<std::uint32_t> engine,std::uint64_t sequence,NativeSceneFadeInitPlan& out,std::string& error){
    if(!source.ready()||!projection.known||!engine||!before.generation||sequence<=before.last_sequence){
        error="Fade-in needs original source,current projection,known engine and next owner epoch";return false;}
    NativeSceneFadeInitPlan next;next.globals=before;
    auto& g=next.globals;g.callback_789cc=0x2a230;g.callback_known=true;
    g.fade={0,303,32,read_native_projection_h(projection)};g.fade_known.fill(1);g.last_sequence=sequence;
    const auto store=[&](std::uint32_t pc,std::uint32_t address,std::uint32_t value){next.writes[next.write_count++]={pc,address,value,4};};
    store(0x2a2dc,0x781dc,g.fade[3]);store(0x2a360,0x789cc,g.callback_789cc);
    store(0x2a510,0x781d4,g.fade[1]);store(0x2a518,0x781d8,g.fade[2]);
    next.audio_update=*engine!=0;next.audio_target=0x7000u&0x1fffu;next.audio_slew=0x200;
    if(next.audio_update){store(0x4c2e0,*engine+0xb8,next.audio_target);store(0x4c2f0,*engine+0xbc,next.audio_slew);}
    store(0x2a52c,0x781d0,g.fade[0]); //4C2CC returnsV0=0 in both branches.
    out=next;error.clear();return true;
}
}
