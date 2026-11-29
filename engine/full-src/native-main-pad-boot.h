#pragma once
#include "native-scene-entry-order.h"

namespace hp1native {
struct NativeMainPadBootReceipt {
    bool returned=false;
    std::uint64_t process=0,sequence=0;
    std::uint32_t source_call=0,source_return=0,argument=0,return_value=0;
    NativePrimaryInputState before,after;
    struct Store {std::uint32_t pc=0,address=0,value=0;};
    std::array<Store,6> writes{};
};
// Main10170 passes1 only in mode4. That recording/file/heap path needs its
// actual producers and refuses here; the entire ordinary13128(0) path is below.
// This is distinct from264F4's earlier12D74: secondary previous182C also clears,
// while secondary pressed17E8, host ownership and visit ordinal survive.
inline bool plan_native_main_pad_boot(const NativeSceneEntryOrderProfile& source,
    std::uint32_t mode,std::uint64_t process,std::uint64_t sequence,
    const NativePrimaryInputState& before,NativeMainPadBootReceipt& out,std::string& error){
    if(!source.ready()||!process||!sequence||sequence==UINT64_MAX||!before.initialized||before.owner!=process||
       !before.lifetime||sequence<=before.main_boot_sequence){error="Main input boot requires original source and same initialized input process/order";return false;}
    if(mode==4){error="Main mode4 recording input requires original file/allocation producers";return false;}
    NativeMainPadBootReceipt next;next.process=process;next.sequence=sequence;next.before=next.after=before;
    next.after.auxiliary_reset_words[0]=0;next.after.secondary_previous=next.after.previous=0;
    next.after.main_boot_known=true;next.after.main_boot_sequence=sequence;
    next.after.recording_mode_1838=next.after.word_1808=0;next.after.recording_limit_1824=99;
    constexpr std::array<std::uint32_t,6> pcs{{0x13130,0x13134,0x13138,0x1313c,0x13140,0x131b8}};
    constexpr std::array<std::uint32_t,6> offsets{{0x1834,0x182c,0x181c,0x1838,0x1808,0x1824}};
    for(unsigned n=0;n<6;++n)next.writes[n]={pcs[n],0x775f8+offsets[n],n==5?99u:0u};
    next.source_call=0x10170;next.source_return=0x10178;next.return_value=99;next.returned=true;
    out=next;error.clear();return true;
}
}
