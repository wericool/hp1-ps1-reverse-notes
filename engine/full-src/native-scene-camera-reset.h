#pragma once
#include "native-process-projection.h"
#include "native-scene-entry-order.h"

namespace hp1native {
struct NativeSceneCameraResetStore {
    std::uint32_t pc=0,address=0,value=0;unsigned width=4;
};
struct NativeSceneCameraResetPlan {
    NativeProcessProjection projection;
    std::uint16_t yaw=0;
    std::uint32_t eye_y=0;
    std::array<std::uint32_t,3> rotation{};
    std::array<NativeSceneCameraResetStore,6> writes{};
    std::uint32_t return_value=0;
};
struct NativeSceneCameraResetReceipt {
    bool returned=false;
    std::uint64_t process=0,scene=0,sequence=0;
    std::uint32_t source_return=0;
    NativeSceneCameraResetPlan result;
};
// Entire2408C, including the real13AB8(160) projection calculation.
// Source map argument is overwritten before the child call and never read.
// Only these six RAM stores and GTE H change; other listener/view fields stay
// with their current owners. In particular yaw is a HALFWORD store.
inline bool plan_native_scene_camera_reset(const NativeSceneEntryOrderProfile& source,
    const NativeProcessProjection& before,NativeSceneCameraResetPlan& out,std::string& error){
    if(!source.ready()||!before.known){error="Scene camera reset requires original source and known process projection";return false;}
    NativeSceneCameraResetPlan next;next.projection=before;
    if(!set_native_projection_scale(next.projection,160)){error="Scene camera projection owner unavailable";return false;}
    next.yaw=0;next.eye_y=0x1000;next.rotation={0,0x1000,0};next.return_value=0x1000;
    next.writes={{{0x13ad0,0x78e8c,next.projection.focal_word,4},
        {0x240a8,0x7898e,next.yaw,2},{0x240b0,0x7b52c,next.rotation[0],4},
        {0x240b8,0x78998,next.eye_y,4},{0x240c0,0x7b530,next.rotation[1],4},
        {0x240c8,0x7b534,next.rotation[2],4}}};
    out=next;error.clear();return true;
}
}
