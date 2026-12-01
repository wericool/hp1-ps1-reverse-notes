#pragma once
#include "native-scene-reuse.h"
#include "native-loading-process.h"
#include "native-scene-entry-order.h"
#include "native-scene-entry-caller.h"
#include <memory>

namespace hp1native {
struct NativeMode3LoadingPrelude {
    bool known=false;
    std::array<std::uint32_t,4> target{};
    ModeProgressionInput input;
    ModeProgressionResult progression;
    std::uint16_t raw_77848=0,raw_7784a=0;
    bool requested_mode_known=false;std::uint32_t requested_mode=0;
};
struct NativeLoadingCallerSnapshot {
    bool title_policy_known=false;std::uint32_t title_policy_7944c=0;
    std::uint32_t title_scene_owner=0;
    bool prefix_prepared=false,prefix_returned=false,completed=false;
    bool retained_world=false;
    std::uint64_t retained_owner=0,request_sequence=0,prelude_sequence=0;
    std::uint64_t serial=0,device=0,archive_before=0,backdrop_before=0,backdrop_after=0;
    std::uint32_t last_pc=0,word_77618=0;
    NativeMode3LoadingPrelude prelude;
    std::shared_ptr<const NativeSceneCallerStep> control;
    bool control_prefix_connected=false;
    bool control_loader_connected=false,postloader_heap_return_ready=false;
    std::uint32_t loaded_map=0,postloader_heap_return=0;
    std::uint64_t postloader_heap_sequence=0;
    bool control_heap_connected=false;
    std::uint32_t saved_scene_heap_7760c=0;
    std::uint64_t screen_effects_process=0,bootstrap_return_sequence=0,setup_return_sequence=0;
    bool control_camera_connected=false;
    std::uint64_t camera_return_sequence=0;
    bool control_tail_connected=false;
};
static_assert(std::is_nothrow_copy_assignable_v<NativeLoadingCallerSnapshot>);
// Supported fresh mode3 branch of264F4. Reuse complete16D58/26084.
// Mode4/demo and mode5 heap-reuse branches remain distinct.
inline bool plan_native_mode3_loading_prelude(const NativeSceneEntryOrderProfile& source,
    const ModeProgressionProfile& progression,const NativeSceneReuseProfile& reuse,
    const SelectedProgressImage& save,const ModeProgressionState& cursors,
    bool mode_known,std::uint32_t mode,NativeMode3LoadingPrelude& out,std::string& error){
    if(!source.ready()||!reuse.ready()||!mode_known||mode==5||!save.generation){error="Fresh mode3 loading caller source/mode unavailable";return false;}
    for(unsigned i=1;i<=5;++i)if(!save.primary_known[i]){error="Loading caller actual target byte unknown";return false;}
    NativeMode3LoadingPrelude next;
    next.requested_mode_known=true;next.requested_mode=mode;
    next.target={save.primary[1],save.primary[2],std::uint32_t(save.primary[4])|(std::uint32_t(save.primary[5])<<8),save.primary[3]};
    next.raw_77848=std::uint16_t(std::uint32_t(save.primary[2])-1u);next.raw_7784a=std::uint16_t(next.target[2]);
    next.input.mode_known=next.input.current_table_matches_shipped_observed=true;next.input.current_mode=3;
    next.input.state=cursors;next.input.episode_first_known=next.input.episode_second_known=next.input.level_known=true;
    next.input.episode_first=next.input.episode_second=save.primary[2];next.input.saved_level=std::uint16_t(next.target[2]);
    if(!execute_mode_progression(progression,next.input,next.progression,error))return false;
    next.known=true;out=next;error.clear();return true;
}
// Adopt the already executed16D58 result. The first26084 is a genuine native
// probe; the controller then STOPS awaiting the real26120 loading picture.
inline bool prepare_native_mode3_caller_control(const NativeSceneEntryOrderProfile& source,
    const NativeSceneReuseProfile& reuse,const NativeMode3LoadingPrelude& prelude,
    std::uint64_t invocation,NativeSceneCallerStep& out,std::string& error){
    if(!prelude.known||!prelude.progression.returned||!prelude.input.mode_known||prelude.input.current_mode!=3||
       !prelude.requested_mode_known||!invocation){error="Caller control requires actual mode3 progression/request/invocation";return false;}
    NativeSceneCallerInputs in;in.mode=3;in.requested_mode=prelude.requested_mode;in.target=prelude.target;in.target_known.set();
    NativeSceneCallerCursor begin;begin.invocation=invocation;NativeSceneCallerStep initial,progressed,selected;
    if(!advance_native_scene_entry_caller(source,begin,in,{},initial,error))return false;
    if(!initial.call||initial.call->operation!=NativeSceneCallerOperation::Progression||initial.writes.size()!=2||
       initial.writes[0].address!=0x7784a||initial.writes[0].value!=prelude.raw_7784a||
       initial.writes[1].address!=0x77848||initial.writes[1].value!=prelude.raw_77848){error="Actual16D58 prelude halfword receipt differs from caller";return false;}
    const auto returned=[&](const NativeSceneCallerCall& call,std::optional<std::uint32_t> value){
        return NativeSceneCallerReturn{call.operation,call.serial,call.pc,value,call.invocation};};
    if(!advance_native_scene_entry_caller(source,initial.cursor,in,returned(*initial.call,prelude.progression.return_value),progressed,error))return false;
    if(!progressed.call||progressed.call->operation!=NativeSceneCallerOperation::ProbeReuse||progressed.call->pc!=0x265ec){error="Fresh mode3 caller did not select first26084";return false;}
    NativeSceneReuseState before,after;NativeSceneReuseReceipt probe;before.mode_known=true;before.mode=prelude.input.current_mode;
    if(!probe_native_scene_reuse(reuse,before,after,probe,error))return false;
    if(!advance_native_scene_entry_caller(source,progressed.cursor,in,returned(*progressed.call,probe.reuses_scene?1u:0u),selected,error))return false;
    if(!selected.call||selected.call->operation!=NativeSceneCallerOperation::LoadingPicture||selected.call->pc!=0x265fc||!selected.writes.empty()){
        error="Mode3 caller did not suspend before actual26120";return false;}
    out=std::move(selected);error.clear();return true;
}
// Only the private renderer can authenticate picture completion before using
// this helper. It stages26608/26610 and the actual second26084. It never
// acknowledges17754 or pretends that the remaining entry tail has run.
inline bool resume_native_mode3_caller_picture(const NativeSceneEntryOrderProfile& source,
    const NativeSceneReuseProfile& reuse,const NativeMode3LoadingPrelude& prelude,
    const NativeSceneCallerStep& pending,NativeSceneCallerStep& out,std::string& error){
    if(!prelude.known||!prelude.input.mode_known||prelude.input.current_mode!=3||!pending.call||
       pending.call->operation!=NativeSceneCallerOperation::LoadingPicture||pending.call->pc!=0x265fc||!pending.cursor.awaiting_return){
        error="Caller picture completion lacks the pending source26120";return false;}
    NativeSceneCallerInputs in;in.target=prelude.target;in.target_known.set();
    const auto returned=[](const NativeSceneCallerCall& call,std::optional<std::uint32_t> value){
        return NativeSceneCallerReturn{call.operation,call.serial,call.pc,value,call.invocation};};
    NativeSceneCallerStep cleared,selected;
    if(!advance_native_scene_entry_caller(source,pending.cursor,in,returned(*pending.call,{}),cleared,error))return false;
    if(!cleared.call||cleared.call->operation!=NativeSceneCallerOperation::ProbeReuse||cleared.call->pc!=0x26614||
       cleared.writes.size()!=2||cleared.writes[0].pc!=0x26608||cleared.writes[0].address!=0x79190||cleared.writes[0].value||
       cleared.writes[1].pc!=0x26610||cleared.writes[1].address!=0x77618||cleared.writes[1].value){
        error="Caller picture-return clears/probe differ from source";return false;}
    NativeSceneReuseState before,after;NativeSceneReuseReceipt probe;before.mode_known=true;before.mode=prelude.input.current_mode;
    if(!probe_native_scene_reuse(reuse,before,after,probe,error))return false;
    if(!advance_native_scene_entry_caller(source,cleared.cursor,in,returned(*cleared.call,probe.reuses_scene?1u:0u),selected,error))return false;
    if(!selected.call||selected.call->operation!=NativeSceneCallerOperation::LoadScene||selected.call->pc!=0x26648||selected.call->arguments!=prelude.target||!selected.writes.empty()){
        error="Mode3 caller did not suspend before actual17754";return false;}
    selected.writes=std::move(cleared.writes);out=std::move(selected);error.clear();return true;
}
// Adopt the actual17754 return and suspend at10804. Its heap return is kept
// separately until the process screen-effects owner can accept2667C; this
// does not acknowledge bootstrap or publish the later7760C/cooldown stores.
inline bool resume_native_mode3_caller_loader(const NativeSceneEntryOrderProfile& source,
    const NativeMode3LoadingPrelude& prelude,const NativeSceneCallerStep& pending,
    std::uint32_t loaded_map,NativeSceneCallerStep& out,std::string& error){
    if(!prelude.known||!pending.call||pending.call->operation!=NativeSceneCallerOperation::LoadScene||
       pending.call->pc!=0x26648||pending.call->arguments!=prelude.target||!pending.cursor.awaiting_return){
        error="Caller loader return lacks the actual pending17754 target";return false;}
    const auto& call=*pending.call;NativeSceneCallerInputs in;NativeSceneCallerStep next;
    const NativeSceneCallerReturn returned{call.operation,call.serial,call.pc,loaded_map,call.invocation};
    if(!advance_native_scene_entry_caller(source,pending.cursor,in,returned,next,error))return false;
    if(!next.call||next.call->operation!=NativeSceneCallerOperation::CaptureHeap||next.call->pc!=0x26660||
       next.writes.size()!=2||next.writes[0].pc!=0x26654||next.writes[0].address!=0x78ae0||next.writes[0].value!=loaded_map||
       next.writes[1].pc!=0x2665c||next.writes[1].address!=0x78adc||next.writes[1].value){
        error="Caller loader-return stores/10804 differ from source";return false;}
    out=std::move(next);error.clear();return true;
}
// Consume only the getter result authenticated by the private heap owner.
// The caller commits the real screen-effects reset alongside these stores.
inline bool resume_native_mode3_caller_heap(const NativeSceneEntryOrderProfile& source,
    const NativeSceneCallerStep& pending,std::uint32_t map,std::uint32_t heap_return,
    NativeSceneCallerStep& out,std::string& error){
    if(!pending.call||pending.call->operation!=NativeSceneCallerOperation::CaptureHeap||pending.call->pc!=0x26660){
        error="Caller heap completion lacks pending10804";return false;}
    const auto& call=*pending.call;NativeSceneCallerInputs in;in.map=map;NativeSceneCallerStep next;
    if(!advance_native_scene_entry_caller(source,pending.cursor,in,
       NativeSceneCallerReturn{call.operation,call.serial,call.pc,heap_return,call.invocation},next,error))return false;
    if(next.writes.size()<2||next.writes[0].pc!=0x26674||next.writes[0].address!=0x7760c||next.writes[0].value!=heap_return||
       next.writes[1].pc!=0x2667c||next.writes[1].address!=0x7d2d8||next.writes[1].width!=1||next.writes[1].value||
       !next.call||(map?(next.call->operation!=NativeSceneCallerOperation::Bootstrap||next.call->arguments[0]!=map):
                      next.call->operation!=NativeSceneCallerOperation::ResetInput)){
        error="Caller heap-return stores/next child differ from source";return false;}
    out=std::move(next);error.clear();return true;
}
// Adopt genuine committed child returns authenticated by the private context.
// No child executes here. Flags requiring initial speech remain suspended;
// without a real16F34 return this helper cannot declare completion.
inline bool resume_native_mode3_caller_tail(const NativeSceneEntryOrderProfile& source,
    const NativeSceneCallerStep& pending,const NativeSceneEntryOrderReceipt& actual,
    std::optional<std::uint32_t> flags,NativeSceneCallerStep& out,std::string& error){
    if(!actual.tail_prepared||actual.allocations_after_tail||actual.original_caller_complete||!actual.process||!actual.scene||
       !actual.save_returned||!actual.input_returned||!actual.hud_returned||!actual.light_returned||!actual.fade_returned||!actual.control_reset||
       !(actual.save_sequence<actual.input_sequence&&actual.input_sequence<actual.hud_sequence&&actual.hud_sequence<actual.light_sequence&&actual.light_sequence<actual.fade_sequence)||
       !flags||(*flags&8u)){
        error="Caller tail requires actual ordered child returns,modal clears and known no-speech flags";return false;}
    try{
        NativeSceneCallerStep next=pending;std::vector<NativeSceneCallerStore> stores;
        const std::array<NativeSceneCallerOperation,5> operations{{NativeSceneCallerOperation::ResetSave,NativeSceneCallerOperation::ResetInput,
            NativeSceneCallerOperation::BootHud,NativeSceneCallerOperation::BootLights,NativeSceneCallerOperation::FadeIn}};
        const std::array<std::uint32_t,5> pcs{{0x266b8,0x266d8,0x266e0,0x266e8,0x266f0}};
        for(unsigned i=0;i<operations.size();++i){
            if(!next.call||next.call->operation!=operations[i]||next.call->pc!=pcs[i]||
               (i==4&&(next.call->argument_count!=1||next.call->arguments[0]!=2))){
                error="Caller tail return does not match its suspended source child";return false;}
            const auto call=*next.call;NativeSceneCallerInputs in;in.flags=flags;NativeSceneCallerStep advanced;
            const std::optional<std::uint32_t> value=i==4?std::optional<std::uint32_t>(0):std::nullopt;
            if(!advance_native_scene_entry_caller(source,next.cursor,in,
               NativeSceneCallerReturn{call.operation,call.serial,call.pc,value,call.invocation},advanced,error))return false;
            stores.insert(stores.end(),advanced.writes.begin(),advanced.writes.end());next=std::move(advanced);
        }
        const std::array<std::uint32_t,4> store_pcs{{0x266c4,0x266cc,0x266d4,0x26720}},addresses{{0x77610,0x789b0,0x789ac,0x79190}};
        if(!next.cursor.completed||next.cursor.awaiting_return||next.call||stores.size()!=4){error="Caller tail did not complete its four actual stores";return false;}
        for(unsigned i=0;i<4;++i)if(stores[i].pc!=store_pcs[i]||stores[i].address!=addresses[i]||stores[i].value||stores[i].width!=4){error="Caller tail store provenance differs from source";return false;}
        next.writes=std::move(stores);out=std::move(next);error.clear();return true;
    }catch(const std::exception& ex){error=ex.what();return false;}
}
// Pure source-store planner. Only the private live caller can publish it.
inline bool plan_native_loading_caller_clear(const NativeSceneEntryOrderProfile& source,
    const NativeLoadingProcessSnapshot& before,std::uint32_t pc,NativeLoadingProcessSnapshot& out,std::string& error){
    if(!source.ready()||!before.initialized||!before.gate_known||!before.toggle_known||!before.IRQ_history_completed||
       before.pending_IRQ_opportunities||before.unresolved_IRQ_opportunities||before.revision==UINT64_MAX||(pc!=0x26608&&pc!=0x26720)){
        error="Loading caller store requires complete callback history and qualified source PC";return false;
    }
    auto next=before;next.gate_79190=0;next.gate_writer=pc;++next.revision;out=next;error.clear();return true;
}
}
