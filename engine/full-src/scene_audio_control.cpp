#include "scene_audio_control.h"
namespace hp1native {
struct SceneAudioControlAccess {static bool ready(const SceneAudioControlProfile& p){return p.ready_;}};
namespace {
bool fail(std::string& e,const char* s){e=s;return false;}
std::uint32_t signed_half(std::uint32_t v){v&=0xFFFFu;return (v&0x8000u)?(v|0xFFFF0000u):v;}
}
bool prepare_scene_audio_control(const std::filesystem::path& gam,SceneAudioControlProfile& out,std::string& error){
    WordArenaProfile source;if(!prepare_word_arena(gam,source,error)){return false;}
    SceneAudioControlProfile next;next.ready_=true;out=next;return true;
}
bool derive_scene_audio_control(const SceneAudioControlProfile& p,const SceneAudioManagerPreimage& before,
    std::uint32_t a0,std::uint32_t a1,SceneAudioControlEffect& out,std::string& error){
    error.clear();if(!SceneAudioControlAccess::ready(p)||!before.slot_known){return fail(error,"Scene audio current source manager slot unavailable");}
    SceneAudioControlEffect next;next.argument_a0=signed_half(a0);next.argument_a1=signed_half(a1);
    //4A468's NULL path does not read a descriptor. A1 is never used by4A468.
    if(!before.manager_coordinate){out=next;return true;}
    const auto segment=before.manager_coordinate&0xE0000000u,physical=before.manager_coordinate&0x1FFFFFFFu;
    if((before.manager_coordinate&3)||(segment!=0&&segment!=0x80000000u&&segment!=0xA0000000u)||
        std::uint64_t(physical)+0x84>0x200000u){return fail(error,"Scene audio manager record RAM extent: modern refusal");}
    if(!before.field80_known){return fail(error,"Scene audio current manager+80 unknown");}
    //Equality branches before LW+7C, so its preimage need not be known.
    if(before.field80==next.argument_a0){out=next;return true;}
    if(!before.field7c_known){return fail(error,"Scene audio current manager+7C unknown");}
    next.writes_field80=next.writes_field7c=true;
    next.address80=before.manager_coordinate+0x80;next.address7c=before.manager_coordinate+0x7C;
    next.field80=next.argument_a0;next.field7c=before.field7c|1u;
    out=next;return true;
}
}
