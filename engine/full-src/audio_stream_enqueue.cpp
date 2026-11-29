#include "audio_stream_enqueue.h"
#include <new>
namespace hp1native {
struct AudioStreamEnqueueAccess {
    static bool ready(const AudioStreamEnqueueProfile& p){return p.ready_;}
    static auto& state(OwnedAudioStreamQueue& o){return o.state_;}
};
namespace {
bool fail(std::string& e,const char* x){e=x;return false;}
bool load(const AudioEngineRegion& r,std::size_t o,std::uint32_t& v,std::string& e){
    if(o+4>r.bytes.size()||r.known.size()!=r.bytes.size())return fail(e,"Audio enqueue native region extent unavailable");
    v=0;for(unsigned j=0;j<4;++j){if(!r.known[o+j])return fail(e,"Audio enqueue required current word unknown");v|=std::uint32_t(r.bytes[o+j])<<(8*j);}return true;
}
void store(AudioEngineRegion& r,std::size_t o,std::uint32_t v){for(unsigned j=0;j<4;++j){r.bytes[o+j]=std::uint8_t(v>>(8*j));r.known[o+j]=1;}}
}
bool prepare_audio_stream_enqueue(const std::filesystem::path& gam,AudioStreamEnqueueProfile& out,std::string& e){
    FrontEndHeapProfile qualified;if(!prepare_front_end_heap(gam,qualified,e))return false;
    AudioStreamEnqueueProfile p;p.ready_=true;out=p;return true;
}
bool bind_audio_stream_queue(const AudioStreamEnqueueProfile& p,const AudioStreamQueueBinding& b,
    const OwnedAudioServiceTail& tail,OwnedAudioStreamQueue& out,std::string& e){
    e.clear();const auto& t=tail.snapshot();
    if(!AudioStreamEnqueueAccess::ready(p)||!b.current_tail_binding_observed||!b.exclusive_stable_regions_observed||
       !t.known||!t.returned||b.tail_generation!=t.generation||!b.generation||b.generation<=out.snapshot().generation||
       !b.sequence||b.sequence<=t.last_sequence||b.sequence<=out.snapshot().last_sequence||
       t.engine.bytes.size()!=0x160||t.engine.known.size()!=0x160||t.ring.bytes.size()!=0x700||t.ring.known.size()!=0x700)
        return fail(e,"Audio enqueue current tail/regions/order binding unavailable");
    try{AudioStreamQueueSnapshot n;n.known=true;n.generation=b.generation;n.last_sequence=b.sequence;
        n.tail_generation=t.generation;n.engine=t.engine;n.ring=t.ring;AudioStreamEnqueueAccess::state(out)=std::move(n);return true;
    }catch(const std::bad_alloc&){return fail(e,"Audio enqueue capture allocation refused");}
}
bool enqueue_audio_stream(const AudioStreamEnqueueProfile& p,const AudioStreamEnqueueInput& in,
    OwnedAudioStreamQueue& out,std::string& e){
    e.clear();const auto& s=out.snapshot();
    if(!AudioStreamEnqueueAccess::ready(p)||!s.known||s.pending_transfer||!in.actual46E14_call_observed||
       in.generation!=s.generation||!in.sequence||in.sequence<=s.last_sequence)
        return fail(e,"Audio enqueue actual call/owner/order or prior transfer unavailable");
    try{
        auto n=s;n.returned=false;n.return_value_known=false;n.return_value=0;n.next_source_address=0;
        std::uint32_t node=0,status=0;
        if(!load(n.engine,0x3C,node,e))return false;
        if(node<n.ring.coordinate||(node-n.ring.coordinate)%28||std::uint64_t(node-n.ring.coordinate)+28>n.ring.bytes.size())
            return fail(e,"Audio enqueue current ring node outside owned storage");
        const auto at=std::size_t(node-n.ring.coordinate);
        if(!load(n.ring,at+4,status,e))return false;
        if(status){n.returned=true;n.return_value_known=true;n.return_value=status;n.last_sequence=in.sequence;
            AudioStreamEnqueueAccess::state(out)=std::move(n);return true;}
        std::uint32_t count=0,next=0,head=0;
        if(!load(n.engine,0x30,count,e)||!load(n.ring,at,next,e)||!load(n.engine,0x38,head,e))return false;
        if(in.service_coordinate&&!in.current_service_identity_known)return fail(e,"Audio enqueue current service+5C identity unknown");
        if(head==node&&!in.current_global_engine_binding_observed)return fail(e,"Audio enqueue immediate global engine binding unknown");
        store(n.engine,0x30,count+1);store(n.ring,at+0x18,in.service_coordinate);
        store(n.ring,at+0xC,in.source_coordinate);store(n.ring,at+0x10,in.spu_coordinate);
        const auto rounded=(in.length+63u)&0xFFFFFFC0u;
        store(n.ring,at+8,rounded);store(n.ring,at+4,1);
        store(n.ring,at+0x14,in.service_coordinate?in.service_identity:0);
        store(n.engine,0x3C,next);n.last_sequence=in.sequence;
        if(head==node){
            store(n.ring,at+4,2);store(n.engine,0xB0,in.source_coordinate);
            n.pending_transfer=true;n.pending_call_sequence=in.sequence;n.pending_resume_address=0x46ED4;n.pending_node=node;n.pending_spu_coordinate=in.spu_coordinate;
            n.pending_source_coordinate=in.source_coordinate;n.pending_length=rounded;n.next_source_address=0x5FDA8;
        }else{
            //46EDC subtracts into V0 itself before46EE0 stores and the JR.
            // No intervening helper on this deferred path, so it returns the
            // restored raw counter, not a Boolean success value.
            n.returned=true;n.return_value_known=true;n.return_value=count;store(n.engine,0x30,count);
        }
        AudioStreamEnqueueAccess::state(out)=std::move(n);return true;
    }catch(const std::bad_alloc&){return fail(e,"Audio enqueue native region allocation refused");}
}
}
