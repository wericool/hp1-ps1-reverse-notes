#pragma once
#include "native-main-actor-clock.h"
#include "native-main-projection.h"
#include "native-presentation-clock.h"
#include "process_frame_budget.h"

namespace hp1native {
class NativeMainCommonTailProfile {
    NativeMainActorClockProfile clock_;
    NativeMainProjectionProfile projection_;
    ProcessFrameBudgetProfile process_;
    bool ready_=false;
    friend bool prepare_native_main_common_tail(const std::filesystem::path&,NativeMainCommonTailProfile&,std::string&);
    friend bool plan_native_main_common_tail(const NativeMainCommonTailProfile&,std::uint64_t,
        const NativePresentationClockSnapshot&,const SourceActorFrameClock&,const NativeProcessProjection&,
        const OwnedProcessFrameBudget&,struct NativeMainCommonTailPlan&,std::string&);
};
struct NativeMainProcessTailReceipt {
    bool stored=false;
    std::uint64_t process=0,stamp_sequence=0,fresh_sequence=0;
    bool prior_stamp_known=false,prior_fresh_known=false;
    std::uint32_t prior_stamp=0,prior_fresh=0,stamp_78b00=0,fresh_7d36c=0;
    NativePresentationClockSnapshot sample;
};
// An unpublished transaction copy, not an additional process authority. The
// owning session commits it only together with the retained clock/view/candidate.
struct NativeMainCommonTailPlan {
    NativeMainActorClockReceipt clock;
    NativeMainProjectionReceipt projection;
    NativeMainProcessTailReceipt receipt;
    OwnedProcessFrameBudget process;
};
inline bool prepare_native_main_common_tail(const std::filesystem::path& gam,NativeMainCommonTailProfile& out,std::string& error){
    NativeMainCommonTailProfile next;
    if(!prepare_native_main_actor_clock(gam,next.clock_,error)||!prepare_native_main_projection(gam,next.projection_,error)||
       !prepare_process_frame_budget(gam,next.process_,error))return false;
    next.ready_=true;out=next;error.clear();return true;
}
// Actual10108 sample ->10110 clock ->10114 stamp ->10118/13AB8 ->1013C fresh.
// The callback and the remaining source Main lifetime are outside this plan.
inline bool plan_native_main_common_tail(const NativeMainCommonTailProfile& source,std::uint64_t sequence,
    const NativePresentationClockSnapshot& sample,const SourceActorFrameClock& clock,const NativeProcessProjection& projection,
    const OwnedProcessFrameBudget& process,NativeMainCommonTailPlan& out,std::string& error){
    const auto& before=process.snapshot();
    if(!source.ready_||!sequence||sequence>=UINT64_MAX-3||!sample.initialized||!sample.device||!sample.revision||
       sample.sampled_ns<sample.epoch_ns||!before.initialized||before.step_open||before.loop_open||before.main_preparation_open||
       sequence<=before.last_sequence||clock.owner!=before.process_id){error="Main common tail requires actual sampled clock, same closed process and ordered epoch";return false;}
    NativeMainCommonTailPlan next;next.process=process;
    if(!plan_native_main_actor_clock(source.clock_,before.process_id,sequence,clock,next.clock,error)||
       !stamp_process_main_presentation(source.process_,{{true,0x10114,before.process_id,sequence+1},true,sample.counter_78afc},next.process,error)||
       !plan_native_main_projection(source.projection_,before.process_id,sequence+2,projection,next.projection,error)||
       !finish_process_main_preparation(source.process_,{true,0x1013c,before.process_id,sequence+3},next.projection.sequence,next.process,error))return false;
    auto& receipt=next.receipt;receipt.stored=true;receipt.process=before.process_id;
    receipt.stamp_sequence=next.process.snapshot().main_stamp_sequence;receipt.fresh_sequence=next.process.snapshot().fresh_sequence;
    receipt.prior_stamp_known=before.main_stamp_known;receipt.prior_fresh_known=before.fresh_known;
    receipt.prior_stamp=before.main_stamp_78b00;receipt.prior_fresh=before.fresh_7d36c;
    receipt.stamp_78b00=next.process.snapshot().main_stamp_78b00;receipt.fresh_7d36c=next.process.snapshot().fresh_7d36c;receipt.sample=sample;
    out=next;error.clear();return true;
}
}
