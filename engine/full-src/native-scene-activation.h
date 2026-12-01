#pragma once
#include "native-scene-transition.h"
#include "scene_loader_entry.h"
#include "native_audio_output.h"
#include "source_audio_spatial.h"
#include "native-scene-entry-order.h"
namespace hp1native {
struct NativeSceneActivationReceipt {
    bool activated=false,old_read_only=false,old_resources_destroyed=false;
    bool native_renderer_entry_policy=true,native_hud_entry_policy=true;
    bool original_coordinator_complete=false,native_silent_audio_replacement=false;
    bool native_pcm_audio_replacement=false; // tracked native voices actually destroyed, not original close/IRQ proof
    bool native_source_audio_replacement=false;
    float inherited_master_volume=0;
    bool source_save34224=false,source_pad12d74=false,source_actor_clock10110=false,source_listener2408c=false;
    bool actor_clock_reset_adopted=false;
    std::uint64_t actor_clock_reset_sequence=0;
    std::uint64_t sequence=0,process_owner=0;
    std::uint32_t frame_clock=0,frame_clock_before=0,control_77610=0;
    NativeAudioDeviceSnapshot old_device,new_device;
    SourceAudioListener listener_after;
    std::string filename;
};
// Full Europe fingerprint qualifies the exact scalar/reset/dispatch words.
inline bool plan_native_scene_entry_reset_effects(const std::filesystem::path& gam,std::uint64_t sequence,
    const SelectedProgressImage& before,const NativeSceneTransitionGlobals& globals,
    SelectedProgressImage& after,NativeSceneTransitionGlobals& entry,std::string& error){
    SceneLoaderEntryProfile source;if(!prepare_scene_loader_entry(gam,source,error))return false;
    if(!before.generation||globals.generation!=before.generation||!sequence||sequence<=before.last_sequence||sequence<=globals.last_sequence||!globals.known_78adc){error="Entry reset requires current source save/globals";return false;}
    NativeSceneEntryOrderProfile resetProfile;SelectedProgressImage raw;
    if(!prepare_native_scene_entry_order(gam,resetProfile,error)||!plan_native_scene_save_reset(resetProfile,before,sequence,raw,error))return false;
    auto shared=globals;
    //26658 mode clear and actual2A2C8(2) fade-in scalar effects. The native
    //renderer has no GTE-H; its prior unknown saved-H remains unknown.
    shared.mode_78adc=0;shared.callback_789cc=0x2a230;shared.callback_known=true;
    shared.fade[0]=0;shared.fade[1]=303;shared.fade[2]=32;
    for(unsigned i=0;i<3;++i)shared.fade_known[i]=1;
    shared.last_sequence=sequence;
    after=raw;entry=shared;error.clear();return true;
}
// Continue/ordinary admission still requires its original completed fade.
inline bool plan_native_scene_entry_tail_effects(const std::filesystem::path& gam,std::uint64_t sequence,
    const SelectedProgressImage& before,const NativeSceneTransitionGlobals& globals,
    SelectedProgressImage& after,NativeSceneTransitionGlobals& entry,std::string& error){
    SceneLoaderEntryProfile source;if(!prepare_scene_loader_entry(gam,source,error))return false;
    if(!before.generation||globals.generation!=before.generation||!sequence||sequence<=before.last_sequence||sequence<=globals.last_sequence||!globals.known_78adc||
       !globals.callback_known||!globals.fade_known[0]||!globals.fade[0]){error="Entry effects require current completed fade/source save";return false;}
    return plan_native_scene_entry_reset_effects(gam,sequence,before,globals,after,entry,error);
}
// Full Europe fingerprint qualifies the exact scalar/reset/dispatch words.
inline bool plan_native_scene_entry(const std::filesystem::path& gam,std::uint64_t sequence,
    const SelectedProgressImage& before,const NativeSceneTransitionGlobals& globals,
    SelectedProgressImage& after,NativeSceneTransitionGlobals& entry,std::string& error){
    SceneLoaderEntryProfile source;if(!prepare_scene_loader_entry(gam,source,error))return false;
    if(!before.generation||globals.generation!=before.generation||!sequence||sequence<=before.last_sequence||sequence<=globals.last_sequence||!globals.known_78adc||globals.mode_78adc!=7||
       !globals.callback_known||!globals.fade_known[0]||!globals.fade[0]){error="Native entry requires completed current mode7 source request";return false;}
    return plan_native_scene_entry_tail_effects(gam,sequence,before,globals,after,entry,error);
}
}
