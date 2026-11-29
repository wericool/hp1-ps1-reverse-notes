#include "audio_streaming_services.h"
#include "audio_sample_transfer.h"
#include "audio_sdk_seed.h"
#include <fstream>
#include <iterator>
#include <algorithm>
#include <new>
namespace hp1native {
struct AudioSampleTransferAccess {
    static bool ready(const AudioSdkSeedProfile& p){return p.ready_;}
    static const auto& bytes(const AudioSdkSeedProfile& p){return p.bytes_;}
    static bool ready(const AudioSampleTransferProfile& p){return p.ready_;}
    static auto& state(OwnedAudioSampleSource& o){o.borrow_lifetime_.reset();return o.state_;}
    static auto& state(OwnedAudioSampleBackend& o){return o.state_;}
    static auto& state(OwnedAudioSampleTransfer& o){return o.state_;}
};
namespace {
bool fail(std::string& e,const char* text){e=text;return false;}
void word(std::vector<std::uint8_t>& b,std::size_t at,std::uint32_t v){for(unsigned j=0;j<4;++j)b[at+j]=std::uint8_t(v>>(8*j));}
// Only the source arg=-1 lowering. Unknown required data is distinct from
// source DIVU/BREAK. Unit/mask reads are conditional, preserving lazy reads.
bool lower(const AudioSampleBackendSnapshot& b,std::uint32_t coord,std::uint16_t& result,bool& stopped,std::string& e){
    stopped=false;
    if(b.alignment_enabled){
        if(!b.alignment_unit_known)return fail(e,"Audio transfer alignment unit unknown");
        if(!b.alignment_unit){stopped=true;return true;}
        if(coord%b.alignment_unit){
            if(!b.alignment_mask_known)return fail(e,"Audio transfer alignment mask unknown");
            coord=(coord+b.alignment_unit)&~b.alignment_mask;
        }
    }
    result=std::uint16_t(coord>>(b.controls.shift&31u));return true;
}
void write(AudioSampleBackendSnapshot& b,std::uint32_t pc,std::uint32_t v){b.writes.push_back({pc,v});}
}
bool capture_audio_stream_sample_source(const AudioSampleTransferProfile& profile,std::uint64_t generation,std::uint64_t sequence,
    const OwnedAudioStreamingServices& services,std::uint32_t service,std::uint32_t source,std::uint32_t bytes,
    OwnedAudioSampleSource& out,std::string& error){
    const auto& s=services.snapshot();const auto& records=s.records;
    if(!AudioSampleTransferAccess::ready(profile)||!s.known||!s.returned||!generation||generation<=out.snapshot().generation||!sequence||sequence<=s.last_sequence||
       records.bytes.size()!=records.known.size()||!audio_streaming_service_owned(s,service))return fail(error,"Stream sample capture current owner/order unavailable");
    try{
        const bool room=audio_room_transfer_owned(s)&&service==s.room_record.coordinate;
        const auto& selected_record=room?s.room_record:records;
        const auto at=std::size_t(service-selected_record.coordinate)+0x54;std::uint32_t buffer=0;
        for(unsigned b=0;b<4;++b){if(selected_record.known.at(at+b)!=1)return fail(error,"Stream sample buffer identity unknown");buffer|=std::uint32_t(selected_record.bytes.at(at+b))<<(8*b);}
        const AudioEngineRegion* selected=nullptr;
        unsigned matches=0;visit_audio_streaming_buffers(s,[&](const auto& region){if(region.coordinate==buffer){++matches;selected=&region;}});
        if(matches>1)return fail(error,"Stream sample buffer owner ambiguous");
        if(!selected||selected->bytes.size()!=(room?0x4000u:0x8000u)||selected->known.size()!=selected->bytes.size()||source<buffer||std::uint64_t(source-buffer)+bytes>selected->bytes.size())return fail(error,"Stream sample source outside actual owned buffer");
        for(auto k:selected->known)if(k>1)return fail(error,"Stream sample knowledge mask invalid");
        AudioSampleSourceSnapshot next;next.known=true;next.generation=generation;next.sequence=sequence;next.coordinate=buffer;
        next.bytes=selected->bytes;next.byte_known=selected->known; // No source writer or zero-fill receipt fabricated.
        AudioSampleTransferAccess::state(out)=std::move(next);error.clear();return true;
    }catch(const std::bad_alloc&){return fail(error,"Stream source capture allocation refused");}
}
bool prepare_audio_sample_transfer(const std::filesystem::path& gam,AudioSampleTransferProfile& out,std::string& e){
    FrontEndHeapProfile qualified;if(!prepare_front_end_heap(gam,qualified,e))return false;
    AudioSampleTransferProfile p;p.ready_=true;out=p;return true;
}
bool produce_audio_initial_pattern(const AudioSampleTransferProfile& p,const AudioInitialPatternCall& c,OwnedAudioSampleSource& out,std::string& e){
    e.clear();
    if(!AudioSampleTransferAccess::ready(p)||!c.actual4A02C_first_block_observed||!c.exclusive_stack_buffer_observed||
       !c.generation||c.generation<=out.snapshot().generation||!c.sequence||c.sequence<=out.snapshot().sequence||
       std::uint64_t(c.stack_buffer_coordinate)+64u>0x100000000ULL)
        return fail(e,"Audio initial pattern current call/stack/order unavailable");
    try{AudioSampleSourceSnapshot n;n.known=true;n.generation=c.generation;n.sequence=c.sequence;
        n.coordinate=c.stack_buffer_coordinate;n.last_writer=0x4A080;
        n.bytes.assign(64,0);n.byte_known.assign(64,1);
        word(n.bytes,0,0x060C);word(n.bytes,16,0x020C);word(n.bytes,32,0x020C);word(n.bytes,48,0x020C);
        AudioSampleTransferAccess::state(out)=std::move(n);return true;
    }catch(const std::bad_alloc&){return fail(e,"Audio pattern capture allocation refused");}
}
bool bind_audio_sample_backend(const AudioSampleTransferProfile& p,const AudioSampleBackendBinding& c,
    const OwnedAudioServiceTail& tail,OwnedAudioSampleBackend& out,std::string& e){
    e.clear();const auto& t=tail.snapshot();
    if(!AudioSampleTransferAccess::ready(p)||!c.current_tail_observed||!c.exclusive_stable_backend_observed||
       !t.known||!t.returned||c.tail_generation!=t.generation||!c.generation||c.generation<=out.snapshot().generation||
       !c.sequence||c.sequence<=out.snapshot().last_sequence||c.sequence<=t.last_sequence||
       !c.transfer_mode_known||c.transfer_mode!=0||!c.alignment_enabled_known||!c.bus_delay_known||
       !t.backend.shift_known||!t.backend.callback_known||!t.backend.register_known[0x1AA/2])
        return fail(e,"Audio sample backend current owner/normal DMA controls unavailable");
    try{AudioSampleBackendSnapshot n;n.known=true;n.generation=c.generation;n.last_sequence=c.sequence;
        n.tail_generation=t.generation;n.queue_engine=t.engine.coordinate;n.queue_ring=t.ring.coordinate;
        n.controls=t.backend;n.transfer_address_known=c.transfer_address_known;
        n.transfer_address=c.transfer_address;n.alignment_enabled=c.alignment_enabled;
        n.alignment_unit=c.alignment_unit;n.alignment_unit_known=c.alignment_unit_known;
        n.alignment_mask=c.alignment_mask;n.alignment_mask_known=c.alignment_mask_known;n.bus_delay=c.bus_delay;
        // A new native sample store owns storage but has NO known original
        // contents. Only actually copied ranges become known.
        n.sample_bytes.assign(0x80000,0);n.sample_known.assign(0x80000,0);
        AudioSampleTransferAccess::state(out)=std::move(n);return true;
    }catch(const std::bad_alloc&){return fail(e,"Audio sample backend allocation refused");}
}
static bool process_audio_sample_transfer(const AudioSampleTransferProfile& p,const AudioSampleTransferCall& c,
    const OwnedAudioStreamQueue& queue,const OwnedAudioSampleSource& source,
    OwnedAudioSampleBackend& backend,OwnedAudioSampleTransfer& out,std::string& e,
    std::uint32_t required_known_prefix,NativeAudioSampleKnownnessReceipt* knownness){
    e.clear();if(!source.currently_valid())return fail(e,"Audio sample borrowed source lifetime expired");
    const auto& q=queue.snapshot();const auto& s=source.snapshot();const auto& old=backend.snapshot();
    if(!AudioSampleTransferAccess::ready(p)||!c.current_queue_and_source_observed||!c.exclusive_source_observed||
       !q.known||!q.pending_transfer||q.next_source_address!=0x5FDA8||
       (q.pending_resume_address!=0x46ED4&&q.pending_resume_address!=0x46FCC&&q.pending_resume_address!=0x46DC8)||
       (old.event_identity&&old.queue_generation==q.generation&&old.queue_sequence==q.pending_call_sequence)||!s.known||!old.known||old.execution_stopped||old.event_pending||
       !c.generation||c.generation<=out.snapshot().generation||c.queue_generation!=q.generation||c.queue_sequence!=q.pending_call_sequence||
       c.source_generation!=s.generation||c.backend_generation!=old.generation||old.tail_generation!=q.tail_generation||
       old.queue_engine!=q.engine.coordinate||old.queue_ring!=q.ring.coordinate||
       !c.sequence||c.sequence<=old.last_sequence||c.sequence<=q.last_sequence||c.sequence<=s.sequence||c.sequence<=out.snapshot().sequence)
        return fail(e,"Audio sample transfer current pending call/owners/order unavailable");
    try{
        auto b=old;NativeAudioSampleKnownnessReceipt receipt;receipt.known=true;receipt.sequence=c.sequence;receipt.required_known_prefix=required_known_prefix;
        AudioSampleTransferSnapshot n;n.known=true;n.generation=c.generation;n.sequence=c.sequence;
        n.queue_generation=q.generation;n.queue_sequence=q.pending_call_sequence;n.source_generation=s.generation;
        n.queue_engine=q.engine.coordinate;n.queue_node=q.pending_node;b.last_sequence=c.sequence;
        auto publish=[&](){receipt.returned=n.returned;receipt.event_identity=n.event_identity;receipt.sample_target=n.sample_target;
            AudioSampleTransferAccess::state(backend)=std::move(b);AudioSampleTransferAccess::state(out)=std::move(n);if(knownness)*knownness=receipt;return true;};
        auto stop=[&](){b.execution_stopped=true;n.execution_stopped=true;n.next_source_address=0x698A8;return publish();};
        std::uint16_t lowered=0;bool stopped=false;
        // Exact unsigned range test, including wrapped subtraction.
        if(q.pending_spu_coordinate-0x1010u<=0x7EFE8u){
            if(!lower(b,q.pending_spu_coordinate,lowered,stopped,e))return false;
            if(stopped)return stop();
            b.transfer_address=lowered;b.transfer_address_known=true;write(b,0x5FDD4,lowered);
            n.address_return=std::uint32_t(lowered)<<(b.controls.shift&31u);
        }else n.address_return=0; // Invalid argument retains actual old cache.
        n.address_return_known=true;
        if(!b.transfer_address_known)return fail(e,"Audio transfer retained address cache unknown");
        const auto length=std::min(q.pending_length,0x7EFF0u);
        const auto target=std::uint32_t(b.transfer_address)<<(b.controls.shift&31u);
        const auto blocks=(length>>6)+std::uint32_t((length&63u)!=0);
        // Zero DMA count hardware semantics are NOT zero-byte delivery proof.
        if(!blocks)return fail(e,"Audio sample zero-count DMA domain not qualified");
        const auto bytes=std::uint64_t(blocks)*64;
        if(s.byte_known.size()!=s.bytes.size()||q.pending_source_coordinate<s.coordinate||
           std::uint64_t(q.pending_source_coordinate)+bytes>0x100000000ULL||
           std::uint64_t(q.pending_source_coordinate-s.coordinate)+bytes>s.bytes.size())
            return fail(e,"Audio sample source rounded DMA extent unavailable");
        const auto offset=std::size_t(q.pending_source_coordinate-s.coordinate);
        if(knownness&&(!required_known_prefix||required_known_prefix>length))return fail(e,"Native sample required logical prefix outside transfer");
        for(std::size_t j=0;j<bytes;++j){
            if(s.byte_known[offset+j])++receipt.known_bytes_copied;
            else {if(!knownness||j<required_known_prefix)return fail(e,"Audio sample source padding/content unknown");++receipt.unknown_bytes;}
        }
        receipt.range_bytes=static_cast<std::uint32_t>(bytes);receipt.unknownness_preserved=receipt.unknown_bytes!=0;
        if(b.sample_bytes.size()!=0x80000||b.sample_known.size()!=0x80000||std::uint64_t(target)+bytes>0x80000)
            return fail(e,"Audio sample target exceeds native owned sample memory");
        //697B4 cmd2 stores current low16 address to cache then control1A6.
        const auto command_address=std::uint16_t(target>>(b.controls.shift&31u));
        b.transfer_address=command_address;write(b,0x695B0,command_address);
        b.controls.registers[0x1A6/2]=command_address;b.controls.register_known[0x1A6/2]=1;
        // Actual store PCs below are confirmed against69534, not an MMIO map.
        write(b,0x695B4,command_address);
        // Native writable controls acknowledge cmd1/cmd3 immediately; this
        // selects the source's normal responses, not hardware timeout replay.
        b.direction=0;write(b,0x695D8,0);
        b.controls.registers[0x1AA/2]=std::uint16_t((b.controls.registers[0x1AA/2]&0xFFCFu)|0x20u);
        b.controls.register_known[0x1AA/2]=1;write(b,0x69620,b.controls.registers[0x1AA/2]);
        b.bus_delay=(b.bus_delay&0xF0FFFFFFu)|0x20000000u;write(b,0x6999C,b.bus_delay);
        b.dma_source=q.pending_source_coordinate;b.dma_blocks=blocks;
        b.dma_madr=b.dma_source;b.dma_bcr=(blocks<<16)|0x10;b.dma_chcr=0x01000201;
        write(b,0x69724,b.dma_source);write(b,0x69750,blocks);write(b,0x69754,b.dma_madr);
        write(b,0x69770,b.dma_bcr);write(b,0x6979C,b.dma_chcr);
        for(std::size_t j=0;j<bytes;++j){
            if(s.byte_known[offset+j]){b.sample_bytes[target+j]=s.bytes[offset+j];b.sample_known[target+j]=1;}
            else b.sample_known[target+j]=0; //Retain opaque target value, never invent a source byte.
        }
        b.event_pending=true;b.event_consumed=false;b.event_identity=c.sequence;b.queue_generation=q.generation;b.queue_sequence=q.pending_call_sequence;
        b.queue_engine=q.engine.coordinate;b.queue_node=q.pending_node;b.sample_target=target;b.copied_bytes=std::uint32_t(bytes);
        n.bytes_copied=true;n.event_identity=b.event_identity;n.sample_target=target;n.copied_bytes=b.copied_bytes;
        //60AB8 advances by capped software length, not rounded physical bytes.
        if(!lower(b,target+length,lowered,stopped,e))return false;
        if(stopped)return stop(); // Native bytes already copied; real BREAK.
        b.transfer_address=lowered;write(b,0x60B18,lowered);
        if(!b.controls.callback){b.sdk_pending=0;b.sdk_pending_known=true;write(b,0x60B28,0);}
        n.returned=true;n.size_return_known=true;n.size_return=length;n.next_source_address=q.pending_resume_address;
        return publish();
    }catch(const std::bad_alloc&){return fail(e,"Audio sample transfer capture allocation refused");}
}
bool transfer_audio_sample(const AudioSampleTransferProfile& p,const AudioSampleTransferCall& c,
    const OwnedAudioStreamQueue& q,const OwnedAudioSampleSource& s,OwnedAudioSampleBackend& b,OwnedAudioSampleTransfer& out,std::string& e){
    return process_audio_sample_transfer(p,c,q,s,b,out,e,0,nullptr);
}
bool transfer_audio_sample_preserving_knownness(const AudioSampleTransferProfile& p,const AudioSampleTransferCall& c,
    const OwnedAudioStreamQueue& q,const OwnedAudioSampleSource& s,std::uint32_t required,
    OwnedAudioSampleBackend& b,OwnedAudioSampleTransfer& out,NativeAudioSampleKnownnessReceipt& receipt,std::string& e){
    return process_audio_sample_transfer(p,c,q,s,b,out,e,required,&receipt);
}
bool prepare_audio_sdk_seed(const std::filesystem::path& gam,AudioSdkSeedProfile& out,std::string& error){
    std::ifstream file(gam,std::ios::binary);std::vector<std::uint8_t> bytes((std::istreambuf_iterator<char>(file)),{});
    std::uint64_t hash=14695981039346656037ull;for(auto value:bytes)hash=(hash^value)*1099511628211ull;
    if(bytes.size()!=432128||hash!=0x01AC5FBD8197D1C9ull)return fail(error,"Original fresh SDK seed source unavailable or changed");
    AudioSdkSeedProfile p;
    std::copy_n(bytes.begin()+0x6617C,16,p.bytes_.begin());
    if(!std::all_of(p.bytes_.begin(),p.bytes_.end(),[](std::uint8_t value){return value==7;}))return fail(error,"Original SDK seed bytes differ");
    p.ready_=true;out=p;error.clear();return true;
}
bool materialize_native_audio_sdk_seed(const AudioSdkSeedProfile& p,std::uint64_t sequence,
    const OwnedAudioServiceTail& tail,OwnedAudioSampleBackend& backend,AudioSdkSeedReceipt& result,std::string& error){
    const auto& t=tail.snapshot();const auto& b=backend.snapshot();
    if(!AudioSampleTransferAccess::ready(p)||!t.known||!t.returned||!b.known||b.tail_generation!=t.generation||
       b.queue_engine!=t.engine.coordinate||!sequence||sequence<=b.last_sequence||sequence<=t.last_sequence||
       b.execution_stopped||b.event_pending||b.event_consumed||b.event_identity||b.queue_generation||b.queue_sequence||
       b.copied_bytes||!b.writes.empty()||b.sample_bytes.size()!=0x80000||b.sample_known.size()!=0x80000||
       !b.controls.shift_known||b.controls.shift!=3||!b.transfer_address_known||b.transfer_address!=0x200||
       b.alignment_enabled!=2||!b.alignment_unit_known||b.alignment_unit!=8||!b.alignment_mask_known||b.alignment_mask!=7||
       std::any_of(b.sample_known.begin(),b.sample_known.end(),[](std::uint8_t known){return known!=0;}))
        return fail(error,"SDK seed materialization requires genuine fresh unconsumed native backend/address1000");
    try {
        auto n=b;const auto& bytes=AudioSampleTransferAccess::bytes(p);
        std::copy(bytes.begin(),bytes.end(),n.sample_bytes.begin()+0x1000);
        std::fill_n(n.sample_known.begin()+0x1000,16,std::uint8_t(1));n.last_sequence=sequence;
        AudioSdkSeedReceipt receipt;receipt.known=receipt.native_materialized=true;
        receipt.bytes_copied=16;receipt.sequence=sequence;receipt.backend_generation=b.generation;receipt.tail_generation=t.generation;
        AudioSampleTransferAccess::state(backend)=std::move(n);result=receipt;error.clear();return true;
    }catch(const std::bad_alloc&){return fail(error,"SDK seed materialization allocation refused before publication");}
}

}
