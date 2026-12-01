#pragma once
#include "native-load-check.h"
#include "native-title-draw-caller.h"
#include "native-title-entry-caller.h"
#include "native-main-common-tail.h"
#include "native-scene-reuse.h"
#include "native-loading-caller.h"
#include "native-mode2-return-entry.h"
#include "native-main-frame-budget.h"
namespace hp1native {
enum class NativeLoadMenuEntryOperation {DefaultKeys,PauseAudio,Background,Menu,Pictures,VSync,FadeIn};
enum class NativeLoadMenuEntryPhase {Start,AfterKeys,AfterPause,AfterBackground,AfterMenu,AfterPictures,AfterFirstWait,AfterFade,AfterFinalWait};
struct NativeLoadMenuEntryCall {
    NativeLoadMenuEntryOperation operation=NativeLoadMenuEntryOperation::DefaultKeys;
    std::uint64_t invocation=0,serial=0;std::uint32_t pc=0,target=0;
    std::array<std::uint32_t,2> arguments{};unsigned argument_count=0;
};
struct NativeLoadMenuEntryCursor {
    NativeLoadMenuEntryPhase phase=NativeLoadMenuEntryPhase::Start;
    std::uint64_t invocation=0,serial=0;bool awaiting_return=false,completed=false;
    NativeLoadMenuEntryCall pending;
};
struct NativeLoadMenuEntryStep {
    NativeLoadMenuEntryCursor cursor;std::vector<NativeTitleEntryStore> writes;
    std::optional<NativeLoadMenuEntryCall> call;
};
// Whole26864 scalar coordinator. Every child remains suspended until the live
// owner executes it. This plan cannot publish Main6 or a replacement world.
inline bool advance_native_load_menu_entry(const NativeSceneEntryOrderProfile& source,const NativeLoadMenuEntryCursor& before,
    const std::optional<NativeLoadMenuEntryCall>& returned,NativeLoadMenuEntryStep& out,std::string& error){
    if(!source.ready()||!before.invocation||before.completed||
       (before.phase==NativeLoadMenuEntryPhase::Start?(before.serial||before.awaiting_return):(!before.serial||!before.awaiting_return))){error="Load entry requires current original source/pending invocation";return false;}
    if(before.awaiting_return){const auto& a=before.pending;
        if(!returned||returned->invocation!=a.invocation||returned->serial!=a.serial||returned->operation!=a.operation||returned->pc!=a.pc||returned->target!=a.target||returned->argument_count!=a.argument_count||returned->arguments!=a.arguments){error="Load entry requires exact native child return";return false;}
    }else if(returned){error="Load entry received unsolicited child return";return false;}
    if(before.serial==UINT64_MAX){error="Load entry serial exhausted";return false;}
    NativeLoadMenuEntryStep next;next.cursor=before;next.cursor.awaiting_return=false;
    const auto call=[&](NativeLoadMenuEntryOperation op,unsigned pc,unsigned target,NativeLoadMenuEntryPhase phase,unsigned arg=0,unsigned count=0){
        NativeLoadMenuEntryCall c{op,before.invocation,before.serial+1,pc,target,{arg,0},count};
        next.cursor.serial=c.serial;next.cursor.phase=phase;next.cursor.pending=c;next.cursor.awaiting_return=true;next.call=c;
    };
    using P=NativeLoadMenuEntryPhase;using O=NativeLoadMenuEntryOperation;
    switch(before.phase){
    case P::Start:call(O::DefaultKeys,0x2686c,0x25f04,P::AfterKeys);break;
    case P::AfterKeys:call(O::PauseAudio,0x26874,0x4c6ac,P::AfterPause);break;
    case P::AfterPause:
        next.writes={{0x26880,0x77b7c,1,4},{0x26888,0x78490,0,4},{0x26890,0x7848c,0,4},{0x26898,0x78494,0,4},{0x268a0,0x78adc,0,4}};
        call(O::Background,0x268a4,0x26734,P::AfterBackground);break;
    case P::AfterBackground:call(O::Menu,0x268ac,0x267bc,P::AfterMenu);break;
    case P::AfterMenu:call(O::Pictures,0x268b4,0x25d18,P::AfterPictures);break;
    case P::AfterPictures:call(O::VSync,0x268bc,0x5b5f8,P::AfterFirstWait,0,1);break;
    case P::AfterFirstWait:call(O::FadeIn,0x268c4,0x2a2c8,P::AfterFade,2,1);break;
    case P::AfterFade:call(O::VSync,0x268cc,0x5b5f8,P::AfterFinalWait,0,1);break;
    case P::AfterFinalWait:next.cursor.completed=true;break;
    default:error="Load entry phase invalid";return false;
    }
    out=std::move(next);error.clear();return true;
}
struct NativeLoadMenuFrameReceipt : NativeMenuWorldFrame {
    std::uint64_t process=0,ordinal=0,entry_sequence=0;
    std::uint32_t scene=0,world_call_pc=0;
    bool post_returned=false,post_failed=false;
    std::uint32_t post_result=0,post_current=0,post_next=0;
    std::uint64_t post_sequence=0;
};
struct NativeStoryMenuFrameReceipt : NativeMenuWorldFrame {
    std::uint64_t process=0,ordinal=0,entry_sequence=0,draw_sequence=0,post_sequence=0;
    std::uint32_t scene=0,world_call_pc=0,cursor=0,pad_kind=0,pressed=0,post_result=0,post_current=0,post_next=0;
    unsigned pictures=0,strips=0,labels=0,glyphs=0;
    bool post_returned=false,post_failed=false,restored=false;
    std::array<std::uint32_t,4> restored_keys{};
};
inline bool qualify_native_load_menu_frame(const std::filesystem::path& gam,std::string& error){
    // Full 2777C wrapper, including jal delay slots and return.
    constexpr std::array<std::uint32_t,12> words{{0x27bdffe8,0xafbf0010,0x0c009c0a,0,0x0c004998,0,0x0c00c62e,0,0x8fbf0010,0,0x03e00008,0x27bd0018}};
    std::ifstream input(gam,std::ios::binary);
    input.seekg(0x2777c-0xf800);
    for(const auto word:words)for(unsigned shift=0;shift<32;shift+=8){
        if(input.get()!=int((word>>shift)&0xffu)){error="Main6 original2777C draw wrapper differs";return false;}
    }
    error.clear();return true;
}
struct NativeLoadMenuEntryReceipt {
    bool begun=false,return_probe_returned=false,pad_opened=false,entry_probe_returned=false,common_returned=false;
    bool parent_returned=false,failed=false,menu_returned=false,pictures_returned=false;
    bool card_sync_native_idle_observed=false,card_sync_source_return_known=false;
    std::uint64_t menu_sequence=0,pictures_sequence=0,parent_sequence=0,random_before_pictures=0,random_after_pictures=0;
    std::uint32_t pictures_heap_before=0,pictures_heap_after=0;
    SelectedSaveStartupResult menu_new_game;
    std::array<NativeTitleVblankReceipt,2> waits{};
    std::vector<NativeTitleEntryStore> menu_stores;
    NativeMainFrameBudgetReceipt main_budget;
    std::uint64_t process=0,ordinal=0,sequence=0,return_sequence=0,pool_generation=0;
    std::uint32_t scene=0,heap_before=0,camera=0;
    std::array<std::uint32_t,4> loaded_keys{};
    NativeSceneReuseReceipt return_probe,entry_probe,background_probe;
    bool background_stamp_returned=false,background_progression_returned=false,background_gate_returned=false;
    bool background_reuse_returned=false,background_fade_returned=false,background_returned=false;
    std::uint64_t background_sequence=0;
    NativeTitleBackgroundEntryPlan background_stamp;
    NativeMode3LoadingPrelude background;
    NativeSceneCallerStep background_control;
    NativeLoadingCallerSnapshot background_caller;
    NativeMainActorClockReceipt clock;NativeMainProjectionReceipt projection;
    NativeMainProcessTailReceipt common;
    std::vector<NativeTitleEntryStore> wrapper_stores;
    unsigned completed_children=0;
    NativeLoadMenuEntryStep entry;
};
}
