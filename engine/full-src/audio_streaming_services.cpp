#include "audio_streaming_services.h"
#include <limits>
#include <new>
namespace hp1native {
struct AudioStreamingServicesAccess {
    static bool ready(const AudioStreamingServicesProfile& p){return p.ready_;}
    static const auto& heap(const AudioStreamingServicesProfile& p){return p.heap_;}
    static const auto& arena(const AudioStreamingServicesProfile& p){return p.arena_;}
    static auto& tail(OwnedAudioServiceTail& o){return o.state_;}
    static auto& state(OwnedAudioStreamingServices& o){return o.state_;}
};
namespace {
bool fail(std::string& e,const char* s){e=s;return false;}
bool backing(std::uint32_t address,std::size_t size){
    const auto segment=address&0xE0000000u;
    return address&&(address&3u)==0&&(segment==0||segment==0x80000000u||segment==0xA0000000u)&&
        std::uint64_t(address&0x1FFFFFFFu)+size<=0x200000;
}
void store(AudioEngineRegion& r,std::size_t at,std::uint32_t value,std::uint32_t pc,AudioStreamingServicesSnapshot& n){
    for(unsigned i=0;i<4;++i){r.bytes[at+i]=std::uint8_t(value>>(8*i));r.known[at+i]=1;}
    n.writes.push_back({pc,r.coordinate+std::uint32_t(at),value});
}
}
bool prepare_audio_streaming_services(const std::filesystem::path& gam,AudioStreamingServicesProfile& out,std::string& e){
    AudioStreamingServicesProfile next;
    if(!prepare_front_end_heap(gam,next.heap_,e)||!prepare_audio_address_arena(gam,next.arena_,e))return false;
    next.ready_=true;out=next;return true;
}
bool execute_audio_streaming_services(const AudioStreamingServicesProfile& p,const AudioStreamingServicesCall& c,
    OwnedAudioServiceTail& tail,OwnedFrontEndHeap& heap,OwnedAudioAddressArena& arena,OwnedAudioStreamingServices& out,std::string& e){
    e.clear();const auto& ts=tail.snapshot();const auto& hs=heap.snapshot();const auto& as=arena.snapshot();
    if(!AudioStreamingServicesAccess::ready(p)||!c.actual4A4A0_entry_observed||!c.current_global_engine_binding_observed||
        !c.exclusive_current_heap_arena_engine_observed||!ts.known||!ts.returned||!hs.known||hs.execution_stopped||!as.known||
        !c.generation||c.generation<=out.snapshot().generation||c.tail_generation!=ts.generation||c.heap_generation!=hs.generation||
        c.arena_generation!=as.generation||as.descriptor_coordinate!=0x7879C||c.count>64||
        !c.sequence||c.sequence<=ts.last_sequence||c.sequence<=hs.last_sequence||c.sequence<=as.last_sequence||
        c.sequence<=out.snapshot().last_sequence||c.sequence>std::numeric_limits<std::uint64_t>::max()-(1u+2u*c.count)||
        ts.engine.bytes.size()!=0x160||ts.engine.known.size()!=0x160||!backing(ts.engine.coordinate,0x160)||
        (c.caller_address!=0&&c.caller_address!=0x4A6DC)||
        (c.caller_address==0x4A6DC&&(c.count!=2||c.outer_caller_address!=0x4C580)))
        return fail(e,"Audio streaming services current private engine/heap/arena/caller/order unavailable");
    try{
        auto nh=heap;auto na=arena;auto nt=ts;AudioStreamingServicesSnapshot n;
        n.engine=ts.engine;n.count=c.count;n.generation=c.generation;n.tail_generation=c.tail_generation;
        n.heap_generation=c.heap_generation;n.arena_generation=c.arena_generation;n.last_sequence=c.sequence;
        n.caller_address=c.caller_address;n.outer_caller_address=c.outer_caller_address;
        store(n.engine,0x98,0,0x4A4C4,n);n.return_value=n.engine.coordinate;
        if(c.count){
            FrontEndHeapCall call;call.observed=true;call.source_address=0x107D4;call.argument=104u*c.count;
            call.generation=c.heap_generation;call.sequence=c.sequence;FrontEndHeapResult result;
            if(!execute_front_end_heap(AudioStreamingServicesAccess::heap(p),call,nh,result,e))return false;
            n.return_value=result.value;store(n.engine,0x98,result.value,0x4A4E8,n);
            if(!result.value)n.source_allocation_failed=true;
            else{
                if(!backing(result.value,104u*c.count))return fail(e,"Audio streaming record RAM backing: modern atomic refusal");
                n.records.coordinate=result.value;n.records.bytes.resize(104u*c.count);n.records.known.resize(104u*c.count);
                for(std::uint32_t i=0;i<c.count;++i){
                    const auto at=std::size_t(i)*104;
                    store(n.records,at+4,i,0x4A510,n);store(n.records,at+8,0,0x4A520,n);store(n.records,at,0,0x4A530,n);
                    store(n.records,at+0x4C,0x8000,0x4A540,n);store(n.records,at+0x50,0x4000,0x4A554,n);
                    call.source_address=0x10854;call.argument=0x8000;call.alignment=0x40;call.sequence=c.sequence+1u+2u*i;
                    if(!execute_front_end_heap(AudioStreamingServicesAccess::heap(p),call,nh,result,e))return false;
                    n.last_sequence=call.sequence;n.return_value=result.value;
                    if(!result.value){n.source_allocation_failed=true;break;}
                    if(!backing(result.value,0x8000))return fail(e,"Audio streaming source buffer RAM backing: modern atomic refusal");
                    AudioEngineRegion buffer;buffer.coordinate=result.value;buffer.bytes.resize(0x8000);buffer.known.resize(0x8000);
                    n.buffers.push_back(std::move(buffer));store(n.records,at+0x54,result.value,0x4A580,n);
                    AudioAddressArenaCall reserve;reserve.observed=true;reserve.source_address=0x46B88;
                    reserve.descriptor_coordinate=0x7879C;reserve.argument=0x8000;reserve.generation=c.arena_generation;
                    reserve.sequence=c.sequence+2u+2u*i;AudioAddressArenaResult got;
                    if(!execute_audio_address_arena(AudioStreamingServicesAccess::arena(p),reserve,na,got,e))return false;
                    n.last_sequence=reserve.sequence;n.return_value=got.value;n.source_loop_index=i+1;
                    if(!got.value){n.source_allocation_failed=true;break;}
                    store(n.records,at+0x58,got.value,0x4A5A4,n);n.completed_services=i+1;
                    n.return_value=(i+1<c.count)?1u:0u;
                }
            }
        }
        n.known=true;n.returned=true;n.next_source_address=c.caller_address?0x4A6E4:0;
        nt.engine=n.engine;nt.last_sequence=n.last_sequence;
        heap=std::move(nh);arena=std::move(na);AudioStreamingServicesAccess::tail(tail)=std::move(nt);
        AudioStreamingServicesAccess::state(out)=std::move(n);return true;
    }catch(const std::bad_alloc&){return fail(e,"Audio streaming services native storage allocation refused");}
}
bool resume_audio_engine_after_streaming_services(const AudioStreamingServicesProfile& p,std::uint64_t sequence,
    OwnedAudioServiceTail& tail,const OwnedFrontEndHeap& heap,const OwnedAudioAddressArena& arena,OwnedAudioStreamingServices& services,std::string& e){
    e.clear();const auto& s=services.snapshot();const auto& t=tail.snapshot();
    if(!AudioStreamingServicesAccess::ready(p)||!s.known||!s.returned||s.caller_resumed||s.caller_address!=0x4A6DC||
        s.outer_caller_address!=0x4C580||s.count!=2||s.tail_generation!=t.generation||
        s.heap_generation!=heap.snapshot().generation||s.arena_generation!=arena.snapshot().generation||
        t.engine.coordinate!=s.engine.coordinate||t.engine.bytes!=s.engine.bytes||t.engine.known!=s.engine.known||
        !sequence||sequence<=s.last_sequence||sequence<=t.last_sequence||sequence<=heap.snapshot().last_sequence||sequence<=arena.snapshot().last_sequence)
        return fail(e,"Audio engine real private streaming-helper return unavailable");
    try{
        auto n=s;auto nt=t;store(n.engine,0xAC,60,0x4A6EC,n);store(n.engine,0xA8,0,0x4A6F0,n);
        n.caller_resumed=true;n.return_value=60;n.next_source_address=0x4C588;n.last_sequence=sequence;
        nt.engine=n.engine;nt.last_sequence=sequence;
        AudioStreamingServicesAccess::tail(tail)=std::move(nt);AudioStreamingServicesAccess::state(services)=std::move(n);return true;
    }catch(const std::bad_alloc&){return fail(e,"Audio engine caller continuation native storage refused");}
}
bool execute_audio_bank_headers_after_engine(const AudioBankHeadersProfile& profile,std::uint64_t generation,
    std::uint64_t sequence,const OwnedAudioServiceTail& tail,OwnedFrontEndHeap& heap,OwnedAudioStreamingServices& services,
    OwnedAudioBankHeaders& headers,std::string& e){
    e.clear();const auto& s=services.snapshot();const auto& t=tail.snapshot();
    if(!s.known||!s.caller_resumed||s.headers_factory_executed||s.next_source_address!=0x4C588||
        s.tail_generation!=t.generation||s.heap_generation!=heap.snapshot().generation||
        s.engine.coordinate!=t.engine.coordinate||s.engine.bytes!=t.engine.bytes||s.engine.known!=t.engine.known||
        !sequence||sequence<=s.last_sequence||sequence<=t.last_sequence||sequence<=heap.snapshot().last_sequence)
        return fail(e,"Audio bank headers genuine private engine caller continuation unavailable");
    try{
        auto n=s;auto nh=heap;auto nb=headers;
        AudioBankHeadersCall call;call.actual4C588_entry_observed=call.caller4C580_return_observed=call.exclusive_current_heap_and_table_observed=true;
        call.generation=generation;call.heap_generation=s.heap_generation;call.sequence=sequence;
        if(!execute_audio_bank_headers(profile,call,nh,nb,e))return false;
        n.headers_factory_executed=true;n.next_source_address=0x4C5C0;n.last_sequence=nb.snapshot().last_sequence;
        heap=std::move(nh);headers=std::move(nb);AudioStreamingServicesAccess::state(services)=std::move(n);return true;
    }catch(const std::bad_alloc&){return fail(e,"Audio bank header caller native storage refused");}
}
}
