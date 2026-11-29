#pragma once
#include "mode_progression.h"
#include "progress_rebind.h"
namespace hp1native {
struct NativeSceneLoadPreludeReceipt {
    bool known=false;
    std::uint64_t generation=0,sequence=0;
    std::uint16_t raw_77848=0,raw_7784a=0;
    std::uint32_t next_source_pc=0;
};
// Source264F4 mode3 branch writes77848/7784A, then26534 calls16D58. Existing
// source-qualified progression kernel/retained raw-save observer are reused;
// there is NO fresh-progress initialization, save reset, scene load or teardown.
inline bool plan_native_scene_load_prelude(const ModeProgressionProfile& profile,
    const ModeProgressionInput& retained,std::uint64_t sequence,const SelectedProgressImage& before,
    const OwnedSelectedProgressImage& typed_before,OwnedSelectedProgressImage& typed_after,
    hp1_native::gameplay::ProgressState& progress,hp1_native::gameplay::ProgressAllocation& allocation,
    ModeProgressionResult& mode,NativeSceneLoadPreludeReceipt& receipt,std::string& error){
    if(!before.generation||before.generation!=typed_before.snapshot().generation||!before.observed||
       before.primary!=typed_before.snapshot().primary||before.primary_known!=typed_before.snapshot().primary_known||
       !retained.mode_known||retained.current_mode!=3||!retained.current_table_matches_shipped_observed||
       !before.primary_known[2]||!before.primary_known[4]||!before.primary_known[5]){
        error="Scene load prelude needs actual mode3/table/current save keys";return false;
    }
    auto next=typed_before;hp1_native::gameplay::ProgressState nextProgress;hp1_native::gameplay::ProgressAllocation nextAllocation;ModeProgressionResult nextMode;
    if(!rebind_selected_progress(profile,retained,before,sequence,next,nextProgress,nextAllocation,nextMode,error))return false;
    NativeSceneLoadPreludeReceipt result;result.known=true;result.generation=before.generation;result.sequence=sequence;
    result.raw_77848=std::uint16_t(std::uint32_t(before.primary[2])-1u);
    result.raw_7784a=std::uint16_t(before.primary[4])|(std::uint16_t(before.primary[5])<<8);
    result.next_source_pc=0x265ec;
    typed_after=next;progress=nextProgress;allocation=nextAllocation;mode=nextMode;receipt=result;error.clear();return true;
}
}
