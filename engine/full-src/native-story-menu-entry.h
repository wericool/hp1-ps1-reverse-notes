#pragma once
#include "native-load-menu-entry.h"
#include "native-front-end.h"
#include "native-story-mesh-birth.h"
namespace hp1native {
struct NativeStoryMenuEntryReceipt {
    bool begun=false,failed=false,return_probe_returned=false,pad_opened=false,entry_probe_returned=false,common_returned=false;
    bool colour_returned=false,prefix_returned=false,parent_returned=false,pictures_returned=false;
    std::uint64_t process=0,ordinal=0,sequence=0,return_sequence=0,pool_generation=0,slot_sequence=0;
    std::uint64_t pictures_sequence=0,parent_sequence=0;
    std::uint32_t scene=0,heap_before=0,camera=0,stamp_77608=0;
    std::array<std::uint32_t,4> loaded_keys{},saved_keys{}; // saved order: 7BA70,7BA90,7BA58,7B548.
    NativeSceneReuseReceipt return_probe,entry_probe,background_probe;
    NativeMainActorClockReceipt clock;NativeMainProjectionReceipt projection;
    NativeMainProcessTailReceipt common;NativeMainFrameBudgetReceipt main_budget;
    std::array<NativeTitleVblankReceipt,2> waits{};
    bool background_stamp_returned=false,background_progression_returned=false,background_gate_returned=false;
    bool background_reuse_returned=false,background_fade_returned=false,background_returned=false;
    std::uint64_t background_sequence=0;
    bool hud_returned=false,mesh_returned=false,resume_returned=false;
    std::uint64_t hud_sequence=0,mesh_sequence=0,resume_sequence=0;
    std::uint64_t random_before_pictures=0,random_after_pictures=0;
    std::uint32_t pictures_heap_before=0,pictures_heap_after=0;
    FinuRegion story_vectors,story_projected;
    NativeSceneReuseReceipt resume_wrapper;
    NativeTitleBackgroundEntryPlan background_stamp;
    NativeMode3LoadingPrelude background;
    NativeSceneCallerStep background_control;
    NativeLoadingCallerSnapshot background_caller;
};
inline bool qualify_native_story_menu_prefix(const std::filesystem::path& gam,std::string& error){
    std::ifstream f(gam,std::ios::binary);
    struct Span{unsigned begin,end;std::uint64_t hash;};constexpr Span spans[]={
        {0x10230,0x10268,2245836372785455274ull},
        {0x268e4,0x269bc,9781957485230574096ull},
        {0x25f04,0x25f70,12388266995483640119ull}
    };
    for(const auto& span:spans){
        f.seekg(std::streamoff(span.begin-0xf800));std::uint64_t hash=14695981039346656037ull;
        for(auto address=span.begin;address<span.end;++address){const auto b=f.get();
            if(b<0){error="268E4 source truncated";return false;}hash=(hash^std::uint8_t(b))*1099511628211ull;}
        if(hash!=span.hash){error="268E4 source profile differs";return false;}
    }
    error.clear();return true;
}
inline bool plan_native_story_menu_keys(const SelectedProgressImage& before,
    std::array<std::uint32_t,4>& saved,SelectedProgressImage& background,std::string& error){
    for(auto offset:{0xau,0xbu,0xcu,0xdu})if(!before.primary_known[offset]){
        error="268E4 saved episode/level/spawn key unavailable";return false;
    }
    auto raw=before;
    // 26914/18/1C/2C copy the four actual saved keys, then 26948..26960 retain them.
    raw.primary[1]=raw.primary[0xa];raw.primary[2]=raw.primary[0xb];raw.primary[3]=raw.primary[0xd];
    raw.primary[4]=raw.primary[0xc];raw.primary[5]=0;
    const std::array<std::uint32_t,4> values{{raw.primary[1],raw.primary[2],
        unsigned(raw.primary[4])|(unsigned(raw.primary[5])<<8),raw.primary[3]}};
    front_end_detail::mode6_keys(raw); // 25F04 mode13 picks {1,0,0,3}.
    saved=values;background=std::move(raw);error.clear();return true;
}
}

