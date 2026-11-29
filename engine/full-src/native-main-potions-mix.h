#pragma once
#include "native-pc-session.h"
#include <fstream>
namespace hp1native {
// Test input only. The displayed symbols are the SAME live source buffers
// used by M134 script21 words1187..1208. No source state is written.
class NativeMainPotionsMix {
    std::ofstream trace_;std::optional<std::uint64_t> last_,success_;unsigned mask_=0,presses_=0;
    bool release_=false;
public:
    NativeMainPotionsMix(const std::filesystem::path& out,bool enabled){if(enabled){trace_.open(out/"potions-mix.csv");if(!trace_)throw std::runtime_error("Potions mix trace unavailable");trace_<<"update,cursor,phase,ingredients,index,timer,offset,expected,input\n";}}
    bool done()const noexcept{return success_&&last_&&*last_>=*success_+600;}
    unsigned input(const NativePcSession& session,const std::filesystem::path& gam){
        const auto u=session.completed_frames();if(last_==u)return mask_;last_=u;mask_=0;
        if(!u||done())return 0;
        const auto* w=session.world();if(!w||!w->entry()||w->entry()->filename!="T1L3M004.WAD")throw std::runtime_error("Potions mix requires actual M134");
        NativeActorVmSnapshot a;std::string error;
        if(!w->snapshot_actor_vm(gam,48,a,error)||a.entry.script_index!=21||a.state.local_count!=26||a.script_words.size()<1347||a.script_words[1170]!=0x00410007u||a.script_words[1207]!=0x1afu)throw std::runtime_error("Original Potions symbol owner unavailable: "+error);
        const auto phase=a.script_words[105],ingredients=a.script_words[107];const auto& v=a.state;
        const auto index=v.locals[4]>>12;std::uint32_t expected=0;
        if(phase==6*4096&&!success_){success_=u;std::cout<<"PC_MAIN_POTIONS_MIX_SUCCESS update="<<u<<" phase=6 original_success_return=1 input_presses="<<presses_<<" source_fields_forced=0\n";}
        if(release_)release_=false;
        else if(!success_&&phase>=5*4096&&phase<10*4096&&v.locals[6]>0&&ingredients<10*4096&&v.cursor==1080&&index>=0&&index<3){
            const auto* arena=w->actor_arena();const auto* refs=w->word_arena_references();
            const auto read=[&](unsigned local,unsigned word){
                using hp1_native::gameplay::ValueKind;
                const auto token=v.locals[local];if(!arena||!refs||!arena->known||refs->world_generation!=arena->generation||v.local_kind[local]!=ValueKind::WordArenaBufferReference||v.local_script[local]!=word_arena_reference_origin||token<=0||std::size_t(token)>refs->handles.size())throw std::runtime_error("Potions symbol buffer owner unavailable");
                const auto& h=refs->handles[std::size_t(token)-1];if(h.released||!h.allocation.present||h.allocation.generation!=arena->generation||(h.encoded_offset&4095u)||std::uint64_t(h.encoded_offset>>12)+word>=h.buffer.words())throw std::runtime_error("Potions symbol buffer extent/lifetime differs");
                const auto address=std::uint64_t(h.buffer.raw_coordinate())+(h.encoded_offset>>10)+4*word;if(address<arena->base||address+4>std::uint64_t(arena->base)+arena->bytes.size())throw std::runtime_error("Potions symbol backing unavailable");
                const auto at=std::size_t(address-arena->base);std::uint32_t result=0;for(unsigned j=0;j<4;++j){if(arena->byte_known[at+j]!=1)throw std::runtime_error("Potions symbol unknown");result|=std::uint32_t(arena->bytes[at+j])<<(8*j);}return result;
            };
            const auto symbol=read(3,unsigned(index));if(symbol%4096||symbol/4096>=4)throw std::runtime_error("Potions displayed symbol outside actual table");
            expected=read(5,symbol/4096);
            if(expected==0x8000)mask_=1u<<4;else if(expected==0x4000)mask_=1u<<5;else if(expected==0x2000)mask_=1u<<6;else if(expected==0x1000)mask_=1u<<7;else throw std::runtime_error("Potions source button not mapped");
            release_=true;++presses_;
        }
        trace_<<u<<','<<v.cursor<<','<<phase/4096<<','<<ingredients/4096<<','<<index<<','<<v.locals[6]/4096<<','<<v.locals[9]<<','<<expected<<','<<mask_<<'\n';trace_.flush();
        if(u>5000)throw std::runtime_error("Potions original input budget reached; retain state");
        return mask_;
    }
};
}
