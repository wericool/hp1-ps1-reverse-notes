#include "tpsx_load_prefix.h"
#include "model_texture_overlay.h"
#include "front_end_heap_identity.h"
#include "renderer_d3d11.h"
#include "language_string_heap.h"
#include "selected_wad_stream_detail.h"
#include <array>
#include <fstream>
#include <limits>
#include <stdexcept>
#include <utility>
namespace hp1native {
struct TpsxLoadPrefixAccess {
    static bool ready(const TpsxLoadPrefixProfile& p){return p.ready_;}
    static const auto& heap(const TpsxLoadPrefixProfile& p){return p.heap_;}
    static auto& state(OwnedTpsxLoadPrefix& p)noexcept{return p.state_;}
    static auto& witness(OwnedTpsxLoadPrefix& p){return p.heap_witness_;}
    static auto& selected_image(OwnedTpsxLoadPrefix& p){return p.selected_image_;}
    static const auto& witness(const OwnedTpsxLoadPrefix& p){return p.heap_witness_;}
    static const auto& witness(const OwnedLanguageStringHeap& p){return p.heap_witness_;}
};
namespace {
bool fail(std::string& e,const char* message){e=message;return false;}
std::uint32_t word(const std::uint8_t* p){return std::uint32_t(p[0])|(std::uint32_t(p[1])<<8)|
    (std::uint32_t(p[2])<<16)|(std::uint32_t(p[3])<<24);}
struct Reader {
    const std::vector<std::uint8_t>& bytes;
    std::size_t cursor=0;
    void skip(std::uint64_t n){
        if(cursor>bytes.size()||n>bytes.size()-cursor){
            throw std::out_of_range("TPSX metadata prefix exceeds declared read");
        }
        cursor+=static_cast<std::size_t>(n);
    }
    std::uint32_t read(){const auto at=cursor;skip(4);return word(bytes.data()+at);}
};
bool fixed_viewport(std::uint32_t mode){return mode==11||mode==2||mode==5||mode==6||
    mode==13||mode==12||mode==14||mode==8;}
}
bool prepare_tpsx_load_prefix(const std::filesystem::path& gam,TpsxLoadPrefixProfile& out,std::string& e){
    TpsxLoadPrefixProfile next;if(!prepare_front_end_heap(gam,next.heap_,e))return false;
    next.ready_=true;out=next;return true;
}
static bool execute_tpsx_payload(const TpsxLoadPrefixProfile& p,const TpsxLoadPrefixCall& c,
    std::vector<std::uint8_t> payload,OwnedFrontEndHeap& heap,OwnedTpsxLoadPrefix& out,std::string& e){
    e.clear();const auto& hs=heap.snapshot();const auto& old=out.snapshot();
    if(!TpsxLoadPrefixAccess::ready(p)||!hs.known||hs.execution_stopped||!c.mode_known||
       (!fixed_viewport(c.mode)&&!c.special_scene_known)||!c.generation||
       c.generation<=old.generation||c.heap_generation!=hs.generation||!c.sequence||
       c.sequence<=hs.last_sequence||c.sequence<=old.last_sequence||!c.max_chunk_bytes)
        return fail(e,"TPSX current shared heap/mode/sequence input unavailable");
    try {
        TpsxLoadPrefixSnapshot next;next.input_mode=c.mode;
        if(payload.size()>c.max_chunk_bytes||payload.size()>64u*1024u*1024u)
            return fail(e,"TPSX native declared read budget refused");
        next.declared_bytes=static_cast<std::uint32_t>(payload.size());next.bytes=std::move(payload);
        auto next_heap=heap;
        FrontEndHeapCall allocation;allocation.observed=true;allocation.source_address=0x107D4;
        allocation.generation=c.heap_generation;allocation.sequence=c.sequence;allocation.argument=next.declared_bytes;
        FrontEndHeapResult returned;
        if(!execute_front_end_heap(TpsxLoadPrefixAccess::heap(p),allocation,next_heap,returned,e))return false;
        next.chunk_base=returned.value;
        if(std::uint64_t(next.chunk_base)+next.bytes.size()>std::numeric_limits<std::uint32_t>::max())
            return fail(e,"TPSX owned read coordinate wraps: modern refusal");
        auto store=[&](std::uint32_t pc,std::uint32_t address,std::uint32_t value){
            next.writes.push_back({pc,address,value});};
        store(0x180B4,0x7918C,0);
        Reader input{next.bytes};next.flags=input.read();store(0x180DC,0x7917C,next.flags);
        if(next.flags&0x14) {
            input.skip(next.flags&4?32:64);
            const auto lookup=input.read();input.skip(2048);store(0x1810C,0x79198,lookup);
        }
        next.descriptor_count=input.read();next.rows=input.read();
        next.descriptor_offset=static_cast<std::uint32_t>(input.cursor);
        store(0x1812C,0x7D368,next.chunk_base+next.descriptor_offset);
        input.skip(std::uint64_t(next.descriptor_count)*12);
        store(0x18148,0x7C6E8,next.descriptor_count-16u);
        if(fixed_viewport(c.mode)) {
            store(0x181AC,0x78A88,c.mode==12?976:720);store(0x181B4,0x78A8C,0);
        } else {
            store(0x181DC,0x78A88,c.special_scene?720:976);store(0x181E8,0x78A8C,256);
        }
        next.auxiliary_word_count=input.read();next.effect_count=input.read();
        next.auxiliary_offset=static_cast<std::uint32_t>(input.cursor);
        store(0x18204,0x77B04,next.chunk_base+next.auxiliary_offset);
        store(0x18214,0x77B00,next.effect_count);
        input.skip(std::uint64_t(next.auxiliary_word_count)*4);
        if(next.flags&8)input.skip(5u*0xC00u);else store(0x18240,0x77954,0);
        next.packed_offset=static_cast<std::uint32_t>(input.cursor);
        next.rewind_proposal=next.chunk_base+next.packed_offset;
        next.next_source_address=next.flags&2?0x18258:0x18268;
        next.known=true;next.generation=c.generation;next.heap_generation=c.heap_generation;
        next.last_sequence=c.sequence;next.heap_frontier=next_heap.snapshot().frontier;
        OwnedTpsxLoadPrefix published;
        TpsxLoadPrefixAccess::state(published)=std::move(next);
        TpsxLoadPrefixAccess::witness(published)=next_heap;
        static_assert(noexcept(heap=std::move(next_heap)),"Heap publication must not throw");
        static_assert(noexcept(out=std::move(published)),"Prefix publication must not throw");
        heap=std::move(next_heap);out=std::move(published);return true;
    } catch(const std::bad_alloc&) {return fail(e,"TPSX native prefix allocation refused");}
      catch(const std::out_of_range& problem) {e=problem.what();return false;}
}
bool execute_tpsx_load_prefix(const TpsxLoadPrefixProfile& p,const TpsxLoadPrefixCall& c,
    const std::filesystem::path& wad,OwnedFrontEndHeap& heap,OwnedTpsxLoadPrefix& out,std::string& e){
    e.clear();try {
        std::ifstream file(wad,std::ios::binary);std::array<std::uint8_t,12> header{};
        if(!file.read(reinterpret_cast<char*>(header.data()),header.size()))return fail(e,"TPSX WAD header unavailable");
        if(header[4]!='X'||header[5]!='S'||header[6]!='P'||header[7]!='T')return fail(e,"TPSX selected WAD first chunk differs");
        const auto declared=word(header.data()+8);
        if(!c.max_chunk_bytes||declared>c.max_chunk_bytes||declared>64u*1024u*1024u)
            return fail(e,"TPSX native declared read budget refused");
        std::vector<std::uint8_t> payload(declared);
        if(!file.read(reinterpret_cast<char*>(payload.data()),payload.size()))return fail(e,"TPSX declared chunk read truncated");
        return execute_tpsx_payload(p,c,std::move(payload),heap,out,e);
    }catch(const std::bad_alloc&){return fail(e,"TPSX native file adapter allocation refused");}
}
bool execute_tpsx_load_prefix_from_stream(const TpsxLoadPrefixProfile& p,const TpsxLoadPrefixCall& c,
    OwnedSelectedWadStream& archive,OwnedFrontEndHeap& heap,OwnedTpsxLoadPrefix& out,std::string& e){
    e.clear();const auto& old=archive.snapshot();const auto& bytes=SelectedWadStreamAccess::image(archive);
    const auto& hs=heap.snapshot();const auto& ws=SelectedWadStreamAccess::witness(archive).snapshot();
    if(!old.known||!old.pending||old.payload_read||old.tag_word!=0x54505358||old.next_source_address!=0x180B0||
       !bytes||!c.sequence||c.sequence<=old.last_sequence||!hs.known||hs.execution_stopped||
       hs.generation!=ws.generation||hs.last_sequence!=ws.last_sequence||hs.frontier!=ws.frontier||
       hs.lower!=ws.lower||hs.upper!=ws.upper||
       !shares_front_end_heap_identity(heap,SelectedWadStreamAccess::witness(archive))||
       old.payload_offset>bytes->size()||old.payload_bytes>bytes->size()-old.payload_offset||
       !c.max_chunk_bytes||old.payload_bytes>c.max_chunk_bytes||old.payload_bytes>64u*1024u*1024u)
        return fail(e,"TPSX immutable selected stream/current header/heap/order unavailable");
    try {
        auto next_archive=archive;auto next_heap=heap;auto next_context=out;
        const auto start=static_cast<std::size_t>(old.payload_offset);
        std::vector<std::uint8_t> payload(bytes->begin()+start,bytes->begin()+start+old.payload_bytes);
        if(!execute_tpsx_payload(p,c,std::move(payload),next_heap,next_context,e))return false;
        TpsxLoadPrefixAccess::selected_image(next_context)=bytes;
        auto& next=SelectedWadStreamAccess::state(next_archive);
        next.cursor=old.payload_offset+old.payload_bytes;next.payload_read=true;next.last_sequence=c.sequence;
        next.tpsx_generation=next_context.snapshot().generation;next.tpsx_chunk_base=next_context.snapshot().chunk_base;
        SelectedWadStreamAccess::witness(next_archive)=next_heap;
        static_assert(noexcept(heap=std::move(next_heap)),"Stream heap publication must not throw");
        static_assert(noexcept(out=std::move(next_context)),"Stream prefix publication must not throw");
        static_assert(noexcept(archive=std::move(next_archive)),"Stream publication must not throw");
        heap=std::move(next_heap);out=std::move(next_context);archive=std::move(next_archive);return true;
    }catch(const std::bad_alloc&){return fail(e,"TPSX owned stream allocation refused");}
}
bool publish_tpsx_gpu_image(const TpsxLoadPrefixProfile& p,std::uint64_t sequence,
    RendererD3D11& renderer,const OwnedFrontEndHeap& heap,OwnedTpsxLoadPrefix& context,std::string& e){
    e.clear();const auto& old=context.snapshot();const auto& hs=heap.snapshot();
    const auto& witness=TpsxLoadPrefixAccess::witness(context).snapshot();
    if(!TpsxLoadPrefixAccess::ready(p)||!old.known||!old.image_decoded||old.next_source_address!=0x1826C||
       old.gpu_image.snapshot().resident||!hs.known||hs.execution_stopped||hs.generation!=old.heap_generation||
       hs.last_sequence!=witness.last_sequence||hs.frontier!=old.heap_frontier||!sequence||sequence<=old.last_sequence||
       !shares_front_end_heap_identity(heap,TpsxLoadPrefixAccess::witness(context)))
        return fail(e,"TPSX GPU upload current decoded prefix/shared heap/order unavailable");
    try {
        auto next=old;OwnedNativeTpsxGpuImage resident;
        if(!renderer.upload_tpsx_image(old.image,resident,e))return false;
        if(!renderer.tpsx_image_matches(resident,old.image))return fail(e,"TPSX uploaded image does not match current decoded asset");
        next.gpu_image=std::move(resident);next.last_sequence=sequence;next.next_source_address=0x182AC;
        static_assert(noexcept(TpsxLoadPrefixAccess::state(context)=std::move(next)),"GPU phase publication must not throw");
        TpsxLoadPrefixAccess::state(context)=std::move(next);return true;
    } catch(const std::bad_alloc&){return fail(e,"TPSX GPU phase preparation allocation refused");}
}
bool continue_tpsx_image_decode(const TpsxLoadPrefixProfile& p,std::uint64_t sequence,
    OwnedFrontEndHeap& heap,OwnedTpsxLoadPrefix& context,std::string& e){
    e.clear();const auto& old=context.snapshot();const auto& hs=heap.snapshot();
    if(!TpsxLoadPrefixAccess::ready(p)||!old.known||old.image_decoded||old.next_source_address!=0x18258||
       !hs.known||hs.execution_stopped||hs.generation!=old.heap_generation||
       hs.last_sequence!=old.last_sequence||hs.frontier!=old.heap_frontier||
       !sequence||sequence<=old.last_sequence||!shares_front_end_heap_identity(heap,TpsxLoadPrefixAccess::witness(context)))
        return fail(e,"TPSX decode current private prefix/shared heap/order unavailable");
    // The existing decoded-image adapter is qualified for these shipped Europe
    // flags. Metadata for other flags can be retained, but is not decoded here.
    if(old.flags!=6&&old.flags!=14)return fail(e,"TPSX decode flags outside qualified Europe image domain");
    try {
        auto next=old;auto next_heap=heap;
        FrontEndHeapCall allocation;allocation.observed=true;allocation.source_address=0x107D4;
        allocation.generation=old.heap_generation;allocation.sequence=sequence;allocation.argument=old.rows<<16;
        FrontEndHeapResult returned;
        if(!execute_front_end_heap(TpsxLoadPrefixAccess::heap(p),allocation,next_heap,returned,e))return false;
        TpsxImage decoded;
        if(!decode_tpsx_image(old.bytes,decoded,e))return false;
        if(decoded.flags!=old.flags||decoded.rows!=old.rows||decoded.descriptors.size()!=old.descriptor_count)
            return fail(e,"TPSX decoder differs from owned metadata prefix");
        if(std::uint64_t(returned.value)+decoded.page.size()>std::numeric_limits<std::uint32_t>::max())
            return fail(e,"TPSX decoded backing coordinate wraps: modern refusal");
        next.image=std::move(decoded);next.image_decoded=true;
        next.decoded_base=returned.value;next.decoded_reserved_bytes=allocation.argument;
        next.last_sequence=sequence;next.heap_frontier=next_heap.snapshot().frontier;
        next.next_source_address=0x1826C;
        OwnedTpsxLoadPrefix published;
        TpsxLoadPrefixAccess::state(published)=std::move(next);
        TpsxLoadPrefixAccess::witness(published)=next_heap;
        TpsxLoadPrefixAccess::selected_image(published)=TpsxLoadPrefixAccess::selected_image(context);
        static_assert(noexcept(heap=std::move(next_heap)),"Heap publication must not throw");
        static_assert(noexcept(context=std::move(published)),"Decoded prefix publication must not throw");
        heap=std::move(next_heap);context=std::move(published);return true;
    } catch(const std::bad_alloc&) {return fail(e,"TPSX native decode allocation refused");}
}
bool continue_tpsx_label_and_rewind(const TpsxLoadPrefixProfile& p,const TpsxLabelCall& c,
    const RendererD3D11& renderer,const OwnedLanguageStringHeap& language,OwnedFrontEndHeap& heap,
    OwnedTpsxLoadPrefix& context,SelectedProgressImage& save,TpsxLabelContinuationResult& out,std::string& e){
    e.clear();const auto& old=context.snapshot();const auto& hs=heap.snapshot();
    const auto& witness=TpsxLoadPrefixAccess::witness(context).snapshot();
    if(!TpsxLoadPrefixAccess::ready(p)||!c.observed||c.source_address!=0x182AC||c.save_base!=0x82420||
       !c.mode_known||!c.sequence||c.sequence<=old.last_sequence||c.sequence<=hs.last_sequence||
       !save.generation||c.sequence<=save.last_sequence||!old.known||old.next_source_address!=0x182AC||
       !old.image_decoded||!renderer.tpsx_image_matches(old.gpu_image,old.image)||
       !hs.known||hs.execution_stopped||hs.generation!=old.heap_generation||hs.last_sequence!=witness.last_sequence||
       hs.frontier!=old.heap_frontier||!shares_front_end_heap_identity(heap,TpsxLoadPrefixAccess::witness(context)))
        return fail(e,"TPSX182AC current GPU/heap/save binding/caller order unavailable");
    try {
        auto next=old;next.input_mode=c.mode;auto next_heap=heap;auto next_save=save;TpsxLabelContinuationResult result;
        auto store=[&](std::uint32_t pc,std::size_t offset,std::uint16_t value,std::uint8_t mask){
            next_save.primary[offset]=std::uint8_t(value);next_save.primary[offset+1]=std::uint8_t(value>>8);
            next_save.primary_known.set(offset,(mask&1)!=0);next_save.primary_known.set(offset+1,(mask&2)!=0);
            result.writes.push_back({pc,c.save_base+static_cast<std::uint32_t>(offset),value,mask});
        };
        store(0x182C0,0x12,0,3);
        const bool selected=(old.flags&0x14)!=0;
        const bool skipped=c.mode==11||c.mode==2||c.mode==6||c.mode==13||c.mode==8;
        if(selected&&!skipped){
            const auto& ls=language.snapshot();
            if(!ls.known||ls.heap_generation!=hs.generation||ls.last_sequence>=old.last_sequence||
               ls.heap_frontier>old.chunk_base||ls.bytes.size()!=ls.byte_known.size()||
               !shares_front_end_heap_identity(heap,TpsxLoadPrefixAccess::witness(language)))
                return fail(e,"TPSX label current owned language table unavailable");
            std::size_t slot=27;
            if(c.mode==3){
                if(!save.primary_known[2])return fail(e,"TPSX mode3 selected byte unknown");
                slot=69u+save.primary[2];
                if(slot>=ls.pointers.size())return fail(e,"TPSX mode3 table index outside owned204 entries");
            }else if(!c.slot27_observed||c.slot27_pointer!=ls.pointers[27])
                return fail(e,"TPSX17868 saved slot27 caller binding unavailable");
            result.source_pointer=ls.pointers[slot];
            if(result.source_pointer<ls.table_base)return fail(e,"TPSX label pointer precedes owned language image");
            const auto source_offset=std::size_t(result.source_pointer-ls.table_base);
            auto read=[&](std::size_t word,std::uint16_t& value,std::uint8_t& mask){
                if(source_offset>ls.bytes.size()||word>(ls.bytes.size()-source_offset)/2||
                   ls.bytes.size()-source_offset-word*2<2)return false;
                const auto at=source_offset+word*2;
                value=std::uint16_t(ls.bytes[at])|std::uint16_t(ls.bytes[at+1])<<8;
                mask=std::uint8_t((ls.byte_known[at]?1:0)|(ls.byte_known[at+1]?2:0));return true;
            };
            if(c.mode==3){
                for(std::size_t word=0;;++word){
                    std::uint16_t value=0;std::uint8_t mask=0;
                    if(!read(word,value,mask)||mask!=3)
                        return fail(e,"TPSX mode3 terminator/branch reads outside known source");
                    if(word>(next_save.primary.size()-0x14)/2)
                        return fail(e,"TPSX mode3 label outside bound selected-save image");
                    if(!value){store(0x18374,0x12+word*2,0,3);break;}
                    store(0x18330,0x12+word*2,value,mask);++result.copied_halfwords;
                }
            }else {
                for(std::size_t word=0;word<32;++word){
                    std::uint16_t value=0;std::uint8_t mask=0;
                    if(!read(word,value,mask))return fail(e,"TPSX fixed32 source outside owned language image");
                    store(0x183B8,0x12+word*2,value,mask);++result.copied_halfwords;
                }
            }
        }
        FrontEndHeapCall setter;setter.observed=true;setter.source_address=0x1082C;
        setter.argument=old.rewind_proposal;setter.generation=old.heap_generation;setter.sequence=c.sequence;
        FrontEndHeapResult returned;
        if(!execute_front_end_heap(TpsxLoadPrefixAccess::heap(p),setter,next_heap,returned,e))return false;
        result.heap_setter_argument=setter.argument;result.heap_setter_return=returned.value;
        result.next_source_address=0x17A1C;result.sequence=c.sequence;
        next.heap_frontier=next_heap.snapshot().frontier;next.last_sequence=c.sequence;next.next_source_address=0x17A1C;
        next_save.last_sequence=c.sequence;next_save.observed=false;
        OwnedTpsxLoadPrefix published;TpsxLoadPrefixAccess::state(published)=std::move(next);
        TpsxLoadPrefixAccess::witness(published)=next_heap;
        TpsxLoadPrefixAccess::selected_image(published)=TpsxLoadPrefixAccess::selected_image(context);
        static_assert(noexcept(context=std::move(published)),"Label context publication must not throw");
        static_assert(noexcept(out=std::move(result)),"Label receipt publication must not throw");
        heap=std::move(next_heap);context=std::move(published);save=next_save;out=std::move(result);return true;
    }catch(const std::bad_alloc&){return fail(e,"TPSX label/rewind native allocation refused");}
}
}

namespace hp1native {
bool step_tpsx_source_effects(const NativeTextureEffectBootProfile& source,std::uint64_t sequence,
    std::uint64_t ordinal,OwnedTpsxLoadPrefix& owner,ModelTextureOverlay& overlay,std::string& error){
    const auto& before=owner.snapshot();
    if(!before.known||!before.generation||!before.effect_boot.returned||!before.image_decoded||
       before.next_source_address!=0x17a1c||!ordinal||ordinal<=before.effect_step.ordinal||sequence<=before.last_sequence||
       !overlay.ready||!overlay.owner||!overlay.lifetime||overlay.descriptors.size()!=before.descriptor_count||
       before.auxiliary_word_count>UINT32_MAX/4||before.effect_step.total_steps==UINT64_MAX){
        error="Texture update requires initialized current TPSX, shared descriptors and a new completed frame";return false;
    }
    NativeTextureEffectStepPlan next;
    if(!plan_native_texture_effect_step(source,sequence,before.chunk_base,before.auxiliary_offset,before.auxiliary_word_count*4,
        before.effect_count,before.descriptor_offset,before.bytes,overlay.descriptors,next,error))return false;
    next.receipt.ordinal=ordinal;next.receipt.total_steps=before.effect_step.total_steps+1;
    auto& state=TpsxLoadPrefixAccess::state(owner);
    // All fallible work precedes these noexcept moves. Keep image identity,
    // journal, face bindings and resource lifetime exactly as they were.
    state.bytes=std::move(next.bytes);overlay.descriptors=std::move(next.descriptors);
    state.effect_step=std::move(next.receipt);state.last_sequence=sequence;error.clear();return true;
}
bool boot_tpsx_source_effects(const NativeTextureEffectBootProfile& source,std::uint64_t sequence,
    bool relocation_known,std::uint32_t relocation,OwnedTpsxLoadPrefix& owner,NativeTextureEffectBootReceipt& out,std::string& error){
    const auto& before=owner.snapshot();
    if(!before.known||!before.generation||!before.image_decoded||before.next_source_address!=0x17a1c||
       before.effect_boot.returned||sequence<=before.last_sequence||before.auxiliary_word_count>UINT32_MAX/4){
        error="Texture effect Main entry requires current returned TPSX and unused effect initializer";return false;
    }
    try{
        auto next=before;std::vector<std::uint8_t> bytes;NativeTextureEffectBootReceipt receipt;
        if(!plan_native_texture_effect_boot(source,sequence,before.chunk_base,before.auxiliary_offset,before.auxiliary_word_count*4,
            before.effect_count,before.descriptor_offset,before.descriptor_count,relocation_known,relocation,before.bytes,bytes,receipt,error))return false;
        next.bytes=std::move(bytes);next.effect_boot=receipt;next.last_sequence=sequence;
        static_assert(std::is_nothrow_move_assignable_v<TpsxLoadPrefixSnapshot>);
        TpsxLoadPrefixAccess::state(owner)=std::move(next);out=std::move(receipt);error.clear();return true;
    }catch(const std::exception& failure){error=failure.what();return false;}
}
}
