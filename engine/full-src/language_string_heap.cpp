#include "language_string_heap.h"
#include <algorithm>
#include <fstream>
#include <limits>
#include <new>
#include <utility>
namespace hp1native {
bool shares_front_end_heap_identity(const OwnedFrontEndHeap&,const OwnedFrontEndHeap&) noexcept;
struct LanguageStringHeapAccess {
    static bool ready(const LanguageStringHeapProfile& p){return p.ready_;}
    static const auto& heap(const LanguageStringHeapProfile& p){return p.heap_;}
    static const auto& names(const LanguageStringHeapProfile& p){return p.names_;}
    static auto& state(OwnedLanguageStringHeap& s)noexcept{return s.state_;}
    static auto& witness(OwnedLanguageStringHeap& s)noexcept{return s.heap_witness_;}
};
namespace {bool fail(std::string& error,const char* message){error=message;return false;}}
bool prepare_language_string_heap(const std::filesystem::path& gam,LanguageStringHeapProfile& out,std::string& error){
    LanguageStringHeapProfile next;
    if(!prepare_front_end_heap(gam,next.heap_,error))return false;
    try {
        std::ifstream file(gam,std::ios::binary);file.seekg(0x77A24-0xF800);
        for(auto& name:next.names_){
            std::array<char,20> row{};
            if(!file.read(row.data(),row.size()))return fail(error,"Language selector source table unavailable");
            const auto end=std::find(row.begin(),row.end(),'\0');
            if(end==row.end())return fail(error,"Language selector source name unterminated");
            name.assign(row.begin(),end);
        }
        next.ready_=true;out=std::move(next);error.clear();return true;
    }catch(const std::bad_alloc&){return fail(error,"Language source profile allocation refused");}
}
bool execute_language_strings_cold(const LanguageStringHeapProfile& p,const LanguageStringColdCall& c,
    const std::filesystem::path& archive_root,OwnedFrontEndHeap& heap,OwnedLanguageStringHeap& out,std::string& error){
    error.clear();const auto& hs=heap.snapshot();const auto& old=out.snapshot();
    const bool forced=c.mode_known&&c.mode==11;
    if(!LanguageStringHeapAccess::ready(p)||!hs.known||hs.execution_stopped||!c.mode_known||
       (!forced&&(!c.load_gate_known||c.load_gate!=2||!c.selector_known||c.selector>=3))||
       !c.generation||c.generation<=old.generation||c.heap_generation!=hs.generation||!c.sequence||
       c.sequence<=hs.last_sequence||c.sequence<=old.last_sequence||
       c.sequence>std::numeric_limits<std::uint64_t>::max()-204||!c.max_owned_bytes)
        return fail(error,"Language194AC cold branch/current heap/caller order unavailable");
    try {
        LanguageStringHeapSnapshot next;next.selector=forced?0:c.selector;
        next.file_name=LanguageStringHeapAccess::names(p)[next.selector];
        hp1_native::text::GameStringsError parse_error;
        if(hp1_native::text::load_game_strings(archive_root/next.file_name,next.strings,&parse_error)!=
           hp1_native::text::GameStringsStatus::Ok)return fail(error,"Language204-record file adapter refused input");
        std::uint64_t size=816;
        for(const auto& entry:next.strings.entries)size+=std::uint64_t(entry.payload_bytes)*2;
        if(size>c.max_owned_bytes||size>std::numeric_limits<std::uint32_t>::max())
            return fail(error,"Language owned byte budget refused");
        next.bytes.resize(static_cast<std::size_t>(size));next.byte_known.resize(next.bytes.size(),0);
        auto next_heap=heap;
        FrontEndHeapCall allocation;allocation.observed=true;allocation.source_address=0x107D4;
        allocation.generation=c.heap_generation;allocation.sequence=c.sequence;allocation.argument=816;
        FrontEndHeapResult returned;
        if(!execute_front_end_heap(LanguageStringHeapAccess::heap(p),allocation,next_heap,returned,error))return false;
        next.table_base=returned.value;
        if(std::uint64_t(next.table_base)+size>std::numeric_limits<std::uint32_t>::max())
            return fail(error,"Language owned source coordinate wraps");
        auto store=[&](std::uint32_t pc,std::uint32_t address,std::uint32_t value,unsigned width=4){
            next.writes.push_back({pc,address,value,width});};
        if(forced)store(0x19464,0x7BA48,2,1);
        store(0x194B0,0x7BA48,1,1);store(0x194B8,0x7BA3C,0);
        store(0x194D4,0x7D350,next.table_base);next.raw_byte_sum=816;store(0x194E0,0x7BA3C,816);
        for(std::size_t i=0;i<next.strings.entries.size();++i){
            const auto& entry=next.strings.entries[i];allocation.sequence=c.sequence+i+1;
            allocation.argument=entry.payload_bytes*2;
            if(!execute_front_end_heap(LanguageStringHeapAccess::heap(p),allocation,next_heap,returned,error))return false;
            const auto offset=std::size_t(returned.value-next.table_base);
            if(offset>next.bytes.size()||allocation.argument>next.bytes.size()-offset)
                return fail(error,"Language actual allocation differs from owned layout");
            next.pointers[i]=returned.value;next.raw_byte_sum+=allocation.argument;
            store(0x19520,0x7BA3C,next.raw_byte_sum);
            for(std::size_t j=0;j<entry.glyphs.size();++j){
                const auto value=entry.glyphs[j];next.bytes[offset+j*2]=std::uint8_t(value);
                next.bytes[offset+j*2+1]=std::uint8_t(value>>8);next.byte_known[offset+j*2]=next.byte_known[offset+j*2+1]=1;
            }
            for(unsigned j=0;j<4;++j){next.bytes[i*4+j]=std::uint8_t(returned.value>>(j*8));next.byte_known[i*4+j]=1;}
            store(0x19540,next.table_base+static_cast<std::uint32_t>(i*4),returned.value);
        }
        next.known=true;next.load_gate_known=true;next.load_gate=1;
        next.generation=c.generation;next.heap_generation=c.heap_generation;
        next.last_sequence=allocation.sequence;next.heap_frontier=next_heap.snapshot().frontier;
        OwnedLanguageStringHeap published;LanguageStringHeapAccess::state(published)=std::move(next);
        LanguageStringHeapAccess::witness(published)=next_heap;
        static_assert(noexcept(heap=std::move(next_heap)),"Heap publication must not throw");
        static_assert(noexcept(out=std::move(published)),"Language owner publication must not throw");
        heap=std::move(next_heap);out=std::move(published);return true;
    }catch(const std::bad_alloc&){return fail(error,"Language cold native allocation refused");}
}
bool execute_language_strings_retained(const LanguageStringHeapProfile& p,const LanguageStringColdCall& c,
    OwnedFrontEndHeap& heap,OwnedLanguageStringHeap& language,std::string& error){
    error.clear();const auto& hs=heap.snapshot();const auto& old=language.snapshot();
    if(!LanguageStringHeapAccess::ready(p)||!hs.known||hs.execution_stopped||!old.known||
       !old.load_gate_known||!c.mode_known||c.mode==11||!c.load_gate_known||
       c.load_gate==2||!c.generation||c.generation<=old.generation||
       c.heap_generation!=hs.generation||old.heap_generation!=hs.generation||
       !c.sequence||c.sequence<=hs.last_sequence||c.sequence<=old.last_sequence||
       !shares_front_end_heap_identity(LanguageStringHeapAccess::witness(language),heap))
        return fail(error,"Language19418 retained branch requires current same-heap language/gate/order");
    try{
        auto next_heap=heap;auto next=old;
        if(c.load_gate==1){
            FrontEndHeapCall call;call.observed=true;call.source_address=0x107d4;
            call.generation=c.heap_generation;call.sequence=c.sequence;call.argument=old.raw_byte_sum;
            FrontEndHeapResult reserved;
            if(!execute_front_end_heap(LanguageStringHeapAccess::heap(p),call,next_heap,reserved,error))return false;
            // Reservation must cover the existing image at its original address.
            // This refuses an unsafe native owner; it invents no source branch.
            if(reserved.value!=old.table_base||next_heap.snapshot().frontier!=old.heap_frontier)
                return fail(error,"Language19494 reservation does not cover retained original image");
        }else if(hs.frontier<old.heap_frontier){
            return fail(error,"Language19418 no-load branch lacks retained reserved backing");
        }
        // The call supplies the current observed gate. Other original producers
        // may have changed it since the previous language invocation; this is
        // an observation, not a19418 source store.
        next.load_gate=c.load_gate;next.load_gate_known=true;
        next.writes.clear();next.generation=c.generation;next.last_sequence=c.sequence;
        OwnedLanguageStringHeap published;LanguageStringHeapAccess::state(published)=std::move(next);
        LanguageStringHeapAccess::witness(published)=next_heap;
        heap=std::move(next_heap);language=std::move(published);return true;
    }catch(const std::bad_alloc&){return fail(error,"Language retained native publication allocation refused");}
}
}
