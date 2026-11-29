#include "audio_transfer_completion.h"
#include <new>
namespace hp1native {
struct AudioTransferCompletionAccess {
    static bool ready(const AudioTransferCompletionProfile& p){return p.ready_;}
    static auto& state(OwnedAudioStreamQueue& o){return o.state_;}
    static auto& state(OwnedAudioSampleBackend& o){return o.state_;}
    static auto& state(OwnedAudioTransferServices& o){return o.state_;}
};
namespace {
bool fail(std::string& e,const char* why){e=why;return false;}
bool load(const AudioEngineRegion& r,std::size_t at,std::uint32_t& v,std::string& e){
    if(r.known.size()!=r.bytes.size()||at+4>r.bytes.size())return fail(e,"Audio completion current extent unavailable");
    v=0;for(unsigned j=0;j<4;++j){if(!r.known[at+j])return fail(e,"Audio completion required current word unknown");v|=std::uint32_t(r.bytes[at+j])<<(8*j);}return true;
}
void store(AudioEngineRegion& r,std::size_t at,std::uint32_t v){for(unsigned j=0;j<4;++j){r.bytes[at+j]=std::uint8_t(v>>(8*j));r.known[at+j]=1;}}
bool node_offset(const AudioStreamQueueSnapshot& q,std::uint32_t node,std::size_t& at,std::string& e){
    if(node<q.ring.coordinate||(node-q.ring.coordinate)%28||std::uint64_t(node-q.ring.coordinate)+28>q.ring.bytes.size())return fail(e,"Audio completion ring link outside owned nodes");
    at=node-q.ring.coordinate;return true;
}
AudioEngineRegion* service(AudioTransferServicesSnapshot& s,std::uint32_t coord,std::string& e){
    for(auto& r:s.regions)if(r.coordinate==coord)return &r;
    fail(e,"Audio completion current service preimage unavailable");return nullptr;
}
bool process(bool callback,const AudioTransferCompletionProfile& p,const AudioTransferCompletionCall& c,
    OwnedAudioSampleBackend& backend,OwnedAudioStreamQueue& queue,OwnedAudioTransferServices& services,
    AudioTransferCompletionResult& result,std::string& e){
    e.clear();const auto& oq=queue.snapshot();const auto& ob=backend.snapshot();const auto& os=services.snapshot();
    if(!AudioTransferCompletionAccess::ready(p)||!c.current_queue_and_backend_observed||!c.current_global_engine_observed||!c.exclusive_services_observed||
       !oq.known||oq.engine.bytes.size()!=0x160||oq.engine.known.size()!=0x160||oq.ring.bytes.size()!=0x700||oq.ring.known.size()!=0x700||
       !ob.known||ob.execution_stopped||!os.known||c.queue_generation!=oq.generation||c.backend_generation!=ob.generation||c.services_generation!=os.generation||
       ob.queue_engine!=oq.engine.coordinate||ob.queue_ring!=oq.ring.coordinate||ob.tail_generation!=oq.tail_generation||
       !c.sequence||c.sequence<=oq.last_sequence||c.sequence<=ob.last_sequence||c.sequence<=os.last_sequence)
        return fail(e,"Audio completion current exclusive owners/order unavailable");
    if(callback&&(!ob.event_pending||!ob.event_identity||!ob.copied_bytes||ob.queue_generation!=oq.generation||
       !ob.controls.callback_known||ob.controls.callback!=0x46EF8||!ob.controls.register_known[0x1AA/2]))
        return fail(e,"Audio completion actual copied-byte event/current supported callback unavailable");
    try{auto q=oq;auto b=ob;auto s=os;AudioTransferCompletionResult out;
        std::uint32_t count=0,events=0;
        if(callback){if(!load(q.engine,0x30,count,e))return false;
            if(count&&!load(q.engine,0x34,events,e))return false;
        }else if(!load(q.engine,0x34,events,e))return false;
        if(q.pending_transfer&&(!callback||!count||q.pending_resume_address!=0x46ED4))
            return fail(e,"Audio completion source transfer frame not yet returned");
        auto publish=[&](){q.last_sequence=c.sequence;b.last_sequence=c.sequence;s.last_sequence=c.sequence;
            AudioTransferCompletionAccess::state(queue)=std::move(q);AudioTransferCompletionAccess::state(backend)=std::move(b);
            AudioTransferCompletionAccess::state(services)=std::move(s);result=out;return true;};
        if(callback){
            // Actual69478 selectednormal direction0 delay has no externally
            // retained state. Native policy does not reproduce device timing.
            out.sdk_delay_selected=b.direction==0;
            b.controls.registers[0x1AA/2]&=0xFFCFu;
            b.writes.push_back({0x694AC,b.controls.registers[0x1AA/2]});
            b.event_pending=false;b.event_consumed=true;
            if(count){store(q.engine,0x34,events+1u);out.returned=true;out.deferred=true;return publish();}
        }else{
            if(!events){out.returned=true;out.return_value=0xFFFFFFFFu;return publish();}
            store(q.engine,0x34,events-1u);
        }
        std::uint32_t head=0,svc=0,length=0,identity=0;
        if(!load(q.engine,0x38,head,e))return false;
        if(callback&&head!=b.queue_node)
            return fail(e,"Audio completion copied event does not identify current queue head");
        std::size_t at=0;if(!node_offset(q,head,at,e)||!load(q.ring,at+0x18,svc,e))return false;
        store(q.ring,at+4,0); // Actual source branch delay, evenNULL service.
        if(svc){auto* r=service(s,svc,e);if(!r)return false;
            std::uint32_t current=0;if(!load(*r,0x5C,current,e)||!load(q.ring,at+0x14,identity,e))return false;
            if(current==identity){std::uint32_t a=0,d=0;
                if(!load(q.ring,at+8,length,e)||!load(*r,0x20,a,e)||!load(*r,0x34,d,e))return false;
                store(*r,0x20,a+length);store(*r,0x34,d+length);
            }
        }
        // Source46CA0 first advances, then examines flags. Reject cycles as
        // modern bounded ownership policy; don't fake an empty return.
        std::uint32_t selected=head;std::array<bool,64> visited{};
        for(;;){std::size_t old_at=0;if(!node_offset(q,selected,old_at,e)||!load(q.ring,old_at,selected,e))return false;
            if(!node_offset(q,selected,at,e))return false;
            const auto slot=at/28;if(visited[slot])return fail(e,"Audio completion scan has no owned terminating node");visited[slot]=true;
            std::uint32_t flags=0;if(!load(q.ring,at+4,flags,e))return false;
            if(!flags)break;
            if(!load(q.ring,at+0x18,svc,e))return false;
            if(!svc)break;
            auto* r=service(s,svc,e);if(!r)return false;
            std::uint32_t active=0,current=0;if(!load(*r,0,active,e))return false;
            if(active){if(!load(*r,0x5C,current,e)||!load(q.ring,at+0x14,identity,e))return false;if(current==identity)break;}
            store(q.ring,at+4,0);
        }
        out.selected_node=selected;std::uint32_t tail=0;if(!load(q.engine,0x3C,tail,e))return false;
        if(selected!=tail){std::uint32_t src=0,dest=0,size=0;
            if(!load(q.ring,at+0xC,src,e)||!load(q.ring,at+0x10,dest,e)||!load(q.ring,at+8,size,e))return false;
            store(q.ring,at+4,2);store(q.engine,0xB0,src);
            q.pending_transfer=true;q.pending_call_sequence=c.sequence;q.returned=false;q.return_value_known=false;q.next_source_address=0x5FDA8;
            q.pending_node=selected;q.pending_source_coordinate=src;q.pending_spu_coordinate=dest;q.pending_length=size;
            q.pending_resume_address=callback?0x46FCC:0x46DC8;
            out.started_next=true;out.next_source_address=0x5FDA8;
        }else{store(q.engine,0x38,selected);out.returned=true;out.return_value=callback?0u:2u;}
        return publish();
    }catch(const std::bad_alloc&){return fail(e,"Audio completion native clone allocation refused");}
}
}
bool prepare_audio_transfer_completion(const std::filesystem::path& gam,AudioTransferCompletionProfile& out,std::string& e){
    FrontEndHeapProfile qualified;if(!prepare_front_end_heap(gam,qualified,e))return false;
    AudioTransferCompletionProfile p;p.ready_=true;out=p;return true;
}
bool capture_audio_transfer_services(const AudioTransferCompletionProfile& p,std::uint64_t gen,std::uint64_t seq,
    const std::vector<AudioTransferServiceCapture>& captures,OwnedAudioTransferServices& out,std::string& e){
    e.clear();if(!AudioTransferCompletionAccess::ready(p)||!gen||gen<=out.snapshot().generation||!seq||seq<=out.snapshot().last_sequence)return fail(e,"Audio service captures current generation/order unavailable");
    try{AudioTransferServicesSnapshot n;n.known=true;n.generation=gen;n.last_sequence=seq;
        for(const auto& c:captures){const auto& r=c.region;
            if(!c.current_observed||!r.coordinate||r.bytes.size()<0x60||r.bytes.size()!=r.known.size()||std::uint64_t(r.coordinate)+r.bytes.size()>0x100000000ULL)return fail(e,"Audio service observed bounded region unavailable");
            for(const auto& prev:n.regions)if(std::uint64_t(r.coordinate)<std::uint64_t(prev.coordinate)+prev.bytes.size()&&std::uint64_t(prev.coordinate)<std::uint64_t(r.coordinate)+r.bytes.size())return fail(e,"Audio service observed regions overlap");
            n.regions.push_back(r);
        }AudioTransferCompletionAccess::state(out)=std::move(n);return true;
    }catch(const std::bad_alloc&){return fail(e,"Audio service capture allocation refused");}
}
bool deliver_audio_transfer_completion(const AudioTransferCompletionProfile& p,const AudioTransferCompletionCall& c,
    OwnedAudioSampleBackend& b,OwnedAudioStreamQueue& q,OwnedAudioTransferServices& s,AudioTransferCompletionResult& out,std::string& e){return process(true,p,c,b,q,s,out,e);}
bool pump_audio_transfer_completion(const AudioTransferCompletionProfile& p,const AudioTransferCompletionCall& c,
    OwnedAudioSampleBackend& b,OwnedAudioStreamQueue& q,OwnedAudioTransferServices& s,AudioTransferCompletionResult& out,std::string& e){return process(false,p,c,b,q,s,out,e);}
}
