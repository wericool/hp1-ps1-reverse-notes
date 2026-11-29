#pragma once
#include "scene_door_load.h"
#include "native-graphics-colour.h"
namespace hp1native {
class NativeAudioStartupContext;
class SceneAudioControlProfile;
class SceneMarkerHelperProfile {
    NativeGraphicsColourProfile colour_;
    bool ready_=false;
    friend struct SceneMarkerHelperAccess;
    friend bool prepare_scene_marker_helper(const std::filesystem::path&,SceneMarkerHelperProfile&,std::string&);
};
struct SceneMarkerHelperSnapshot {
    bool known=false,pending=false,color_helper_completed=false;
    bool audio_helper_completed=false,resource_branch_known=false,returned=false;
    std::uint64_t audio_generation=0,audio_sequence=0;
    std::uint32_t audio_manager_coordinate=0,audio_return_value=0;
    std::uint32_t resource_coordinate=0,return_value=0,source_return_instruction=0;
    std::uint64_t generation=0,last_sequence=0,map_identity=0;
    std::uint32_t marker=0,next_source_address=0,callee_argument=0;
    std::uint32_t pending_caller_address=0,pending_delay_address=0,pending_return_address=0;
    std::array<std::array<std::uint32_t,2>,8> shared_words{};
    std::array<std::array<std::uint32_t,2>,8> color_bytes{};
    std::uint32_t color_pointer=0,audio_argument_a0=0,audio_argument_a1=0;
};
class OwnedSceneMarkerHelper {
    SceneMarkerHelperSnapshot state_;
    std::array<std::uint8_t,84> record_{};
    friend struct SceneMarkerHelperAccess;
public:
    const SceneMarkerHelperSnapshot& snapshot() const noexcept{return state_;}
};
struct SceneMarkerHelperCall {
    bool observed=false;
    std::uint32_t source_address=0;
    std::uint64_t generation=0,sequence=0;
};
bool prepare_scene_marker_helper(const std::filesystem::path&,SceneMarkerHelperProfile&,std::string&);
//Actual18A48 JAL42B78/delayA0=0, consuming an owned known marker/raw table
//from the bounded door loop. Eight shared-word effects through42C60, stop
//BEFORE111CC at42C68. Unknown incoming marker is refused, never zeroed.
//This is detached owned prefix state, not a current loader-memory/return
//receipt. It cannot skip111CC/4C850/46810 or admit42B60/fullboot/main.
bool execute_scene_marker_helper(const SceneMarkerHelperProfile&,const SceneMarkerHelperCall&,
    const OwnedSceneDoorLoad&,OwnedSceneMarkerHelper&,std::string&);
//Exact nonnull111CC/11178 color copy for the same private selected record,
//then42C70..42C90 audio argument preparation. Stops BEFORE4C850. The helper
//does not modify the selected record or marker; private backing is disjoint
//from source color globals in the admitted door-table RAM domain.
bool continue_scene_marker_color(const SceneMarkerHelperProfile&,const SceneMarkerHelperCall&,
    OwnedSceneMarkerHelper&,std::string&);
//Owned pending4C850 call, actual loaded audio owner and exact packed record args.
//Current door identity/record must match; real audio return advances42C94 only.
//No loader/Main acknowledgement. Audio writes cannot alias the source door table.
bool continue_scene_marker_audio(const SceneMarkerHelperProfile&,const SceneMarkerHelperCall&,
    const SceneAudioControlProfile&,NativeAudioStartupContext&,const OwnedSceneDoorLoad&,
    OwnedSceneMarkerHelper&,std::string&);
//Actual42C94..42CC4 using reloaded current owned marker+36. NULL completes the
//helper return to18A50; nonNULL stops BEFORE46810 with A0=marker (notresource).
//No texture/driver/resource completion or full loader return is implied.
// r607 item 116: the 46810 call made at 42CB0 returned to 42CB8; 42CB8..42CC0 (lw ra / jr ra) return to 18A50 with v0 = 46810's last
// v0 (its outer loop exit sltiu a3 < 2 with a3 = 2 -> 0). Requires the pending resource call; no other state changes.
bool complete_scene_marker_resource_return(const SceneMarkerHelperProfile&,const SceneMarkerHelperCall&,OwnedSceneMarkerHelper&,std::string&);
bool continue_scene_marker_resource_branch(const SceneMarkerHelperProfile&,const SceneMarkerHelperCall&,
    const OwnedSceneDoorLoad&,OwnedSceneMarkerHelper&,std::string&);

}
