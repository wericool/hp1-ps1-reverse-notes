#include "finu_load_prefix.h"
#include "selected_wad_stream_detail.h"
#include "front_end_heap_identity.h"
#include "renderer_d3d11.h"
#include <algorithm>
#include <limits>
#include <new>
#include <type_traits>
#include <utility>
namespace hp1native {
struct FinuLoadPrefixAccess {
    static bool ready(const FinuLoadPrefixProfile& p){return p.ready_;}
    static const auto& heap(const FinuLoadPrefixProfile& p){return p.heap_;}
    static auto& state(OwnedFinuLoadPrefix& p){return p.state_;}
    static const auto& witness(const OwnedFinuLoadPrefix& p){return p.heap_witness_;}
    static auto& witness(OwnedFinuLoadPrefix& p){return p.heap_witness_;}
    static auto& image(OwnedFinuLoadPrefix& p){return p.image_;}
};
namespace {
bool fail(std::string& e,const char* s){e=s;return false;}
bool same(const OwnedFrontEndHeap& a,const OwnedFrontEndHeap& b){const auto& x=a.snapshot();const auto& y=b.snapshot();
    return x.known&&y.known&&!x.execution_stopped&&!y.execution_stopped&&x.generation==y.generation&&
        x.last_sequence==y.last_sequence&&x.lower==y.lower&&x.upper==y.upper&&x.frontier==y.frontier&&shares_front_end_heap_identity(a,b);
}
bool backing(std::uint32_t coordinate,std::uint64_t bytes){const auto segment=coordinate&0xE0000000u;
    return coordinate&&!(coordinate&3u)&&(segment==0||segment==0x80000000u||segment==0xA0000000u)&&
        std::uint64_t(coordinate&0x1FFFFFFFu)+bytes<=0x200000u;
}
}
bool prepare_finu_load_prefix(const std::filesystem::path& gam,FinuLoadPrefixProfile& out,std::string& e){
    FinuLoadPrefixProfile next;if(!prepare_front_end_heap(gam,next.heap_,e))return false;next.ready_=true;out=next;return true;
}
bool execute_finu_load_prefix_from_stream(const FinuLoadPrefixProfile& p,std::uint64_t generation,
    std::uint64_t sequence,std::uint64_t budget,OwnedSelectedWadStream& archive,OwnedFrontEndHeap& heap,
    OwnedFinuLoadPrefix& out,std::string& e){
    e.clear();const auto& ar=archive.snapshot();const auto& bytes=SelectedWadStreamAccess::image(archive);
    if(!FinuLoadPrefixAccess::ready(p)||!ar.known||!ar.pending||ar.payload_read||ar.tag_word!=0x554E4946||
       ar.next_source_address!=0x17B1C||ar.cursor!=ar.payload_offset||!bytes||!generation||generation<=out.snapshot().generation||
       !sequence||sequence<=ar.last_sequence||sequence<=heap.snapshot().last_sequence||sequence<=out.snapshot().last_sequence||
       sequence>std::numeric_limits<std::uint64_t>::max()-2||!budget||ar.payload_bytes>budget||ar.payload_bytes<6||
       ar.payload_offset>bytes->size()||ar.payload_bytes>bytes->size()-ar.payload_offset||
       !same(heap,SelectedWadStreamAccess::witness(archive)))return fail(e,"FINU actual pending read/current heap/order/extent unavailable");
    try {
        auto nh=heap;auto na=archive;OwnedFinuLoadPrefix next;auto& f=FinuLoadPrefixAccess::state(next);
        const auto start=static_cast<std::size_t>(ar.payload_offset);
        f.original_bytes.assign(bytes->begin()+start,bytes->begin()+start+ar.payload_bytes);
        f.payload.bytes=f.original_bytes;f.payload.known.assign(ar.payload_bytes,1);
        f.scratch.bytes.resize(24576);f.scratch.known.assign(24576,0);f.cache.bytes.resize(768);f.cache.known.assign(768,0);
        std::array<FinuRegion*,3> regions{{&f.payload,&f.scratch,&f.cache}};
        for(unsigned i=0;i<regions.size();++i){FrontEndHeapCall call;call.observed=true;call.source_address=0x107D4;
            call.argument=static_cast<std::uint32_t>(regions[i]->bytes.size());call.generation=nh.snapshot().generation;call.sequence=sequence+i;
            FrontEndHeapResult got;if(!execute_front_end_heap(FinuLoadPrefixAccess::heap(p),call,nh,got,e))return false;
            if(!backing(got.value,regions[i]->bytes.size()))return fail(e,"FINU allocation RAM extent: modern atomic refusal");
            regions[i]->coordinate=got.value;
        }
        f.glyph_count=std::uint16_t(f.payload.bytes[4])|(std::uint16_t(f.payload.bytes[5])<<8);
        f.glyph_table=f.payload.coordinate+16u;f.bitmap_base=f.glyph_table+(std::uint32_t(f.glyph_count)<<3);
        f.writes={{0x17B44,0x789E0,f.payload.coordinate,4},{0x17B4C,0x789E4,f.glyph_table,4},
                  {0x17B5C,0x789E8,f.bitmap_base,4},{0x17B6C,0x789EC,f.scratch.coordinate,4},{0x17B7C,0x789F0,f.cache.coordinate,4}};
        f.known=true;f.generation=generation;f.heap_generation=nh.snapshot().generation;f.last_sequence=sequence+2;
        f.payload_offset=ar.payload_offset;f.declared_bytes=ar.payload_bytes;f.next_source_address=0x17B80;
        FinuLoadPrefixAccess::witness(next)=nh;FinuLoadPrefixAccess::image(next)=bytes;
        auto& s=SelectedWadStreamAccess::state(na);s.cursor=ar.payload_offset+ar.payload_bytes;s.payload_read=true;s.last_sequence=f.last_sequence;
        SelectedWadStreamAccess::witness(na)=nh;
        static_assert(std::is_nothrow_move_assignable<OwnedFinuLoadPrefix>::value,"FINU prefix publication must not allocate");
        static_assert(std::is_nothrow_move_assignable<OwnedSelectedWadStream>::value,"FINU archive publication must not allocate");
        heap=nh;archive=std::move(na);out=std::move(next);return true;
    }catch(const std::bad_alloc&){return fail(e,"FINU host allocation refused before publication");}
}
bool initialize_finu_glyph_cache(const FinuLoadPrefixProfile& p,std::uint64_t sequence,
    const OwnedFrontEndHeap& heap,OwnedFinuLoadPrefix& out,std::string& e){
    e.clear();const auto& old=out.snapshot();
    if(!FinuLoadPrefixAccess::ready(p)||!old.known||old.cache_initialized||old.next_source_address!=0x17B80||
       !sequence||sequence<=old.last_sequence||sequence<=heap.snapshot().last_sequence||!same(heap,FinuLoadPrefixAccess::witness(out))||
       old.payload.bytes.size()<16u+std::size_t(old.glyph_count)*8u||old.payload.known.size()!=old.payload.bytes.size()||
       old.cache.bytes.size()!=768||old.cache.known.size()!=768)return fail(e,"FINU actual cache entry/current known glyph extent unavailable");
    try {
        auto next=out;auto& f=FinuLoadPrefixAccess::state(next);
        auto put=[&](FinuRegion& region,std::size_t offset,std::uint32_t value,unsigned width,std::uint32_t pc){
            for(unsigned n=0;n<width;++n){region.bytes[offset+n]=std::uint8_t(value>>(8*n));region.known[offset+n]=1;}
            f.writes.push_back({pc,region.coordinate+static_cast<std::uint32_t>(offset),value,width});
        };
        for(unsigned i=0;i<96;++i)put(f.cache,i*8u+2,0,1,0x558B8);
        for(unsigned row=0;row<12;++row)for(unsigned col=0;col<8;++col){const auto at=(row*8u+col)*8u;
            put(f.cache,at+4,col*24u,2,0x558F0);put(f.cache,at,0,2,0x5590C);put(f.cache,at+2,0,1,0x55910);
            put(f.cache,at+6,std::uint16_t(row*f.payload.bytes[0]),2,0x55920);
        }
        for(unsigned i=0;i<f.glyph_count;++i)put(f.payload,16u+i*8u+2,255,1,0x55964);
        f.cache_initialized=true;f.last_sequence=sequence;f.next_source_address=0x55988;out=std::move(next);return true;
    }catch(const std::bad_alloc&){return fail(e,"FINU glyph cache allocation refused before publication");}
}
bool initialize_finu_glyph_metadata(const FinuLoadPrefixProfile& p,std::uint64_t sequence,
    const OwnedFrontEndHeap& heap,OwnedFinuLoadPrefix& out,std::string& e){
    e.clear();const auto& old=out.snapshot();
    if(!FinuLoadPrefixAccess::ready(p)||!old.known||!old.cache_initialized||!old.cache_palette_returned||
       old.glyph_metadata_initialized||old.next_source_address!=0x17B88||!old.cache_palette.snapshot().resident||
       !sequence||sequence<=old.last_sequence||sequence<=heap.snapshot().last_sequence||
       !same(heap,FinuLoadPrefixAccess::witness(out))||old.payload.bytes.size()<16||
       old.payload.known.size()!=old.payload.bytes.size())return fail(e,"FINU metadata actual palette return/current heap/order unavailable");
    const auto& b=old.payload.bytes;const auto& k=old.payload.known;
    const auto word=[&](std::size_t at){return std::uint32_t(b[at])|std::uint32_t(b[at+1])<<8|
        std::uint32_t(b[at+2])<<16|std::uint32_t(b[at+3])<<24;};
    if(!k[0]||!k[4]||!k[5]||!k[12]||!k[13]||!k[14]||!k[15]||
       (std::uint16_t(b[4])|(std::uint16_t(b[5])<<8))!=old.glyph_count||
       old.glyph_table!=old.payload.coordinate+16u||old.bitmap_base!=old.glyph_table+(std::uint32_t(old.glyph_count)<<3))
        return fail(e,"FINU metadata known original header publications unavailable");
    const auto opaque_offset=16ull+(std::uint64_t(old.glyph_count)<<3)+word(12);
    // These bounds/alignment checks are native atomic refusal policy, not
    // original code checks. Future icon extents are checked by their consumer.
    if(opaque_offset>b.size()||b.size()-opaque_offset<260||
       ((old.payload.coordinate+opaque_offset+256)&3u)||
       !backing(old.payload.coordinate,opaque_offset+260))
        return fail(e,"FINU metadata count load extent/alignment: native atomic refusal");
    const auto count_at=static_cast<std::size_t>(opaque_offset+256);
    for(unsigned i=0;i<4;++i)if(!k[count_at+i])return fail(e,"FINU metadata icon count bytes unknown");
    try {
        auto next=out;auto& f=FinuLoadPrefixAccess::state(next);
        f.opaque_table=f.payload.coordinate+static_cast<std::uint32_t>(opaque_offset);
        f.icon_count_coordinate=f.opaque_table+256u;f.icon_count=word(count_at);
        f.icon_table=f.opaque_table+264u;f.icon_data_cursor=f.icon_table+(f.icon_count<<4);
        f.writes.push_back({0x17BAC,0x789DC,f.icon_count_coordinate,4});
        f.writes.push_back({0x17BB8,0x789D4,f.opaque_table,4});
        f.writes.push_back({0x17BC4,0x789D8,f.icon_table,4});
        for(unsigned i=0;i<f.glyph_count;++i){const auto at=16u+i*8u;
            f.payload.bytes[at+7]=0x41;f.payload.known[at+7]=1;
            f.writes.push_back({0x17BE8,f.glyph_table+i*8u+7u,0x41,1});
            f.payload.bytes[at+6]=b[0];f.payload.known[at+6]=1;
            f.writes.push_back({0x17C04,f.glyph_table+i*8u+6u,b[0],1});
        }
        f.glyph_metadata_initialized=true;f.next_source_address=0x17C28;f.last_sequence=sequence;
        out=std::move(next);return true;
    }catch(const std::bad_alloc&){return fail(e,"FINU metadata allocation refused before publication");}
}
bool plan_finu_mode_tail(const FinuLoadPrefixProfile& p,std::uint32_t mode,const std::optional<std::uint32_t>& policy,
    std::vector<FinuWrite>& writes,std::string& e){
    if(!FinuLoadPrefixAccess::ready(p))return fail(e,"FINU mode tail source unavailable");
    if(mode==2&&!policy)return fail(e,"FINU17E0C requires actual known7944C producer before mode2 test");
    const bool publish=std::uint32_t(mode-3u)<2u||(mode==2&&*policy!=0);
    try{
        std::vector<FinuWrite> next;
        if(publish)next={{0x17E3C,0x78E90,0x1ED800,4},{0x17E44,0x78E94,0x1EB000,4},{0x17E48,0x79190,1,4}};
        writes=std::move(next);e.clear();return true;
    }catch(const std::bad_alloc&){return fail(e,"FINU scalar-tail allocation refused before publication");}
}
static bool complete_finu_resource_impl(const FinuLoadPrefixProfile& p,std::uint64_t sequence,RendererD3D11& renderer,
    const OwnedTpsxLoadPrefix& tpsx,const OwnedFrontEndHeap& heap,OwnedSelectedWadStream& archive,
    OwnedFinuLoadPrefix& out,const std::optional<std::uint32_t>& mode2Policy,std::string& e){
    e.clear();const auto& f=out.snapshot();const auto& t=tpsx.snapshot();const auto& a=archive.snapshot();
    const auto& bytes=SelectedWadStreamAccess::image(archive);
    if(!FinuLoadPrefixAccess::ready(p)||!f.known||!f.icons_uploaded||f.handler_returned||f.next_source_address!=0x17DEC||
       !t.known||t.next_source_address!=0x17A1C||!renderer.tpsx_image_matches(t.gpu_image,t.image)||
       !same(heap,FinuLoadPrefixAccess::witness(out))||!same(heap,SelectedWadStreamAccess::witness(archive))||
       t.heap_generation!=heap.snapshot().generation||!shares_front_end_heap_identity(heap,SelectedWadStreamAccess::witness(tpsx))||
       !a.known||!a.pending||!a.payload_read||a.tag_word!=0x554E4946||a.next_source_address!=0x17B1C||
       !bytes||bytes!=FinuLoadPrefixAccess::image(out)||bytes!=SelectedWadStreamAccess::selected_image(tpsx)||
       a.payload_offset!=f.payload_offset||a.payload_bytes!=f.declared_bytes||a.cursor!=a.payload_offset+a.payload_bytes||
       a.payload_offset>bytes->size()||a.payload_bytes>bytes->size()-a.payload_offset||f.original_bytes.size()!=a.payload_bytes||
       !std::equal(f.original_bytes.begin(),f.original_bytes.end(),bytes->begin()+static_cast<std::size_t>(a.payload_offset))||
       !sequence||sequence<=f.last_sequence||sequence<=a.last_sequence||sequence<=t.last_sequence||sequence<=heap.snapshot().last_sequence)
        return fail(e,"FINU actual completed resources/current stream/TPSX/heap/order unavailable");
    std::vector<FinuWrite> modeWrites;
    if(!plan_finu_mode_tail(p,t.input_mode,mode2Policy,modeWrites,e))return false;
    try {
        auto next=out;auto next_archive=archive;auto& state=FinuLoadPrefixAccess::state(next);
        state.writes.insert(state.writes.end(),modeWrites.begin(),modeWrites.end());
        state.handler_returned=true;state.last_sequence=sequence;state.next_source_address=0x17A1C;
        auto& ar=SelectedWadStreamAccess::state(next_archive);ar.pending=false;ar.last_sequence=sequence;ar.next_source_address=0x17A1C;
        static_assert(std::is_nothrow_move_assignable<OwnedSelectedWadStream>::value,"FINU stream publication must not allocate");
        static_assert(std::is_nothrow_move_assignable<OwnedFinuLoadPrefix>::value,"FINU publication must not allocate");
        out=std::move(next);archive=std::move(next_archive);return true;
    }catch(const std::bad_alloc&){return fail(e,"FINU completion native allocation refused before publication");}
}
bool complete_finu_resource(const FinuLoadPrefixProfile& p,std::uint64_t sequence,RendererD3D11& renderer,
    const OwnedTpsxLoadPrefix& tpsx,const OwnedFrontEndHeap& heap,OwnedSelectedWadStream& archive,
    OwnedFinuLoadPrefix& out,std::string& e){
    return complete_finu_resource_impl(p,sequence,renderer,tpsx,heap,archive,out,{},e);
}
bool complete_finu_resource_mode2(const FinuLoadPrefixProfile& p,std::uint64_t sequence,RendererD3D11& renderer,
    const OwnedTpsxLoadPrefix& tpsx,const OwnedFrontEndHeap& heap,OwnedSelectedWadStream& archive,
    OwnedFinuLoadPrefix& out,const NativeMode2FinuPolicy& policy,std::string& e){
    if(!policy.process_||!policy.entry_||policy.texture_!=&tpsx||policy.heap_!=&heap||policy.stream_!=&archive||policy.font_!=&out||
       tpsx.snapshot().input_mode!=2)return fail(e,"FINU mode2 needs actual private same-process entry/resource policy proof");
    return complete_finu_resource_impl(p,sequence,renderer,tpsx,heap,archive,out,policy.policy_,e);
}
bool upload_finu_icons(const FinuLoadPrefixProfile& p,std::uint64_t sequence,RendererD3D11& renderer,
    const OwnedTpsxLoadPrefix& tpsx,const OwnedFrontEndHeap& heap,OwnedFinuLoadPrefix& out,std::string& e){
    e.clear();const auto& old=out.snapshot();const auto& t=tpsx.snapshot();
    if(!FinuLoadPrefixAccess::ready(p)||!old.known||!old.glyph_metadata_initialized||old.icons_uploaded||
       old.next_source_address!=0x17C28||!sequence||sequence<=old.last_sequence||sequence<=t.last_sequence||
       sequence<=heap.snapshot().last_sequence||!same(heap,FinuLoadPrefixAccess::witness(out))||
       !t.known||t.next_source_address!=0x17A1C||t.heap_generation!=heap.snapshot().generation||
       !shares_front_end_heap_identity(heap,SelectedWadStreamAccess::witness(tpsx))||
       !FinuLoadPrefixAccess::image(out)||FinuLoadPrefixAccess::image(out)!=SelectedWadStreamAccess::selected_image(tpsx)||
       !renderer.tpsx_image_matches(t.gpu_image,t.image))return fail(e,"FINU icon actual metadata/current immutable TPSX/heap/GPU unavailable");
    std::uint32_t x=0,y=0;bool hx=false,hy=false;
    for(const auto& w:t.writes){if(w.address==0x78A88){x=w.value;hx=true;}if(w.address==0x78A8C){y=w.value;hy=true;}}
    if(!hx||!hy)return fail(e,"FINU icon actual TPSX coordinate publications unavailable");
    const auto& b=old.payload.bytes;const auto& k=old.payload.known;
    if(k.size()!=b.size()||old.icon_table<old.payload.coordinate||old.icon_data_cursor<old.payload.coordinate)
        return fail(e,"FINU icon source spans unavailable");
    const auto table=std::uint64_t(old.icon_table-old.payload.coordinate);
    std::uint64_t cursor=old.icon_data_cursor-old.payload.coordinate;
    if(old.icon_count&&(table>b.size()||std::uint64_t(old.icon_count)*16>b.size()-table))
        return fail(e,"FINU icon descriptor extent: native atomic refusal");
    auto known=[&](std::uint64_t offset,std::uint64_t count){return offset<=b.size()&&count<=b.size()-offset&&
        std::all_of(k.begin()+static_cast<std::size_t>(offset),k.begin()+static_cast<std::size_t>(offset+count),[](std::uint8_t v){return v==1;});};
    auto half=[&](std::size_t at){return std::uint16_t(std::uint16_t(b[at])|(std::uint16_t(b[at+1])<<8));};
    try {
        auto next=out;auto& f=FinuLoadPrefixAccess::state(next);f.icons.reserve(old.icon_count);
        auto put=[&](std::size_t at,std::uint16_t value,std::uint32_t pc){
            f.payload.bytes[at]=std::uint8_t(value);f.payload.bytes[at+1]=std::uint8_t(value>>8);
            f.payload.known[at]=f.payload.known[at+1]=1;f.writes.push_back({pc,f.payload.coordinate+static_cast<std::uint32_t>(at),value,2});};
        for(std::uint32_t i=0;i<old.icon_count;++i){const auto at=static_cast<std::size_t>(table+i*16ull);
            if(!known(at+8,4)||!known(cursor,32))return fail(e,"FINU icon known palette/metric span unavailable");
            const auto width=half(at+8),height=half(at+10);
            // Positive, word-aligned packed4bpp native asset domain. Negative
            // original arithmetic is preserved in research, never fake-uploaded.
            if(!width||width>=0x8000u||(width&3u)||!height||height>=0x8000u)
                return fail(e,"FINU icon packed4bpp dimensions: native atomic refusal");
            FinuIconResource icon;icon.index=i;icon.palette_offset=static_cast<std::uint32_t>(cursor);
            icon.palette_x=std::uint16_t(x-16u);icon.palette_y=std::uint16_t(y+248u-i);
            icon.descriptor_x=std::uint16_t(x-16u+((i&1u)?32u:0u));
            // Original odd transfer X differs from its stored descriptor X.
            icon.bitmap_x=std::uint16_t(x-((i&1u)?8u:16u));
            icon.bitmap_y=std::uint16_t(y+66u+(i>>1)*18u+(i+1u==old.icon_count?7u:0u));
            icon.pixel_width=width;icon.height=height;
            for(unsigned n=0;n<16;++n)icon.palette[n]=half(static_cast<std::size_t>(cursor)+n*2u);
            cursor+=32;icon.bitmap_offset=static_cast<std::uint32_t>(cursor);
            const auto byte_count=std::uint64_t(width)*height/2u;
            if(!known(cursor,byte_count))return fail(e,"FINU icon packed bitmap extent/knownness: native atomic refusal");
            icon.words.resize(static_cast<std::size_t>(byte_count/2));
            for(std::size_t n=0;n<icon.words.size();++n)icon.words[n]=half(static_cast<std::size_t>(cursor)+n*2u);
            put(at+4,icon.palette_x,0x17C78);put(at+6,icon.palette_y,0x17C80);
            put(at,icon.descriptor_x,(i&1u)?0x17CD8:0x17CF0);put(at+2,icon.bitmap_y,0x17D50);
            cursor+=byte_count;f.icons.push_back(std::move(icon));
        }
        // Resources are retained only in the unpublished transaction until all
        // native transfers complete. No PS1 SDK/device calls or VRAM are used.
        for(auto& icon:f.icons){
            if(!renderer.upload_font_palette(icon.palette,icon.palette_x,icon.palette_y,icon.gpu_palette,e)||
               !renderer.upload_font_bitmap(icon.words,icon.pixel_width/4u,icon.height,icon.bitmap_x,icon.bitmap_y,icon.gpu_bitmap,e))return false;
        }
        f.icon_data_cursor=f.payload.coordinate+static_cast<std::uint32_t>(cursor);
        f.icons_uploaded=true;f.last_sequence=sequence;f.next_source_address=0x17DEC;
        out=std::move(next);return true;
    }catch(const std::bad_alloc&){return fail(e,"FINU icon native allocation refused before publication");}
}
bool publish_finu_cache_palette(const FinuLoadPrefixProfile& p,std::uint64_t sequence,RendererD3D11& renderer,
    const OwnedTpsxLoadPrefix& tpsx,const OwnedFrontEndHeap& heap,OwnedFinuLoadPrefix& out,std::string& e){
    e.clear();const auto& f=out.snapshot();const auto& t=tpsx.snapshot();const auto& image=FinuLoadPrefixAccess::image(out);
    const auto u32=[](const std::vector<std::uint8_t>& b,std::size_t at){return std::uint32_t(b[at])|std::uint32_t(b[at+1])<<8|std::uint32_t(b[at+2])<<16|std::uint32_t(b[at+3])<<24;};
    if(!FinuLoadPrefixAccess::ready(p)||!f.known||!f.cache_initialized||f.cache_palette_returned||f.next_source_address!=0x55988||
       !sequence||sequence<=f.last_sequence||sequence<=heap.snapshot().last_sequence||sequence<=t.last_sequence||
       !same(heap,FinuLoadPrefixAccess::witness(out))||!t.known||t.next_source_address!=0x17A1C||
       t.heap_generation!=heap.snapshot().generation||!shares_front_end_heap_identity(heap,SelectedWadStreamAccess::witness(tpsx))||
       !image||image!=SelectedWadStreamAccess::selected_image(tpsx)||image->size()<12||u32(*image,4)!=0x54505358||u32(*image,8)!=t.declared_bytes||
       t.declared_bytes>image->size()-12||t.bytes.size()!=t.declared_bytes||!std::equal(t.bytes.begin(),t.bytes.end(),image->begin()+12)||
       !renderer.tpsx_image_matches(t.gpu_image,t.image))return fail(e,"FINU palette same-file/currentTPSX/GPU/heap continuation unavailable");
    std::uint32_t x=0,y=0;bool have_x=false,have_y=false;
    for(const auto& w:t.writes){if(w.address==0x78A88){x=w.value;have_x=true;}if(w.address==0x78A8C){y=w.value;have_y=true;}}
    if(!have_x||!have_y)return fail(e,"FINU palette actual TPSX coordinate publications unavailable");
    const auto target_x=std::uint16_t(std::uint16_t(x)-16u),target_y=std::uint16_t(std::uint16_t(y)+65u);
    // Immutable initial-data table78AB4 in the exact Europe image qualified by
    // prepare_finu_load_prefix's full-file source fingerprint. This is native
    // asset initialization, not evidence for arbitrary original RAM writers.
    std::array<std::uint16_t,16> palette{};palette[15]=0xFFFF;
    try {
        auto next=out;auto& state=FinuLoadPrefixAccess::state(next);OwnedNativeFontPalette resident;
        if(!renderer.upload_font_palette(palette,target_x,target_y,resident,e))return false;
        if(!renderer.font_palette_matches(resident,palette,target_x,target_y))return fail(e,"FINU palette actual native publication mismatch");
        state.cache_palette=std::move(resident);state.cache_palette_returned=true;state.next_source_address=0x17B88;state.last_sequence=sequence;
        // 55898's actual return address from17B80; after native transfer completion.
        out=std::move(next);return true;
    }catch(const std::bad_alloc&){return fail(e,"FINU palette bookkeeping allocation refused before publication");}
}
}
