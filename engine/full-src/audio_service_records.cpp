#include "audio_service_records.h"
#include <new>
namespace hp1native {
struct AudioServiceRecordsAccess {
    static bool ready(const AudioServiceRecordsProfile& p){return p.ready_;}
    static const auto& heap(const AudioServiceRecordsProfile& p){return p.heap_;}
    static const auto& pitch(const AudioServiceRecordsProfile& p){return p.pitch_;}
    static auto& state(OwnedAudioServiceRecords& s){return s.state_;}
};
namespace {
bool fail(std::string& error,const char* s){error=s;return false;}
bool backing(std::uint32_t a,std::uint32_t n){
    const auto segment=a&0xE0000000u;
    return a&&(a&3u)==0&&(segment==0||segment==0x80000000u||segment==0xA0000000u)&&
        std::uint64_t(a&0x1FFFFFFFu)+n<=0x200000;
}
void store(AudioEngineRegion& r,std::size_t at,std::uint32_t v){
    for(unsigned j=0;j<4;++j){r.bytes[at+j]=std::uint8_t(v>>(8*j));r.known[at+j]=1;}
}
}
bool prepare_audio_service_records(const std::filesystem::path& gam,AudioServiceRecordsProfile& out,std::string& error){
    AudioServiceRecordsProfile next;
    if(!prepare_front_end_heap(gam,next.heap_,error)||!prepare_audio_pitch_conversion(gam,next.pitch_,error)){return false;}
    next.ready_=true;out=next;return true;
}
bool execute_audio_service_records(const AudioServiceRecordsProfile& p,const AudioServiceRecordsInput& in,
    OwnedFrontEndHeap& heap,OwnedAudioServiceRecords& out,std::string& error){
    error.clear();const auto& hs=heap.snapshot();const auto& old=out.snapshot();
    if(!AudioServiceRecordsAccess::ready(p)||!in.current_engine_binding_observed||!in.config24_observed||
       !in.keyoff608A8_return_observed||!in.wait5B5F8_return_observed||!in.stable_engine_storage_observed||
       !hs.known||hs.execution_stopped||in.heap_generation!=hs.generation||!in.generation||
       in.generation<=old.generation||!in.sequence||in.sequence<=hs.last_sequence||in.sequence<=old.last_sequence||
       in.engine.bytes.size()!=0x160||in.engine.known.size()!=0x160||!backing(in.engine.coordinate,0x160)){
        return fail(error,"Audio service current engine/config/platform/storage/order unavailable");}
    try {
        auto next_heap=heap;AudioServiceRecordsSnapshot next;next.engine=in.engine;
        next.generation=in.generation;next.heap_generation=in.heap_generation;next.last_sequence=in.sequence;
        for(auto at:{0u,4u,0x40u,0xCu,8u,0x14u,0x10u,0x1Cu,0x18u}){store(next.engine,at,0);}
        FrontEndHeapCall call;call.observed=true;call.source_address=0x107D4;call.argument=24*84;
        call.generation=in.heap_generation;call.sequence=in.sequence;FrontEndHeapResult allocation;
        if(!execute_front_end_heap(AudioServiceRecordsAccess::heap(p),call,next_heap,allocation,error)){return false;}
        if(!backing(allocation.value,24*84)){return fail(error,"Audio service record host/RAM allocation refused");}
        const auto ea=next.engine.coordinate&0x1FFFFFFFu,ra=allocation.value&0x1FFFFFFFu;
        if(std::uint64_t(ea)<std::uint64_t(ra)+24*84&&std::uint64_t(ra)<std::uint64_t(ea)+0x160){
            return fail(error,"Audio service engine/records overlap: modern stable-storage refusal");}
        next.records.coordinate=allocation.value;next.records.bytes.resize(24*84);next.records.known.resize(24*84);
        std::uint32_t head=0;AudioPitchConversionResult previous_conversion;
        for(unsigned i=0;i<24;++i){
            const auto at=std::size_t(i)*84;const auto coordinate=allocation.value+std::uint32_t(at);
            store(next.records,at+8,0);store(next.records,at+0xC,i);
            store(next.records,at+0x14,1u<<i);store(next.records,at+0x18,0x3FFFF);
            AudioVoiceAttributeBytes attributes;
            for(unsigned j=0;j<64;++j){attributes.bytes[j]=next.records.bytes[at+0x14+j];attributes.known[j]=next.records.known[at+0x14+j];}
            auto observations=in.voice_reads[i];
            // Complete getter/list/caller gap preserves the conversion temps.
            // Later zero-pitch voices inherit those actual native raw results;
            // only the first voice requires an external incoming temp capture.
            if(i){observations.conversion.zero_temporaries_known=true;
                observations.conversion.incoming_t1=previous_conversion.t1;
                observations.conversion.incoming_t2=previous_conversion.t2;}
            AudioVoiceReadbackResult read;
            if(!read_audio_voice_attributes(AudioServiceRecordsAccess::pitch(p),attributes,observations,read,error)){return false;}
            for(unsigned j=0;j<64;++j){next.records.bytes[at+0x14+j]=read.attributes.bytes[j];next.records.known[at+0x14+j]=read.attributes.known[j];}
            if(read.division_break){
                next.known=true;next.execution_stopped=true;next.next_source_address=read.conversion.stop_source_address;
                next.stopped_conversion=read.conversion;heap=std::move(next_heap);AudioServiceRecordsAccess::state(out)=std::move(next);return true;
            }
            if(!read.returned){return fail(error,"Audio service getter source continuation unavailable");}
            previous_conversion=read.conversion;
            store(next.records,at+0x18,0); //47B4C call delay, before4774C.
            store(next.records,at+4,next.engine.coordinate+8);store(next.records,at,head);
            if(head){store(next.records,std::size_t(head-allocation.value)+4,coordinate);}
            store(next.engine,8,coordinate);head=coordinate;++next.completed_records;
        }
        next.known=true;next.next_source_address=0x47B64;
        heap=std::move(next_heap);AudioServiceRecordsAccess::state(out)=std::move(next);return true;
    }catch(const std::bad_alloc&){return fail(error,"Audio service record host allocation refused");}
}
}
