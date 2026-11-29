#pragma once
#include "native-scene-entry-order.h"
#include "native-world-text-window.h"
namespace hp1native {
struct NativeMainTextResetReceipt {
    bool returned=false;
    std::uint64_t process=0,sequence=0;
    struct Store {std::uint32_t pc=0,address=0,value=0,width=0;};
    std::array<Store,16> writes{};
};
// Full52F70 and both52F44 leaves. The windows stay with their current owner;
// the source resets only eight fields, preserving text payload/layout/choices.
inline bool reset_native_main_text(const NativeSceneEntryOrderProfile& source,std::uint64_t process,
    std::uint64_t sequence,NativeTextWindow& dialogue,NativeTextWindow& narration,
    NativeMainTextResetReceipt& out,std::string& error){
    if(!source.ready()||!process||!sequence||sequence==UINT64_MAX||!dialogue.booted||!dialogue.dialogue||!narration.booted||narration.dialogue){
        error="Main text reset requires qualified source and both existing typed windows";return false;
    }
    NativeMainTextResetReceipt next;next.process=process;next.sequence=sequence;
    constexpr std::array<std::uint32_t,8> pcs{{0x52f48,0x52f50,0x52f54,0x52f58,0x52f5c,0x52f60,0x52f64,0x52f6c}};
    constexpr std::array<std::uint32_t,8> offsets{{0x5a8,0,1,2,0x5c6,0x5b0,0x5b4,0x5b8}};
    constexpr std::array<std::uint32_t,8> values{{4096,0,0,0,0,0,UINT32_MAX,0}},widths{{2,1,1,1,2,4,4,4}};
    for(unsigned window=0;window<2;++window)for(unsigned n=0;n<8;++n)
        next.writes[window*8+n]={pcs[n],(window?0x7c0e8u:0x7ba98u)+offsets[n],values[n],widths[n]};
    // No allocations after validation; native speech-device retirement is a
    // separate owner operation and is deliberately not inferred by this leaf.
    for(auto* window:{&narration,&dialogue}){
        window->close_flag=4096;window->active=0;window->line_count=window->first_line=0;
        window->timer=0;window->speech_group=0;window->speech_id=-1;window->speech_countdown=0;
    }
    next.returned=true;out=next;error.clear();return true;
}
}
