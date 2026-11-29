#include "audio_kind1_irq.h"
#include "audio_irq_clock.h"
#include <new>
#include <stdexcept>
namespace hp1native {
struct AudioKind1IRQAccess {
    static bool ready(const AudioKind1IRQProfile& p){return p.ready_;}
    static auto& voice(OwnedAudioKind1Voice& o){return o.state_;}
    static auto& prefix(OwnedAudioKind1Prefix& o){return o.state_;}
    static auto& tail(OwnedAudioServiceTail& o){return o.state_;}
    static auto& services(OwnedAudioStreamingServices& o){return o.state_;}
    static auto& backend(OwnedAudioSampleBackend& o){return o.state_;}
    static auto& state(OwnedAudioKind1IRQ& o){return o.state_;}
};
namespace {
bool fail(std::string& e,const char* s){e=s;return false;}
std::uint32_t word(const AudioEngineRegion& r,std::size_t at){
    if(r.bytes.size()!=r.known.size()||at+4>r.bytes.size())throw std::logic_error("IRQ current region bounds unavailable");
    std::uint32_t v=0;for(unsigned j=0;j<4;++j){if(!r.known[at+j])throw std::logic_error("IRQ required current word unknown");v|=std::uint32_t(r.bytes[at+j])<<(8*j);}return v;
}
void store(AudioEngineRegion& r,std::size_t at,std::uint32_t value,std::uint32_t pc,AudioKind1IRQSnapshot& n){
    if(r.bytes.size()!=r.known.size()||at+4>r.bytes.size())throw std::logic_error("IRQ current store bounds unavailable");
    for(unsigned j=0;j<4;++j){r.bytes[at+j]=std::uint8_t(value>>(8*j));r.known[at+j]=1;}
    n.writes.push_back({pc,r.coordinate+std::uint32_t(at),value,4,false});
}
void control(AudioKind1IRQSnapshot& n,std::uint32_t pc,unsigned offset,std::uint16_t value){
    n.controls.registers[offset/2]=value;n.controls.register_known[offset/2]=1;
    n.writes.push_back({pc,offset,value,2,true});
}
}
bool prepare_audio_kind1_irq(const std::filesystem::path& gam,AudioKind1IRQProfile& out,std::string& e){
    FrontEndHeapProfile p;if(!prepare_front_end_heap(gam,p,e))return false;
    AudioKind1IRQProfile n;n.ready_=true;out=n;return true;
}
bool synchronize_audio_irq_engine_views(std::uint64_t sequence,OwnedAudioKind1IRQ& irq,OwnedAudioKind1Prefix& prefix,
    OwnedAudioKind1Voice& voice,OwnedAudioServiceTail& tail,OwnedAudioStreamingServices& services,
    OwnedAudioSampleBackend& backend,std::string& e){
    const auto& i=irq.snapshot();const auto& k=prefix.snapshot();const auto& v=voice.snapshot();
    const auto& t=tail.snapshot();const auto& s=services.snapshot();const auto& b=backend.snapshot();
    if(!i.known||!i.returned||!k.known||!v.known||!t.known||!s.known||!b.known||b.event_pending||!b.event_consumed||
       !sequence||sequence<=i.last_sequence||sequence<=k.last_sequence||sequence<=v.last_sequence||
       sequence<=t.last_sequence||sequence<=s.last_sequence||sequence<=b.last_sequence||
       k.tail_generation!=t.generation||v.prefix_generation!=k.generation||i.prefix_generation!=k.generation||i.voice_generation!=v.generation||
       b.tail_generation!=t.generation||b.queue_engine!=t.engine.coordinate||
       t.engine.coordinate!=i.engine.coordinate||s.engine.coordinate!=t.engine.coordinate||
       k.storage.engine.coordinate!=i.engine.coordinate||v.engine.coordinate!=i.engine.coordinate||
       s.engine.bytes!=t.engine.bytes||s.engine.known!=t.engine.known||
       k.storage.engine.bytes!=i.engine.bytes||k.storage.engine.known!=i.engine.known||
       v.engine.bytes!=i.engine.bytes||v.engine.known!=i.engine.known||
       b.controls.shift!=t.backend.shift||b.controls.shift_known!=t.backend.shift_known||
       b.controls.callback!=t.backend.callback||b.controls.callback_known!=t.backend.callback_known)
        return fail(e,"Native IRQ view renewal requires genuine same-engine drained transfer owners");
    try {
        // The bank operation must preserve the clock cursor/counter/extent/base.
        for(unsigned at:{0x44u,0x48u,0x4Cu,0x50u})
            if(word(t.engine,at)!=word(i.engine,at))return fail(e,"Native bank transfer changed reserved clock fields");
        auto ni=i;auto nk=k;auto nv=v;auto nt=t;auto ns=s;auto nb=b;
        ni.engine=t.engine;ni.controls=b.controls;ni.last_sequence=sequence;
        nk.storage.engine=t.engine;nk.storage.last_sequence=sequence;nk.last_sequence=sequence;
        nv.engine=t.engine;nv.last_sequence=sequence;nt.backend=b.controls;nt.last_sequence=sequence;ns.last_sequence=sequence;nb.last_sequence=sequence;
        AudioKind1IRQAccess::state(irq)=std::move(ni);AudioKind1IRQAccess::prefix(prefix)=std::move(nk);
        AudioKind1IRQAccess::voice(voice)=std::move(nv);AudioKind1IRQAccess::tail(tail)=std::move(nt);
        AudioKind1IRQAccess::services(services)=std::move(ns);AudioKind1IRQAccess::backend(backend)=std::move(nb);
        e.clear();return true;
    }catch(const std::bad_alloc&){return fail(e,"Native IRQ view renewal allocation refused");}
    catch(const std::logic_error& x){e=x.what();return false;}
}
bool execute_audio_irq_clock_event(const AudioKind1IRQProfile& p,std::uint64_t sequence,
    OwnedAudioKind1IRQ& irq,OwnedAudioKind1Prefix& prefix,OwnedAudioKind1Voice& voice,
    OwnedAudioServiceTail& tail,OwnedAudioStreamingServices& services,OwnedAudioSampleBackend& backend,
    AudioIRQClockEventResult& result,std::string& e){
    e.clear();const auto& i=irq.snapshot();const auto& k=prefix.snapshot();const auto& v=voice.snapshot();
    const auto& t=tail.snapshot();const auto& s=services.snapshot();const auto& b=backend.snapshot();
    const auto& c=i.current;
    if(!AudioKind1IRQAccess::ready(p)||!i.known||!i.returned||i.execution_stopped||!c.active_known||!c.active||
       !c.callback_known||c.callback!=0x47D0C||!c.irq9_callback_known||c.irq9_callback!=0x47D0C||
       !c.mask_known||!(c.mask&0x200)||!c.cached_mask_known||!(c.cached_mask&0x200)||
       !k.known||!v.known||!t.known||!s.known||!b.known||b.execution_stopped||
       !sequence||sequence<=i.last_sequence||sequence<=k.last_sequence||sequence<=v.last_sequence||
       sequence<=t.last_sequence||sequence<=s.last_sequence||sequence<=b.last_sequence)
        return fail(e,("IRQ clock current registered canonical owners/order unavailable: irq="+std::to_string(i.known)+"/"+std::to_string(i.returned)+"/"+std::to_string(i.execution_stopped)+
            " active="+std::to_string(c.active)+" callbacks="+std::to_string(c.callback)+"/"+std::to_string(c.irq9_callback)+
            " masks="+std::to_string(c.mask)+"/"+std::to_string(c.cached_mask)+" owners="+std::to_string(k.known)+std::to_string(v.known)+std::to_string(t.known)+std::to_string(s.known)+std::to_string(b.known)+
            " backend_stopped="+std::to_string(b.execution_stopped)+" pending="+std::to_string(b.event_pending)+" consumed="+std::to_string(b.event_consumed)+
            " sequence="+std::to_string(sequence)+" last="+std::to_string(i.last_sequence)+","+std::to_string(k.last_sequence)+","+std::to_string(v.last_sequence)+","+std::to_string(t.last_sequence)+","+std::to_string(s.last_sequence)+","+std::to_string(b.last_sequence)).c_str());
    for(const auto* engine:{&k.storage.engine,&v.engine,&s.engine,&i.engine})
        if(engine->coordinate!=t.engine.coordinate||engine->bytes!=t.engine.bytes||engine->known!=t.engine.known)
            return fail(e,"IRQ clock engine owner coherence unavailable");
    if(b.controls.registers!=t.backend.registers||b.controls.register_known!=t.backend.register_known||
       !b.controls.shift_known||!b.controls.register_known[0x1AA/2])
        return fail(e,"IRQ clock current source-facing controls unavailable");
    try {
        //47D0C reads only current clock words and writable IRQ controls.
        //A different sample-transfer event may remain pending: this handler
        //neither consumes that event nor changes its payload/identity.
        auto ni=i;ni.controls=b.controls;auto nk=k;auto nv=v;auto nt=t;auto ns=s;auto nb=b;
        AudioIRQClockEventResult out;out.sequence=sequence;
        out.old_position=word(ni.engine,0x44);
        auto position=std::uint32_t(out.old_position+512u);
        store(ni.engine,0x44,position,0x47D28,ni);
        if(position>=word(ni.engine,0x4C)){position=0;store(ni.engine,0x44,0,0x47D38,ni);}
        out.next_position=position;out.address_argument=word(ni.engine,0x50)+position;
        auto address=out.address_argument;
        if(address<=0x7FFF8){
            if(b.alignment_enabled){
                if(!b.alignment_unit_known||!b.alignment_unit)
                    return fail(e,"IRQ clock native selected nonzero alignment policy unavailable");
                if(address%b.alignment_unit){
                    if(!b.alignment_mask_known)return fail(e,"IRQ clock current alignment mask unavailable");
                    address=(address+b.alignment_unit)&~b.alignment_mask;
                }
            }
            control(ni,0x69914,0x1A4,std::uint16_t(address>>(b.controls.shift&31u)));
            out.address_return=address;
        }
        // Real60388(3) normal path over owned writable controls. No PS1 timing.
        control(ni,0x603B8,0x1AA,std::uint16_t(ni.controls.registers[0x1AA/2]&0xFFBF));
        control(ni,0x60444,0x1AA,std::uint16_t(ni.controls.registers[0x1AA/2]|0x40));
        out.counter=word(ni.engine,0x48)+1u;store(ni.engine,0x48,out.counter,0x47D60,ni);
        ni.last_sequence=sequence;ni.address_argument=out.address_argument;ni.address_return=out.address_return;
        nk.storage.engine=ni.engine;nk.storage.last_sequence=sequence;nk.last_sequence=sequence;
        nv.engine=ni.engine;nv.last_sequence=sequence;nt.engine=ni.engine;nt.backend=ni.controls;nt.last_sequence=sequence;
        ns.engine=ni.engine;ns.last_sequence=sequence;nb.controls=ni.controls;nb.last_sequence=sequence;
        AudioKind1IRQAccess::voice(voice)=std::move(nv);AudioKind1IRQAccess::prefix(prefix)=std::move(nk);
        AudioKind1IRQAccess::tail(tail)=std::move(nt);AudioKind1IRQAccess::services(services)=std::move(ns);
        AudioKind1IRQAccess::backend(backend)=std::move(nb);AudioKind1IRQAccess::state(irq)=std::move(ni);
        out.returned=true;result=out;return true;
    }catch(const std::bad_alloc&){return fail(e,"IRQ clock native allocation refused");}
    catch(const std::logic_error& x){e=x.what();return false;}
}
bool execute_audio_kind1_irq(const AudioKind1IRQProfile& p,const AudioKind1IRQCall& c,
    OwnedAudioKind1Voice& voice,OwnedAudioKind1Prefix& prefix,OwnedAudioServiceTail& tail,
    OwnedAudioStreamingServices& services,OwnedAudioSampleBackend& backend,OwnedAudioKind1IRQ& out,std::string& e){
    e.clear();const auto& v=voice.snapshot();const auto& k=prefix.snapshot();const auto& t=tail.snapshot();const auto& s=services.snapshot();const auto& b=backend.snapshot();
    if(!AudioKind1IRQAccess::ready(p)||!c.current.exclusive_current_observed||!v.known||!v.voice_acquired||!v.keyon_requested||v.next_source_address!=0x4A258||
        !k.known||!k.producer_completed||k.next_source_address!=0x4A258||v.prefix_generation!=k.generation||!t.known||!s.known||s.next_source_address!=0x4A258||
        k.tail_generation!=t.generation||v.engine.coordinate!=t.engine.coordinate||v.engine.bytes!=t.engine.bytes||v.engine.known!=t.engine.known||
        k.storage.engine.bytes!=t.engine.bytes||k.storage.engine.known!=t.engine.known||s.engine.bytes!=t.engine.bytes||s.engine.known!=t.engine.known||
        !b.known||b.execution_stopped||b.event_pending||!b.event_consumed||b.generation!=k.backend_generation||b.tail_generation!=t.generation||b.queue_engine!=t.engine.coordinate||
        b.controls.registers!=t.backend.registers||b.controls.register_known!=t.backend.register_known||b.controls.shift!=t.backend.shift||
        b.controls.callback!=t.backend.callback||b.controls.callback_known!=t.backend.callback_known||
        !b.controls.shift_known||!b.controls.register_known[0x1AA/2]||!c.generation||c.generation<=out.snapshot().generation||
        !c.sequence||c.sequence<=v.last_sequence||c.sequence<=k.last_sequence||c.sequence<=t.last_sequence||c.sequence<=s.last_sequence||c.sequence<=b.last_sequence||c.sequence<=out.snapshot().last_sequence)
        return fail(e,"Kind1 IRQ private voice/current engine/backend/capture/order unavailable");
    try {
        auto nv=v;auto nk=k;auto nt=t;auto ns=s;auto nb=b;AudioKind1IRQSnapshot n;
        n.generation=c.generation;n.last_sequence=c.sequence;n.voice_generation=v.generation;n.prefix_generation=k.generation;n.backend_generation=b.generation;
        n.current=c.current;n.engine=t.engine;n.controls=b.controls;
        n.address_argument=word(n.engine,0x50)+word(n.engine,0x44);
        bool stopped=false;
        if(n.address_argument<=0x7FFF8){
            auto address=n.address_argument;
            if(b.alignment_enabled){
                if(!b.alignment_unit_known)return fail(e,"IRQ current alignment unit unknown");
                if(!b.alignment_unit)stopped=true;
                else if(address%b.alignment_unit){
                    if(!b.alignment_mask_known)return fail(e,"IRQ current alignment mask unknown");
                    address=(address+b.alignment_unit)&~b.alignment_mask;
                }
            }
            if(!stopped){const auto shifted=address>>(b.controls.shift&31u);control(n,0x69914,0x1A4,std::uint16_t(shifted));n.address_return=address;}
        }
        if(stopped){n.known=true;n.execution_stopped=true;n.next_source_address=0x698A8;
            nk.next_source_address=0x698A8;nk.last_sequence=c.sequence;nv.next_source_address=0x698A8;nv.last_sequence=c.sequence;
            ns.next_source_address=0x698A8;ns.last_sequence=c.sequence;nt.last_sequence=c.sequence;nb.last_sequence=c.sequence;nb.execution_stopped=true;
            nk.storage.next_source_address=0x698A8;nk.storage.last_sequence=c.sequence;}
        else {
            if(!n.current.callback_known)return fail(e,"IRQ current distinct callback75978 unknown");
            n.callback_return=n.current.callback;
            if(n.current.callback!=0x47D0C){
                n.current.callback=0x47D0C;n.writes.push_back({0x604EC,0x75978,0x47D0C,4,false});
                if(!n.current.current_driver_binding_observed||!n.current.driver_coordinate||(n.current.driver_coordinate&3u)||n.current.driver_target!=0x588F0||!n.current.irq9_callback_known)
                    return fail(e,"IRQ9 current selected native driver/callback binding unknown");
                if(n.current.irq9_callback!=0x47D0C){
                    if(!n.current.active_known)return fail(e,"IRQ9 current registration active halfword unknown");
                    if(n.current.active){
                        if(!n.current.mask_binding_known||!n.current.mask_coordinate||(n.current.mask_coordinate&1u)||!n.current.mask_known||!n.current.cached_mask_known)
                            return fail(e,"IRQ9 current native mask binding/preimages unknown");
                        const auto oldmask=n.current.mask;n.writes.push_back({0x58954,n.current.mask_coordinate,0,2,false});
                        n.current.irq9_callback=0x47D0C;n.writes.push_back({0x58968,0x6EAE0,0x47D0C,4,false});
                        n.current.cached_mask=std::uint16_t(n.current.cached_mask|0x200);n.writes.push_back({0x5897C,0x6EAE8,n.current.cached_mask,2,false});
                        n.current.mask=std::uint16_t(oldmask|0x200);n.writes.push_back({0x58A10,n.current.mask_coordinate,n.current.mask,2,false});n.driver_registration_executed=true;
                    }
                }
            }
            // Explicit native writable-control policy: both polls observe
            // their preceding writes immediately. No hardware timeout claim.
            control(n,0x603B8,0x1AA,std::uint16_t(n.controls.registers[0x1AA/2]&0xFFBF));
            control(n,0x60444,0x1AA,std::uint16_t(n.controls.registers[0x1AA/2]|0x40));
            n.immediate_control_ack_policy=true;n.control_return=3;
            store(n.engine,4,word(n.engine,4)|1u,0x4A288,n);
            store(nk.auxiliary,0xC,word(n.engine,0x48),0x4A294,n);
            store(nk.storage.manager,4,nk.auxiliary.coordinate,0x4A298,n);
            n.known=true;n.returned=true;n.return_value=1;n.next_source_address=0x4AEA0;
            nk.storage.engine=n.engine;nk.storage.last_sequence=c.sequence;nk.storage.next_source_address=0x4AEA0;nk.last_sequence=c.sequence;nk.next_source_address=0x4AEA0;
            nv.engine=n.engine;nv.last_sequence=c.sequence;nv.next_source_address=0x4AEA0;
            nt.engine=n.engine;nt.backend=n.controls;nt.last_sequence=c.sequence;
            ns.engine=n.engine;ns.last_sequence=c.sequence;ns.next_source_address=0x4AEA0;
            nb.controls=n.controls;nb.last_sequence=c.sequence;
        }
        AudioKind1IRQAccess::voice(voice)=std::move(nv);AudioKind1IRQAccess::prefix(prefix)=std::move(nk);
        AudioKind1IRQAccess::tail(tail)=std::move(nt);AudioKind1IRQAccess::services(services)=std::move(ns);
        AudioKind1IRQAccess::backend(backend)=std::move(nb);AudioKind1IRQAccess::state(out)=std::move(n);return true;
    }catch(const std::bad_alloc&){return fail(e,"Kind1 IRQ native storage refused");}
    catch(const std::logic_error& x){e=x.what();return false;}
}
}
