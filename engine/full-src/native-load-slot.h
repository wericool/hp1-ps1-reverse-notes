#pragma once
#include "native-front-end.h"
#include "audio_manager_dispatch.h"
#include "progress_rebind.h"
namespace hp1native {
struct NativeLoadSlotPlan {
    SelectedProgressImage progress;
    NativeSceneTransitionGlobals globals;
    NativeAudioOptions audio;
    std::array<std::uint32_t,2> display{};
    std::uint16_t episode_77848=0,level_7784a=0;
    std::array<AudioOptionsEntryCall,8> options{};
    unsigned option_count=0;
    bool display_between_groups=false;
};
// 33174..332C8 is the state-13 caller, including the keep-current game branch.
// The retained byte ranges come from the caller's registers and six saved words.
// 33C34 copies the incoming slot to backup before 26008 alters primary.
inline bool plan_native_load_slot_33c34(const SelectedSaveSlots& slots,std::int32_t slot,bool keep,
    const SelectedProgressImage& before,const NativeSceneTransitionGlobals& globals,
    NativeLoadSlotPlan& out,std::string& error){
    if(slot<0||std::size_t(slot)>=slots.bytes.size()){error="33C34 requires a real selected slot";return false;}
    NativeLoadSlotPlan next;next.progress=before;next.globals=globals;
    if(!native_save_apply_slot(slots,std::size_t(slot),next.progress,error))return false;
    const auto signed_word=[](std::uint8_t b){return b<128?std::uint32_t(b):(0xffffff00u|b);};
    auto& p=next.progress;
    next.display={{signed_word(p.primary[0x55]),signed_word(p.primary[0x56])}};
    const auto option=[&](unsigned channel,std::uint8_t value){
        next.options[next.option_count++]={channel==3?0x4c810u:0x4c770u,channel==3?0u:channel,signed_word(value),128};
    };
    option(0,p.primary[0x52]);option(1,p.primary[0x52]);option(2,p.primary[0x53]);option(3,p.primary[0x54]);
    next.episode_77848=std::uint16_t(std::uint32_t(p.primary[0xe])-1u);
    next.level_7784a=p.primary[0xf];
    if(!keep&&!front_end_detail::reset_tables(next.globals,p,0,error))return false;
    if(!native_progress_summary_339f8(p,next.globals,error))return false;
    if(keep){
        for(const auto& range:std::array<std::array<unsigned,2>,4>{{{{1,6}},{{0x52,0x58}},{{0x544,0x55c}},{{0x570,0x572}}}}){
            for(unsigned i=range[0];i<range[1];++i){
                if(!before.primary_known[i]){error="33184 retained primary preimage unknown";return false;}
                p.primary[i]=before.primary[i];p.primary_known.set(i);
            }
        }
        next.display_between_groups=true;
        option(2,p.primary[0x53]);option(0,p.primary[0x52]);option(1,p.primary[0x52]);option(3,p.primary[0x54]);
    }
    if(!native_audio_options_from_primary(p,next.audio,error))return false;
    out=std::move(next);error.clear();return true;
}
inline bool plan_native_load_merge_33bac(SelectedProgressImage& progress,NativeSceneTransitionGlobals& globals,std::string& error){
    auto p=progress;auto g=globals;
    if(!native_progress_summary_339f8(p,g,error)||!g.known_7ba38){if(error.empty())error="33BAC bonus word unknown";return false;}
    if(g.word_7ba38){if(!p.primary_known[0x27b]){error="16F48 primary bit unknown";return false;}p.primary[0x27b]|=0x80;}
    for(unsigned i=0;i<6;++i){
        if(!g.summary_known[i]||!p.primary_known[0x572+i]){error="33BAC progression summary unknown";return false;}
        p.primary[0x572+i]=std::max(p.primary[0x572+i],g.summary[i]);
    }
    progress=std::move(p);globals=std::move(g);error.clear();return true;
}
inline bool qualify_native_slot_load_source(const std::filesystem::path& gam,std::string& error){
    std::ifstream file(gam,std::ios::binary);
    if(!file){error="33C34 needs source executable";return false;}
    struct Span {unsigned begin,end;std::uint64_t hash;};
    const Span spans[]={
        {0x33174,0x332cc,15693159498580478347ull},
        {0x339f8,0x33d88,7613840271937048104ull},
        {0x26008,0x26048,2519886596213142354ull},
        {0x16f48,0x16f9c,11732519182899703845ull}
    };
    for(const auto& span:spans){
        file.seekg(std::streamoff(span.begin-0xf800));std::uint64_t hash=14695981039346656037ull;
        for(auto address=span.begin;address<span.end;++address){
            const auto v=file.get();
            if(v<0){error="33C34 source truncated";return false;}
            hash=(hash^std::uint8_t(v))*1099511628211ull;
        }
        if(hash!=span.hash){error="33C34 source profile differs";return false;}
    }
    error.clear();return true;
}
struct NativeLoadSlotReceipt {
    bool staged=false,returned=false,offsets_stored=false,display_applied=false;
    std::uint64_t process=0,ordinal=0,draw_sequence=0,sequence=0;
    std::uint32_t scene=0,target=0;
    std::int32_t slot=-1;
    unsigned completed_options=0;
    std::array<AudioOptionsEntryReceipt,8> option_returns{};
    NativeLoadSlotPlan plan;
    OwnedSelectedProgressImage owned;
    hp1_native::gameplay::ProgressState typed;
    hp1_native::gameplay::ProgressAllocation allocation;
};
}
