#pragma once
#include "cutscene_camera.h"
#include <array>

namespace hp1native {
// The finite script44 path56..60, parameter10000. Its waypoint flags do not
// enable D60's smoothing/jitter branches. This is the original last focus
// adjustment E60..E98, after the six E28..E5C writes (including global26).
struct CastleIntroFocusProfile {
    bool ready=false;
    std::array<std::int16_t,4096> sine{}; // original6C940
};
bool prepare_castle_intro_focus(const std::filesystem::path& original_executable,
    const CastleHubLevelRecords&,CastleIntroFocusProfile&,std::string& error);

// Base action positions already include global26, exactly once. Output keeps
// the supplied camera's padding fields and replaces only XYZ/three long angles.
// Fractional negative pitch uses negation BEFORE ASR12, as getters96..98 do;
// this differs from240D4's later s16(angle>>12) eye quantization.
bool finalize_castle_intro_focus(const CastleIntroFocusProfile&,
    const IntroCameraPoseAction& base_action,const ActorInstancePose& previous_camera,
    ActorInstancePose& final_camera,std::string& error);
} //namespace hp1native
