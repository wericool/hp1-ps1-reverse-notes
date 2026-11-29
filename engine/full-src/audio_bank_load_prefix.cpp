#include "audio_bank_load_prefix.h"
#include "audio_menu_bank.h"
#include "front_end_heap_identity.h"
#include "audio_bank_table_detail.h"
#include <fstream>
#include <algorithm>
#include <iterator>
#include <limits>
#include <new>
namespace hp1native {
struct AudioBankLoadPrefixAccess {
    static bool ready(const AudioMenuBankProfile& p){return p.ready_;}
    static const auto& heap(const AudioMenuBankProfile& p){return p.heap_;}
    static auto& menu(OwnedAudioMenuBank& p){return p.state_;}
    static const auto& menu_heap(const OwnedAudioMenuBank& p){return p.return_heap_;}
    static auto& state(OwnedAudioMenuBank& p){return p.state_;}
    static auto& prefix_lifetime(OwnedAudioMenuBank& p){return p.sample_lifetime_;}
    static const auto& prefix_lifetime(const OwnedAudioMenuBank& p){return p.sample_lifetime_;}
    static bool ready(const AudioBankLoadPrefixProfile& p){return p.ready_;}
    static const auto& heap(const AudioBankLoadPrefixProfile& p){return p.heap_;}
    static auto& headers(OwnedAudioBankHeaders& p){return p.state_;}
    static auto& state(OwnedAudioBankLoadPrefix& p){return p.state_;}
    static auto& prefix_lifetime(OwnedAudioBankLoadPrefix& p){return p.sample_lifetime_;}
    static const auto& prefix_lifetime(const OwnedAudioBankLoadPrefix& p){return p.sample_lifetime_;}
    static auto& upload(OwnedAudioBankUploadEntry& p){return p.state_;}
    static auto& upload_lifetime(OwnedAudioBankUploadEntry& p){return p.sample_lifetime_;}
    static const auto& upload_lifetime(const OwnedAudioBankUploadEntry& p){return p.sample_lifetime_;}
    static auto& source(OwnedAudioSampleSource& p){return p.state_;}
    static auto& lifetime(OwnedAudioSampleSource& p){return p.borrow_lifetime_;}
    static auto& tail(OwnedAudioServiceTail& p){return p.state_;}
    static auto& services(OwnedAudioStreamingServices& p){return p.state_;}
};
namespace {
bool fail(std::string& e,const char* s){e=s;return false;}
bool span(const AudioEngineRegion& r,std::size_t at,std::size_t size){
    if(r.bytes.size()!=r.known.size()||at>r.bytes.size()||size>r.bytes.size()-at)return false;
    for(std::size_t i=at;i<at+size;++i)if(!r.known[i])return false;
    return true;
}
std::uint32_t word(const AudioEngineRegion& r,std::size_t at){
    return std::uint32_t(r.bytes[at])|(std::uint32_t(r.bytes[at+1])<<8)|
        (std::uint32_t(r.bytes[at+2])<<16)|(std::uint32_t(r.bytes[at+3])<<24);
}
void store(AudioEngineRegion& r,std::size_t at,std::uint32_t value){
    for(unsigned i=0;i<4;++i){r.bytes[at+i]=std::uint8_t(value>>(8*i));r.known[at+i]=1;}
}
bool backing(std::uint32_t address,std::size_t size){
    const auto segment=address&0xE0000000u;
    return address&&(address&3u)==0&&(segment==0||segment==0x80000000u||segment==0xA0000000u)&&
        std::uint64_t(address&0x1FFFFFFFu)+size<=0x200000;
}
}
bool prepare_audio_bank_load_prefix(const std::filesystem::path& gam,AudioBankLoadPrefixProfile& out,std::string& e){
    AudioBankLoadPrefixProfile next;if(!prepare_front_end_heap(gam,next.heap_,e))return false;
    next.ready_=true;out=next;return true;
}
static bool execute_audio_bank_load_prefix_impl(const AudioBankLoadPrefixProfile& p,const AudioBankLoadPrefixCall& c,
    const std::vector<std::uint8_t>& bytes,const AudioEngineBootstrapSnapshot& es,OwnedFrontEndHeap& heap,
    OwnedAudioBankHeaders& headers,OwnedAudioBankLoadPrefix& out,std::string& e){
    e.clear();const auto& hs=heap.snapshot();const auto& bs=headers.snapshot();
    if(!AudioBankLoadPrefixAccess::ready(p)||!c.actual17F30_entry_observed||!c.current_selected_archive_read_observed||
        !c.current_engine_binding_observed||!c.exclusive_heap_and_headers_observed||!hs.known||hs.execution_stopped||
        !bs.known||!es.known||!c.generation||c.generation<=out.snapshot().generation||
        c.heap_generation!=hs.generation||bs.heap_generation!=hs.generation||es.heap_generation!=hs.generation||
        c.headers_generation!=bs.generation||c.engine_generation!=es.generation||
        c.engine_coordinate!=es.engine_coordinate||!c.engine_coordinate||!c.sequence||
        c.sequence<=hs.last_sequence||c.sequence<=bs.last_sequence||c.sequence<=es.last_sequence||c.sequence<=out.snapshot().last_sequence||
        c.sequence==std::numeric_limits<std::uint64_t>::max())
        return fail(e,"Audio bank selected loader/current private heap/header/engine admission unavailable");
    try{
        AudioBankLoadPrefixSnapshot next;if(!parse_audio_bank_layout(bytes.data(),bytes.size(),next.original_layout,e))return false;
        auto next_heap=heap;auto next_headers=bs;
        FrontEndHeapCall alloc;alloc.observed=true;alloc.source_address=0x107D4;alloc.generation=c.heap_generation;
        alloc.sequence=c.sequence;alloc.argument=next.original_layout.declared_chunk_bytes;FrontEndHeapResult allocated;
        if(!execute_front_end_heap(AudioBankLoadPrefixAccess::heap(p),alloc,next_heap,allocated,e))return false;
        if(!backing(allocated.value,next.original_layout.declared_chunk.size()))return fail(e,"Audio bank declared read RAM bounds: modern atomic refusal");
        next.generation=c.generation;next.heap_generation=c.heap_generation;next.headers_generation=c.headers_generation;
        next.last_sequence=c.sequence;next.chunk.coordinate=allocated.value;
        next.chunk.bytes=next.original_layout.declared_chunk;next.chunk.known.assign(next.chunk.bytes.size(),1);
        next.writes.push_back({0x17F34,0x7918C,0});next.writes.push_back({0x17F58,0x79180,next.original_layout.flags});
        const auto& layout=next.original_layout;
        if(layout.auxiliary_count){
            const auto at=std::size_t(layout.auxiliary.offset);
            if(!span(next.chunk,at,12))return fail(e,"Audio bank auxiliary source header truncated");
            const auto mask=word(next.chunk,at+4);
            const auto base=next.chunk.coordinate+std::uint32_t(at);
            std::uint32_t payload=base+12u+(layout.auxiliary_count<<4),total=0;
            next.auxiliary_coordinate_known=true;next.auxiliary_coordinate=base;
            next.writes.push_back({0x4C99C,0x788A0,base});store(next.chunk,at,0);next.writes.push_back({0x4C9A0,base,0});
            std::size_t descriptor=at+12;
            for(unsigned bit=1;bit<16;++bit){if(!(mask&(1u<<bit)))continue;
                if(!span(next.chunk,descriptor,8))return fail(e,"Audio bank auxiliary selected record truncated");
                const auto count=word(next.chunk,descriptor+4),relative=word(next.chunk,descriptor);
                total+=count;store(next.chunk,descriptor,relative+payload);
                next.writes.push_back({0x4C9D8,next.chunk.coordinate+std::uint32_t(descriptor),relative+payload});
                descriptor+=16;
            }
            payload+=20u*total;store(next.chunk,at+8,payload);next.writes.push_back({0x4CA00,base+8u,payload});
        }
        if(layout.directory_count){
            const auto at=layout.directory.offset;const auto base=next.chunk.coordinate+at;
            auto& target=next_headers.headers[4];
            if(!span(next_headers.table,16,4)||word(next_headers.table,16)!=target.coordinate||!target.coordinate||!span(target,0,16))
                return fail(e,"Audio bank current fifth header pointer/storage unavailable");
            next.directory_coordinate_known=true;next.directory_coordinate=base;
            next.writes.push_back({0x4CC94,0x788A4,base});store(target,0,layout.directory_count);
            next.writes.push_back({0x4CC98,target.coordinate,layout.directory_count});store(target,12,base+8u);
            next.writes.push_back({0x4CC9C,target.coordinate+12u,base+8u});next_headers.last_sequence=c.sequence;
        }
        const auto* bank=&layout.banks[0];next.pending_caller_address=0x18050;
        if(!bank->source_upload_called){bank=&layout.banks[1];next.pending_caller_address=0x18098;}
        if(bank->source_upload_called){
            next.pending_upload=true;next.pending_index=bank->index;next.pending_count=bank->count;
            next.pending_table_coordinate=next.chunk.coordinate+bank->table.offset;
            next.pending_sample_coordinate=next.chunk.coordinate+bank->samples.offset;next.pending_length=bank->declared_bytes;
            next.next_source_address=0x4CCA8;
        }else{
            FrontEndHeapCall rewind;rewind.observed=true;rewind.source_address=0x1082C;rewind.generation=c.heap_generation;
            rewind.sequence=c.sequence+1;rewind.argument=next.chunk.coordinate+layout.rewind_relative_offset;
            FrontEndHeapResult result;if(!execute_front_end_heap(AudioBankLoadPrefixAccess::heap(p),rewind,next_heap,result,e))return false;
            next.heap_rewind_performed=true;next.last_sequence=rewind.sequence;next.pending_caller_address=0;
            // Returned raw rewind result is retained as a diagnostic write
            // nowhere: source ignores it. No sample callee was required.
            next.next_source_address=0x180A8;
        }
        next.known=true;auto lifetime=std::make_shared<std::atomic_bool>(true);heap=std::move(next_heap);AudioBankLoadPrefixAccess::headers(headers)=std::move(next_headers);
        AudioBankLoadPrefixAccess::state(out)=std::move(next);AudioBankLoadPrefixAccess::prefix_lifetime(out)=std::move(lifetime);return true;
    }catch(const std::bad_alloc&){return fail(e,"Audio bank loader native allocation refused");}
}
bool execute_audio_bank_load_prefix(const AudioBankLoadPrefixProfile& p,const AudioBankLoadPrefixCall& c,
    const std::filesystem::path& wad,const OwnedAudioEngineBootstrap& engine,OwnedFrontEndHeap& heap,
    OwnedAudioBankHeaders& headers,OwnedAudioBankLoadPrefix& out,std::string& e){
    try {
        std::ifstream f(wad,std::ios::binary);if(!f)return fail(e,"Audio bank selected WAD unavailable");
        const std::vector<std::uint8_t> bytes{std::istreambuf_iterator<char>(f),{}};
        if(f.bad())return fail(e,"Audio bank selected WAD read failed");
        return execute_audio_bank_load_prefix_impl(p,c,bytes,engine.snapshot(),heap,headers,out,e);
    }catch(const std::bad_alloc&){return fail(e,"Audio bank file adapter allocation refused");}
}
bool execute_audio_bank_load_prefix_after_caller_bytes(const AudioBankLoadPrefixProfile& p,const AudioBankLoadPrefixCall& c,
    const std::vector<std::uint8_t>& wad,const OwnedAudioCallerReturn& caller,const OwnedAudioServiceTail& tail,
    const OwnedAudioStreamingServices& services,OwnedFrontEndHeap& heap,OwnedAudioBankHeaders& headers,
    OwnedAudioBankLoadPrefix& out,std::string& e){
    e.clear();const auto& a=caller.snapshot();const auto& t=tail.snapshot();const auto& s=services.snapshot();const auto& h=heap.snapshot();
    if(!a.known||!a.returned||a.source_return_instruction!=0x4C634||!t.known||!s.known||
        a.heap_generation!=h.generation||a.last_sequence!=t.last_sequence||a.last_sequence!=s.last_sequence||
        s.next_source_address!=0||h.frontier<a.completed_heap_frontier||!c.sequence||c.sequence<=a.last_sequence||
        a.engine.coordinate!=t.engine.coordinate||a.engine.bytes!=t.engine.bytes||a.engine.known!=t.engine.known||
        a.engine.coordinate!=s.engine.coordinate||a.engine.bytes!=s.engine.bytes||a.engine.known!=s.engine.known||
        a.ring.coordinate!=t.ring.coordinate||a.ring.bytes!=t.ring.bytes||a.ring.known!=t.ring.known||
        c.engine_generation!=a.generation||c.engine_coordinate!=a.engine.coordinate)
        return fail(e,"Audio bank genuine completed caller/current engine admission unavailable");
    // Immutable private return capability carries the current engine provenance.
    // This internal view does not execute/recreate bootstrap or reset its memory.
    AudioEngineBootstrapSnapshot current;current.known=true;current.generation=a.generation;
    current.heap_generation=a.heap_generation;current.last_sequence=a.last_sequence;
    current.engine_coordinate=a.engine.coordinate;current.engine=a.engine;current.ring=a.ring;
    if(!execute_audio_bank_load_prefix_impl(p,c,wad,current,heap,headers,out,e))return false;
    auto& result=AudioBankLoadPrefixAccess::state(out);
    result.completed_caller_generation=a.generation;result.completed_caller_frontier=a.completed_heap_frontier;
    return true;
}
bool execute_audio_bank_load_prefix_after_caller(const AudioBankLoadPrefixProfile& p,const AudioBankLoadPrefixCall& c,
    const std::filesystem::path& wad,const OwnedAudioCallerReturn& caller,const OwnedAudioServiceTail& tail,
    const OwnedAudioStreamingServices& services,OwnedFrontEndHeap& heap,OwnedAudioBankHeaders& headers,
    OwnedAudioBankLoadPrefix& out,std::string& e){
    try {
        std::ifstream f(wad,std::ios::binary);if(!f)return fail(e,"Audio bank selected WAD unavailable");
        const std::vector<std::uint8_t> bytes{std::istreambuf_iterator<char>(f),{}};
        if(f.bad())return fail(e,"Audio bank selected WAD read failed");
        return execute_audio_bank_load_prefix_after_caller_bytes(p,c,bytes,caller,tail,services,heap,headers,out,e);
    }catch(const std::bad_alloc&){return fail(e,"Audio bank file adapter allocation refused");}
}
static bool begin_audio_bank_upload_impl(const AudioBankLoadPrefixProfile& p,std::uint64_t generation,std::uint64_t sequence,
    const AudioCallerReturnSnapshot& a,std::uint64_t menu_generation,std::uint32_t sample_frontier,const OwnedAudioServiceTail& tail,const OwnedAudioStreamingServices& services,
    const OwnedFrontEndHeap& heap,OwnedAudioBankHeaders& headers,OwnedAudioBankLoadPrefix& prefix,
    OwnedAudioBankUploadEntry& out,std::string& e){
    e.clear();if(!AudioBankLoadPrefixAccess::prefix_lifetime(prefix)||!AudioBankLoadPrefixAccess::prefix_lifetime(prefix)->load(std::memory_order_acquire))return fail(e,"Bank sample phase lifetime/owner differs");const auto& t=tail.snapshot();const auto& s=services.snapshot();
    const auto& h=heap.snapshot();const auto& b=headers.snapshot();const auto& f=prefix.snapshot();
    if(!AudioBankLoadPrefixAccess::ready(p)||!a.known||!a.returned||
        !t.known||!s.known||!h.known||h.execution_stopped||!b.known||!f.known||!f.pending_upload||f.next_source_address!=0x4CCA8||
        f.heap_generation!=h.generation||f.headers_generation!=b.generation||a.heap_generation!=h.generation||b.heap_generation!=h.generation||
        f.completed_menu_generation!=menu_generation||f.completed_caller_generation!=a.generation||f.completed_caller_frontier!=a.completed_heap_frontier||
        h.frontier<a.completed_heap_frontier||t.last_sequence!=a.last_sequence||s.last_sequence!=a.last_sequence||s.next_source_address!=0||
        a.engine.coordinate!=t.engine.coordinate||a.engine.bytes!=t.engine.bytes||a.engine.known!=t.engine.known||
        a.engine.coordinate!=s.engine.coordinate||a.engine.bytes!=s.engine.bytes||a.engine.known!=s.engine.known||!a.engine.coordinate||
        a.ring.coordinate!=t.ring.coordinate||a.ring.bytes!=t.ring.bytes||a.ring.known!=t.ring.known||
        !generation||generation<=out.snapshot().generation||!sequence||sequence<=h.last_sequence||sequence<=b.last_sequence||
        sequence<=f.last_sequence||sequence<=a.last_sequence||sequence<=out.snapshot().last_sequence||f.pending_index>=b.headers.size())
        return fail(e,"Bank upload genuine private pending wrapper/current owners unavailable");
    const auto index=f.pending_index;const auto& selected=b.headers[index];
    if(!span(b.table,index*4,4)||word(b.table,index*4)!=selected.coordinate||!selected.coordinate||!span(selected,0,16)||
        f.pending_table_coordinate<f.chunk.coordinate||
        !span(f.chunk,f.pending_table_coordinate-f.chunk.coordinate,std::uint64_t(f.pending_count)*20))
        return fail(e,"Bank upload current selected header/table binding unavailable");
    try {
        auto nb=b;auto nf=f;AudioBankUploadEntrySnapshot n;
        n.generation=generation;n.prefix_generation=f.generation;n.headers_generation=b.generation;n.heap_generation=h.generation;
        n.last_sequence=sequence;n.index=index;n.count=f.pending_count;n.header_coordinate=selected.coordinate;
        n.table_coordinate=f.pending_table_coordinate;n.source_coordinate=f.pending_sample_coordinate;n.length=f.pending_length;
        n.pending_loader_return=f.pending_caller_address;
        // Original wrapper publishes both fields before entering4A740 and waiting.
        store(nb.headers[index],0,n.count);n.writes.push_back({0x4CCD8,selected.coordinate,n.count});
        store(nb.headers[index],12,n.table_coordinate);n.writes.push_back({0x4CCE0,selected.coordinate+12,n.table_coordinate});
        nb.last_sequence=sequence;nf.last_sequence=sequence;nf.pending_upload=false;nf.next_source_address=0x4A7A8;
        n.known=true;n.waiting_for_first_pump=true;n.next_source_address=0x4A7A8;
        n.engine=t.engine;n.ring=t.ring;n.tail_generation=t.generation;
        n.expected_sample_frontier=sample_frontier;
        AudioBankLoadPrefixAccess::headers(headers)=std::move(nb);AudioBankLoadPrefixAccess::state(prefix)=std::move(nf);
        AudioBankLoadPrefixAccess::upload(out)=std::move(n);AudioBankLoadPrefixAccess::upload_lifetime(out)=AudioBankLoadPrefixAccess::prefix_lifetime(prefix);return true;
    }catch(const std::bad_alloc&){return fail(e,"Bank upload entry native storage refused");}
}
bool begin_audio_bank_upload(const AudioBankLoadPrefixProfile& p,std::uint64_t generation,std::uint64_t sequence,
    const OwnedAudioCallerReturn& caller,const OwnedAudioServiceTail& tail,const OwnedAudioStreamingServices& services,
    const OwnedFrontEndHeap& heap,OwnedAudioBankHeaders& headers,OwnedAudioBankLoadPrefix& prefix,
    OwnedAudioBankUploadEntry& out,std::string& e){
    const auto& a=caller.snapshot();const auto& engine=tail.snapshot().engine;
    if(a.source_return_instruction!=0x4C634||!span(engine,0x4C,8))return fail(e,"Bank upload constructor return unavailable");
    return begin_audio_bank_upload_impl(p,generation,sequence,a,0,word(engine,0x50)+word(engine,0x4C),tail,services,heap,headers,prefix,out,e);
}
// This view is private data, not an owned/fabricated caller-return capability.
static bool menu_predecessor(const OwnedAudioMenuBank& menu,const OwnedAudioServiceTail& tail,
    const OwnedAudioStreamingServices& services,const OwnedFrontEndHeap& heap,const OwnedAudioBankHeaders& headers,
    AudioCallerReturnSnapshot& a,std::string& e){
    const auto& m=menu.snapshot();const auto& t=tail.snapshot();const auto& s=services.snapshot();const auto& h=heap.snapshot();const auto& b=headers.snapshot();
    const auto same=[](const AudioEngineRegion& x,const AudioEngineRegion& y){return x.coordinate==y.coordinate&&x.bytes==y.bytes&&x.known==y.known;};
    const auto& options=m.main_options;
    if(options.known&&(options.sources!=std::array<std::uint32_t,4>{0x4c770,0x4c770,0x4c770,0x4c810}||
       options.source_sequence<=m.return_audio_sequence||options.source_sequence==UINT64_MAX||
       options.owner_sequence!=options.source_sequence+1||!same(options.before_engine,m.returned_engine)||
       options.after_engine.coordinate!=m.returned_engine.coordinate))
        return fail(e,"Bank menu/Main-options continuation has foreign or incomplete history");
    const auto& currentEngine=options.known?options.after_engine:m.returned_engine;
    const auto currentSequence=options.known?options.owner_sequence:m.return_audio_sequence;
    if(!m.known||!m.loader_returned||!m.heap_rewound||m.pending_upload||m.next_source_address||!m.group_root||
       !shares_front_end_heap_identity(heap,AudioBankLoadPrefixAccess::menu_heap(menu))||!h.known||h.execution_stopped||
       h.generation!=m.heap_generation||h.frontier<m.completed_heap_frontier||h.last_sequence<AudioBankLoadPrefixAccess::menu_heap(menu).snapshot().last_sequence||
       !t.known||!s.known||s.next_source_address||t.generation!=m.return_tail_generation||
       t.last_sequence!=currentSequence||s.last_sequence!=currentSequence||
       !same(t.engine,currentEngine)||!same(s.engine,currentEngine)||!same(t.ring,m.returned_ring)||
       !b.known||b.generation!=m.headers_generation||b.heap_generation!=m.heap_generation||b.headers.empty()||
       !same(b.headers[0],m.returned_header)||!span(b.table,0,4)||word(b.table,0)!=m.returned_header.coordinate)
        return fail(e,"Bank genuine menu-return/current heap/header/engine predecessor unavailable");
    a.known=a.returned=true;a.generation=m.generation;a.heap_generation=m.heap_generation;
    a.last_sequence=currentSequence;a.completed_heap_frontier=m.completed_heap_frontier;
    a.engine=currentEngine;a.ring=m.returned_ring;return true;
}
bool execute_audio_bank_load_prefix_after_menu_bytes(const AudioBankLoadPrefixProfile& p,const AudioBankLoadPrefixCall& c,
    const std::vector<std::uint8_t>& bytes,const OwnedAudioMenuBank& menu,const OwnedAudioServiceTail& tail,
    const OwnedAudioStreamingServices& services,OwnedFrontEndHeap& heap,OwnedAudioBankHeaders& headers,
    OwnedAudioBankLoadPrefix& out,std::string& e){
    AudioCallerReturnSnapshot a;if(!menu_predecessor(menu,tail,services,heap,headers,a,e))return false;
    AudioEngineBootstrapSnapshot current;current.known=true;current.generation=a.generation;current.heap_generation=a.heap_generation;
    current.last_sequence=a.last_sequence;current.engine_coordinate=a.engine.coordinate;current.engine=a.engine;current.ring=a.ring;
    if(!execute_audio_bank_load_prefix_impl(p,c,bytes,current,heap,headers,out,e))return false;
    auto& result=AudioBankLoadPrefixAccess::state(out);result.completed_caller_generation=a.generation;
    result.completed_caller_frontier=a.completed_heap_frontier;result.completed_menu_generation=menu.snapshot().generation;return true;
}
bool begin_audio_bank_upload_after_menu(const AudioBankLoadPrefixProfile& p,std::uint64_t generation,std::uint64_t sequence,
    const OwnedAudioMenuBank& menu,const OwnedAudioServiceTail& tail,const OwnedAudioStreamingServices& services,
    const OwnedFrontEndHeap& heap,OwnedAudioBankHeaders& headers,OwnedAudioBankLoadPrefix& prefix,
    OwnedAudioBankUploadEntry& out,std::string& e){
    AudioCallerReturnSnapshot a;if(!menu_predecessor(menu,tail,services,heap,headers,a,e))return false;
    return begin_audio_bank_upload_impl(p,generation,sequence,a,menu.snapshot().generation,menu.snapshot().completed_sample_frontier,tail,services,heap,headers,prefix,out,e);
}

bool advance_audio_bank_first_wait(const AudioTransferCompletionProfile& p,std::uint64_t sequence,
    OwnedAudioBankUploadEntry& upload,OwnedAudioServiceTail& tail,OwnedAudioStreamingServices& streaming,
    OwnedAudioStreamQueue& queue,OwnedAudioSampleBackend& backend,OwnedAudioTransferServices& services,std::string& e){
    e.clear();if(!upload.currently_valid())return fail(e,"Bank upload phase lifetime expired");const auto& u=upload.snapshot();const auto& t=tail.snapshot();const auto& s=streaming.snapshot();const auto& q=queue.snapshot();
    if(!u.known||!u.waiting_for_first_pump||u.first_wait_finished||u.next_source_address!=0x4A7A8||!t.known||!s.known||!q.known||
        t.generation!=u.tail_generation||q.tail_generation!=t.generation||q.engine.coordinate!=u.engine.coordinate||q.ring.coordinate!=u.ring.coordinate||
        t.engine.coordinate!=u.engine.coordinate||s.engine.coordinate!=u.engine.coordinate||t.ring.coordinate!=u.ring.coordinate||
        t.engine.bytes!=u.engine.bytes||t.engine.known!=u.engine.known||t.ring.bytes!=u.ring.bytes||t.ring.known!=u.ring.known||
        q.engine.bytes!=u.engine.bytes||q.engine.known!=u.engine.known||q.ring.bytes!=u.ring.bytes||q.ring.known!=u.ring.known||
        s.engine.bytes!=u.engine.bytes||s.engine.known!=u.engine.known||!sequence||sequence<=u.last_sequence||sequence<=t.last_sequence||sequence<=s.last_sequence)
        return fail(e,"Bank first wait current private upload/queue/owners unavailable");
    if(q.pending_transfer||backend.snapshot().event_pending||!span(q.engine,0x34,12)||word(q.engine,0x34))
        return fail(e,"Bank first wait selected idle transport unavailable; pending events need actual delivery/resume");
    try {
        auto nq=queue;auto nb=backend;auto nv=services;auto nt=t;auto ns=s;auto nu=u;
        AudioTransferCompletionCall c;c.current_queue_and_backend_observed=c.current_global_engine_observed=c.exclusive_services_observed=true;
        c.queue_generation=q.generation;c.backend_generation=backend.snapshot().generation;c.services_generation=services.snapshot().generation;c.sequence=sequence;
        AudioTransferCompletionResult result;
        if(!pump_audio_transfer_completion(p,c,nb,nq,nv,result,e))return false;
        if(!result.returned||result.started_next||!span(nq.snapshot().engine,0x38,8))return fail(e,"Bank first wait pump continuation unavailable");
        nu.pump_return_value=result.return_value;
        nu.wait_return_value=(word(nq.snapshot().engine,0x38)^word(nq.snapshot().engine,0x3C))<1u;
        nu.first_wait_finished=nu.wait_return_value!=0;nu.waiting_for_first_pump=!nu.first_wait_finished;
        nu.next_source_address=nu.first_wait_finished?0x4A7BC:0x4A7A8;nu.last_sequence=sequence;
        nu.engine=nq.snapshot().engine;nu.ring=nq.snapshot().ring;
        nt.engine=nu.engine;nt.ring=nu.ring;nt.last_sequence=sequence;ns.engine=nu.engine;ns.last_sequence=sequence;
        queue=std::move(nq);backend=std::move(nb);services=std::move(nv);
        AudioBankLoadPrefixAccess::tail(tail)=std::move(nt);AudioBankLoadPrefixAccess::services(streaming)=std::move(ns);
        AudioBankLoadPrefixAccess::upload(upload)=std::move(nu);return true;
    }catch(const std::bad_alloc&){return fail(e,"Bank first wait native storage refused");}
}
bool reserve_and_enqueue_first_audio_bank(const AudioAddressArenaProfile& ap,const AudioStreamEnqueueProfile& qp,
    std::uint64_t sequence,OwnedAudioBankUploadEntry& upload,OwnedAudioAddressArena& arena,OwnedAudioStreamQueue& queue,
    OwnedAudioServiceTail& tail,OwnedAudioStreamingServices& streaming,std::string& e){
    e.clear();if(!upload.currently_valid())return fail(e,"Bank upload phase lifetime expired");const auto& u=upload.snapshot();const auto& a=arena.snapshot();const auto& q=queue.snapshot();const auto& t=tail.snapshot();const auto& s=streaming.snapshot();
    if(!u.known||!u.first_wait_finished||u.waiting_for_first_pump||u.next_source_address!=0x4A7BC||u.sample_reserved||u.enqueue_started||
        !a.known||a.descriptor_coordinate!=0x7879C||a.generation!=s.arena_generation||!q.known||q.pending_transfer||!t.known||!s.known||
        t.generation!=u.tail_generation||q.tail_generation!=u.tail_generation||q.engine.coordinate!=u.engine.coordinate||q.ring.coordinate!=u.ring.coordinate||
        q.engine.bytes!=u.engine.bytes||q.engine.known!=u.engine.known||q.ring.bytes!=u.ring.bytes||q.ring.known!=u.ring.known||
        t.engine.coordinate!=u.engine.coordinate||t.engine.bytes!=u.engine.bytes||t.engine.known!=u.engine.known||
        t.ring.coordinate!=u.ring.coordinate||t.ring.bytes!=u.ring.bytes||t.ring.known!=u.ring.known||s.engine.coordinate!=u.engine.coordinate||s.engine.bytes!=u.engine.bytes||s.engine.known!=u.engine.known||
        !sequence||sequence<=u.last_sequence||sequence<=a.last_sequence||sequence<=q.last_sequence||sequence<=t.last_sequence||sequence<=s.last_sequence||sequence==std::numeric_limits<std::uint64_t>::max())
        return fail(e,"First bank genuine prewait/current arena/queue/order unavailable");
    // The predecessor supplies the actual retained reservation frontier:
    // kind1-only startup, or genuine menu0 completion before scene banks.
    if(!span(u.engine,0x4C,8)||a.head!=u.expected_sample_frontier)
        return fail(e,"First bank predecessor sample reservation frontier differs");
    try {
        auto na=arena;auto nq=queue;auto nu=u;auto nt=t;auto ns=s;
        AudioAddressArenaCall c;c.observed=true;c.source_address=0x46B88;c.descriptor_coordinate=0x7879C;
        c.generation=a.generation;c.sequence=sequence;c.argument=u.length;AudioAddressArenaResult allocated;
        if(!execute_audio_address_arena(ap,c,na,allocated,e))return false;
        nu.arena_generation=a.generation;nu.rounded_length=allocated.rounded_request;nu.sample_target=allocated.value;nu.last_sequence=sequence;
        if(!allocated.value){
            // Actual4A7D0 ->4AAE8. Outer wrapper failure cleanup remains next.
            nu.arena_exhausted=true;nu.next_source_address=0x4AAE8;
        }else{
            AudioStreamEnqueueInput in;in.actual46E14_call_observed=true;in.current_global_engine_binding_observed=true;
            in.current_service_identity_known=true;in.generation=q.generation;in.sequence=sequence+1;
            in.service_coordinate=0;in.source_coordinate=u.source_coordinate;in.spu_coordinate=allocated.value;in.length=u.length;
            if(!enqueue_audio_stream(qp,in,nq,e))return false;
            nu.sample_reserved=true;nu.enqueue_started=true;nu.last_sequence=in.sequence;
            nu.engine=nq.snapshot().engine;nu.ring=nq.snapshot().ring;
            nu.next_source_address=nq.snapshot().pending_transfer?0x5FDA8:0x4A7EC;
            nt.engine=nu.engine;nt.ring=nu.ring;nt.last_sequence=nu.last_sequence;ns.engine=nu.engine;ns.last_sequence=nu.last_sequence;
        }
        arena=std::move(na);queue=std::move(nq);AudioBankLoadPrefixAccess::upload(upload)=std::move(nu);
        AudioBankLoadPrefixAccess::tail(tail)=std::move(nt);AudioBankLoadPrefixAccess::services(streaming)=std::move(ns);return true;
    }catch(const std::bad_alloc&){return fail(e,"First bank reserve/enqueue native storage refused");}
}
template<class Profile,class Asset>
static bool borrow_bank_source_impl(const Profile& p,std::uint64_t generation,std::uint64_t sequence,
    const Asset& prefix,const OwnedAudioBankUploadEntry& upload,const OwnedAudioStreamQueue& queue,
    OwnedAudioSampleSource& out,std::string& e){
    e.clear();const auto& f=prefix.snapshot();const auto& u=upload.snapshot();const auto& q=queue.snapshot();
    if(!AudioBankLoadPrefixAccess::ready(p)||!f.known||!u.known||!u.enqueue_started||!u.sample_reserved||u.next_source_address!=0x5FDA8||
        !q.known||!q.pending_transfer||q.pending_resume_address!=0x46ED4||q.next_source_address!=0x5FDA8||u.prefix_generation!=f.generation||
        q.pending_source_coordinate!=u.source_coordinate||q.pending_spu_coordinate!=u.sample_target||q.pending_length!=u.rounded_length||
        q.engine.coordinate!=u.engine.coordinate||q.engine.bytes!=u.engine.bytes||q.engine.known!=u.engine.known||
        q.ring.coordinate!=u.ring.coordinate||q.ring.bytes!=u.ring.bytes||q.ring.known!=u.ring.known||
        !generation||generation<=out.snapshot().generation||!sequence||sequence<=u.last_sequence||sequence<=f.last_sequence||sequence<=q.last_sequence||sequence<=out.snapshot().sequence||
        u.source_coordinate<f.chunk.coordinate||!u.rounded_length||u.rounded_length>0x80000u||
        f.chunk.bytes.size()!=f.chunk.known.size()||std::uint64_t(u.source_coordinate)+u.rounded_length>0x200000u)
        return fail(e,"Bank source genuine private chunk/pending byte helper binding unavailable");
    const auto at=std::size_t(u.source_coordinate-f.chunk.coordinate);
    if(at>f.chunk.bytes.size()||u.length>f.chunk.bytes.size()-at)return fail(e,"Bank declared sample extent not in actually read chunk");
    try {
        AudioSampleSourceSnapshot n;n.known=true;n.generation=generation;n.sequence=sequence;n.coordinate=u.source_coordinate;
        // Borrowed view, not a new sample writer. The actual read was17F48.
        n.last_writer=0;n.bytes.resize(u.rounded_length);n.byte_known.resize(u.rounded_length);
        const auto available=std::min(std::size_t(u.rounded_length),f.chunk.bytes.size()-at);
        for(std::size_t j=0;j<available;++j){n.bytes[j]=f.chunk.bytes[at+j];n.byte_known[j]=f.chunk.known[at+j];}
        const auto alive=AudioBankLoadPrefixAccess::prefix_lifetime(prefix);
        if(!alive||!alive->load(std::memory_order_acquire)||AudioBankLoadPrefixAccess::upload_lifetime(upload)!=alive)return fail(e,"Bank sample chunk lifetime/owner differs");
        AudioBankLoadPrefixAccess::source(out)=std::move(n);AudioBankLoadPrefixAccess::lifetime(out)=std::move(alive);return true;
    }catch(const std::bad_alloc&){return fail(e,"Bank source borrowed backing allocation refused");}
}
template<class Asset>
static bool mutate_bank_table_impl(const AudioTransferContinuationProfile& p,std::uint64_t sequence,
    const OwnedAudioSampleTransfer& transfer,const OwnedAudioSampleBackend& backend,OwnedAudioStreamQueue& queue,
    OwnedAudioBankHeaders& headers,Asset& prefix,OwnedAudioBankUploadEntry& upload,
    OwnedAudioServiceTail& tail,OwnedAudioStreamingServices& streaming,std::string& e){
    e.clear();if(!upload.currently_valid())return fail(e,"Bank upload phase lifetime expired");if(!AudioBankLoadPrefixAccess::prefix_lifetime(prefix)||!AudioBankLoadPrefixAccess::prefix_lifetime(prefix)->load(std::memory_order_acquire)||AudioBankLoadPrefixAccess::upload_lifetime(upload)!=AudioBankLoadPrefixAccess::prefix_lifetime(prefix))return fail(e,"Bank sample phase lifetime/owner differs");const auto& u=upload.snapshot();const auto& f=prefix.snapshot();const auto& b=headers.snapshot();
    const auto& q=queue.snapshot();const auto& t=tail.snapshot();const auto& s=streaming.snapshot();
    if(!u.known||!u.enqueue_started||!u.sample_reserved||u.transfer_caller_returned||u.table_mutated||u.next_source_address!=0x5FDA8||
        !f.known||f.generation!=u.prefix_generation||!b.known||b.generation!=u.headers_generation||u.index>=b.headers.size()||
        !q.known||q.engine.coordinate!=u.engine.coordinate||q.ring.coordinate!=u.ring.coordinate||
        q.engine.bytes!=u.engine.bytes||q.engine.known!=u.engine.known||q.ring.bytes!=u.ring.bytes||q.ring.known!=u.ring.known||
        !t.known||!s.known||t.generation!=u.tail_generation||t.engine.coordinate!=u.engine.coordinate||s.engine.coordinate!=u.engine.coordinate||
        t.engine.bytes!=u.engine.bytes||t.engine.known!=u.engine.known||s.engine.bytes!=u.engine.bytes||s.engine.known!=u.engine.known||
        t.ring.coordinate!=u.ring.coordinate||t.ring.bytes!=u.ring.bytes||t.ring.known!=u.ring.known||
        !sequence||sequence<=u.last_sequence||sequence<=f.last_sequence||sequence<=b.last_sequence||sequence<=t.last_sequence||sequence<=s.last_sequence)
        return fail(e,"Bank table genuine pending transfer/current owners unavailable");
    const auto& header=b.headers[u.index];
    if(header.coordinate!=u.header_coordinate||!span(header,0,16)||word(header,0)!=u.count||word(header,12)!=u.table_coordinate||
        u.table_coordinate<f.chunk.coordinate||!span(f.chunk,u.table_coordinate-f.chunk.coordinate,std::uint64_t(u.count)*20))
        return fail(e,"Bank table current header/declared chunk extent unavailable");
    try {
        auto nq=queue;auto nb=b;auto nf=f;auto nu=u;auto nt=t;auto ns=s;
        AudioTransferContinuationCall c;c.current_transfer_and_queue_observed=c.exclusive_queue_observed=true;
        c.queue_generation=q.generation;c.transfer_generation=transfer.snapshot().generation;c.backend_generation=backend.snapshot().generation;c.sequence=sequence;
        if(!resume_audio_transfer_caller(p,c,transfer,backend,nq,e))return false;
        detail::mutate_audio_bank_table(nb.headers[u.index],nf.chunk,u.count,u.table_coordinate,u.sample_target,nu.writes);
        nu.transfer_caller_returned=true;nu.table_mutated=true;nu.next_source_address=0x4A8C4;nu.last_sequence=sequence;
        nu.engine=nq.snapshot().engine;nu.ring=nq.snapshot().ring;
        nb.last_sequence=sequence;nf.last_sequence=sequence;nf.next_source_address=0x4A8C4;
        nt.engine=nu.engine;nt.ring=nu.ring;nt.last_sequence=sequence;ns.engine=nu.engine;ns.last_sequence=sequence;
        queue=std::move(nq);AudioBankLoadPrefixAccess::headers(headers)=std::move(nb);
        AudioBankLoadPrefixAccess::state(prefix)=std::move(nf);AudioBankLoadPrefixAccess::upload(upload)=std::move(nu);
        AudioBankLoadPrefixAccess::tail(tail)=std::move(nt);AudioBankLoadPrefixAccess::services(streaming)=std::move(ns);return true;
    }catch(const std::bad_alloc&){return fail(e,"Bank table native storage refused");}
}
template<class Asset>
static bool finish_bank_postwait_impl(const AudioTransferCompletionProfile& p,std::uint64_t sequence,
    OwnedAudioBankUploadEntry& upload,Asset& prefix,OwnedAudioStreamQueue& queue,
    OwnedAudioSampleBackend& backend,OwnedAudioTransferServices& services,OwnedAudioServiceTail& tail,
    OwnedAudioStreamingServices& streaming,std::string& e){
    e.clear();if(!upload.currently_valid())return fail(e,"Bank upload phase lifetime expired");if(!AudioBankLoadPrefixAccess::prefix_lifetime(prefix)||!AudioBankLoadPrefixAccess::prefix_lifetime(prefix)->load(std::memory_order_acquire)||AudioBankLoadPrefixAccess::upload_lifetime(upload)!=AudioBankLoadPrefixAccess::prefix_lifetime(prefix))return fail(e,"Bank sample phase lifetime/owner differs");const auto& u=upload.snapshot();const auto& f=prefix.snapshot();const auto& q=queue.snapshot();
    const auto& t=tail.snapshot();const auto& s=streaming.snapshot();
    if(!u.known||!u.transfer_caller_returned||!u.table_mutated||u.postwait_finished||u.next_source_address!=0x4A8C4||
        !f.known||f.generation!=u.prefix_generation||f.next_source_address!=0x4A8C4||!q.known||q.pending_transfer||
        q.engine.coordinate!=u.engine.coordinate||q.engine.bytes!=u.engine.bytes||q.engine.known!=u.engine.known||
        q.ring.coordinate!=u.ring.coordinate||q.ring.bytes!=u.ring.bytes||q.ring.known!=u.ring.known||
        !t.known||!s.known||t.generation!=u.tail_generation||t.engine.coordinate!=u.engine.coordinate||s.engine.coordinate!=u.engine.coordinate||
        t.engine.bytes!=u.engine.bytes||t.engine.known!=u.engine.known||s.engine.bytes!=u.engine.bytes||s.engine.known!=u.engine.known||
        t.ring.coordinate!=u.ring.coordinate||t.ring.bytes!=u.ring.bytes||t.ring.known!=u.ring.known||
        !span(q.engine,0x30,8)||word(q.engine,0x30)||word(q.engine,0x34)||
        !sequence||sequence<=u.last_sequence||sequence<=f.last_sequence||sequence<=t.last_sequence||sequence<=s.last_sequence||
        sequence==std::numeric_limits<std::uint64_t>::max())
        return fail(e,"Bank postwait genuine completed table/current single-bank owners unavailable");
    try {
        auto nq=queue;auto nb=backend;auto nv=services;auto nu=u;auto nf=f;auto nt=t;auto ns=s;
        AudioTransferCompletionCall c;c.current_queue_and_backend_observed=c.current_global_engine_observed=c.exclusive_services_observed=true;
        c.queue_generation=q.generation;c.backend_generation=backend.snapshot().generation;c.services_generation=services.snapshot().generation;c.sequence=sequence;
        AudioTransferCompletionResult delivered;
        if(!deliver_audio_transfer_completion(p,c,nb,nq,nv,delivered,e))return false;
        if(!delivered.returned||delivered.deferred||delivered.started_next)return fail(e,"Bank postwait nonempty callback continuation not supported by selected path");
        c.sequence++;AudioTransferCompletionResult pumped;
        if(!pump_audio_transfer_completion(p,c,nb,nq,nv,pumped,e))return false;
        if(!pumped.returned||pumped.started_next||!span(nq.snapshot().engine,0x38,8))return fail(e,"Bank postwait actual pump return unavailable");
        nu.postwait_return=(word(nq.snapshot().engine,0x38)^word(nq.snapshot().engine,0x3C))<1u;
        if(!nu.postwait_return)return fail(e,"Bank postwait selected callback/pump did not empty queue");
        nu.event_delivered=true;nu.postwait_finished=true;nu.callee_return=nu.header_coordinate;nu.wrapper_return=0;
        nu.next_source_address=nu.pending_loader_return+8u;nu.last_sequence=c.sequence;
        nu.engine=nq.snapshot().engine;nu.ring=nq.snapshot().ring;
        nf.next_source_address=nu.next_source_address;nf.last_sequence=c.sequence;
        nt.engine=nu.engine;nt.ring=nu.ring;nt.last_sequence=c.sequence;ns.engine=nu.engine;ns.last_sequence=c.sequence;
        queue=std::move(nq);backend=std::move(nb);services=std::move(nv);
        AudioBankLoadPrefixAccess::upload(upload)=std::move(nu);AudioBankLoadPrefixAccess::state(prefix)=std::move(nf);
        AudioBankLoadPrefixAccess::tail(tail)=std::move(nt);AudioBankLoadPrefixAccess::services(streaming)=std::move(ns);return true;
    }catch(const std::bad_alloc&){return fail(e,"Bank postwait native storage refused");}
}
bool borrow_audio_bank_sample_source(const AudioBankLoadPrefixProfile& p,std::uint64_t g,std::uint64_t seq,const OwnedAudioBankLoadPrefix& a,const OwnedAudioBankUploadEntry& u,const OwnedAudioStreamQueue& q,OwnedAudioSampleSource& o,std::string& e){return borrow_bank_source_impl(p,g,seq,a,u,q,o,e);}
bool borrow_audio_menu_sample_source(const AudioMenuBankProfile& p,std::uint64_t g,std::uint64_t seq,const OwnedAudioMenuBank& a,const OwnedAudioBankUploadEntry& u,const OwnedAudioStreamQueue& q,OwnedAudioSampleSource& o,std::string& e){return borrow_bank_source_impl(p,g,seq,a,u,q,o,e);}
bool resume_and_mutate_audio_bank_table(const AudioTransferContinuationProfile& p,std::uint64_t seq,const OwnedAudioSampleTransfer& tr,const OwnedAudioSampleBackend& b,OwnedAudioStreamQueue& q,OwnedAudioBankHeaders& h,OwnedAudioBankLoadPrefix& a,OwnedAudioBankUploadEntry& u,OwnedAudioServiceTail& t,OwnedAudioStreamingServices& s,std::string& e){return mutate_bank_table_impl(p,seq,tr,b,q,h,a,u,t,s,e);}
bool resume_and_mutate_audio_menu_table(const AudioTransferContinuationProfile& p,std::uint64_t seq,const OwnedAudioSampleTransfer& tr,const OwnedAudioSampleBackend& b,OwnedAudioStreamQueue& q,OwnedAudioBankHeaders& h,OwnedAudioMenuBank& a,OwnedAudioBankUploadEntry& u,OwnedAudioServiceTail& t,OwnedAudioStreamingServices& s,std::string& e){return mutate_bank_table_impl(p,seq,tr,b,q,h,a,u,t,s,e);}
bool finish_audio_bank_postwait(const AudioTransferCompletionProfile& p,std::uint64_t seq,OwnedAudioBankUploadEntry& u,OwnedAudioBankLoadPrefix& a,OwnedAudioStreamQueue& q,OwnedAudioSampleBackend& b,OwnedAudioTransferServices& tr,OwnedAudioServiceTail& t,OwnedAudioStreamingServices& s,std::string& e){return finish_bank_postwait_impl(p,seq,u,a,q,b,tr,t,s,e);}
bool finish_audio_menu_postwait(const AudioTransferCompletionProfile& p,std::uint64_t seq,OwnedAudioBankUploadEntry& u,OwnedAudioMenuBank& a,OwnedAudioStreamQueue& q,OwnedAudioSampleBackend& b,OwnedAudioTransferServices& tr,OwnedAudioServiceTail& t,OwnedAudioStreamingServices& s,std::string& e){return finish_bank_postwait_impl(p,seq,u,a,q,b,tr,t,s,e);}
bool begin_second_audio_bank(const AudioBankLoadPrefixProfile& p,std::uint64_t generation,std::uint64_t sequence,
    const OwnedAudioBankUploadEntry& first,const OwnedAudioServiceTail& tail,const OwnedAudioStreamingServices& streaming,
    const OwnedAudioAddressArena& arena,const OwnedFrontEndHeap& heap,OwnedAudioBankHeaders& headers,
    OwnedAudioBankLoadPrefix& prefix,OwnedAudioBankUploadEntry& second,std::string& e){
    e.clear();if(!AudioBankLoadPrefixAccess::prefix_lifetime(prefix)||!AudioBankLoadPrefixAccess::prefix_lifetime(prefix)->load(std::memory_order_acquire)||AudioBankLoadPrefixAccess::upload_lifetime(first)!=AudioBankLoadPrefixAccess::prefix_lifetime(prefix))return fail(e,"Bank sample phase lifetime/owner differs");const auto& u=first.snapshot();const auto& t=tail.snapshot();const auto& s=streaming.snapshot();
    const auto& a=arena.snapshot();const auto& h=heap.snapshot();const auto& b=headers.snapshot();const auto& f=prefix.snapshot();
    if(&first==&second||!AudioBankLoadPrefixAccess::ready(p)||!u.known||!u.postwait_finished||!u.event_delivered||
        u.index!=1||u.pending_loader_return!=0x18050||u.next_source_address!=0x18058||u.wrapper_return||
        !f.known||f.generation!=u.prefix_generation||f.next_source_address!=0x18058||!(f.original_layout.flags&1u)||
        !f.original_layout.banks[1].source_upload_called||!b.known||b.generation!=u.headers_generation||
        !h.known||h.execution_stopped||h.generation!=u.heap_generation||!a.known||a.generation!=u.arena_generation||
        a.descriptor_coordinate!=0x7879C||a.head!=u.sample_target+u.rounded_length||!t.known||!s.known||
        t.generation!=u.tail_generation||s.arena_generation!=a.generation||t.engine.coordinate!=u.engine.coordinate||s.engine.coordinate!=u.engine.coordinate||
        t.engine.bytes!=u.engine.bytes||t.engine.known!=u.engine.known||s.engine.bytes!=u.engine.bytes||s.engine.known!=u.engine.known||
        t.ring.coordinate!=u.ring.coordinate||t.ring.bytes!=u.ring.bytes||t.ring.known!=u.ring.known||
        !generation||generation<=second.snapshot().generation||!sequence||sequence<=u.last_sequence||sequence<=f.last_sequence||
        sequence<=b.last_sequence||sequence<=h.last_sequence||sequence<=a.last_sequence||sequence<=t.last_sequence||sequence<=s.last_sequence)
        return fail(e,"Second bank genuine parent/current owners/optional branch unavailable");
    const auto& layout=f.original_layout.banks[1];const auto& header=b.headers[2];
    if(!span(b.table,8,4)||word(b.table,8)!=header.coordinate||!header.coordinate||!span(header,0,16)||
        !span(f.chunk,layout.table.offset,std::uint64_t(layout.count)*20))return fail(e,"Second bank actual header/table extent unavailable");
    try {
        auto nb=b;auto nf=f;AudioBankUploadEntrySnapshot n;
        n.known=true;n.waiting_for_first_pump=true;n.generation=generation;n.prefix_generation=f.generation;
        n.headers_generation=b.generation;n.heap_generation=h.generation;n.tail_generation=t.generation;n.last_sequence=sequence;
        n.index=2;n.count=layout.count;n.header_coordinate=header.coordinate;n.table_coordinate=f.chunk.coordinate+layout.table.offset;
        n.source_coordinate=f.chunk.coordinate+layout.samples.offset;n.length=layout.declared_bytes;
        n.pending_loader_return=0x18098;n.next_source_address=0x4A7A8;n.engine=t.engine;n.ring=t.ring;n.expected_sample_frontier=a.head;
        store(nb.headers[2],0,n.count);n.writes.push_back({0x4CCD8,header.coordinate,n.count});
        store(nb.headers[2],12,n.table_coordinate);n.writes.push_back({0x4CCE0,header.coordinate+12,n.table_coordinate});
        nb.last_sequence=sequence;nf.last_sequence=sequence;nf.next_source_address=0x4A7A8;
        AudioBankLoadPrefixAccess::headers(headers)=std::move(nb);AudioBankLoadPrefixAccess::state(prefix)=std::move(nf);
        AudioBankLoadPrefixAccess::upload(second)=std::move(n);AudioBankLoadPrefixAccess::upload_lifetime(second)=AudioBankLoadPrefixAccess::prefix_lifetime(prefix);return true;
    }catch(const std::bad_alloc&){return fail(e,"Second bank native backing refused");}
}
bool rewind_completed_audio_bank_loader(const AudioBankLoadPrefixProfile& p,std::uint64_t sequence,
    const OwnedAudioBankUploadEntry& last,const OwnedAudioStreamQueue& queue,const OwnedAudioSampleBackend& backend,
    OwnedFrontEndHeap& heap,OwnedAudioBankLoadPrefix& prefix,const std::vector<OwnedAudioSampleSource*>& sources,std::string& e){
    e.clear();if(!AudioBankLoadPrefixAccess::prefix_lifetime(prefix)||!AudioBankLoadPrefixAccess::prefix_lifetime(prefix)->load(std::memory_order_acquire)||AudioBankLoadPrefixAccess::upload_lifetime(last)!=AudioBankLoadPrefixAccess::prefix_lifetime(prefix))return fail(e,"Bank sample phase lifetime/owner differs");const auto& u=last.snapshot();const auto& q=queue.snapshot();const auto& b=backend.snapshot();const auto& h=heap.snapshot();const auto& f=prefix.snapshot();
    if(!AudioBankLoadPrefixAccess::ready(p)||!u.known||!u.postwait_finished||!u.event_delivered||!f.known||f.generation!=u.prefix_generation||
        f.heap_rewind_performed||f.next_source_address!=u.next_source_address||!h.known||h.execution_stopped||h.generation!=u.heap_generation||
        !q.known||q.pending_transfer||!b.known||b.event_pending||!b.event_consumed||q.engine.coordinate!=u.engine.coordinate||
        q.engine.bytes!=u.engine.bytes||q.engine.known!=u.engine.known||q.ring.coordinate!=u.ring.coordinate||q.ring.bytes!=u.ring.bytes||q.ring.known!=u.ring.known||
        !span(q.engine,0x30,16)||word(q.engine,0x30)||word(q.engine,0x34)||word(q.engine,0x38)!=word(q.engine,0x3C)||
        !sequence||sequence<=u.last_sequence||sequence<=f.last_sequence||sequence<=h.last_sequence||sequence<=q.last_sequence||sequence<=b.last_sequence)
        return fail(e,"Bank loader genuine completed banks/empty queue/current heap unavailable");
    const bool second_called=f.original_layout.banks[1].source_upload_called;
    if((second_called&&(u.index!=2||u.next_source_address!=0x180A0))||
        (!second_called&&(u.index!=1||u.next_source_address!=0x18058)))
        return fail(e,"Bank loader requested next bank has not returned");
    const auto retained=std::size_t(f.original_layout.rewind_relative_offset);
    if(retained>f.chunk.bytes.size()||h.frontier!=f.chunk.coordinate+((f.original_layout.declared_chunk_bytes+3u)&~3u))
        return fail(e,"Bank loader savedS5/current exclusive allocation frontier differs");
    unsigned expected_sources=0;for(const auto& bank:f.original_layout.banks)if(bank.source_upload_called)++expected_sources;
    if(sources.size()!=expected_sources)return fail(e,"Bank loader every live sample borrow must be present");
    std::array<bool,2> covered{};
    for(std::size_t j=0;j<sources.size();++j){
        if(!sources[j])return fail(e,"Bank loader NULL sample borrow");
        for(std::size_t k=0;k<j;++k)if(sources[k]==sources[j])return fail(e,"Bank loader duplicate sample borrow");
        const auto& v=sources[j]->snapshot();bool matched=false;std::size_t declared=0;
        for(std::size_t bank_index=0;bank_index<2;++bank_index){const auto& bank=f.original_layout.banks[bank_index];
            if(bank.source_upload_called&&v.coordinate==f.chunk.coordinate+bank.samples.offset&&v.bytes.size()==bank.rounded_bytes){
                if(covered[bank_index])return fail(e,"Bank loader duplicate sample-bank coverage");
                covered[bank_index]=true;matched=true;declared=bank.declared_bytes;
            }
        }
        if(!matched||!sources[j]->currently_valid()||AudioBankLoadPrefixAccess::lifetime(*sources[j])!=AudioBankLoadPrefixAccess::prefix_lifetime(prefix)||!v.known||v.coordinate<f.chunk.coordinate+retained||v.bytes.size()!=v.byte_known.size()||
            std::uint64_t(v.coordinate)+declared>h.frontier)return fail(e,"Bank loader borrow provenance/lifetime differs");
        const auto at=std::size_t(v.coordinate-f.chunk.coordinate);
        for(std::size_t k=0;k<v.bytes.size();++k){
            const bool resident=at+k<f.chunk.bytes.size();const bool known=resident&&f.chunk.known[at+k]!=0;
            if((k<declared&&!known)||bool(v.byte_known[k])!=known||(known&&v.bytes[k]!=f.chunk.bytes[at+k]))
                return fail(e,"Bank loader sample borrow does not match current actual read/unknown tail");
        }
    }
    try{
        auto nh=heap;auto nf=f;std::vector<AudioSampleSourceSnapshot> expired;
        for(auto* source:sources){auto v=source->snapshot();v.known=false;v.sequence=sequence;std::fill(v.byte_known.begin(),v.byte_known.end(),0);expired.push_back(std::move(v));}
        FrontEndHeapCall c;c.observed=true;c.source_address=0x1082C;c.generation=h.generation;c.sequence=sequence;c.argument=f.chunk.coordinate+std::uint32_t(retained);
        FrontEndHeapResult got;if(!execute_front_end_heap(AudioBankLoadPrefixAccess::heap(p),c,nh,got,e))return false;
        if(got.value||nh.snapshot().frontier!=c.argument)return fail(e,"Bank loader original savedS5 rewind rejected");
        nf.chunk.bytes.resize(retained);nf.chunk.known.resize(retained);nf.heap_rewind_performed=true;nf.next_source_address=0x180A8;nf.last_sequence=sequence;
        heap=std::move(nh);AudioBankLoadPrefixAccess::state(prefix)=std::move(nf);
        AudioBankLoadPrefixAccess::prefix_lifetime(prefix)->store(false,std::memory_order_release);
        for(std::size_t j=0;j<sources.size();++j){
            AudioBankLoadPrefixAccess::lifetime(*sources[j])->store(false,std::memory_order_release);
            AudioBankLoadPrefixAccess::source(*sources[j])=std::move(expired[j]);
        }
        return true;
    }catch(const std::bad_alloc&){return fail(e,"Bank loader rewind native bookkeeping refused");}
}
bool build_audio_menu_request(const AudioMenuBankProfile& profile,const OwnedAudioBankHeaders& headers,unsigned kind,
    const AudioSoundRequestCapture& current,AudioSoundRequestCapture& result,std::uint32_t& bankCount,
    std::vector<AudioBankMetadataWrite>& writes,std::string& error){
    const auto& h=headers.snapshot();if(!AudioBankLoadPrefixAccess::ready(profile)||!h.known||kind>2||!span(h.table,0,4)||!span(h.headers[0],0,4)||word(h.table,0)!=h.headers[0].coordinate||!h.headers[0].coordinate)
        return fail(error,"Menu packet needs current bank0 header binding and kind0..2");
    for(auto k:current.known)if(k>1)return fail(error,"Menu request current knownness invalid");
    try{auto n=current;std::vector<AudioBankMetadataWrite> stores;
        const auto put=[&](unsigned offset,unsigned value,unsigned pc,unsigned width){for(unsigned i=0;i<width;++i){n.bytes[offset+i]=std::uint8_t(value>>(8*i));n.known[offset+i]=1;}stores.push_back({pc,0x7b5c0+offset,value,std::uint8_t(width)});};
        put(0,9,0x2b9a8,4);put(14,0xffff,0x2b9b4,2);put(16,127,0x2b9c0,4);
        put(4,h.headers[0].coordinate,0x4ce54,4);put(12,kind,0x4ce5c,2);
        result=n;bankCount=word(h.headers[0],0);writes=std::move(stores);error.clear();return true;
    }catch(const std::exception& e){error=e.what();return false;}
}
bool prepare_audio_menu_bank(const std::filesystem::path& gam,AudioMenuBankProfile& out,std::string& error){
    AudioMenuBankProfile p;if(!prepare_front_end_heap(gam,p.heap_,error))return false;
    std::ifstream file(gam,std::ios::binary);struct Span{unsigned address,size;std::uint64_t hash;};
    const Span spans[]={{317192,196,16814193710330802185ull},{314536,116,184218922831617336ull},
        {65672,68,4967508438798654341ull},{488996,24,18055285620554621503ull}};for(const auto& span:spans){std::vector<unsigned char> bytes(span.size);file.seekg(span.address-0xf800);
        if(!file.read(reinterpret_cast<char*>(bytes.data()),bytes.size()))return fail(error,"Original menu bank entry source unavailable");
        std::uint64_t hash=14695981039346656037ull;for(auto b:bytes)hash=(hash^b)*1099511628211ull;
        if(hash!=span.hash)return fail(error,"Original menu bank entry source differs");}
    p.ready_=true;out=p;error.clear();return true;
}
bool select_audio_menu_bank_file(const AudioMenuBankProfile& profile,std::uint32_t mode,std::string& filename,std::string& error){
    if(!AudioBankLoadPrefixAccess::ready(profile))return fail(error,"Source bank0 selection profile unavailable");
    filename=(mode==2||mode==11||mode==6||mode==13)?"FETHUND.WAD":"FESOUND.WAD";
    error.clear();return true;
}
bool begin_audio_menu_bank(const AudioMenuBankProfile& profile,const AudioMenuBankEntryCall& call,
    const std::vector<std::uint8_t>& bytes,OwnedFrontEndHeap& heap,OwnedAudioBankHeaders& headers,OwnedAudioMenuBank& out,std::string& error){
    const auto& hs=heap.snapshot();const auto& bs=headers.snapshot();
    if(!AudioBankLoadPrefixAccess::ready(profile)||!call.current_file_bytes_observed||!call.exclusive_heap_and_headers_observed||!hs.known||hs.execution_stopped||!bs.known||out.snapshot().known||
       !call.generation||call.heap_generation!=hs.generation||bs.heap_generation!=hs.generation||call.headers_generation!=bs.generation||!call.sequence||call.sequence<=hs.last_sequence||call.sequence<=bs.last_sequence)
        return fail(error,"Menu bank entry needs current immutable file and genuine heap/header owners/order");
    try{if(bytes.size()<64||bytes.size()>0x200000)return fail(error,"Menu bank file extent unavailable");
        const auto fileWord=[&](std::size_t at){return std::uint32_t(bytes.at(at))|(std::uint32_t(bytes.at(at+1))<<8)|(std::uint32_t(bytes.at(at+2))<<16)|(std::uint32_t(bytes.at(at+3))<<24);};
        const auto declared=fileWord(0);if(declared!=bytes.size())return fail(error,"Menu bank declared allocation/file size differs");
        std::uint64_t total=0;for(unsigned i=0;i<3;++i)total+=fileWord(4+20*i+16)&0xfffffu;
        if(total>UINT32_MAX||64+total!=bytes.size())return fail(error,"Menu bank three sample lengths do not cover exact file payload");
        const auto& header=bs.headers[0];if(!span(header,0,16)||word(header,0)||word(header,12))return fail(error,"Menu bank0 header is not genuine empty owner");
        auto nextHeap=heap;auto nextHeaders=bs;AudioMenuBankSnapshot n;
        FrontEndHeapCall alloc;alloc.observed=true;alloc.source_address=0x107d4;alloc.argument=declared;alloc.generation=call.heap_generation;alloc.sequence=call.sequence;FrontEndHeapResult got;
        if(!execute_front_end_heap(AudioBankLoadPrefixAccess::heap(profile),alloc,nextHeap,got,error))return false;
        if(!backing(got.value,declared))return fail(error,"Menu bank allocation NULL/RAM domain unqualified");
        n.chunk.coordinate=got.value;n.chunk.bytes.resize(declared);n.chunk.known.resize(declared);
        // Both source bank0 files' size word includes itself. Native supplies only
        // actual remaining bytes; four unused allocation-tail bytes stay UNKNOWN.
        std::copy(bytes.begin()+4,bytes.end(),n.chunk.bytes.begin());std::fill(n.chunk.known.begin(),n.chunk.known.begin()+bytes.size()-4,1);
        n.sample_layout.index=0;n.sample_layout.count=3;n.sample_layout.declared_bytes=std::uint32_t(total);
        n.sample_layout.source_upload_called=true;n.sample_layout.table={0,60};n.sample_layout.samples={60,std::uint32_t(total)};
        for(unsigned i=0;i<3;++i){std::array<std::uint8_t,20> d{};std::copy_n(n.chunk.bytes.begin()+20*i,20,d.begin());n.sample_layout.descriptors.push_back(d);}
        for(unsigned i=0;i<3;++i){const auto at=20*i+8;const auto raw=std::uint16_t(n.chunk.bytes[at])|(std::uint16_t(n.chunk.bytes[at+1])<<8);const auto flags=(raw&0xfffeu)|8u;
            n.chunk.bytes[at]=std::uint8_t(flags);n.chunk.bytes[at+1]=std::uint8_t(flags>>8);n.writes.push_back({0x4d778,got.value+at,flags,2});}
        store(nextHeaders.headers[0],0,3);n.writes.push_back({0x4ccd8,header.coordinate,3,4});
        store(nextHeaders.headers[0],12,got.value);n.writes.push_back({0x4cce0,header.coordinate+12,got.value,4});
        nextHeaders.last_sequence=call.sequence;n.known=n.pending_upload=true;n.generation=call.generation;n.heap_generation=hs.generation;n.headers_generation=bs.generation;n.last_sequence=call.sequence;
        n.declared_allocation_bytes=declared;n.available_payload_bytes=std::uint32_t(bytes.size()-4);n.sample_coordinate=got.value+60;n.sample_bytes=std::uint32_t(total);n.next_source_address=0x4a740;n.caller_after_upload=0x4ccf8;
        auto alive=std::make_shared<std::atomic_bool>(true);heap=std::move(nextHeap);AudioBankLoadPrefixAccess::headers(headers)=std::move(nextHeaders);AudioBankLoadPrefixAccess::menu(out)=std::move(n);AudioBankLoadPrefixAccess::prefix_lifetime(out)=std::move(alive);error.clear();return true;
    }catch(const std::exception& e){error=e.what();return false;}
}

bool begin_audio_menu_bank_upload(const AudioMenuBankProfile& p,std::uint64_t generation,std::uint64_t sequence,
    const OwnedAudioServiceTail& tail,const OwnedAudioStreamingServices& streaming,const OwnedFrontEndHeap& heap,
    const OwnedAudioBankHeaders& headers,OwnedAudioMenuBank& menu,OwnedAudioBankUploadEntry& out,std::string& e){
    const auto& f=menu.snapshot();const auto& t=tail.snapshot();const auto& s=streaming.snapshot();const auto& h=heap.snapshot();const auto& b=headers.snapshot();const auto alive=AudioBankLoadPrefixAccess::prefix_lifetime(menu);
    if(!AudioBankLoadPrefixAccess::ready(p)||!alive||!alive->load()||!f.known||!f.pending_upload||f.next_source_address!=0x4a740||!t.known||!t.returned||!s.known||!h.known||h.execution_stopped||!b.known||out.snapshot().known||
       !generation||f.heap_generation!=h.generation||f.headers_generation!=b.generation||b.heap_generation!=h.generation||h.frontier<f.chunk.coordinate+f.declared_allocation_bytes||
       t.engine.coordinate!=s.engine.coordinate||t.engine.bytes!=s.engine.bytes||t.engine.known!=s.engine.known||!span(b.headers[0],0,16)||word(b.headers[0],0)!=3||word(b.headers[0],12)!=f.chunk.coordinate||
       !sequence||sequence<=f.last_sequence||sequence<=t.last_sequence||sequence<=s.last_sequence||sequence<=h.last_sequence||sequence<=b.last_sequence)
        return fail(e,"Menu upload needs genuine pending bank0 and current canonical owners");
    try{auto nf=f;AudioBankUploadEntrySnapshot n;n.known=n.waiting_for_first_pump=true;n.generation=generation;n.prefix_generation=f.generation;n.headers_generation=b.generation;n.heap_generation=h.generation;n.last_sequence=sequence;
        n.index=0;n.count=3;n.header_coordinate=b.headers[0].coordinate;n.table_coordinate=f.chunk.coordinate;n.source_coordinate=f.sample_coordinate;n.length=f.sample_bytes;n.pending_loader_return=0x4d798;n.next_source_address=0x4a7a8;
        n.engine=t.engine;n.ring=t.ring;n.tail_generation=t.generation;
        if(!span(t.engine,0x4c,8))return fail(e,"Menu upload preceding kind1 reservation unknown");
        n.expected_sample_frontier=word(t.engine,0x50)+word(t.engine,0x4c);nf.pending_upload=false;nf.next_source_address=n.next_source_address;nf.last_sequence=sequence;
        AudioBankLoadPrefixAccess::menu(menu)=std::move(nf);AudioBankLoadPrefixAccess::upload(out)=std::move(n);AudioBankLoadPrefixAccess::upload_lifetime(out)=alive;e.clear();return true;
    }catch(const std::exception& x){e=x.what();return false;}
}
bool rewind_completed_audio_menu_bank(const AudioMenuBankProfile& p,std::uint64_t sequence,const OwnedAudioBankUploadEntry& upload,
    const OwnedAudioStreamQueue& queue,const OwnedAudioSampleBackend& backend,OwnedFrontEndHeap& heap,OwnedAudioMenuBank& menu,std::string& e){
    const auto& u=upload.snapshot();const auto& m=menu.snapshot();const auto& q=queue.snapshot();const auto& b=backend.snapshot();const auto& h=heap.snapshot();const auto alive=AudioBankLoadPrefixAccess::prefix_lifetime(menu);
    if(!AudioBankLoadPrefixAccess::ready(p)||!upload.currently_valid()||!alive||!alive->load()||!m.known||m.heap_rewound||AudioBankLoadPrefixAccess::upload_lifetime(upload)!=alive||u.index||u.prefix_generation!=m.generation||u.next_source_address!=0x4d7a0||!u.postwait_finished||!u.event_delivered||!u.table_mutated||
       u.callee_return!=u.header_coordinate||u.wrapper_return||m.next_source_address!=0x4d7a0||!q.known||q.pending_transfer||!b.known||b.event_pending||!b.event_consumed||b.copied_bytes!=u.rounded_length||b.sample_target!=u.sample_target||
       q.tail_generation!=u.tail_generation||b.tail_generation!=u.tail_generation||b.queue_generation!=q.generation||b.queue_engine!=q.engine.coordinate||q.engine.coordinate!=u.engine.coordinate||q.engine.bytes!=u.engine.bytes||q.engine.known!=u.engine.known||q.ring.coordinate!=u.ring.coordinate||q.ring.bytes!=u.ring.bytes||q.ring.known!=u.ring.known||
       h.generation!=m.heap_generation||!sequence||sequence<=u.last_sequence||sequence<=m.last_sequence||sequence<=q.last_sequence||sequence<=b.last_sequence||sequence<=h.last_sequence)
        return fail(e,"Menu heap rewind requires genuine copied bytes, callback/postwait return and same lifetime");
    try{auto nh=heap;auto n=m;FrontEndHeapCall c;c.observed=true;c.source_address=0x1082c;c.argument=m.sample_coordinate;c.generation=h.generation;c.sequence=sequence;FrontEndHeapResult r;
        if(!execute_front_end_heap(AudioBankLoadPrefixAccess::heap(p),c,nh,r,e))return false;
        if(r.value||nh.snapshot().frontier!=m.sample_coordinate)return fail(e,"Menu original heap rewind rejected");
        n.chunk.bytes.resize(60);n.chunk.known.resize(60);n.heap_rewound=true;n.next_source_address=0x4ce6c;n.last_sequence=sequence;
        heap=std::move(nh);AudioBankLoadPrefixAccess::menu(menu)=std::move(n);alive->store(false,std::memory_order_release);e.clear();return true;
    }catch(const std::exception& x){e=x.what();return false;}
}

}
