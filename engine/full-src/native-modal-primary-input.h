#pragma once
#include "native-mode-pad-edges.h"
namespace hp1native {
class NativeModalPrimaryInputProfile {
    bool ready_=false;
    friend bool prepare_native_modal_primary_input(const std::filesystem::path&,NativeModalPrimaryInputProfile&,std::string&);
public:bool ready()const noexcept{return ready_;}
};
inline bool prepare_native_modal_primary_input(const std::filesystem::path& gam,NativeModalPrimaryInputProfile& out,std::string& error){
    constexpr std::array<std::array<std::uint64_t,3>,4> spans{{{{0x13a64,84,13906471377615521144ull}},{{0x27724,16,2526392005152337299ull}},{{0x27638,20,9911374214616194057ull}},{{0x275ac,40,17346773485033454257ull}}}};
    std::ifstream f(gam,std::ios::binary);
    for(const auto& s:spans){f.seekg(std::streamoff(s[0]-0xf800));std::uint64_t hash=14695981039346656037ull;
        for(unsigned n=0;n<s[1];++n){const auto c=f.get();if(c<0){error="Modal primary source truncated";return false;}hash=(hash^std::uint8_t(c))*1099511628211ull;}
        if(hash!=s[2]){error="Modal primary source differs";return false;}}
    NativeModalPrimaryInputProfile next;next.ready_=true;out=next;error.clear();return true;
}
struct NativeModalPrimaryInputReceipt {
    bool returned=false;
    std::uint64_t scene=0,ordinal=0,total_calls=0;
    std::uint32_t source_call=0x27724,source_return=0x2772c,control=0,batch_index=0;
    NativePrimaryInputState before,after;
    NativePrimaryInputSnapshot snapshot;
    struct Store {std::uint32_t pc=0,address=0,value=0;};
    std::array<Store,5> writes{};unsigned write_count=0;
};
struct NativePauseResumeInputPlan {
    NativePrimaryInputState input;
    NativePrimaryInputSnapshot snapshot;
    NativePadWords pad;
    std::array<NativeModalPrimaryInputReceipt::Store,3> writes{};
};
inline bool plan_native_pause_resume_input(const NativeModalPrimaryInputProfile& profile,std::uint32_t priorHeld,
    const NativePrimaryInputState& input,const NativePrimaryInputSnapshot& snapshot,const NativePadWords& pad,
    NativePauseResumeInputPlan& out,std::string& error){
    if(!profile.ready()||!input.initialized||!snapshot.known||snapshot.owner!=input.owner||snapshot.lifetime!=input.lifetime){error="Pause resume requires same actual input owner";return false;}
    NativePauseResumeInputPlan next;next.input=input;next.snapshot=snapshot;next.pad=pad;
    next.input.previous=0;next.pad.held=priorHeld;next.snapshot.pressed=0;next.snapshot.held=priorHeld;next.snapshot.pad_known=true;next.snapshot.pad=next.pad;
    next.writes={{{0x275b8,0x78e08,0},{0x275c0,0x78e14,0},{0x275c8,0x78e10,priorHeld}}};out=next;error.clear();return true;
}
inline bool plan_native_modal_primary_input(const NativeModalPrimaryInputProfile& profile,const NativeModePadEdgesReceipt& mode,
    std::uint32_t control,const OwnedProcessFrameBudget& process,const NativePrimaryInputState& input,
    const NativePadWords& pad,bool secondary_known,std::uint32_t secondary_held,NativeModalPrimaryInputReceipt& out,std::string& error){
    const auto& budget=process.snapshot();
    if(!profile.ready()||!mode.returned||!mode.scene||!mode.ordinal||(control!=1&&control!=2)||
       !budget.initialized||budget.step_open||budget.loop_open||!budget.batch_index_known||!input.initialized||
       input.owner!=budget.process_id||!input.lifetime||(!budget.batch_index_7ba6c&&!secondary_known)||
       pad.held!=mode.after.held||pad.axis_x!=mode.after.axis_x||pad.axis_y!=mode.after.axis_y){
        error="Modal27724 requires actual control,closed process,retained batch and finalized pad";return false;}
    NativeModalPrimaryInputReceipt next;next.scene=mode.scene;next.ordinal=mode.ordinal;next.control=control;
    next.batch_index=budget.batch_index_7ba6c;next.before=next.after=input;
    NativePrimaryInputSample sample{true,secondary_known,input.owner,input.lifetime,input.last_ordinal,pad.held,secondary_held};sample.pad_known=true;sample.pad=pad;
    primary_input_detail::apply_words(sample,next.batch_index,next.after,next.snapshot);
    // Actor visitation metadata is deliberately unchanged:source input calls
    // may execute while no actor quantum/step/loop is admitted.
    next.writes[0]={0x13a7c,0x78e08,next.snapshot.pressed};next.writes[1]={0x13a88,0x78e04,next.snapshot.released};next.writes[2]={0x13a8c,0x78e14,next.after.previous};next.write_count=3;
    if(!next.batch_index){next.writes[3]={0x13aa8,0x78de0,next.after.secondary_pressed};next.writes[4]={0x13aac,0x78e24,next.after.secondary_previous};next.write_count=5;}
    next.returned=true;out=next;error.clear();return true;
}
}
