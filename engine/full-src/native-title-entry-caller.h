#pragma once
#include "native-scene-entry-order.h"
#include <optional>
#include <vector>
namespace hp1native {
enum class NativeTitleEntryOperation { NewGame,DefaultKeys,Background,BootHud,Pictures,VSync,Resume };
enum class NativeTitleEntryPhase { Start,AfterNewGame,AfterKeys,AfterBackground,AfterHud,AfterPictures,AfterVSync,AfterResume };
struct NativeTitleEntryStore {std::uint32_t pc=0,address=0,value=0;unsigned width=4;};
struct NativeTitleEntryCall {
    NativeTitleEntryOperation operation=NativeTitleEntryOperation::NewGame;
    std::uint64_t invocation=0,serial=0;
    std::uint32_t pc=0,target=0;
    std::array<std::uint32_t,2> arguments{};unsigned argument_count=0;
};
struct NativeTitleEntryReturn {
    NativeTitleEntryOperation operation=NativeTitleEntryOperation::NewGame;
    std::uint64_t invocation=0,serial=0;std::uint32_t call_pc=0;
};
struct NativeTitleEntryCursor {
    NativeTitleEntryPhase phase=NativeTitleEntryPhase::Start;
    std::uint64_t invocation=0,serial=0;
    bool awaiting_return=false,completed=false;
    NativeTitleEntryOperation operation=NativeTitleEntryOperation::NewGame;
    std::uint32_t call_pc=0;
};
struct NativeTitleEntryStep {
    NativeTitleEntryCursor cursor;
    std::vector<NativeTitleEntryStore> writes;
    std::optional<NativeTitleEntryCall> call;
};
// Complete26458 coordinator. Child calls remain suspended until the owning
// native runtime executes them. This pure plan cannot admit or publish Main2.
inline bool advance_native_title_entry(const NativeSceneEntryOrderProfile& source,
    const NativeTitleEntryCursor& before,const std::optional<std::uint8_t>& boot_79458,
    const std::optional<NativeTitleEntryReturn>& returned,NativeTitleEntryStep& out,std::string& error){
    if(!source.ready()||!before.invocation||before.completed||
       (before.phase==NativeTitleEntryPhase::Start&&(before.serial||before.awaiting_return))||
       (before.phase!=NativeTitleEntryPhase::Start&&(!before.serial||!before.awaiting_return))){
        error="Title entry needs qualified source and a pending native invocation";return false;
    }
    if(before.awaiting_return){
        if(!returned||returned->invocation!=before.invocation||returned->serial!=before.serial||
           returned->operation!=before.operation||returned->call_pc!=before.call_pc){
            error="Title entry needs the exact pending child return";return false;
        }
    }else if(returned){error="Title entry received an unsolicited child return";return false;}
    NativeTitleEntryStep next;next.cursor=before;next.cursor.awaiting_return=false;
    const auto store=[&](std::uint32_t pc,std::uint32_t address,std::uint32_t value,unsigned width=4){next.writes.push_back({pc,address,value,width});};
    const auto call=[&](NativeTitleEntryOperation operation,std::uint32_t pc,std::uint32_t target,NativeTitleEntryPhase phase,
        std::array<std::uint32_t,2> arguments=std::array<std::uint32_t,2>{},unsigned count=0){
        ++next.cursor.serial;next.cursor.operation=operation;next.cursor.call_pc=pc;next.cursor.phase=phase;next.cursor.awaiting_return=true;
        next.call=NativeTitleEntryCall{operation,before.invocation,next.cursor.serial,pc,target,arguments,count};
    };
    if(before.serial==UINT64_MAX){error="Title entry child serial exhausted";return false;}
    using Phase=NativeTitleEntryPhase;using Op=NativeTitleEntryOperation;
    switch(before.phase){
    case Phase::Start:
        store(0x2646c,0x7d40c,1,1);call(Op::NewGame,0x26470,0x3407c,Phase::AfterNewGame,{0x100,0},2);break;
    case Phase::AfterNewGame:call(Op::DefaultKeys,0x26478,0x25f04,Phase::AfterKeys);break;
    case Phase::AfterKeys:
        store(0x26484,0x78adc,0);call(Op::Background,0x26488,0x26734,Phase::AfterBackground);break;
    case Phase::AfterBackground:call(Op::BootHud,0x26490,0x2d3a4,Phase::AfterHud);break;
    case Phase::AfterHud:
        store(0x2649c,0x77610,0);call(Op::Pictures,0x264a0,0x25d18,Phase::AfterPictures);break;
    case Phase::AfterPictures:
        // Reload after25D18 exactly where264AC reads it. A missing byte
        // refuses without exposing the two following stores or a fake delay.
        if(!boot_79458){error="Title entry boot byte79458 is unknown after25D18";return false;}
        store(0x264b0,0x79448,0);store(0x264b4,0x7944c,0);
        if(*boot_79458){store(0x264c4,0x79458,0,1);store(0x264cc,0x79454,0x50,1);}
        call(Op::VSync,0x264d0,0x5b5f8,Phase::AfterVSync,{0,0},1);break;
    case Phase::AfterVSync:call(Op::Resume,0x264d8,0x26048,Phase::AfterResume);break;
    case Phase::AfterResume:
        store(0x264e8,0x7d40c,0,1);next.cursor.completed=true;break;
    default:error="Title entry phase is unknown";return false;
    }
    out=std::move(next);error.clear();return true;
}
struct NativeTitleBackgroundEntryPlan {
    NativeTitleEntryStore stamp;
    std::uint32_t source_call=0x2674c,child=0x264f4,source_return=0x26754;
};
//26734 samples the existing process78AFC immediately before264F4. It has no
// independent scene/input/clock owner and does not acknowledge child return.
inline bool plan_native_title_background_entry(const NativeSceneEntryOrderProfile& source,
    const std::optional<std::uint32_t>& counter_78afc,NativeTitleBackgroundEntryPlan& out,std::string& error){
    if(!source.ready()||!counter_78afc){error="Title background entry needs actual process presentation counter";return false;}
    NativeTitleBackgroundEntryPlan next;next.stamp={0x26748,0x77608,*counter_78afc,4};out=next;error.clear();return true;
}
}
