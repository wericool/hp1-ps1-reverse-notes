#pragma once
#include "native-scene-entry-order.h"
#include <optional>

namespace hp1native {
enum class NativeSceneCallerOperation {
    Progression,Title,RestoreHeap,RestoreMarkerRoot,ProbeReuse,LoadingPicture,FadeIn,
    LoadScene,CaptureHeap,Bootstrap,SetupMap,ResetRotation,ResetSave,
    ResetInput,BootHud,BootLights,Speech
};
enum class NativeSceneCallerPhase {
    Start,AfterProgression,AfterHeapRestore,BeginTail,AfterPictureProbe,ClearBeforeLoad,
    AfterLoadProbe,AfterLoad,AfterHeapCapture,AfterBootstrap,AfterSetup,AfterRotation,
    ResetTail,AfterInput,AfterHud,AfterLights,AfterFade,ClearAndReturn,Return
};
struct NativeSceneCallerCall {
    NativeSceneCallerOperation operation=NativeSceneCallerOperation::Progression;
    std::uint64_t serial=0;
    std::uint32_t pc=0,target=0;
    std::array<std::uint32_t,4> arguments{};
    unsigned argument_count=0;
    std::uint64_t invocation=0;
};
struct NativeSceneCallerReturn {
    NativeSceneCallerOperation operation=NativeSceneCallerOperation::Progression;
    std::uint64_t serial=0;std::uint32_t call_pc=0;
    std::optional<std::uint32_t> value;
    std::uint64_t invocation=0;
};
struct NativeSceneCallerCursor {
    NativeSceneCallerPhase phase=NativeSceneCallerPhase::Start;
    bool awaiting_return=false,completed=false;
    std::uint64_t serial=0;
    NativeSceneCallerOperation operation=NativeSceneCallerOperation::Progression;
    std::uint32_t call_pc=0;
    std::uint64_t invocation=0;
};
// Fresh snapshots from existing native owners at each child-return boundary.
// Callees may change map/terrain/flags. Reloading here preserves source order;
// this is not another mutable Globals bank or a guessed child result.
struct NativeSceneCallerInputs {
    std::optional<std::uint32_t> mode,demo_abort,requested_mode,picture_policy;
    std::optional<std::uint32_t> saved_heap,map,terrain,flags;
    std::array<std::uint32_t,4> target{};std::bitset<4> target_known;
};
struct NativeSceneCallerStore {std::uint32_t pc=0,address=0,value=0;unsigned width=4;};
struct NativeSceneCallerStep {
    NativeSceneCallerCursor cursor;
    std::vector<NativeSceneCallerStore> writes;
    std::optional<NativeSceneCallerCall> call;
};

// Complete264F4 caller control flow. Pause at typed native child calls; the
// actual owner must execute the recovered child before supplying its receipt.
// No guest instructions are interpreted and no child completion is invented.
// A refusal publishes neither cursor nor stores. Call/store PC values are
// provenance only. Renderer/heap/audio publication stays with their owners.
inline bool advance_native_scene_entry_caller(const NativeSceneEntryOrderProfile& source,
    const NativeSceneCallerCursor& before,const NativeSceneCallerInputs& in,
    const std::optional<NativeSceneCallerReturn>& returned,NativeSceneCallerStep& out,std::string& error){
    try{
        if(!source.ready()||before.completed||!before.invocation)throw std::runtime_error("Scene caller source/invocation unavailable or already completed");
        if((before.phase==NativeSceneCallerPhase::Start&&(before.serial||before.awaiting_return))||
           (before.phase!=NativeSceneCallerPhase::Start&&(!before.serial||!before.awaiting_return)))
            throw std::runtime_error("Scene caller continuation has no matching suspended child");
        NativeSceneCallerStep next;next.cursor=before;
        if(before.awaiting_return){
            if(!returned||returned->invocation!=before.invocation||returned->serial!=before.serial||returned->operation!=before.operation||returned->call_pc!=before.call_pc)
                throw std::runtime_error("Scene caller requires the exact pending native child receipt");
            next.cursor.awaiting_return=false;
        }else if(returned)throw std::runtime_error("Scene caller received an unsolicited child return");
        const auto need=[](const std::optional<std::uint32_t>& word){if(!word)throw std::runtime_error("Scene caller consumed owner word unknown");return *word;};
        const auto result=[&](){if(!returned)return need({});return need(returned->value);};
        const auto store=[&](unsigned pc,unsigned address,unsigned value,unsigned width=4){next.writes.push_back({pc,address,value,width});};
        const auto call=[&](NativeSceneCallerOperation op,unsigned pc,unsigned target,NativeSceneCallerPhase after,
            std::array<std::uint32_t,4> args=std::array<std::uint32_t,4>{},unsigned count=0){
            if(next.cursor.serial==UINT64_MAX)throw std::runtime_error("Scene caller child serial exhausted");
            ++next.cursor.serial;next.cursor.phase=after;next.cursor.awaiting_return=true;next.cursor.operation=op;next.cursor.call_pc=pc;
            next.call=NativeSceneCallerCall{op,next.cursor.serial,pc,target,args,count};
            next.call->invocation=next.cursor.invocation;
        };
        using Phase=NativeSceneCallerPhase;using Op=NativeSceneCallerOperation;
        // At most three local blocks separate child calls in this function.
        for(unsigned block=0;block<4;++block){switch(next.cursor.phase){
        case Phase::Start:
            if(need(in.mode)==3){
                if(!in.target_known.test(1)||!in.target_known.test(2)||in.target[1]>255||in.target[2]>65535)throw std::runtime_error("Scene caller initial save halfword/episode unknown or out of range");
                store(0x26528,0x7784a,std::uint16_t(in.target[2]),2);
                store(0x26530,0x77848,std::uint16_t(in.target[1]-1u),2);
            }
            call(Op::Progression,0x26534,0x16d58,Phase::AfterProgression);break;
        case Phase::AfterProgression:{
            const auto mode=need(in.mode);
            if(mode==4&&need(in.demo_abort)==1){
                store(0x26568,0x775f8,2);store(0x26570,0x77600,2);
                call(Op::Title,0x26574,0x26458,Phase::Return);break;
            }
            if(need(in.requested_mode)==5){call(Op::RestoreHeap,0x265a0,0x1082c,Phase::AfterHeapRestore,{need(in.saved_heap),0,0,0},1);break;}
            if(mode==3||mode==4||(mode==2&&need(in.picture_policy)!=0)){
                call(Op::ProbeReuse,0x265ec,0x26084,Phase::AfterPictureProbe);break;
            }
            next.cursor.phase=Phase::ClearBeforeLoad;continue;
        }
        case Phase::AfterHeapRestore:call(Op::RestoreMarkerRoot,0x265a8,0x42b30,Phase::BeginTail);break;
        case Phase::AfterPictureProbe:
            if(!result()){call(Op::LoadingPicture,0x265fc,0x26120,Phase::ClearBeforeLoad);break;}
            next.cursor.phase=Phase::ClearBeforeLoad;continue;
        case Phase::ClearBeforeLoad:
            store(0x26608,0x79190,0);store(0x26610,0x77618,0);
            call(Op::ProbeReuse,0x26614,0x26084,Phase::AfterLoadProbe);break;
        case Phase::AfterLoadProbe:
            if(result()){call(Op::FadeIn,0x26624,0x2a2c8,Phase::Return,{2,0,0,0},1);break;}
            if(!in.target_known.all()||in.target[0]>255||in.target[1]>255||in.target[2]>65535||in.target[3]>255)throw std::runtime_error("Scene caller current source load tuple unknown or out of range");
            call(Op::LoadScene,0x26648,0x17754,Phase::AfterLoad,in.target,4);break;
        case Phase::AfterLoad:store(0x26654,0x78ae0,result());next.cursor.phase=Phase::BeginTail;continue;
        case Phase::BeginTail:
            store(0x2665c,0x78adc,0);call(Op::CaptureHeap,0x26660,0x10804,Phase::AfterHeapCapture);break;
        case Phase::AfterHeapCapture:
            store(0x26674,0x7760c,result());store(0x2667c,0x7d2d8,0,1);
            if(const auto map=need(in.map)){call(Op::Bootstrap,0x26688,0x36cdc,Phase::AfterBootstrap,{map,0,0,0},1);break;}
            next.cursor.phase=Phase::ResetTail;continue;
        case Phase::AfterBootstrap:call(Op::SetupMap,0x266a0,0x1b5a0,Phase::AfterSetup,{need(in.map),need(in.terrain),0,0},2);break;
        case Phase::AfterSetup:call(Op::ResetRotation,0x266b0,0x2408c,Phase::AfterRotation,{need(in.map),0,0,0},1);break;
        case Phase::AfterRotation:call(Op::ResetSave,0x266b8,0x34224,Phase::ResetTail);break;
        case Phase::ResetTail:
            store(0x266c4,0x77610,0);store(0x266cc,0x789b0,0);store(0x266d4,0x789ac,0);
            call(Op::ResetInput,0x266d8,0x12d74,Phase::AfterInput);break;
        case Phase::AfterInput:call(Op::BootHud,0x266e0,0x2d3a4,Phase::AfterHud);break;
        case Phase::AfterHud:call(Op::BootLights,0x266e8,0x1e070,Phase::AfterLights);break;
        case Phase::AfterLights:call(Op::FadeIn,0x266f0,0x2a2c8,Phase::AfterFade,{2,0,0,0},1);break;
        case Phase::AfterFade:
            if(need(in.flags)&8u){call(Op::Speech,0x26714,0x16f34,Phase::ClearAndReturn,{0,25,1,0},3);break;}
            next.cursor.phase=Phase::ClearAndReturn;continue;
        case Phase::ClearAndReturn:store(0x26720,0x79190,0);next.cursor.phase=Phase::Return;continue;
        case Phase::Return:next.cursor.completed=true;break;
        default:throw std::runtime_error("Scene caller continuation phase invalid");
        }
            out=std::move(next);error.clear();return true;
        }
        throw std::runtime_error("Scene caller local phase bound exceeded");
    }catch(const std::exception& e){error=e.what();return false;}
}
}
