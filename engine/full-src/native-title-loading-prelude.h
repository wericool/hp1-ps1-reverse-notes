#pragma once
#include "native-loading-caller.h"
#include "selected_save_startup.h"
namespace hp1native {
struct NativeTitleLoadingPrelude {
    // Historical shared DTO name; its input.current_mode is really2 here.
    NativeMode3LoadingPrelude scene;
    bool picture_policy_known=false;std::uint32_t picture_policy_7944c=0;
};
inline bool plan_native_title_loading_prelude(const NativeSceneEntryOrderProfile& source,const ModeProgressionProfile& progression,
    const SelectedProgressImage& save,const ModeProgressionState& cursors,const SelectedSaveStartupResult& startup,
    bool requested_known,std::uint32_t requested,bool policy_known,std::uint32_t policy,
    NativeTitleLoadingPrelude& out,std::string& error){
    if(!source.ready()||!save.generation||!startup.returned||!startup.sequence||!requested_known||requested!=0||!policy_known){
        error="Title loading needs actual3407C/26484 and retained7944C preimage";return false;
    }
    for(unsigned i=1;i<=5;++i)if(!save.primary_known[i]){error="Title loading source tuple is unknown";return false;}
    NativeTitleLoadingPrelude next;auto& scene=next.scene;
    scene.target={save.primary[1],save.primary[2],unsigned(save.primary[4])|(unsigned(save.primary[5])<<8),save.primary[3]};
    //264F4 writes these halfwords only in mode3.25F04 changed the save
    //tuple but did not change3407C's actual0/1 halfword stores.
    scene.raw_77848=startup.raw_77848;scene.raw_7784a=startup.raw_7784a;
    scene.requested_mode_known=true;scene.requested_mode=requested;
    scene.input.mode_known=true;scene.input.current_mode=2;scene.input.state=cursors;
    if(!execute_mode_progression(progression,scene.input,scene.progression,error))return false;
    scene.known=true;next.picture_policy_known=true;next.picture_policy_7944c=policy;
    out=std::move(next);error.clear();return true;
}
// Actual no-picture/fresh branch. The source controller supports other
// branches; their picture or reuse child must execute before live admission.
inline bool prepare_native_title_loading_control(const NativeSceneEntryOrderProfile& source,const NativeSceneReuseProfile& reuse,
    const NativeTitleLoadingPrelude& prelude,const NativeSceneReuseState& loaded,std::uint64_t invocation,
    NativeSceneCallerStep& out,std::string& error){
    const auto& scene=prelude.scene;
    if(!scene.known||!scene.input.mode_known||scene.input.current_mode!=2||!scene.progression.returned||
       !scene.requested_mode_known||scene.requested_mode!=0||!prelude.picture_policy_known||!invocation){
        error="Title caller requires actual mode2 progression/policy/request";return false;
    }
    if(prelude.picture_policy_7944c){error="Title loading picture branch needs its actual26120 child";return false;}
    NativeSceneCallerInputs in;in.mode=2;in.requested_mode=scene.requested_mode;in.picture_policy=prelude.picture_policy_7944c;
    in.target=scene.target;in.target_known.set();NativeSceneCallerCursor begin;begin.invocation=invocation;
    NativeSceneCallerStep initial,progressed,selected;
    if(!advance_native_scene_entry_caller(source,begin,in,{},initial,error))return false;
    if(!initial.call||initial.call->pc!=0x26534||!initial.writes.empty()){error="Mode2 progression must not invent mode3 halfword stores";return false;}
    const auto returned=[](const NativeSceneCallerCall& call,std::optional<std::uint32_t> value){return NativeSceneCallerReturn{call.operation,call.serial,call.pc,value,call.invocation};};
    if(!advance_native_scene_entry_caller(source,initial.cursor,in,returned(*initial.call,scene.progression.return_value),progressed,error))return false;
    if(!progressed.call||progressed.call->operation!=NativeSceneCallerOperation::ProbeReuse||progressed.call->pc!=0x26614||
       progressed.writes.size()!=2||progressed.writes[0].pc!=0x26608||progressed.writes[0].address!=0x79190||progressed.writes[0].value||
       progressed.writes[1].pc!=0x26610||progressed.writes[1].address!=0x77618||progressed.writes[1].value){error="Title no-picture clear/probe differs from source";return false;}
    if(!loaded.mode_known||loaded.mode!=2){error="Title reuse probe needs actual mode2 loaded keys";return false;}
    NativeSceneReuseState after;NativeSceneReuseReceipt probe;
    if(!probe_native_scene_reuse(reuse,loaded,after,probe,error))return false;
    if(probe.reuses_scene){error="Title retained-scene branch needs its actual fade child";return false;}
    if(!advance_native_scene_entry_caller(source,progressed.cursor,in,returned(*progressed.call,0),selected,error))return false;
    if(!selected.call||selected.call->operation!=NativeSceneCallerOperation::LoadScene||selected.call->pc!=0x26648||
       selected.call->arguments!=scene.target||!selected.writes.empty()){error="Title caller did not select actual17754";return false;}
    selected.writes=std::move(progressed.writes);out=std::move(selected);error.clear();return true;
}
}
