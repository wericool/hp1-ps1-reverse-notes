#include "audio_kind1_prefix.h"
#include <limits>
#include <new>
#include <stdexcept>
namespace hp1native {
struct AudioKind1PrefixAccess {
    static bool ready(const AudioKind1PrefixProfile& p){return p.ready_;}
    static const auto& heap(const AudioKind1PrefixProfile& p){return p.heap_;}
    static const auto& arena(const AudioKind1PrefixProfile& p){return p.arena_;}
    static const auto& queue(const AudioKind1PrefixProfile& p){return p.queue_;}
    static const auto& transfer(const AudioKind1PrefixProfile& p){return p.transfer_;}
    static const auto& completion(const AudioKind1PrefixProfile& p){return p.completion_;}
    static auto& state(OwnedAudioKind1Prefix& o){return o.state_;}
    static auto& identity(OwnedAudioKind1Prefix& o){return o.producer_identity_;}
    static auto identity(const OwnedAudioKind1Prefix& o){return o.producer_identity_;}
    static auto identity(const OwnedAudioGeneratedStream& o){return o.identity_;}
    static auto& tail(OwnedAudioServiceTail& o){return o.state_;}
    static auto& services(OwnedAudioStreamingServices& o){return o.state_;}
};
namespace {
bool fail(std::string& e,const char* s){e=s;return false;}
AudioEngineRegion region(std::uint32_t c,std::size_t n){
    if(!c||(c&3u)||std::uint64_t(c)+n>0x200000)throw std::logic_error("Kind1 native allocation RAM bounds refused");
    AudioEngineRegion r;r.coordinate=c;r.bytes.resize(n);r.known.resize(n);return r;
}
struct Memory {
    AudioKind1PrefixSnapshot& n;
    AudioEngineRegion& at(std::uint32_t c,unsigned width){
        for(auto* r:{&n.storage.manager,&n.storage.commands,&n.storage.logical_records,&n.storage.engine,&n.auxiliary})
            if(c>=r->coordinate&&std::uint64_t(c-r->coordinate)+width<=r->bytes.size())return *r;
        throw std::logic_error("Kind1 native coordinate outside owned regions");
    }
    std::uint32_t read(std::uint32_t c){
        auto& r=at(c,4);const auto p=c-r.coordinate;std::uint32_t value=0;
        for(unsigned j=0;j<4;++j){if(!r.known[p+j])throw std::logic_error("Kind1 required current word unknown");value|=std::uint32_t(r.bytes[p+j])<<(8*j);}return value;
    }
    void write(std::uint32_t c,std::uint32_t value,std::uint32_t pc,unsigned width=4){
        auto& r=at(c,width);const auto p=c-r.coordinate;
        for(unsigned j=0;j<width;++j){r.bytes[p+j]=std::uint8_t(value>>(8*j));r.known[p+j]=1;}
        n.storage.writes.push_back({pc,c,value,std::uint8_t(width)});
    }
    void prepend(std::uint32_t node,std::uint32_t sentinel){
        const auto old=read(sentinel);write(node+4,sentinel,0x47750);write(node,old,0x47754);
        if(old)write(old+4,node,0x47768);
        write(sentinel,node,0x47770);
    }
};
}
bool prepare_audio_kind1_prefix(const std::filesystem::path& gam,AudioKind1PrefixProfile& out,std::string& e){
    AudioKind1PrefixProfile n;
    if(!prepare_front_end_heap(gam,n.heap_,e)||!prepare_audio_address_arena(gam,n.arena_,e)||
        !prepare_audio_stream_enqueue(gam,n.queue_,e)||!prepare_audio_sample_transfer(gam,n.transfer_,e)||
        !prepare_audio_transfer_completion(gam,n.completion_,e))return false;
    n.ready_=true;out=n;return true;
}
bool execute_audio_kind1_prefix(const AudioKind1PrefixProfile& p,std::uint64_t gen,std::uint64_t seq,
    const OwnedAudioResourceManager& first,OwnedAudioServiceTail& tail,OwnedFrontEndHeap& heap,OwnedAudioAddressArena& arena,
    OwnedAudioStreamingServices& services,OwnedAudioKind1Prefix& out,std::string& e){
    e.clear();const auto& f=first.snapshot();const auto& t=tail.snapshot();const auto& h=heap.snapshot();const auto& a=arena.snapshot();const auto& s=services.snapshot();
    if(!AudioKind1PrefixAccess::ready(p)||!f.known||!f.returned||!f.published||!f.return_value||f.next_source_address!=0x4C5E0||
        !s.known||s.next_source_address!=0x4C5E0||!t.known||!t.returned||!h.known||h.execution_stopped||!a.known||a.descriptor_coordinate!=0x7879C||
        f.tail_generation!=t.generation||f.heap_generation!=h.generation||s.arena_generation!=a.generation||
        f.engine.coordinate!=t.engine.coordinate||f.engine.bytes!=t.engine.bytes||f.engine.known!=t.engine.known||
        s.engine.bytes!=t.engine.bytes||s.engine.known!=t.engine.known||s.engine.coordinate!=t.engine.coordinate||
        !gen||gen<=out.snapshot().generation||!seq||seq<=f.last_sequence||seq<=t.last_sequence||seq<=h.last_sequence||seq<=a.last_sequence||seq<=s.last_sequence||
        seq<=out.snapshot().last_sequence||seq>std::numeric_limits<std::uint64_t>::max()-7)
        return fail(e,"Kind1 private first-manager/current engine/heap/arena/caller order unavailable");
    try {
        auto nh=heap;auto na=arena;auto nt=t;auto ns=s;AudioKind1PrefixSnapshot n;
        n.generation=gen;n.first_manager_generation=f.generation;n.tail_generation=t.generation;n.heap_generation=h.generation;n.arena_generation=a.generation;
        n.storage.engine=t.engine;n.storage.generation=gen;n.storage.tail_generation=t.generation;n.storage.heap_generation=h.generation;Memory mem{n};
        if(mem.read(t.engine.coordinate)!=f.return_value)return fail(e,"Kind1 actual previous manager head differs");
        const std::uint64_t start=h.frontier,end=start+100+112*32+76*32+40;
        for(const auto* r:{&t.engine,&t.ring,&f.manager,&f.commands,&f.logical_records})
            if(start<std::uint64_t(r->coordinate)+r->bytes.size()&&r->coordinate<end)return fail(e,"Kind1 allocation aliases prior owned regions");
        FrontEndHeapCall c;c.observed=true;c.generation=h.generation;c.sequence=seq;FrontEndHeapResult got;
        auto alloc=[&](std::uint32_t pc,std::uint32_t arg){
            c.source_address=pc;c.argument=arg;
            if(!execute_front_end_heap(AudioKind1PrefixAccess::heap(p),c,nh,got,e))return false;
            n.last_sequence=c.sequence++;return true;
        };
        if(!alloc(0x10804,0))return false;
        n.storage.saved_heap_frontier=got.value;
        if(!alloc(0x107D4,100))return false;
        bool rewind=false;
        if(!got.value)n.source_failed=true;
        else {
            n.storage.manager=region(got.value,100);const auto m=got.value,q=m+0x20;
            if(!alloc(0x107D4,112*32))return false;
            if(!got.value){n.source_failed=true;rewind=true;}
            else {
                n.storage.commands=region(got.value,112*32);
                for(const auto& w:std::array<std::array<std::uint32_t,2>,6>{{{{4,0x47804}},{{0,0x47808}},{{12,0x4780C}},{{8,0x47810}},{{20,0x47814}},{{16,0x47818}}}})mem.write(q+w[0],0,w[1]);
                mem.write(q+24,128,0x47820);
                for(unsigned i=0;i<128;++i)mem.prepend(n.storage.commands.coordinate+i*28,q);
                if(!alloc(0x107D4,76*32))return false;
                if(!got.value){n.source_failed=true;rewind=true;}
                else {
                    n.storage.logical_records=region(got.value,76*32);
                    mem.write(m+0x14,0,0x4ADB8);mem.write(m+0x10,0,0x4ADBC);mem.write(m+0x1C,0,0x4ADC0);mem.write(m+0x18,0,0x4ADC4);
                    for(unsigned i=0;i<32;++i){const auto r=n.storage.logical_records.coordinate+i*76;
                        mem.write(r+0x3A,0,0x4ADF0,1);mem.write(r+0x3E,1,0x4ADF4,1);
                        mem.write(r+0x1C,0,0x4ADF8);mem.write(r+0x18,0,0x4ADFC);mem.write(r+0x10,0,0x4AE00);mem.write(r+0x14,0,0x4AE04);
                        mem.write(r+0x28,128,0x4AE08);mem.write(r+0x2C,128,0x4AE0C);mem.write(r+0x20,4096,0x4AE14);mem.prepend(r,m+0x10);
                    }
                    mem.write(m+8,t.engine.coordinate,0x4AE34);mem.write(m+0x58,mem.read(t.engine.coordinate+0xAC),0x4AE40);
                    mem.write(m+0x4C,1,0x4AE4C);mem.write(m,0,0x4AE58);mem.write(m+0x5C,128,0x4AE5C);mem.write(m+0x50,32,0x4AE60);
                    mem.write(m+4,0,0x4AE6C);mem.write(m+0x54,mem.read(t.engine.coordinate+0xA8),0x4AE74);
                    // Actual kind1 initializer allocates40 BEFORE reading flag.
                    if(!alloc(0x107D4,40))return false;
                    if(!got.value){n.source_failed=true;rewind=true;}
                    else {
                        n.auxiliary=region(got.value,40);
                        if(mem.read(t.engine.coordinate+4)&1u)return fail(e,"Kind1 first one-time initializer flag already set");
                        mem.write(t.engine.coordinate+0x44,512,0x4A198);mem.write(t.engine.coordinate+0x48,0,0x4A1A0);mem.write(t.engine.coordinate+0x4C,2048,0x4A1A8);
                        AudioAddressArenaCall reserve;reserve.observed=true;reserve.source_address=0x46B88;reserve.descriptor_coordinate=0x7879C;
                        reserve.argument=2048;reserve.generation=a.generation;reserve.sequence=c.sequence++;AudioAddressArenaResult result;
                        if(!execute_audio_address_arena(AudioKind1PrefixAccess::arena(p),reserve,na,result,e))return false;
                        n.last_sequence=reserve.sequence;n.sample_base=result.value;mem.write(t.engine.coordinate+0x50,result.value,0x4A1B0);
                        if(!result.value){n.source_failed=true;rewind=true;}
                    }
                }
            }
        }
        if(rewind&&!alloc(0x1082C,n.storage.saved_heap_frontier))return false;
        n.known=true;n.storage.known=true;n.storage.last_sequence=n.last_sequence;
        n.next_source_address=n.source_failed?0x4C5FC:0x4A1BC;
        n.storage.next_source_address=n.next_source_address;
        if(n.source_failed){n.storage.returned=true;n.storage.source_allocation_failed=true;n.storage.published=true;
            n.storage.published_coordinate=0x7887C;n.storage.writes.push_back({0x4C5F8,0x7887C,0,4});}
        // Source manager has NOT yet been prepended andC is NOT initialized.
        nt.engine=n.storage.engine;nt.last_sequence=n.last_sequence;ns.engine=nt.engine;ns.last_sequence=n.last_sequence;ns.next_source_address=n.next_source_address;
        heap=std::move(nh);arena=std::move(na);AudioKind1PrefixAccess::tail(tail)=std::move(nt);AudioKind1PrefixAccess::services(services)=std::move(ns);
        AudioKind1PrefixAccess::state(out)=std::move(n);return true;
    }catch(const std::bad_alloc&){return fail(e,"Kind1 native storage allocation refused");}
    catch(const std::logic_error& x){e=x.what();return false;}
}
bool begin_audio_kind1_generated_stream(const AudioKind1PrefixProfile& p,const AudioGeneratedStreamProfile& gp,
    const AudioSampleBackendBinding& binding,std::uint32_t stack,std::uint64_t sequence,const OwnedAudioServiceTail& tail,
    OwnedAudioKind1Prefix& prefix,OwnedAudioStreamQueue& queue,OwnedAudioSampleBackend& backend,
    OwnedAudioTransferServices& services,OwnedAudioGeneratedStream& program,std::string& e){
    e.clear();const auto& n=prefix.snapshot();const auto& t=tail.snapshot();
    if(!AudioKind1PrefixAccess::ready(p)||!n.known||n.source_failed||n.producer_started||n.next_source_address!=0x4A1BC||
        n.tail_generation!=t.generation||n.storage.engine.bytes!=t.engine.bytes||n.storage.engine.known!=t.engine.known||n.storage.engine.coordinate!=t.engine.coordinate||
        !sequence||sequence<=n.last_sequence||sequence<=t.last_sequence||sequence>std::numeric_limits<std::uint64_t>::max()-3||
        binding.sequence!=sequence||binding.generation!=n.generation||binding.tail_generation!=n.tail_generation||
        queue.snapshot().known||backend.snapshot().known||services.snapshot().known||program.snapshot().known)
        return fail(e,"Kind1 private successful reservation/current engine/fresh generator owners unavailable");
    try {
        auto nq=queue;auto nb=backend;auto ns=services;auto np=program;auto next=n;
        AudioStreamQueueBinding qb;qb.current_tail_binding_observed=qb.exclusive_stable_regions_observed=true;
        qb.generation=n.generation;qb.tail_generation=n.tail_generation;qb.sequence=sequence;
        if(!bind_audio_stream_queue(AudioKind1PrefixAccess::queue(p),qb,tail,nq,e)||
            !bind_audio_sample_backend(AudioKind1PrefixAccess::transfer(p),binding,tail,nb,e)||
            !capture_audio_transfer_services(AudioKind1PrefixAccess::completion(p),n.generation,sequence,{},ns,e))return false;
        AudioGeneratedStreamCall c;c.actual4A02C_entry_observed=c.current4A1C0_caller_observed=c.current_global_engine_observed=c.exclusive_source_queue_backend_observed=true;
        c.generation=n.generation;c.sequence=sequence+1;c.base=n.sample_base;c.extent=2048;c.stack_buffer_coordinate=stack;
        if(!begin_audio_generated_stream(gp,c,nq,nb,ns,np,e))return false;
        next.producer_started=true;next.producer_generation=np.snapshot().generation;next.queue_generation=nq.snapshot().generation;next.backend_generation=nb.snapshot().generation;
        next.producer_source_coordinate=np.source_snapshot().coordinate;
        next.last_sequence=np.snapshot().last_sequence;next.next_source_address=np.snapshot().next_source_address;
        const auto identity=AudioKind1PrefixAccess::identity(np);
        if(!identity)return fail(e,"Kind1 actual producer private identity missing");
        queue=std::move(nq);backend=std::move(nb);services=std::move(ns);program=std::move(np);
        AudioKind1PrefixAccess::state(prefix)=std::move(next);AudioKind1PrefixAccess::identity(prefix)=identity;return true;
    }catch(const std::bad_alloc&){return fail(e,"Kind1 generator private bridge native storage refused");}
}
bool resume_audio_kind1_after_generated_stream(std::uint64_t sequence,OwnedAudioKind1Prefix& prefix,
    const OwnedAudioGeneratedStream& program,const OwnedAudioStreamQueue& queue,const OwnedAudioSampleBackend& backend,
    OwnedAudioServiceTail& tail,OwnedAudioStreamingServices& services,std::string& e){
    e.clear();const auto& n=prefix.snapshot();const auto& p=program.snapshot();const auto& q=queue.snapshot();const auto& b=backend.snapshot();const auto& t=tail.snapshot();const auto& s=services.snapshot();
    if(!n.known||!n.producer_started||n.producer_completed||!AudioKind1PrefixAccess::identity(prefix)||AudioKind1PrefixAccess::identity(prefix)!=AudioKind1PrefixAccess::identity(program)||!p.known||!p.returned||p.completed_blocks!=33||p.submitted_blocks!=33||p.return_value!=1||p.next_source_address!=0x4A1C8||
        p.generation!=n.producer_generation||p.base!=n.sample_base||p.extent!=2048||q.generation!=n.queue_generation||b.generation!=n.backend_generation||
        p.engine_coordinate!=n.storage.engine.coordinate||p.ring_coordinate!=t.ring.coordinate||q.engine.coordinate!=p.engine_coordinate||b.queue_engine!=p.engine_coordinate||
        !q.known||q.pending_transfer||!b.known||b.event_pending||!b.event_consumed||b.execution_stopped||
        n.tail_generation!=t.generation||s.tail_generation!=t.generation||s.engine.bytes!=t.engine.bytes||s.engine.known!=t.engine.known||
        t.engine.bytes!=n.storage.engine.bytes||t.engine.known!=n.storage.engine.known||
        !sequence||sequence<=n.last_sequence||sequence<=p.last_sequence||sequence<=q.last_sequence||sequence<=b.last_sequence||sequence<=t.last_sequence||sequence<=s.last_sequence)
        return fail(e,"Kind1 actual private completed producer/current engine owners/order unavailable");
    try {
        auto next=n;auto nt=t;auto ns=s;
        next.producer_completed=true;next.last_sequence=sequence;next.next_source_address=0x4A1C8;next.storage.engine=q.engine;
        next.storage.last_sequence=sequence;next.storage.next_source_address=0x4A1C8;
        nt.engine=q.engine;nt.ring=q.ring;nt.backend=b.controls;nt.last_sequence=sequence;
        ns.engine=q.engine;ns.last_sequence=sequence;ns.next_source_address=0x4A1C8;
        AudioKind1PrefixAccess::state(prefix)=std::move(next);AudioKind1PrefixAccess::tail(tail)=std::move(nt);AudioKind1PrefixAccess::services(services)=std::move(ns);return true;
    }catch(const std::bad_alloc&){return fail(e,"Kind1 completed producer reconciliation native storage refused");}
}
}
