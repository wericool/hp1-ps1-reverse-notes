#pragma once
#include "native-actor-camera-bind.h"
#include "native-pad.h"
#include <cstring>
namespace hp1native {
struct NativePrimaryInputState {
    bool initialized=false,visited=false;
    std::uint64_t owner=0,lifetime=0,last_ordinal=0;
    std::uint32_t previous=0,secondary_previous=0,secondary_pressed=0;
    //12D74 also clears GP1834/1840/183C. Recording/playback execution is
    //still unsupported; these are the actual reset words, not port2 edges.
    bool auxiliary_reset_known=false;
    std::array<std::uint32_t,3> auxiliary_reset_words{};
    // Main10170/13128(0), distinct from12D74's per-scene reset.
    bool main_boot_known=false;
    std::uint64_t main_boot_sequence=0;
    std::uint32_t recording_mode_1838=0,recording_limit_1824=0,word_1808=0;
};
struct NativePrimaryInputSample {
    bool primary_known=false,secondary_known=false;
    std::uint64_t owner=0,lifetime=0,ordinal=0;
    std::uint32_t held=0,secondary_held=0;
    bool pad_known=false;NativePadWords pad{}; // optional analog pad words (selectors 66..71); absent = those selectors refuse
};
struct NativePrimaryInputSnapshot {
    bool known=false;
    std::uint64_t owner=0,lifetime=0,ordinal=0;
    std::uint32_t held=0,pressed=0,released=0,secondary_pressed=0,secondary_held=0,batch_index=0;
    bool pad_known=false;NativePadWords pad{};
};
// Explicit Windows input-session reset policy, not a claim of retail pad boot.
inline bool initialize_native_primary_input(const NativeActorCameraBindProfile& profile,
    std::uint64_t owner,std::uint64_t lifetime,NativePrimaryInputState& state,std::string& error){
    if(!profile.ready()||!owner||!lifetime||state.initialized){error="Primary input fresh Windows session unavailable";return false;}
    NativePrimaryInputState next;next.initialized=true;next.owner=owner;next.lifetime=lifetime;state=next;error.clear();return true;
}
// Shared source-word arithmetic of13A64. Admission and host actor ordinals
// belong to the calling path;27724 can execute while actors do not advance.
namespace primary_input_detail {
inline void apply_words(const NativePrimaryInputSample& sample,std::uint32_t batch_index,
    NativePrimaryInputState& state,NativePrimaryInputSnapshot& out){
    auto next=state;NativePrimaryInputSnapshot value;
    // A qualified disconnected131CC poll calls12D74 before13A64: primary
    // previous181C becomes zero, so it does not invent a release edge.
    // Legacy scalar-only13A64 callers do not claim that polling prefix.
    if(sample.pad_known&&!sample.pad.connected)next.previous=0;
    value.known=true;value.owner=sample.owner;value.lifetime=sample.lifetime;value.ordinal=sample.ordinal;
    value.batch_index=batch_index;value.held=sample.held;value.pad_known=sample.pad_known;value.pad=sample.pad;value.pressed=~next.previous&sample.held;
    value.released=~sample.held&next.previous;next.previous=sample.held;
    if(!value.batch_index){next.secondary_pressed=~state.secondary_previous&sample.secondary_held;next.secondary_previous=sample.secondary_held;}
    value.secondary_pressed=next.secondary_pressed;value.secondary_held=sample.secondary_held;
    state=next;out=value;
}
}
// Entire13A64..13AB4; no pad polling or platform callback is inferred.
inline bool native_primary_input(const NativeActorCameraBindProfile& profile,const NativePrimaryInputSample& sample,
    const OwnedProcessFrameBudget& process,NativePrimaryInputState& state,NativePrimaryInputSnapshot& out,std::string& error){
    const auto& budget=process.snapshot();
    if(!profile.ready()||!state.initialized||!budget.initialized||!budget.step_open||!budget.loop_open||
       !budget.batch_index_known||sample.owner!=state.owner||sample.owner!=budget.process_id||
       sample.lifetime!=state.lifetime||!sample.primary_known||(!budget.batch_index_7ba6c&&!sample.secondary_known)||
       (!state.visited&&sample.ordinal!=0)||(state.visited&&(state.last_ordinal==UINT64_MAX||sample.ordinal!=state.last_ordinal+1))){
        error="Primary13A64 requires next owned input sample/admitted process/counter";return false;
    }
    if(sample.pad_known&&sample.pad.held!=sample.held){error="Primary input held differs from SAME pad poll sample";return false;}
    primary_input_detail::apply_words(sample,budget.batch_index_7ba6c,state,out);
    state.visited=true;state.last_ordinal=sample.ordinal;error.clear();return true;
}

inline bool native_primary_input_field(void* user,std::uint16_t selector,std::int32_t& out){
    if(!user){return false;}
    const auto& input=*static_cast<const NativePrimaryInputSnapshot*>(user);if(!input.known){return false;}
    std::uint32_t value=0;
    if(selector==0x3f){value=input.held;}else if(selector==0x40){value=input.released;}
    else if(selector==0x41){value=input.pressed;}
    // r607 item 112: 0x3D07C / 0x3D090 read the second pad words 0x78E28 (held, the poll sample) and 0x78DE0 (pressed edge of 13A64).
    else if(selector==0x48){value=input.secondary_held;}else if(selector==0x49){value=input.secondary_pressed;}
    else if(selector>=0x42&&selector<=0x47){
        // Read table 0x76750 selectors 66..71 (pad words of 0x131CC): axis Q12 mapping 0x3CEC4/0x3CF5C, magnitude 0x3CFF4, angle 0x3D044,
        // stick direction in world 0x3D058, pad kind 0x3CEB0.
        if(!input.pad_known){return false;}
        const auto& pad=input.pad;
        const auto axis=[](std::int32_t v)->std::int32_t{
            if(v>0){if(v<2817)return 0;if(v>=8101)return 4096;v-=2048;return (v>>1)+(v>>3);}
            if(v>=-2816)return 0;
            if(v<-8100)return -4096;
            v+=2048;return (v>>1)+(v>>3);
        };
        std::int32_t result=0;
        if(selector==0x42)result=axis(pad.axis_x);
        else if(selector==0x43)result=axis(pad.axis_y);
        else if(selector==0x44){const auto m=pad.magnitude;result=m<45u?0:m<126u?std::int32_t((m-32u)*40u):4096;}
        else if(selector==0x45)result=std::int32_t(std::uint32_t(std::int32_t(std::int16_t(pad.angle)))<<12);
        else if(selector==0x46)result=std::int32_t(((std::uint32_t(std::int32_t(std::int16_t(pad.camera_yaw)))+std::uint32_t(std::int32_t(std::int16_t(pad.angle))))&0xFFFu)<<12);
        else result=std::int32_t(pad.kind<<12);
        out=result;return true;
    }else{return false;}
    std::memcpy(&out,&value,4);return true;
}
}
