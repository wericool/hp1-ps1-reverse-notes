#include "audio_bank_headers.h"
#include <limits>
#include <new>
namespace hp1native {
struct AudioBankHeadersAccess {
    static bool ready(const AudioBankHeadersProfile& p){return p.ready_;}
    static const auto& heap(const AudioBankHeadersProfile& p){return p.heap_;}
    static auto& state(OwnedAudioBankHeaders& p){return p.state_;}
};
namespace {
bool fail(std::string& e,const char* s){e=s;return false;}
bool backing(std::uint32_t address){
    const auto segment=address&0xE0000000u;
    return address&&(address&3u)==0&&(segment==0||segment==0x80000000u||segment==0xA0000000u)&&
        std::uint64_t(address&0x1FFFFFFFu)+16u<=0x200000;
}
}
bool prepare_audio_bank_headers(const std::filesystem::path& gam,AudioBankHeadersProfile& out,std::string& e){
    AudioBankHeadersProfile next;if(!prepare_front_end_heap(gam,next.heap_,e))return false;
    next.ready_=true;out=next;return true;
}
bool execute_audio_bank_headers(const AudioBankHeadersProfile& p,const AudioBankHeadersCall& c,
    OwnedFrontEndHeap& heap,OwnedAudioBankHeaders& out,std::string& e){
    e.clear();const auto& hs=heap.snapshot();const auto& old=out.snapshot();
    if(!AudioBankHeadersAccess::ready(p)||!c.actual4C588_entry_observed||!c.caller4C580_return_observed||
        !c.exclusive_current_heap_and_table_observed||!hs.known||hs.execution_stopped||
        !c.generation||c.generation<=old.generation||c.heap_generation!=hs.generation||
        !c.sequence||c.sequence<=hs.last_sequence||c.sequence<=old.last_sequence||
        c.sequence>std::numeric_limits<std::uint64_t>::max()-4u)
        return fail(e,"Audio bank header actual caller return/heap/table/order unavailable");
    try{
        auto next_heap=heap;AudioBankHeadersSnapshot next;
        next.generation=c.generation;next.heap_generation=c.heap_generation;next.last_sequence=c.sequence+4u;
        next.table.coordinate=0x78884;next.table.bytes.resize(20);next.table.known.assign(20,1);
        for(unsigned i=0;i<5;++i){
            FrontEndHeapCall alloc;alloc.observed=true;alloc.source_address=0x107D4;alloc.argument=16;
            alloc.generation=c.heap_generation;alloc.sequence=c.sequence+i;FrontEndHeapResult result;
            if(!execute_front_end_heap(AudioBankHeadersAccess::heap(p),alloc,next_heap,result,e))return false;
            if(!backing(result.value))return fail(e,"Audio bank header RAM/NULL: modern atomic refusal");
            for(unsigned b=0;b<4;++b)next.table.bytes[i*4+b]=std::uint8_t(result.value>>(8*b));
            auto& header=next.headers[i];header.coordinate=result.value;
            header.bytes.assign(16,0);header.known.assign(16,1);
        }
        next.known=true;next.next_source_address=0x4C5C0;
        heap=std::move(next_heap);AudioBankHeadersAccess::state(out)=std::move(next);return true;
    }catch(const std::bad_alloc&){return fail(e,"Audio bank header host allocation refused");}
}
}
