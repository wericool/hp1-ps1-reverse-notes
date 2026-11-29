#include "audio_engine_bootstrap.h"
#include <new>
#include <limits>
namespace hp1native {
struct AudioEngineBootstrapAccess {
    static bool ready(const AudioEngineBootstrapProfile& p){return p.ready_;}
    static const auto& heap(const AudioEngineBootstrapProfile& p){return p.heap_;}
    static auto& state(OwnedAudioEngineBootstrap& o){return o.state_;}
};
namespace {
bool fail(std::string& e,const char* s){e=s;return false;}
bool backing(std::uint32_t address,std::uint32_t size){
    const auto segment=address&0xE0000000u;
    return address&&(address&3u)==0&&(segment==0||segment==0x80000000u||segment==0xA0000000u)&&
        std::uint64_t(address&0x1FFFFFFFu)+size<=0x200000;
}
void store(AudioEngineRegion& region,std::size_t at,std::uint32_t value){
    for(unsigned i=0;i<4;++i){region.bytes[at+i]=std::uint8_t(value>>(8*i));region.known[at+i]=1;}
}
}
bool prepare_audio_engine_bootstrap(const std::filesystem::path& gam,AudioEngineBootstrapProfile& out,std::string& error){
    AudioEngineBootstrapProfile next;if(!prepare_front_end_heap(gam,next.heap_,error)){return false;}
    next.ready_=true;out=next;return true;
}
bool execute_audio_engine_bootstrap(const AudioEngineBootstrapProfile& p,const AudioEngineBootstrapCall& c,
    OwnedFrontEndHeap& heap,OwnedAudioEngineBootstrap& engine,std::string& error){
    error.clear();const auto& hs=heap.snapshot();const auto& old=engine.snapshot();
    if(!AudioEngineBootstrapAccess::ready(p)||!c.observed||!c.platform_return_observed||!c.engine_slot_null_observed||
        !c.caller_config_producer_observed||c.source_address!=0x4A5F0||c.caller_address!=0x4C580||
        !hs.known||hs.execution_stopped||!c.generation||c.generation<=old.generation||
        c.heap_generation!=hs.generation||!c.sequence||c.sequence<=hs.last_sequence||c.sequence<=old.last_sequence||
        c.sequence==std::numeric_limits<std::uint64_t>::max()){
        return fail(error,"Audio engine actual fresh constructor/caller/platform/heap/order unavailable");}
    try{
        auto next_heap=heap;AudioEngineBootstrapSnapshot next;next.generation=c.generation;
        next.heap_generation=c.heap_generation;next.last_sequence=c.sequence+1;
        FrontEndHeapCall call;call.observed=true;call.source_address=0x107D4;call.generation=c.heap_generation;
        call.sequence=c.sequence;call.argument=0x160;FrontEndHeapResult first;
        if(!execute_front_end_heap(AudioEngineBootstrapAccess::heap(p),call,next_heap,first,error)){return false;}
        if(!backing(first.value,0x160)){return fail(error,"Audio engine record RAM/NULL: modern atomic refusal");}
        next.engine.coordinate=first.value;next.engine.bytes.resize(0x160);next.engine.known.resize(0x160);
        store(next.engine,0xC0,0x1000);store(next.engine,0xB8,0x1000);store(next.engine,0xBC,0);store(next.engine,0x90,0);
        store(next.engine,0xA0,0x80000000u);store(next.engine,0x9C,1);next.engine_coordinate=first.value;
        store(next.engine,0xB4,0);store(next.engine,0x94,2);
        for(unsigned i=0;i<3;++i){store(next.engine,0xE0+0x24*i,0);}
        call.sequence++;call.argument=0x700;FrontEndHeapResult second;
        if(!execute_front_end_heap(AudioEngineBootstrapAccess::heap(p),call,next_heap,second,error)){return false;}
        if(!backing(second.value,0x700)){return fail(error,"Audio engine ring RAM/NULL: modern atomic refusal");}
        next.ring.coordinate=second.value;next.ring.bytes.resize(0x700);next.ring.known.resize(0x700);
        store(next.engine,0x158,second.value);store(next.engine,0x15C,second.value);
        for(auto at:{0xCCu,0xC8u,0xD4u,0xD8u}){store(next.engine,at,0);}store(next.engine,0xC4,1);
        for(unsigned i=0;i<64;++i){const auto at=std::size_t(i)*0x1C;
            store(next.ring,at+0x18,0);store(next.ring,at+4,0);
            store(next.ring,at,second.value+(i==63?0:0x1C*(i+1)));
        }
        next.known=true;next.next_source_address=0x46B6C;
        next.pending_caller_address=0x4A6C4;next.pending_delay_address=0x4A6C8;next.pending_return_address=0x4A6CC;
        next.pending_arguments={0x7879C,0x1010,0x80000};
        heap=std::move(next_heap);AudioEngineBootstrapAccess::state(engine)=std::move(next);return true;
    }catch(const std::bad_alloc&){return fail(error,"Audio engine source region host allocation refused");}
}
}
