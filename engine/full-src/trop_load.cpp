#include "trop_load.h"
#include "dpsx_load_prefix.h"
#include "selected_wad_stream_detail.h"
#include "front_end_heap_identity.h"
#include <algorithm>
#include <new>
#include <type_traits>
#include <fstream>
#include <iterator>
#include "renderer_d3d11.h"
namespace hp1native {
struct TropLoadAccess {
    static bool ready(const TropLoadProfile& p){return p.ready_;}
    static const auto& heap_profile(const TropLoadProfile& p){return p.heap_;}
    static auto& state(OwnedTropLoad& p){return p.state_;}
    static auto& image(OwnedTropLoad& p){return p.image_;}
    static const auto& image(const OwnedTropLoad& p){return p.image_;}
    static auto& witness(OwnedTropLoad& p){return p.heap_witness_;}
    static const auto& witness(const OwnedTropLoad& p){return p.heap_witness_;}
};
namespace {
bool fail(std::string& e,const char* message){e=message;return false;}
bool current(const OwnedFrontEndHeap& a,const OwnedFrontEndHeap& b){
    const auto& x=a.snapshot();const auto& y=b.snapshot();
    return x.known&&y.known&&!x.execution_stopped&&!y.execution_stopped&&
        x.generation==y.generation&&x.last_sequence==y.last_sequence&&
        x.lower==y.lower&&x.upper==y.upper&&x.frontier==y.frontier&&shares_front_end_heap_identity(a,b);
}
std::uint32_t word(const std::vector<std::uint8_t>& b,std::size_t at){
    return std::uint32_t(b[at])|std::uint32_t(b[at+1])<<8|std::uint32_t(b[at+2])<<16|std::uint32_t(b[at+3])<<24;
}
}
bool prepare_trop_load(const std::filesystem::path& gam,TropLoadProfile& out,std::string& e){
    TropLoadProfile next;if(!prepare_front_end_heap(gam,next.heap_,e))return false;
    next.ready_=true;out=next;return true;
}
bool execute_trop_from_stream(const TropLoadProfile& profile,const TropLoadCall& call,
    OwnedSelectedWadStream& archive,OwnedFrontEndHeap& heap,OwnedTropLoad& out,std::string& e){
    e.clear();const auto& a=archive.snapshot();const auto& image=SelectedWadStreamAccess::image(archive);
    if(!TropLoadAccess::ready(profile)||!a.known||!a.pending||a.payload_read||a.tag_word!=0x504F5254||
       a.next_source_address!=0x17EB4||a.cursor!=a.payload_offset||!image||!call.generation||
       call.generation<=out.snapshot().generation||!call.sequence||call.sequence<=a.last_sequence||
       call.sequence<=heap.snapshot().last_sequence||call.sequence<=out.snapshot().last_sequence||
       !call.max_chunk_bytes||!call.max_records||a.payload_bytes<8||a.payload_bytes>call.max_chunk_bytes||
       a.payload_offset>image->size()||a.payload_bytes>image->size()-a.payload_offset||
       !current(heap,SelectedWadStreamAccess::witness(archive)))
        return fail(e,"TROP current pending archive/heap/order/host budget unavailable");
    try {
        OwnedTropLoad next;auto& s=TropLoadAccess::state(next);
        s.generation=call.generation;s.heap_generation=heap.snapshot().generation;
        s.payload_offset=a.payload_offset;s.declared_bytes=a.payload_bytes;
        s.original_bytes.assign(image->begin()+static_cast<std::size_t>(a.payload_offset),
            image->begin()+static_cast<std::size_t>(a.payload_offset+a.payload_bytes));
        s.bytes=s.original_bytes;s.known_bytes.assign(s.bytes.size(),1);
        s.descriptor_count=word(s.bytes,0);s.record_count=word(s.bytes,4);
        if(s.record_count>call.max_records||std::uint64_t(s.record_count)*32u>s.bytes.size()-8u)
            return fail(e,"TROP5501C record extent/work: native atomic refusal");
        auto nh=heap;auto na=archive;
        FrontEndHeapCall alloc;alloc.observed=true;alloc.source_address=0x107D4;
        alloc.argument=a.payload_bytes;alloc.generation=nh.snapshot().generation;alloc.sequence=call.sequence;
        FrontEndHeapResult result;
        if(!execute_front_end_heap(TropLoadAccess::heap_profile(profile),alloc,nh,result,e))return false;
        const auto segment=result.value&0xE0000000u;
        if(!result.value||(result.value&3u)||(segment!=0&&segment!=0x80000000u&&segment!=0xA0000000u)||
           std::uint64_t(result.value&0x1FFFFFFFu)+a.payload_bytes>0x200000u)
            return fail(e,"TROP backing coordinate extent: native atomic refusal");
        s.base=result.value;s.records=s.base+8u;
        s.descriptors=s.records+(s.record_count<<5);s.tail=s.descriptors+s.descriptor_count*12u;
        s.writes={{0x17EDC,0x7BA30,s.descriptor_count},{0x17EF8,0x7D318,s.records},
                  {0x17F00,0x7C840,s.record_count},{0x17F10,0x7D414,s.descriptors},{0x17F1C,0x7BA7C,s.tail}};
        s.writes.reserve(5u+std::size_t(s.record_count)*2u);
        for(std::uint32_t i=0;i<s.record_count;++i){
            const auto at=8u+std::size_t(i)*32u;
            // Preserve exact source order: load both original indices, store+0,
            // then store+4. Unsigned arithmetic wraps just like the two SLLs.
            const auto first=s.descriptors+word(s.bytes,at)*12u;
            const auto second=s.descriptors+word(s.bytes,at+4)*12u;
            for(unsigned j=0;j<4;++j){s.bytes[at+j]=std::uint8_t(first>>(8*j));}
            s.writes.push_back({0x55060,s.records+i*32u,first});
            for(unsigned j=0;j<4;++j){s.bytes[at+4+j]=std::uint8_t(second>>(8*j));}
            s.writes.push_back({0x55074,s.records+i*32u+4u,second});
        }
        s.known=s.handler_returned=true;s.last_sequence=call.sequence;
        s.source_return_instruction=0x55084;s.next_source_address=0x17A1C;
        auto& ar=SelectedWadStreamAccess::state(na);ar.cursor=a.payload_offset+a.payload_bytes;
        ar.payload_read=true;ar.pending=false;ar.last_sequence=call.sequence;ar.next_source_address=0x17A1C;
        SelectedWadStreamAccess::witness(na)=nh;TropLoadAccess::witness(next)=nh;TropLoadAccess::image(next)=image;
        static_assert(std::is_nothrow_move_assignable<OwnedTropLoad>::value,"TROP atomic publication");
        static_assert(std::is_nothrow_move_assignable<OwnedSelectedWadStream>::value,"TROP archive atomic publication");
        heap=nh;archive=std::move(na);out=std::move(next);return true;
    }catch(const std::bad_alloc&){return fail(e,"TROP allocation refused before publication");}
}
bool execute_zero_end_from_stream(const TropLoadProfile& profile,std::uint64_t generation,
    std::uint64_t sequence,const OwnedTropLoad& trop,const OwnedFrontEndHeap& heap,
    OwnedSelectedWadStream& archive,ZeroEndReceipt& out,std::string& e){
    e.clear();const auto& a=archive.snapshot();const auto& t=trop.snapshot();
    const auto& image=SelectedWadStreamAccess::image(archive);
    if(!TropLoadAccess::ready(profile)||!generation||generation<=out.generation||!sequence||
       sequence<=a.last_sequence||sequence<=heap.snapshot().last_sequence||sequence<=out.sequence||
       !a.known||!a.pending||a.payload_read||a.tag_word!=0x454E4420||a.next_source_address!=0x17AE0||
       a.payload_bytes||a.cursor!=a.payload_offset||!image||a.payload_offset>image->size()||
       !t.known||!t.handler_returned||t.next_source_address!=0x17A1C||t.last_sequence>=a.last_sequence||
       a.header_offset!=t.payload_offset+t.declared_bytes||image!=TropLoadAccess::image(trop)||
       !current(heap,SelectedWadStreamAccess::witness(archive))||!current(heap,TropLoadAccess::witness(trop)))
        return fail(e,"Zero END current completed TROP/archive/heap/order unavailable; nonzero payload unsupported");
    // No dynamic allocation follows these checks; publish real loop-local effect.
    auto next=a;ZeroEndReceipt receipt;receipt.known=true;receipt.generation=generation;receipt.sequence=sequence;
    receipt.termination_word=std::uint16_t(a.termination_word+1u);
    receipt.progress_write={0x17B0C,0x7918C,100};receipt.source_local_store=0x17B18;receipt.next_source_address=0x17A1C;
    next.pending=false;next.payload_read=true;next.termination_word=receipt.termination_word;
    next.last_sequence=sequence;next.next_source_address=0x17A1C;
    SelectedWadStreamAccess::state(archive)=next;out=receipt;return true;
}
struct ScenePostloopAccess {
    static const auto& image(const OwnedDpsxPreviousWaypoint& p){return p.image_;}
    static const auto& witness(const OwnedDpsxPreviousWaypoint& p){return p.heap_witness_;}
    static void bind_parent(OwnedScenePostloop& p,const OwnedDpsxLoadPrefix& d){
        const auto& s=d.snapshot();p.parent_generation_=s.generation;p.parent_sequence_=s.last_sequence;
        p.parent_payload_=s.payload_offset;p.parent_base_=s.base;p.parent_header_=s.map.header;
        p.parent_cells_=s.map.cells;p.parent_present_=s.map.present;
    }
    static bool parent_matches(const OwnedScenePostloop& p,const OwnedDpsxLoadPrefix& d){
        const auto& s=d.snapshot();return p.parent_generation_==s.generation&&p.parent_sequence_==s.last_sequence&&
            p.parent_payload_==s.payload_offset&&p.parent_base_==s.base&&p.parent_header_==s.map.header&&
            p.parent_cells_==s.map.cells&&p.parent_present_==s.map.present;
    }
    static bool parent_identity_matches(const OwnedScenePostloop& p,const OwnedDpsxLoadPrefix& d){
        const auto& s=d.snapshot();return p.parent_generation_&&p.parent_generation_==s.generation&&
            p.parent_payload_==s.payload_offset&&p.parent_base_==s.base&&p.parent_header_==s.map.header&&
            p.parent_cells_==s.map.cells&&p.parent_present_==s.map.present;
    }
    static bool ready(const SceneFinishProfile& p){return p.ready_;}
    static const auto& reflection(const SceneFinishProfile& p){return p.reflection_;}
    static const auto& palettes(const SceneFinishProfile& p){return p.reflection_.bitmap;}
    static const auto& special(const SceneFinishProfile& p){return p.reflection_.palette;}
    static const auto& image(const OwnedScenePostloop& p){return p.image_;}
    static const auto& witness(const OwnedScenePostloop& p){return p.heap_witness_;}
    static auto& state(OwnedSceneFinish& p){return p.state_;}
    static auto& witness(OwnedSceneFinish& p){return p.heap_witness_;}
    static auto& image(OwnedSceneFinish& p){return p.image_;}
    static const auto& image(const OwnedDpsxLoadPrefix& p){return p.image_;}
    static const auto& witness(const OwnedDpsxLoadPrefix& p){return p.heap_witness_;}
    static const auto& image(const OwnedTropLoad& p){return p.image_;}
    static const auto& witness(const OwnedTropLoad& p){return p.heap_witness_;}
    static auto& state(OwnedScenePostloop& p){return p.state_;}
    static auto& witness(OwnedScenePostloop& p){return p.heap_witness_;}
    static auto& image(OwnedScenePostloop& p){return p.image_;}
};
bool scene_postloop_belongs_to_scene(const OwnedScenePostloop& cells,const OwnedDpsxLoadPrefix& scene) noexcept{
    return cells.snapshot().known&&scene.snapshot().known&&ScenePostloopAccess::image(cells)&&
        ScenePostloopAccess::image(cells)==ScenePostloopAccess::image(scene)&&ScenePostloopAccess::parent_identity_matches(cells,scene)&&
        shares_front_end_heap_identity(ScenePostloopAccess::witness(cells),ScenePostloopAccess::witness(scene));
}
bool execute_scene_postloop_cells(const TropLoadProfile& profile,const ScenePostloopCall& call,
    const OwnedDpsxLoadPrefix& dpsx,const OwnedDpsxPreviousWaypoint& previous,const OwnedTropLoad& trop,OwnedSelectedWadStream& archive,
    OwnedFrontEndHeap& heap,OwnedScenePostloop& out,std::string& e){
    e.clear();const auto& a=archive.snapshot();const auto& d=dpsx.snapshot();
    const auto& t=trop.snapshot();const auto& image=SelectedWadStreamAccess::image(archive);
    const auto& dh=ScenePostloopAccess::witness(dpsx).snapshot();
    const auto& h=heap.snapshot();
    if(!TropLoadAccess::ready(profile)||!call.generation||out.snapshot().known||!call.sequence||
       !call.max_bytes||!call.max_steps||call.sequence<=a.last_sequence||call.sequence<=h.last_sequence||
       !a.known||a.pending||a.next_source_address!=0x19238||a.termination_word!=1||a.tag_word!=0x454E4420||
       a.cursor!=a.payload_offset||!image||a.payload_offset>image->size()||
       a.payload_bytes>image->size()-a.payload_offset||
       !t.known||!t.handler_returned||t.next_source_address!=0x17A1C||
       t.last_sequence>=a.last_sequence||a.header_offset!=t.payload_offset+t.declared_bytes||
       ScenePostloopAccess::image(trop)!=image||!current(heap,ScenePostloopAccess::witness(trop))||
       !current(heap,SelectedWadStreamAccess::witness(archive))||!d.known||d.next_source_address!=0x17A1C||
       !d.scene_helper_returned||d.map.actor_graph_pending||d.last_sequence>=t.last_sequence||
       ScenePostloopAccess::image(dpsx)!=image||!dh.known||dh.execution_stopped||dh.generation!=h.generation||
       dh.lower!=h.lower||dh.upper!=h.upper||dh.frontier>h.frontier||
       !shares_front_end_heap_identity(heap,ScenePostloopAccess::witness(dpsx))||
       !previous.snapshot().known||previous.snapshot().archive_generation!=a.generation||
       !previous.map_register().known||previous.map_register().sequence>=t.last_sequence||
       (previous.map_register().writer!=0x1775C&&previous.map_register().writer!=0x187FC)||
       ScenePostloopAccess::image(previous)!=image||
       !shares_front_end_heap_identity(heap,ScenePostloopAccess::witness(previous))||
       (d.map.present&&(previous.map_register().writer!=0x187FC||
           previous.map_register().value!=d.base+d.map.header)))
        return fail(e,"Postloop requires actual completed END/TROP/map/current shared heap owners");
    try {
        OwnedScenePostloop next;auto& n=ScenePostloopAccess::state(next);
        n.generation=call.generation;n.sequence=call.sequence;n.archive_generation=a.generation;
        n.close_caller=0x19238;n.native_archive_closed=true;n.next_source_address=0x1933C;
        n.descriptor_count=t.descriptor_count;n.map_header=previous.map_register().value;
        ScenePostloopAccess::bind_parent(next,dpsx);
        auto nh=heap;auto na=archive;
        if(t.descriptor_count){
            if(!d.map.present||d.map.header>d.bytes.size()||d.bytes.size()-d.map.header<16||
               d.known_bytes.size()!=d.bytes.size())return fail(e,"Postloop actual S6 map header unavailable");
            for(unsigned j=0;j<4;++j)if(!d.known_bytes[d.map.header+12+j])
                return fail(e,"Postloop S6+C allocation size unknown");
            n.map_header=d.base+d.map.header;n.declared_bytes=word(d.bytes,d.map.header+12);
            if(n.declared_bytes!=d.map.cells||n.declared_bytes>call.max_bytes||n.declared_bytes>call.max_steps||
               std::uint64_t(t.descriptor_count)*12u>t.bytes.size()||
               t.known_bytes.size()!=t.bytes.size()||t.descriptors<t.base||t.tail<t.base)
                return fail(e,"Postloop map/descriptor extent or native storage budget unavailable");
            const auto descriptors=std::uint64_t(t.descriptors-t.base),tail=std::uint64_t(t.tail-t.base);
            if(descriptors>t.bytes.size()||std::uint64_t(t.descriptor_count)*12u>t.bytes.size()-descriptors||
               tail!=descriptors+std::uint64_t(t.descriptor_count)*12u||tail>t.bytes.size())
                return fail(e,"Postloop current TROP descriptor/tail range unavailable");
            FrontEndHeapCall alloc;alloc.observed=true;alloc.source_address=0x107D4;
            alloc.argument=n.declared_bytes;alloc.generation=h.generation;alloc.sequence=call.sequence;
            FrontEndHeapResult result;
            if(!execute_front_end_heap(TropLoadAccess::heap_profile(profile),alloc,nh,result,e))return false;
            const auto segment=result.value&0xE0000000u;
            if(!result.value||(result.value&3u)||(segment!=0&&segment!=0x80000000u&&segment!=0xA0000000u)||
               std::uint64_t(result.value&0x1FFFFFFFu)+n.declared_bytes>0x200000u)
                return fail(e,"Postloop native backing coordinate refused");
            n.coordinate=result.value;n.map_allocated=true;
            n.bytes.assign(n.declared_bytes,0);n.known_bytes.assign(n.bytes.size(),1);
            n.writes.push_back({0x19268,0x7B5FC,n.coordinate,4});
            std::uint64_t steps=n.declared_bytes;
            for(std::uint32_t i=0;i<n.declared_bytes;++i)n.writes.push_back({0x19284,n.coordinate+i,0,1});
            for(std::uint32_t i=0;i<t.descriptor_count;++i){
                if(++steps>call.max_steps)return fail(e,"Postloop descriptor native work budget refused");
                const auto at=static_cast<std::size_t>(descriptors)+std::size_t(i)*12u;
                for(unsigned j=1;j<=5;++j)if(!t.known_bytes[at+j])return fail(e,"Postloop descriptor source byte unknown");
                const auto count=t.bytes[at+2],value=t.bytes[at+1];
                // A1 starts as LHU but subsequent ADDIU does not truncate at16bits.
                std::uint32_t index=std::uint32_t(t.bytes[at+4])|std::uint32_t(t.bytes[at+5])<<8;
                for(std::uint32_t j=0;j<count;++j,++index){
                    if(++steps>call.max_steps)return fail(e,"Postloop tail native work budget refused");
                    const auto offset=tail+std::uint64_t(index)*2u;
                    if(offset>t.bytes.size()||t.bytes.size()-offset<2||!t.known_bytes[offset]||!t.known_bytes[offset+1])
                        return fail(e,"Postloop TROP tail halfword outside current known bytes");
                    const auto cell=std::uint32_t(t.bytes[offset])|std::uint32_t(t.bytes[offset+1])<<8;
                    if(cell>=n.bytes.size())return fail(e,"Postloop tail cell outside actual S6+C allocation");
                    n.bytes[cell]=value;n.writes.push_back({0x192FC,n.coordinate+cell,value,1});
                }
            }
        }
        n.known=true;auto& ar=SelectedWadStreamAccess::state(na);ar.last_sequence=call.sequence;
        ar.next_source_address=0x1933C;SelectedWadStreamAccess::witness(na)=nh;
        ScenePostloopAccess::witness(next)=nh;ScenePostloopAccess::image(next)=image;
        static_assert(std::is_nothrow_move_assignable_v<OwnedScenePostloop>);
        static_assert(std::is_nothrow_move_assignable_v<OwnedSelectedWadStream>);
        heap=nh;archive=std::move(na);out=std::move(next);return true;
    }catch(const std::bad_alloc&){return fail(e,"Postloop allocation refused before publication");}
}

bool prepare_scene_finish(const std::filesystem::path& gam,SceneFinishProfile& out,std::string& e){
    return prepare_scene_finish(gam,gam.parent_path().parent_path()/"archive"/"REFLECT.DAT",out,e);
}
bool prepare_scene_finish(const std::filesystem::path& gam,const std::filesystem::path& reflectionFile,SceneFinishProfile& out,std::string& e){
    e.clear();try{
        SceneFinishProfile next;if(!prepare_trop_load(gam,next.source_,e))return false;
        std::ifstream file(gam,std::ios::binary);if(!file)return fail(e,"Scene finish original palette source unavailable");
        const std::vector<std::uint8_t> bytes((std::istreambuf_iterator<char>(file)),{});
        std::uint64_t hash=14695981039346656037ULL;for(auto b:bytes)hash=(hash^b)*1099511628211ULL;
        if(bytes.size()!=0x69800||hash!=0x01AC5FBD8197D1C9ULL)return fail(e,"Scene finish Europe source changed");
        if(!load_native_reflection_source(gam,reflectionFile,next.reflection_,e))return false;
        next.ready_=true;out=std::move(next);return true;
    }catch(const std::bad_alloc&){return fail(e,"Scene finish source allocation refused");}
}
bool finish_scene_loader(const SceneFinishProfile& profile,const SceneFinishCall& call,
    const OwnedDpsxLoadPrefix& dpsx,const OwnedScenePostloop& postloop,OwnedSelectedWadStream& archive,
    const OwnedFrontEndHeap& heap,SelectedProgressImage& progress,RendererD3D11& renderer,
    OwnedSceneFinish& out,std::string& e){
    e.clear();const auto& a=archive.snapshot();const auto& p=postloop.snapshot();const auto& d=dpsx.snapshot();
    const auto& image=SelectedWadStreamAccess::image(archive);
    if(!ScenePostloopAccess::ready(profile)||!call.mode_known||!call.arguments_known||!call.generation||
       !call.sequence||out.snapshot().known||call.sequence<=a.last_sequence||call.sequence<=p.sequence||
       call.sequence<=heap.snapshot().last_sequence||call.sequence<=progress.last_sequence||
       !a.known||a.pending||a.next_source_address!=0x1933C||a.termination_word!=1||!p.known||
       !p.native_archive_closed||p.original_cd_close_proven||p.next_source_address!=0x1933C||
       p.archive_generation!=a.generation||!image||image!=ScenePostloopAccess::image(postloop)||
       !current(heap,ScenePostloopAccess::witness(postloop))||!current(heap,SelectedWadStreamAccess::witness(archive))||
       !d.known||d.next_source_address!=0x17A1C||!ScenePostloopAccess::parent_matches(postloop,dpsx)||image!=ScenePostloopAccess::image(dpsx)||
       !shares_front_end_heap_identity(heap,ScenePostloopAccess::witness(dpsx)))
        return fail(e,"Scene finish actual postloop/archive/DPSX/heap/caller inputs unavailable");
    try {
        auto save=progress;auto na=archive;OwnedSceneFinish next;auto& n=ScenePostloopAccess::state(next);
        n.generation=call.generation;n.sequence=call.sequence;n.mode=call.mode;
        n.reflection_source_loaded=ScenePostloopAccess::reflection(profile).known;n.reflection_source_fingerprint=ScenePostloopAccess::reflection(profile).fingerprint;
        n.return_value=p.map_header;
        n.writes={{0x1934C,0x77B08,1,4},{0x19358,0x789B0,0,4},
                  {0x19360,0x789AC,0,4},{0x19368,0x7C84C,0,1}};
        if(call.arguments[2]!=999){
            if(!save.generation||!save.primary_known[1])return fail(e,"Scene finish current selected primary type unknown");
            // This leaf consumes raw known bytes, not the canonical actor view.
            // TPSX labels legitimately invalidate observed; never fabricate a typed capture.
            n.selection_backup_called=true;
            bool skip=false;
            if(save.primary[1]==1){
                if(!save.primary_known[2])return fail(e,"Scene finish selected primary chapter unknown");
                skip=save.primary[2]==0||save.primary[2]==9;
            }
            if(!skip){
                for(unsigned i:{2u,3u,4u})if(!save.primary_known[i])return fail(e,"Scene finish selected primary copy byte unknown");
                const unsigned destination[4]={10,11,12,13},source[4]={1,2,4,3};
                const std::uint32_t pcs[4]={0x25FF0,0x25FF4,0x25FF8,0x25FFC};
                for(unsigned i=0;i<4;++i){save.primary[destination[i]]=save.primary[source[i]];save.primary_known.set(destination[i]);
                    n.writes.push_back({pcs[i],0x82420u+destination[i],save.primary[destination[i]],1});}
                n.selection_backup_written=true;save.observed=false;save.last_sequence=call.sequence;
            }
            const std::uint32_t pcs[4]={0x193C8,0x193D0,0x193D8,0x193E0};
            const std::uint32_t addresses[4]={0x7B604,0x7B5F8,0x7D354,0x7C81C};
            for(unsigned i=0;i<4;++i)n.writes.push_back({pcs[i],addresses[i],call.arguments[i],4});
        }
        const bool skipPalettes=call.mode==11||call.mode==2||call.mode==6||call.mode==13||call.mode==8;
        if(!skipPalettes){
            // Actual immutable resources and completion fences, not a synthetic GPU-return token.
            if(!renderer.upload_font_bitmap(ScenePostloopAccess::palettes(profile),16,64,960,256,n.palettes,e)||
               !renderer.upload_font_palette(ScenePostloopAccess::special(profile),960,320,n.special_palette,e))return false;
            n.native_palette_uploads=true;
        }
        n.known=n.returned=true;n.source_return=0x19410;n.stack_restore=0x98;n.next_source_address=0;
        ScenePostloopAccess::witness(next)=heap;ScenePostloopAccess::image(next)=image;
        auto& ar=SelectedWadStreamAccess::state(na);ar.last_sequence=call.sequence;ar.next_source_address=0;
        static_assert(std::is_nothrow_move_assignable_v<OwnedSceneFinish>);
        static_assert(std::is_nothrow_move_assignable_v<OwnedSelectedWadStream>);
        static_assert(std::is_nothrow_copy_assignable_v<SelectedProgressImage>);
        progress=save;archive=std::move(na);out=std::move(next);return true;
    }catch(const std::bad_alloc&){return fail(e,"Scene finish allocation refused before publication");}
}

}
