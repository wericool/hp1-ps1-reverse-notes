#pragma once
#include "process_frame_budget.h"
#include "native-presentation-clock.h"
namespace hp1native {
struct NativeMainFrameBudgetReceipt {
    bool returned=false;
    std::uint64_t process=0,sequence=0;
    std::uint32_t sample_pc=0,budget_store_pc=0,previous_store_pc=0;
    NativePresentationClockSnapshot sample;
    ProcessFrameBudgetSnapshot before,after;
};
struct NativeMainFrameBudgetPlan {
    OwnedProcessFrameBudget process;
    NativeMainFrameBudgetReceipt receipt;
};
inline bool plan_native_main_frame_budget(const ProcessFrameBudgetProfile& source,std::uint64_t sequence,
    const NativePresentationClockSnapshot& sample,const OwnedProcessFrameBudget& process,NativeMainFrameBudgetPlan& out,std::string& error){
    if(!sample.initialized||!sample.device||!sample.revision||sample.sampled_ns<sample.epoch_ns){
        error="Main frame entry requires actual current presentation clock sample";return false;
    }
    NativeMainFrameBudgetPlan next;next.process=process;next.receipt.before=process.snapshot();
    const auto owner=process.snapshot().process_id;
    if(!begin_process_main_frame_loop(source,{{true,0x101b0,owner,sequence},true,sample.counter_78afc},next.process,error))return false;
    auto& r=next.receipt;r.process=owner;r.sequence=sequence;r.sample=sample;r.after=next.process.snapshot();
    r.sample_pc=0x101a8;r.budget_store_pc=0x101b0;r.previous_store_pc=0x101b4;r.returned=true;
    out=next;error.clear();return true;
}
struct NativeTextureEffectLoadReceipt {
    bool adopted=false;
    std::uint32_t scene_owner=0;
    std::uint64_t process=0,sequence=0,finish_sequence=0;
};
}
