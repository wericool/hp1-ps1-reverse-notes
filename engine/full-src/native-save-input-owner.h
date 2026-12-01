#pragma once
#include "native-scene-entry-order.h"
namespace hp1native {
struct NativeSaveInputOwnerReceipt {
    bool returned=false,cleared=false;
    std::uint64_t scene=0,ordinal=0;
    std::uint32_t supplied=0,remaining=0;
    NativePrimaryInputState before,after;
    NativePrimaryInputSnapshot snapshot_before,snapshot_after;
    NativePadWords pad_before,pad_after;
};
inline bool plan_native_save_input_effects(const NativeSceneEntryOrderProfile& profile,bool cleared,std::uint32_t remaining,
    const NativePrimaryInputState& input,const NativePrimaryInputSnapshot& snapshot,const NativePadWords& pad,
    NativeSaveInputOwnerReceipt& out,std::string& error){
    if(!input.initialized||!input.auxiliary_reset_known||input.owner!=snapshot.owner||input.lifetime!=snapshot.lifetime){
        error="Save effects require the actual shared input owner";return false;
    }
    NativeSaveInputOwnerReceipt next;next.cleared=cleared;next.supplied=input.auxiliary_reset_words[1];next.remaining=remaining;
    next.before=next.after=input;next.snapshot_before=next.snapshot_after=snapshot;next.pad_before=next.pad_after=pad;
    if(cleared){
        NativeSceneInputResetPlan reset;
        if(!plan_native_scene_input_reset(profile,input,snapshot,reset,error))return false;
        next.after=reset.state;next.snapshot_after=reset.snapshot;next.pad_after.held=next.pad_after.direction=0;
    }
    //24D34 can consume Cross from78E38. Stick axes and primary actor
    //metadata are not part of those effects and must survive.
    next.after.auxiliary_reset_words[1]=remaining;
    next.returned=true;out=std::move(next);error.clear();return true;
}
}
