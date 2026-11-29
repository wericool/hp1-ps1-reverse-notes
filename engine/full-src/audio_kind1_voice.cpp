#include "audio_kind1_voice.h"
#include <new>
#include <stdexcept>
namespace hp1native {
struct AudioKind1VoiceAccess {
    static bool ready(const AudioKind1VoiceProfile& p){return p.ready_;}
    static const auto& heap(const AudioKind1VoiceProfile& p){return p.heap_;}
    static auto& prefix(OwnedAudioKind1Prefix& o){return o.state_;}
    static auto& tail(OwnedAudioServiceTail& o){return o.state_;}
    static auto& services(OwnedAudioStreamingServices& o){return o.state_;}
    static auto& state(OwnedAudioKind1Voice& o){return o.state_;}
};
namespace {
bool fail(std::string& e,const char* s){e=s;return false;}
struct Memory {
    AudioKind1VoiceSnapshot& n;
    AudioEngineRegion& region(std::uint32_t c,unsigned width){
        for(auto* r:{&n.engine,&n.physical_records,&n.logical_record})
            if(c>=r->coordinate&&std::uint64_t(c-r->coordinate)+width<=r->bytes.size()&&r->bytes.size()==r->known.size())return *r;
        throw std::logic_error("Kind1 voice current coordinate outside owned regions");
    }
    std::uint32_t read(std::uint32_t c,unsigned width=4){
        auto& r=region(c,width);const auto at=c-r.coordinate;std::uint32_t v=0;
        for(unsigned i=0;i<width;++i){if(!r.known[at+i])throw std::logic_error("Kind1 voice required current word unknown");v|=std::uint32_t(r.bytes[at+i])<<(8*i);}return v;
    }
    void write(std::uint32_t c,std::uint32_t value,std::uint32_t pc,unsigned width=4){
        auto& r=region(c,width);const auto at=c-r.coordinate;
        for(unsigned i=0;i<width;++i){r.bytes[at+i]=std::uint8_t(value>>(8*i));r.known[at+i]=1;}
        n.writes.push_back({pc,c,value,std::uint8_t(width)});
    }
    void unlink(std::uint32_t node){
        const auto next=read(node),previous=read(node+4);
        if(next)write(next+4,previous,0x4778C);
        if(previous)write(previous,next,0x477A8);
    }
    void prepend(std::uint32_t node,std::uint32_t sentinel){
        const auto old=read(sentinel);write(node+4,sentinel,0x47750);write(node,old,0x47754);
        if(old)write(old+4,node,0x47768);
        write(sentinel,node,0x47770);
    }
};
}
bool prepare_audio_kind1_voice(const std::filesystem::path& gam,AudioKind1VoiceProfile& out,std::string& e){
    AudioKind1VoiceProfile n;if(!prepare_front_end_heap(gam,n.heap_,e))return false;
    n.ready_=true;out=n;return true;
}
bool execute_audio_kind1_voice(const AudioKind1VoiceProfile& p,std::uint64_t generation,std::uint64_t sequence,
    const OwnedAudioServiceRecords& records,OwnedAudioKind1Prefix& prefix,OwnedFrontEndHeap& heap,
    OwnedAudioServiceTail& tail,OwnedAudioStreamingServices& services,OwnedAudioKind1Voice& out,std::string& e){
    e.clear();const auto& r=records.snapshot();const auto& k=prefix.snapshot();const auto& h=heap.snapshot();const auto& t=tail.snapshot();const auto& s=services.snapshot();
    if(!AudioKind1VoiceAccess::ready(p)||!k.known||!k.producer_completed||k.source_failed||k.next_source_address!=0x4A1C8||
        !r.known||r.execution_stopped||r.completed_records!=24||r.next_source_address!=0x47B64||r.records.bytes.size()!=24*84||r.records.known.size()!=24*84||
        t.prefix_generation!=r.generation||r.engine.coordinate!=t.engine.coordinate||!t.known||!t.returned||!s.known||s.next_source_address!=0x4A1C8||
        k.tail_generation!=t.generation||k.heap_generation!=h.generation||!h.known||h.execution_stopped||
        t.engine.bytes!=k.storage.engine.bytes||t.engine.known!=k.storage.engine.known||t.engine.bytes!=s.engine.bytes||t.engine.known!=s.engine.known||
        !generation||generation<=out.snapshot().generation||!sequence||sequence<=k.last_sequence||sequence<=h.last_sequence||sequence<=t.last_sequence||
        sequence<=s.last_sequence||sequence<=r.last_sequence||sequence<=out.snapshot().last_sequence)
        return fail(e,"Kind1 voice private completed producer/current24 pool/heap/order unavailable");
    try {
        auto nh=heap;auto nk=k;auto nt=t;auto ns=s;AudioKind1VoiceSnapshot n;
        n.engine=t.engine;n.physical_records=r.records;n.generation=generation;n.prefix_generation=k.generation;
        n.records_generation=r.generation;n.heap_generation=h.generation;n.last_sequence=sequence;Memory mem{n};const auto engine=n.engine.coordinate;
        // Admission is the genuine untouched initial24-record pool. Later
        // voice operations must use the NEW current pool below, not this seed.
        std::uint32_t original_head=0;
        for(unsigned j=0;j<4;++j){if(!r.engine.known[8+j])return fail(e,"Kind1 original physical head unknown");original_head|=std::uint32_t(r.engine.bytes[8+j])<<(8*j);}
        if(mem.read(engine+8)!=original_head||!original_head||mem.read(engine+0x10)||mem.read(engine+0x18))
            return fail(e,"Kind1 first voice actual initial free pool/list admission differs");
        const std::uint64_t begin=h.frontier,end=begin+76;
        for(const auto* region:std::array<const AudioEngineRegion*,7>{{&n.engine,&n.physical_records,&k.storage.manager,&k.storage.commands,&k.storage.logical_records,&k.auxiliary,&t.ring}})
            if(begin<std::uint64_t(region->coordinate)+region->bytes.size()&&region->coordinate<end)return fail(e,"Kind1 logical allocation aliases current owned storage");
        FrontEndHeapCall c;c.observed=true;c.source_address=0x107D4;c.argument=76;c.generation=h.generation;c.sequence=sequence;FrontEndHeapResult got;
        if(!execute_front_end_heap(AudioKind1VoiceAccess::heap(p),c,nh,got,e))return false;
        // Original does not NULL-check before SW1C; refuse its undefined host
        // dereference domain atomically, do not invent an allocation return.
        if(!got.value||(got.value&3u)||std::uint64_t(got.value)+76>0x200000)return fail(e,"Kind1 logical NULL/RAM dereference domain unqualified");
        n.logical_record.coordinate=got.value;n.logical_record.bytes.resize(76);n.logical_record.known.resize(76);const auto logical=got.value;
        mem.write(engine+0x40,logical,0x4A1D8);mem.write(logical+0x1C,0,0x4A1DC);
        //47F28 priorityFF/channel0. Exact list links determine physical slot.
        mem.write(logical+0x3C,0xFF,0x47F54,1);mem.write(logical+0x3A,0,0x47F58,1);mem.write(logical+0x10,0,0x47F5C);
        const auto physical=mem.read(engine+8);mem.unlink(physical);mem.prepend(physical,engine+0x18);
        mem.write(physical+8,logical,0x47FA4);mem.write(logical+0x10,physical,0x47FA8);mem.write(physical+0x10,0xFFFFFFFF,0x47FB0);
        const auto mask=mem.read(physical+0x14);mem.write(engine+0x20,mem.read(engine+0x20)|mask,0x47FC4);
        n.voice_acquired=true;n.acquire_return_value=1;n.physical_coordinate=physical;n.physical_index=mem.read(physical+0xC);n.physical_mask=mask;
        const auto base=mem.read(engine+0x50);
        if(base!=k.sample_base)return fail(e,"Kind1 voice sample reserve/current engine differs");
        if(mem.read(physical+0x30)!=base){mem.write(physical+0x30,base,0x481E4);mem.write(physical+0x18,mem.read(physical+0x18)|0x80,0x481EC);}
        if(mem.read(physical+0x34)!=base){mem.write(physical+0x34,base,0x48214);mem.write(physical+0x18,mem.read(physical+0x18)|0x10000,0x4821C);}
        // Wrapped unsigned reciprocal spine48184..481A4; comparison is
        // LHU vs sign-extended derived half, not merely low16 equality.
        const auto shifted=std::uint32_t(11025u<<12);
        const auto pitch=std::uint32_t((std::uint64_t(shifted)*0xBE37C63Bu)>>32)>>15;
        const auto low=std::uint16_t(pitch);
        const auto sign=std::uint32_t(std::int32_t(low<0x8000?std::int32_t(low):std::int32_t(low)-0x10000));
        if(mem.read(physical+0x28,2)!=sign){mem.write(physical+0x28,pitch,0x481B4,2);mem.write(physical+0x18,mem.read(physical+0x18)|0x10,0x481BC);}
        // Signed halves equal zero iff their raw16bits equal zero.
        if(mem.read(physical+0x1C,2)){mem.write(physical+0x1C,0,0x48148,2);mem.write(physical+0x18,mem.read(physical+0x18)|1,0x48150);}
        if(mem.read(physical+0x1E,2)){mem.write(physical+0x1E,0,0x4816C,2);mem.write(physical+0x18,mem.read(physical+0x18)|2,0x48174);}
        mem.write(physical+0x10,1,0x48094);const auto keyoff=mem.read(engine+0x28);
        if(keyoff&mask)mem.write(engine+0x28,keyoff&~mask,0x480B4);
        mem.write(engine+0x24,mem.read(engine+0x24)|mask,0x480C4);
        n.keyon_requested=true;n.known=true;n.next_source_address=0x4A258;
        nk.storage.engine=n.engine;nk.storage.last_sequence=sequence;nk.storage.next_source_address=0x4A258;nk.last_sequence=sequence;nk.next_source_address=0x4A258;
        nt.engine=n.engine;nt.last_sequence=sequence;ns.engine=n.engine;ns.last_sequence=sequence;ns.next_source_address=0x4A258;
        heap=std::move(nh);AudioKind1VoiceAccess::prefix(prefix)=std::move(nk);AudioKind1VoiceAccess::tail(tail)=std::move(nt);
        AudioKind1VoiceAccess::services(services)=std::move(ns);AudioKind1VoiceAccess::state(out)=std::move(n);return true;
    }catch(const std::bad_alloc&){return fail(e,"Kind1 voice native storage refused");}
    catch(const std::logic_error& x){e=x.what();return false;}
}
}
