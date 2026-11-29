#include "audio_generated_stream.h"
#include <atomic>
#include <limits>
#include <new>
namespace hp1native {
struct AudioGeneratedStreamAccess {
    static bool ready(const AudioGeneratedStreamProfile& p){return p.ready_;}
    static const auto& queue(const AudioGeneratedStreamProfile& p){return p.queue_;}
    static const auto& transfer(const AudioGeneratedStreamProfile& p){return p.transfer_;}
    static const auto& continuation(const AudioGeneratedStreamProfile& p){return p.continuation_;}
    static const auto& completion(const AudioGeneratedStreamProfile& p){return p.completion_;}
    static auto& state(OwnedAudioGeneratedStream& o){return o.state_;}
    static auto& identity(OwnedAudioGeneratedStream& o){return o.identity_;}
    static auto& source(OwnedAudioGeneratedStream& o){return o.source_;}
    static auto& source_state(OwnedAudioSampleSource& o){return o.state_;}
};
namespace {
std::atomic<std::uint64_t> next_generated_identity{1};
bool fail(std::string& e,const char* s){e=s;return false;}
bool word(const AudioEngineRegion& r,std::size_t at,std::uint32_t& v){
    if(r.bytes.size()!=r.known.size()||at+4>r.bytes.size())return false;
    v=0;for(unsigned i=0;i<4;++i){if(!r.known[at+i])return false;v|=std::uint32_t(r.bytes[at+i])<<(8*i);}return true;
}
bool empty(const AudioStreamQueueSnapshot& q){
    std::uint32_t head=0,tail=0,critical=0,deferred=0;
    return q.known&&!q.pending_transfer&&word(q.engine,0x38,head)&&word(q.engine,0x3C,tail)&&
        head==tail&&word(q.engine,0x30,critical)&&critical==0&&word(q.engine,0x34,deferred)&&deferred==0;
}
void mutate(OwnedAudioGeneratedStream& p,std::uint32_t at,std::uint32_t value,std::uint32_t pc,std::uint64_t seq){
    auto& s=AudioGeneratedStreamAccess::source_state(AudioGeneratedStreamAccess::source(p));
    for(unsigned j=0;j<4;++j){s.bytes[at+j]=std::uint8_t(value>>(8*j));s.byte_known[at+j]=1;}
    s.last_writer=pc;s.sequence=seq;
}
bool submit(const AudioGeneratedStreamProfile& p,std::uint64_t seq,OwnedAudioStreamQueue& q,OwnedAudioGeneratedStream& program,std::string& e){
    auto& n=AudioGeneratedStreamAccess::state(program);const auto& src=program.source_snapshot();
    const auto index=n.submitted_blocks;
    AudioStreamEnqueueInput in;in.actual46E14_call_observed=in.current_global_engine_binding_observed=true;
    in.generation=q.snapshot().generation;in.sequence=seq;in.source_coordinate=src.coordinate;
    in.spu_coordinate=n.base+(index==32?2048-64:64*index);in.length=64;
    if(!enqueue_audio_stream(AudioGeneratedStreamAccess::queue(p),in,q,e))return false;
    if(!q.snapshot().pending_transfer||q.snapshot().pending_length!=64||q.snapshot().pending_resume_address!=0x46ED4)
        return fail(e,"Generated stream actual immediate native enqueue unavailable");
    AudioGeneratedBlockReceipt r;r.index=index;r.source_call=index==0?0x4A088:index==32?0x4A110:0x4A0C8;
    r.wait_call=index==0?0x4A094:index==32?0x4A11C:0x4A0D4;r.target=in.spu_coordinate;r.queue_sequence=seq;r.bytes=src.bytes;
    n.receipts.push_back(std::move(r));n.submitted_blocks++;n.pending_call_sequence=seq;n.last_sequence=seq;
    n.waiting=true;n.next_source_address=index==0?0x4A090:index==32?0x4A118:0x4A0D0;return true;
}
}
bool prepare_audio_generated_stream(const std::filesystem::path& gam,AudioGeneratedStreamProfile& out,std::string& e){
    AudioGeneratedStreamProfile n;
    if(!prepare_audio_stream_enqueue(gam,n.queue_,e)||!prepare_audio_sample_transfer(gam,n.transfer_,e)||
        !prepare_audio_transfer_continuation(gam,n.continuation_,e)||!prepare_audio_transfer_completion(gam,n.completion_,e))return false;
    n.ready_=true;out=n;return true;
}
bool begin_audio_generated_stream(const AudioGeneratedStreamProfile& p,const AudioGeneratedStreamCall& c,
    OwnedAudioStreamQueue& queue,const OwnedAudioSampleBackend& backend,const OwnedAudioTransferServices& services,
    OwnedAudioGeneratedStream& out,std::string& e){
    e.clear();const auto& q=queue.snapshot();const auto& b=backend.snapshot();const auto& s=services.snapshot();
    if(!AudioGeneratedStreamAccess::ready(p)||!c.actual4A02C_entry_observed||!c.current4A1C0_caller_observed||
        !c.current_global_engine_observed||!c.exclusive_source_queue_backend_observed||!empty(q)||!b.known||b.execution_stopped||b.event_pending||
        !s.known||(out.snapshot().known&&!out.snapshot().returned)||b.queue_engine!=q.engine.coordinate||b.queue_ring!=q.ring.coordinate||b.tail_generation!=q.tail_generation||
        !b.controls.shift_known||b.controls.shift!=3||c.extent!=2048||c.base<0x1010||(c.base&7u)||std::uint64_t(c.base)+2048>0x80000||
        !c.stack_buffer_coordinate||(c.stack_buffer_coordinate&3u)||std::uint64_t(c.stack_buffer_coordinate)+64>0x200000||
        !c.generation||c.generation<=out.snapshot().generation||!c.sequence||c.sequence<=q.last_sequence||c.sequence<=b.last_sequence||
        c.sequence<=s.last_sequence||c.sequence<=out.snapshot().last_sequence||c.sequence>std::numeric_limits<std::uint64_t>::max()-2)
        return fail(e,"Generated stream real shipped caller/current empty queue/backend/stack/order unavailable");
    if(b.alignment_enabled&&(!b.alignment_unit_known||!b.alignment_unit||c.base%b.alignment_unit||64%b.alignment_unit))
        return fail(e,"Generated stream selected exact target alignment unavailable");
    for(const auto* region:{&q.engine,&q.ring})
        if(std::uint64_t(c.stack_buffer_coordinate)<std::uint64_t(region->coordinate)+region->bytes.size()&&
            std::uint64_t(region->coordinate)<std::uint64_t(c.stack_buffer_coordinate)+64)
            return fail(e,"Generated stream stack source overlaps current owned audio regions");
    try {
        auto nq=queue;OwnedAudioGeneratedStream n;auto& ns=AudioGeneratedStreamAccess::state(n);
        ns.known=true;ns.generation=c.generation;ns.queue_generation=q.generation;ns.backend_generation=b.generation;ns.services_generation=s.generation;
        ns.engine_coordinate=q.engine.coordinate;ns.ring_coordinate=q.ring.coordinate;ns.base=c.base;ns.extent=c.extent;
        AudioInitialPatternCall initial;initial.actual4A02C_first_block_observed=initial.exclusive_stack_buffer_observed=true;
        initial.generation=c.generation;initial.sequence=c.sequence;initial.stack_buffer_coordinate=c.stack_buffer_coordinate;
        if(!produce_audio_initial_pattern(AudioGeneratedStreamAccess::transfer(p),initial,AudioGeneratedStreamAccess::source(n),e)||
            !submit(p,c.sequence+1,nq,n,e))return false;
        const auto identity=next_generated_identity.fetch_add(1);
        if(!identity)return fail(e,"Generated stream native identity exhausted");
        AudioGeneratedStreamAccess::identity(n)=identity;
        queue=std::move(nq);out=std::move(n);return true;
    }catch(const std::bad_alloc&){return fail(e,"Generated stream native storage refused");}
}
bool advance_audio_generated_stream(const AudioGeneratedStreamProfile& p,std::uint64_t sequence,
    OwnedAudioStreamQueue& queue,OwnedAudioSampleBackend& backend,OwnedAudioTransferServices& services,
    OwnedAudioGeneratedStream& program,std::string& e){
    e.clear();const auto& n=program.snapshot();const auto& q=queue.snapshot();const auto& b=backend.snapshot();const auto& s=services.snapshot();
    if(!AudioGeneratedStreamAccess::ready(p)||!n.known||!n.waiting||n.returned||n.completed_blocks>=33||n.submitted_blocks!=n.completed_blocks+1||
        !q.pending_transfer||q.pending_call_sequence!=n.pending_call_sequence||q.generation!=n.queue_generation||b.generation!=n.backend_generation||
        s.generation!=n.services_generation||q.engine.coordinate!=n.engine_coordinate||q.ring.coordinate!=n.ring_coordinate||
        !sequence||sequence<=n.last_sequence||sequence<=q.last_sequence||sequence<=b.last_sequence||sequence<=s.last_sequence||
        sequence>std::numeric_limits<std::uint64_t>::max()-5)
        return fail(e,"Generated stream private pending block/current owners/order unavailable");
    try {
        auto np=program;auto nq=queue;auto nb=backend;auto ns=services;
        auto& next=AudioGeneratedStreamAccess::state(np);
        AudioSampleTransferCall tc;tc.current_queue_and_source_observed=tc.exclusive_source_observed=true;
        tc.generation=n.completed_blocks+1;tc.queue_generation=q.generation;tc.queue_sequence=n.pending_call_sequence;
        tc.source_generation=np.source_snapshot().generation;tc.backend_generation=b.generation;tc.sequence=sequence;
        OwnedAudioSampleTransfer transfer;
        if(!transfer_audio_sample(AudioGeneratedStreamAccess::transfer(p),tc,nq,AudioGeneratedStreamAccess::source(np),nb,transfer,e))return false;
        if(!transfer.snapshot().returned||!transfer.snapshot().bytes_copied||transfer.snapshot().copied_bytes!=64||
            transfer.snapshot().sample_target!=next.receipts.back().target)return fail(e,"Generated stream selected exact64 byte transfer unavailable");
        AudioTransferCompletionCall ec;ec.current_queue_and_backend_observed=ec.current_global_engine_observed=ec.exclusive_services_observed=true;
        ec.queue_generation=q.generation;ec.backend_generation=b.generation;ec.services_generation=s.generation;ec.sequence=sequence+1;
        AudioTransferCompletionResult completion;
        // Native serialized policy: deliver the actual copied-byte event while
        // source46E14 is critical; it defers. The real46ED4 return then allows
        // the actual46D08 pump inside46DE0 to drain it.
        if(!deliver_audio_transfer_completion(AudioGeneratedStreamAccess::completion(p),ec,nb,nq,ns,completion,e)||
            !completion.deferred)return fail(e,"Generated stream selected real early callback unavailable");
        AudioTransferContinuationCall cc;cc.current_transfer_and_queue_observed=cc.exclusive_queue_observed=true;
        cc.queue_generation=q.generation;cc.transfer_generation=transfer.snapshot().generation;cc.backend_generation=b.generation;cc.sequence=sequence+2;
        if(!resume_audio_transfer_caller(AudioGeneratedStreamAccess::continuation(p),cc,transfer,nb,nq,e))return false;
        ec.sequence=sequence+3;
        if(!pump_audio_transfer_completion(AudioGeneratedStreamAccess::completion(p),ec,nb,nq,ns,completion,e))return false;
        std::uint32_t head=0,tail=0;
        if(!completion.returned||completion.started_next||!word(nq.snapshot().engine,0x38,head)||!word(nq.snapshot().engine,0x3C,tail))
            return fail(e,"Generated stream actual wait pump/queue reads unavailable");
        const auto wait=std::uint32_t((head^tail)<1u); //46E04/46E08
        if(!wait||!empty(nq.snapshot()))return fail(e,"Generated stream selected serialized wait did not drain");
        next.receipts.back().event_identity=transfer.snapshot().event_identity;next.receipts.back().wait_return=wait;
        next.completed_blocks++;next.waiting=false;next.last_sequence=sequence+3;
        if(next.completed_blocks==33){next.returned=true;next.return_value=wait;next.next_source_address=0x4A1C8;}
        else {
            if(next.completed_blocks==1)mutate(np,0,0x020C,0x4A0A4,sequence+4);
            if(next.completed_blocks==32)mutate(np,48,0x030C,0x4A108,sequence+4);
            // S3 is captured ONCE at4A0B8; middle backedge targets4A0BC.
            // Every submission remains64 bytes even as destination advances.
            if(!submit(p,sequence+5,nq,np,e))return false;
        }
        queue=std::move(nq);backend=std::move(nb);services=std::move(ns);program=std::move(np);return true;
    }catch(const std::bad_alloc&){return fail(e,"Generated stream native step storage refused");}
}
}
