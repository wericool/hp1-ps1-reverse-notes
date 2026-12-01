#pragma once
#include "actor_instances.h"
#include "native_math.h"
#include <array>
#include <string>

namespace hp1native {
struct SourceCameraTables {
    std::array<std::int16_t,4096> eye_sine{}; // original6C940, 240D4
    std::array<std::array<std::int16_t,2>,4096> sdk_sine_cosine{}; //7110C
    bool ready=false;
};
struct SourceCameraView {
    ActorInstancePose source_pose; // raw focus and long Euler fields unchanged
    std::array<std::int16_t,3> euler{}; // original s16(angle>>12)
    std::array<std::int32_t,3> eye_source{};
    std::array<std::int16_t,9> rotation_q12{}; // original78E40 row-major
    std::array<std::int32_t,3> translation_source{};
    Vec3 eye,right,up,forward;
    Mat4 view{}; // normal native column-major HLSL view, no projection/device
};

// The eye cache and SDK rotation use different original tables/rounding.
// EURO1 is read as data only; no original CPU/SDK/device is executed here.
bool load_source_camera_tables(const std::filesystem::path&,SourceCameraTables&,std::string& error);

// Original240D4 orbit eye +13C90/5DD04 view, optional roll5DF44/5E1D4.
// Input position is camera focus, not the eye; angles are raw long Q12 values.
// Native view rowX=originalX, rowY=-originalY, rowZ=originalZ to preserve screen
// orientation with D3D's Y-up clip / top-down viewport. Use view directly:
// reconstructing look_at_lh from forward/up reverses the original right axis.
// Positions/matrix translation use source units/1024; no FOV/pixel aspect or
// waypoint interpolation is guessed. Failure leaves output unchanged.
bool prepare_source_camera_view(const SourceCameraTables&,const ActorInstancePose&,
                                SourceCameraView&,std::string& error);
// Original13C90 alone consumes the already-written78994 eye cache. It does
// not run240D4 or derive a new eye from this frame's camera focus.
bool prepare_source_camera_view_from_eye(const SourceCameraTables&,const ActorInstancePose&,
    const std::array<std::int32_t,3>& eye,SourceCameraView&,std::string& error);
} // namespace hp1native
