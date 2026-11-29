#pragma once
#include "word_arena.h"
namespace hp1native {
class SceneAudioControlProfile {
    bool ready_=false;
    friend struct SceneAudioControlAccess;
    friend bool prepare_scene_audio_control(const std::filesystem::path&,SceneAudioControlProfile&,std::string&);
};
struct SceneAudioManagerPreimage {
    bool slot_known=false,field80_known=false,field7c_known=false;
    std::uint32_t manager_coordinate=0,field80=0,field7c=0;
};
struct SceneAudioControlEffect {
    bool writes_field80=false,writes_field7c=false;
    std::uint32_t field80=0,field7c=0,returned_value=0;
    std::uint32_t address80=0,address7c=0,argument_a0=0,argument_a1=0;
};
bool prepare_scene_audio_control(const std::filesystem::path&,SceneAudioControlProfile&,std::string&);
//Pure exact4C850 signed16 wrapper and4A468 scalar effect. Preimage describes
//current source78798 and descriptor fields; no manager constructor/current
//shared-memory ownership or source startup receipt is produced. Null and
//equal-field branches preserve untouched words even when7C is unknown.
//Output unchanged on named modern refusal. No backend/hardware operation.
bool derive_scene_audio_control(const SceneAudioControlProfile&,const SceneAudioManagerPreimage&,
    std::uint32_t argument_a0,std::uint32_t argument_a1,SceneAudioControlEffect&,std::string&);
}
