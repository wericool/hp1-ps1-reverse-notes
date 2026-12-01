#include "front_end_heap.h"
#include "native-heap-reservation-watch.h"
#include <mutex>
#include <algorithm>
#include <limits>
#include <atomic>
#include <fstream>
#include <iterator>
#include <new>
#include <vector>
namespace hp1native {
namespace {std::mutex reservation_mutex;NativeHeapReservationWatch* reservation_head=nullptr;}
struct FrontEndHeapAccess {
    static bool ready(const FrontEndHeapProfile& p){return p.ready_;}
    static auto& state(OwnedFrontEndHeap& h){return h.state_;}
    static auto& identity(OwnedFrontEndHeap& h){return h.identity_;}
    static bool same(const OwnedFrontEndHeap& a,const OwnedFrontEndHeap& b){return a.identity_&&a.identity_==b.identity_;}
    static void observe(const OwnedFrontEndHeap& heap,const FrontEndHeapSnapshot& before,const FrontEndHeapCall& call,const FrontEndHeapResult& result){
        std::lock_guard<std::mutex> lock(reservation_mutex);
        for(auto* w=reservation_head;w;w=w->next_){
            if(!same(heap,w->witness_))continue;
            auto& s=w->state_;const auto& after=heap.snapshot();
            if(s.calls==UINT64_MAX){s.bounded=false;continue;}++s.calls;
            if(before.generation!=s.generation||after.generation!=s.generation||before.lower!=s.lower||after.lower!=s.lower||before.upper!=s.upper||after.upper!=s.upper||
               before.frontier<s.lower||before.frontier>s.upper||after.frontier<s.lower||after.frontier>s.upper||after.execution_stopped)s.bounded=false;
            s.peak_frontier=std::max(s.peak_frontier,std::max(before.frontier,after.frontier));
            const bool allocation=call.source_address==0x10780||call.source_address==0x107D4||call.source_address==0x10854;
            if(allocation){
                if(s.allocations==UINT64_MAX)s.bounded=false;else ++s.allocations;
                const auto end=std::uint64_t(before.frontier)+result.advance;
                if(end!=after.frontier||end>s.upper||std::uint64_t(call.argument)+3>UINT32_MAX||result.division_break)s.bounded=false;
            }else if((call.source_address==0x107A0||call.source_address==0x1082C)&&!result.value&&after.frontier<before.frontier){
                if(s.rewinds==UINT64_MAX)s.bounded=false;else ++s.rewinds;
            }
        }
    }
};
NativeHeapReservationWatch::~NativeHeapReservationWatch(){stop();}
bool NativeHeapReservationWatch::begin(const OwnedFrontEndHeap& heap,std::string& error){
    std::lock_guard<std::mutex> lock(reservation_mutex);const auto& h=heap.snapshot();
    if(active_||!h.known||h.execution_stopped||!h.generation||!h.last_sequence||h.lower>h.frontier||h.frontier>h.upper||!FrontEndHeapAccess::same(heap,heap)){
        error="Heap reservation watch requires unused scope and actual bounded source heap identity";return false;
    }
    witness_=heap;state_={};state_.known=state_.bounded=true;state_.generation=h.generation;state_.lower=h.lower;state_.upper=h.upper;
    state_.initial_frontier=state_.peak_frontier=h.frontier;next_=reservation_head;reservation_head=this;active_=true;error.clear();return true;
}
void NativeHeapReservationWatch::stop(){
    std::lock_guard<std::mutex> lock(reservation_mutex);if(!active_)return;
    auto** link=&reservation_head;while(*link&&*link!=this)link=&(*link)->next_;
    if(*link){*link=next_;}
    active_=false;next_=nullptr;
}
NativeHeapReservationSnapshot NativeHeapReservationWatch::snapshot()const{std::lock_guard<std::mutex> lock(reservation_mutex);return state_;}
bool NativeHeapReservationWatch::untouched_above_reservations(const OwnedFrontEndHeap& heap,std::uint32_t address,unsigned bytes)const{
    std::lock_guard<std::mutex> lock(reservation_mutex);
    return active_&&FrontEndHeapAccess::same(heap,witness_)&&heap.snapshot().known&&!heap.snapshot().execution_stopped&&heap.snapshot().generation==state_.generation&&state_.known&&state_.bounded&&bytes&&address>=state_.peak_frontier&&address>=state_.lower&&std::uint64_t(address)+bytes<=state_.upper;
}
bool shares_front_end_heap_identity(const OwnedFrontEndHeap& a,const OwnedFrontEndHeap& b) noexcept{return FrontEndHeapAccess::same(a,b);}
bool publish_front_end_heap_transaction(const FrontEndHeapProfile& profile,const OwnedFrontEndHeap& before,
    std::uint64_t sequence,OwnedFrontEndHeap& candidate,std::string& error){
    const auto& old=before.snapshot();const auto& next=candidate.snapshot();
    if(!FrontEndHeapAccess::ready(profile)||!FrontEndHeapAccess::same(before,candidate)||!old.known||!next.known||
       old.generation!=next.generation||old.lower!=next.lower||old.upper!=next.upper||old.execution_stopped||next.execution_stopped||
       sequence<=old.last_sequence||next.last_sequence<old.last_sequence){error="Heap transaction current identity/generation/order unavailable";return false;}
    FrontEndHeapAccess::state(candidate).last_sequence=sequence;error.clear();return true;
}
namespace {
std::atomic<std::uint64_t> next_identity{1};
bool fail(std::string& error,const char* message){error=message;return false;}
}
bool prepare_front_end_heap(const std::filesystem::path& path,FrontEndHeapProfile& out,std::string& error){
    error.clear();try{
        std::ifstream file(path,std::ios::binary);
        if(!file){return fail(error,"Front-end heap original source unavailable");}
        const std::vector<std::uint8_t> bytes((std::istreambuf_iterator<char>(file)),{});
        std::uint64_t hash=14695981039346656037ULL;
        for(auto byte:bytes){hash=(hash^byte)*1099511628211ULL;}
        if(bytes.size()!=0x69800||hash!=0x01AC5FBD8197D1C9ULL){return fail(error,"Front-end heap Europe source differs");}
        FrontEndHeapProfile next;next.ready_=true;out=next;return true;
    }catch(const std::bad_alloc&){return fail(error,"Front-end heap source host allocation refused");}
}
bool initialize_front_end_heap(const FrontEndHeapProfile& profile,const FrontEndHeapInitializeCall& call,
    OwnedFrontEndHeap& heap,std::uint32_t& returned,std::string& error){
    error.clear();const auto& old=heap.snapshot();
    if(!FrontEndHeapAccess::ready(profile)||!call.observed||!call.base_word_observed||call.source_address!=0x10750||
        !call.generation||call.generation<=old.generation||!call.sequence||call.sequence<=old.last_sequence){
        return fail(error,"Front-end heap initialization source/base/order unavailable");
    }
    // This is10750's mask, not the usual PS1 physical-address mask.
    FrontEndHeapSnapshot next;next.known=true;next.lower=call.base_word&0x07FFFFFFu;
    next.upper=0x001FE000;next.frontier=next.lower;
    next.generation=call.generation;next.last_sequence=call.sequence;
    const auto identity=next_identity.fetch_add(1);
    if(!identity){return fail(error,"Front-end heap native identity exhausted");}
    FrontEndHeapAccess::state(heap)=next;FrontEndHeapAccess::identity(heap)=identity;
    returned=next.lower;return true;
}
bool execute_front_end_heap(const FrontEndHeapProfile& profile,const FrontEndHeapCall& call,
    OwnedFrontEndHeap& heap,FrontEndHeapResult& out,std::string& error){
    error.clear();const auto& old=heap.snapshot();
    if(!FrontEndHeapAccess::ready(profile)||!old.known||old.execution_stopped||!call.observed||call.generation!=old.generation||
        !call.sequence||call.sequence<=old.last_sequence){return fail(error,"Front-end heap source/generation/order unavailable");}
    if((call.source_address==0x10780||call.source_address==0x10794||call.source_address==0x107A0)&&
        call.descriptor_address!=0x78B04){return fail(error,"Front-end heap direct descriptor binding unavailable");}
    auto next=old;FrontEndHeapResult result;
    switch(call.source_address){
    case 0x10780:
        result.value=old.frontier;result.advance=call.argument;
        next.frontier=old.frontier+result.advance;break;
    case 0x107D4:
        result.value=old.frontier;result.advance=(call.argument+3u)&0xFFFFFFFCu;
        next.frontier=old.frontier+result.advance;break;
    case 0x10854:
        result.advance=((call.argument+3u)&0xFFFFFFFCu)+call.alignment;
        next.frontier=old.frontier+result.advance;
        // The original allocation has already occurred before BREAK1088C.
        // No normal return value is available for a zero alignment.
        if(!call.alignment){result.division_break=true;next.execution_stopped=true;}
        else{result.value=old.frontier+call.alignment-(old.frontier%call.alignment);}
        break;
    case 0x10794: case 0x10804:
        result.value=old.frontier;break;
    case 0x107A0: case 0x1082C:
        result.value=(call.argument<old.lower||old.upper<call.argument)?1u:0u;
        if(!result.value){next.frontier=call.argument;}break;
    default:return fail(error,"Front-end heap leaf not qualified");
    }
    // Sequence is native provenance bookkeeping; getters/rejected setters do
    // not write original descriptor words. No payload is changed by rewind.
    next.last_sequence=call.sequence;
    const auto before=old;FrontEndHeapAccess::state(heap)=next;out=result;
    FrontEndHeapAccess::observe(heap,before,call,result);return true;
}
void invalidate_front_end_heap(OwnedFrontEndHeap& heap) noexcept{
    FrontEndHeapAccess::state(heap).known=false;
}
}
