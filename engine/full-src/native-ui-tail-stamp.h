#pragma once
#include "process_frame_budget.h"
#include "native-presentation-clock.h"
namespace hp1native {
// Actual common54094 store after mode8 skips53FC4..54084. No budget,
// backlog,control read or extra VSync is fabricated for this UI branch.
bool stamp_process_frame_previous(const ProcessFrameBudgetProfile&,const ProcessMainStampCall&,OwnedProcessFrameBudget&,std::string&);
struct NativeUiTailStampReceipt {
    bool returned=false;
    std::uint64_t process=0,ordinal=0,entry=0,sequence=0;
    NativePresentationClockSnapshot sample;
    ProcessFrameBudgetSnapshot before,after;
};
}
