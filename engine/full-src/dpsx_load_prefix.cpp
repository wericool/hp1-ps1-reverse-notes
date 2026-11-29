#include "dpsx_load_prefix.h"
#include "selected_wad_stream_detail.h"
#include "front_end_heap_identity.h"
#include "native_audio_startup.h"
#include "renderer_d3d11.h"
#include <fstream>
#include "dpsx_actor_relocation.h"
#include <algorithm>
#include <limits>
#include <new>
#include <type_traits>
namespace hp1native {
struct DpsxLoadPrefixAccess {
    static const auto& colour(const DpsxLoadPrefixProfile& p){return p.colour_;}
    static auto& map_register(OwnedDpsxPreviousWaypoint& p){return p.map_register_;}
    static auto& state(OwnedDpsxTailPool& p){return p.state_;}
    static auto& image(OwnedDpsxTailPool& p){return p.image_;}
    static auto& witness(OwnedDpsxTailPool& p){return p.heap_witness_;}
    static auto& state(OwnedDpsxGroupPending& p){return p.state_;}
    static auto& image(OwnedDpsxGroupPending& p){return p.image_;}
    static auto& witness(OwnedDpsxGroupPending& p){return p.heap_witness_;}
    static const auto& image(const OwnedDpsxLoadPrefix& p){return p.image_;}
    static const auto& witness(const OwnedDpsxLoadPrefix& p){return p.heap_witness_;}
    static auto& state(OwnedDpsxResourcePreimage& p){return p.state_;}
    static auto& image(OwnedDpsxResourcePreimage& p){return p.image_;}
    static auto& witness(OwnedDpsxResourcePreimage& p){return p.heap_witness_;}
    static bool ready(const DpsxLoadPrefixProfile& p){return p.ready_;}
    static const auto& profile(const DpsxLoadPrefixProfile& p){return p.heap_;}
    static auto& state(OwnedDpsxLoadPrefix& p){return p.state_;}
    static auto& witness(OwnedDpsxLoadPrefix& p){return p.heap_witness_;}
    static auto& image(OwnedDpsxLoadPrefix& p){return p.image_;}
    static auto& door(OwnedDpsxLoadPrefix& p){return p.doors_.state_;}
    static auto& marker(OwnedDpsxLoadPrefix& p){return p.scene_marker_;}
    static auto& state(OwnedDpsxPreviousWaypoint& p){return p.state_;}
    static auto& witness(OwnedDpsxPreviousWaypoint& p){return p.heap_witness_;}
    static auto& image(OwnedDpsxPreviousWaypoint& p){return p.image_;}
};
namespace {
bool fail(std::string& e,const char* s){e=s;return false;}
bool same(const OwnedFrontEndHeap& a,const OwnedFrontEndHeap& b){const auto& x=a.snapshot();const auto& y=b.snapshot();return
    x.known&&y.known&&!x.execution_stopped&&!y.execution_stopped&&x.generation==y.generation&&x.last_sequence==y.last_sequence&&
    x.lower==y.lower&&x.upper==y.upper&&x.frontier==y.frontier&&shares_front_end_heap_identity(a,b);}
}
bool prepare_dpsx_load_prefix(const std::filesystem::path& gam,DpsxLoadPrefixProfile& out,std::string& e){
    DpsxLoadPrefixProfile next;if(!prepare_front_end_heap(gam,next.heap_,e)||!prepare_native_graphics_colour(gam,next.colour_,e))return false;next.ready_=true;out=next;return true;}
bool begin_dpsx_previous_waypoint_from_fresh_stream(const DpsxLoadPrefixProfile& profile,std::uint64_t sequence,
    OwnedSelectedWadStream& archive,const OwnedFrontEndHeap& heap,OwnedDpsxPreviousWaypoint& out,std::string& e){
    e.clear();const auto& a=archive.snapshot();const auto& image=SelectedWadStreamAccess::image(archive);
    if(!DpsxLoadPrefixAccess::ready(profile)||out.snapshot().known||!a.known||!a.generation||a.pending||a.payload_read||
       a.cursor!=4||a.next_source_address!=0x17A1C||a.header_offset||a.payload_offset||a.termination_word||
       !image||!same(heap,SelectedWadStreamAccess::witness(archive))||!sequence||
       sequence<=a.last_sequence||sequence<=heap.snapshot().last_sequence)
        return fail(e,"DPSX previous waypoint requires genuine fresh archive/current heap/order");
    OwnedDpsxPreviousWaypoint next;
    DpsxLoadPrefixAccess::map_register(next)={true,0,0x1775C,sequence};
    auto& s=DpsxLoadPrefixAccess::state(next);s.known=true;s.archive_generation=a.generation;
    s.value=0;s.source_reset_instruction=0x17764;s.last_sequence=sequence;
    DpsxLoadPrefixAccess::image(next)=image;DpsxLoadPrefixAccess::witness(next)=heap;
    static_assert(std::is_nothrow_move_assignable_v<OwnedDpsxPreviousWaypoint>);
    out=std::move(next);SelectedWadStreamAccess::state(archive).last_sequence=sequence;return true;
}
bool execute_dpsx_model_prefix_from_stream(const DpsxLoadPrefixProfile& profile,const DpsxLoadPrefixCall& c,
    OwnedSelectedWadStream& archive,OwnedFrontEndHeap& heap,OwnedDpsxLoadPrefix& out,std::string& e){
    e.clear();const auto& a=archive.snapshot();const auto& image=SelectedWadStreamAccess::image(archive);
    if(!DpsxLoadPrefixAccess::ready(profile)||!a.known||!a.pending||a.payload_read||a.tag_word!=0x44505358||a.next_source_address!=0x183D8||
       a.cursor!=a.payload_offset||!image||!c.color_observed||c.color_coordinate!=0x77808||!c.generation||c.generation<=out.snapshot().generation||
       !c.sequence||c.sequence<=a.last_sequence||c.sequence<=heap.snapshot().last_sequence||c.sequence<=out.snapshot().last_sequence||
       !c.max_chunk_bytes||a.payload_bytes>c.max_chunk_bytes||a.payload_bytes<2060||a.payload_offset>image->size()||a.payload_bytes>image->size()-a.payload_offset||
       !same(heap,SelectedWadStreamAccess::witness(archive)))return fail(e,"DPSX actual pending stream/current heap/color/order unavailable");
    try {
        auto nh=heap;auto na=archive;OwnedDpsxLoadPrefix next;auto& s=DpsxLoadPrefixAccess::state(next);
        s.original_bytes.assign(image->begin()+static_cast<std::size_t>(a.payload_offset),image->begin()+static_cast<std::size_t>(a.payload_offset+a.payload_bytes));
        s.bytes=s.original_bytes;s.known_bytes.assign(s.bytes.size(),1);
        FrontEndHeapCall alloc;alloc.observed=true;alloc.source_address=0x107D4;alloc.argument=a.payload_bytes;alloc.generation=nh.snapshot().generation;alloc.sequence=c.sequence;
        FrontEndHeapResult got;if(!execute_front_end_heap(DpsxLoadPrefixAccess::profile(profile),alloc,nh,got,e))return false;
        const auto segment=got.value&0xE0000000u;
        if(!got.value||(got.value&3u)||(segment!=0&&segment!=0x80000000u&&segment!=0xA0000000u)||
           std::uint64_t(got.value&0x1FFFFFFFu)+a.payload_bytes>0x200000u)return fail(e,"DPSX backing extent: native atomic refusal");
        s.base=got.value;s.declared_bytes=a.payload_bytes;s.payload_offset=a.payload_offset;s.generation=c.generation;s.heap_generation=nh.snapshot().generation;
        auto word=[&](std::size_t at){const auto& b=s.original_bytes;return std::uint32_t(b[at])|std::uint32_t(b[at+1])<<8|std::uint32_t(b[at+2])<<16|std::uint32_t(b[at+3])<<24;};
        auto half=[&](std::size_t at){return std::uint32_t(s.original_bytes[at])|std::uint32_t(s.original_bytes[at+1])<<8;};
        auto write=[&](std::uint32_t pc,std::uint32_t coordinate,std::uint32_t value,unsigned width){s.writes.push_back({pc,coordinate,value,width});};
        // Source dispatch17A7C's ALWAYS-executed17A80 delay slot setsV0=12.
        write(0x183DC,0x7918C,12,4);write(0x183F4,0x7B528,s.base,4);write(0x18414,0x7918C,24,4);
        NativeGraphicsColourInput colour_input;colour_input.argument=c.color_coordinate;colour_input.argument_known=true;
        colour_input.source=c.color;colour_input.source_known.set();NativeGraphicsColourPlan colour;
        if(!plan_native_graphics_colour(DpsxLoadPrefixAccess::colour(profile),colour_input,colour,e))return false;
        for(const auto& w:colour.writes)write(w.pc,w.address,w.value,w.width);
        s.color_completed=true;s.flags=word(0);s.unique_textures=word(4);s.model_count=word(2056);
        write(0x18428,0x7915C,s.flags,4);write(0x18438,0x79198,s.unique_textures,4);
        if(s.model_count>(s.bytes.size()-2060)/104u)return fail(e,"DPSX actor model count/header extent: native atomic refusal");
        std::uint64_t cursor=2060;
        for(std::uint32_t i=0;i<s.model_count;++i){if(cursor>s.bytes.size()||s.bytes.size()-cursor<104)return fail(e,"DPSX actor model header truncated");
            DpsxModelSpan m;m.header=static_cast<std::uint32_t>(cursor);m.vertex_count=word(m.header+0x48);m.face_count=word(m.header+0x54);
            m.bound_count=half(m.header+0x5C)+half(m.header+0x5E)+half(m.header+0x60);
            const auto vertices=cursor+104u,normals=vertices+std::uint64_t(m.vertex_count)*8u,faces=normals+std::uint64_t(m.vertex_count)*8u;
            const auto bounds=faces+std::uint64_t(m.face_count)*20u,end=bounds+std::uint64_t(m.bound_count)*32u;
            if(end>s.bytes.size())return fail(e,"DPSX actor model data extent: native atomic refusal");
            m.vertices=static_cast<std::uint32_t>(vertices);m.normals=static_cast<std::uint32_t>(normals);m.faces=static_cast<std::uint32_t>(faces);m.bounds=static_cast<std::uint32_t>(bounds);m.end=static_cast<std::uint32_t>(end);
            const std::array<std::array<std::uint32_t,3>,4> stores{{{{0x18460,m.header+0x4C,m.vertices}},{{0x18470,m.header+0x50,m.normals}},{{0x18484,m.header+0x58,m.faces}},{{0x18498,m.header+0x64,m.bounds}}}};
            for(const auto& w:stores){const auto value=s.base+w[2];for(unsigned n=0;n<4;++n)s.bytes[w[1]+n]=std::uint8_t(value>>(8*n));write(w[0],s.base+w[1],value,4);}
            s.models.push_back(m);cursor=end;
        }
        write(0x184C0,0x7918C,36,4);s.cursor=static_cast<std::uint32_t>(cursor);s.next_source_address=0x184C4;s.last_sequence=c.sequence;s.known=true;
        auto& ar=SelectedWadStreamAccess::state(na);ar.cursor=a.payload_offset+a.payload_bytes;ar.payload_read=true;ar.last_sequence=c.sequence;
        SelectedWadStreamAccess::witness(na)=nh;DpsxLoadPrefixAccess::witness(next)=nh;DpsxLoadPrefixAccess::image(next)=image;
        static_assert(std::is_nothrow_move_assignable<OwnedSelectedWadStream>::value,"DPSX stream publication must not allocate");
        static_assert(std::is_nothrow_move_assignable<OwnedDpsxLoadPrefix>::value,"DPSX publication must not allocate");
        heap=nh;archive=std::move(na);out=std::move(next);return true;
    }catch(const std::bad_alloc&){return fail(e,"DPSX native allocation refused before publication");}
}

bool execute_dpsx_animations_from_stream(const DpsxLoadPrefixProfile& profile,const DpsxAnimationCall& c,
    OwnedSelectedWadStream& archive,OwnedFrontEndHeap& heap,OwnedDpsxLoadPrefix& out,std::string& e){
    e.clear();const auto& old=out.snapshot();const auto& a=archive.snapshot();
    if(!DpsxLoadPrefixAccess::ready(profile)||!old.known||old.next_source_address!=0x184C4||
       !a.known||!a.pending||!a.payload_read||a.tag_word!=0x44505358||a.next_source_address!=0x183D8||
       a.payload_offset!=old.payload_offset||a.payload_bytes!=old.declared_bytes||a.cursor!=a.payload_offset+a.payload_bytes||
       DpsxLoadPrefixAccess::image(out)!=SelectedWadStreamAccess::image(archive)||
       !same(heap,DpsxLoadPrefixAccess::witness(out))||!same(heap,SelectedWadStreamAccess::witness(archive))||
       !c.generation||c.generation<=old.generation||!c.sequence||c.sequence<=old.last_sequence||
       c.sequence<=a.last_sequence||c.sequence<=heap.snapshot().last_sequence||!c.max_steps)
        return fail(e,"DPSX animation owner/current heap/frontier/order unavailable");
    try {
        auto next=out;auto na=archive;auto& s=DpsxLoadPrefixAccess::state(next);
        std::uint64_t cursor=s.cursor,steps=0;
        auto room=[&](std::uint64_t at,std::uint64_t n){return at<=s.bytes.size()&&n<=s.bytes.size()-at;};
        auto word=[&](std::uint64_t at){return std::uint32_t(s.bytes[at])|std::uint32_t(s.bytes[at+1])<<8|
            std::uint32_t(s.bytes[at+2])<<16|std::uint32_t(s.bytes[at+3])<<24;};
        auto advance=[&](std::uint64_t n){if(!room(cursor,n))return false;cursor+=n;return true;};
        auto store=[&](std::uint32_t pc,std::uint64_t at,std::uint32_t value){
            if(!room(at,4))return false;
            for(unsigned n=0;n<4;++n)s.bytes[at+n]=std::uint8_t(value>>(8*n));
            s.writes.push_back({pc,s.base+static_cast<std::uint32_t>(at),value,4});return true;};
        auto pointer=[&](std::uint32_t pc,std::uint64_t at){return store(pc,at,s.base+static_cast<std::uint32_t>(cursor));};
        if(!room(cursor,4))return fail(e,"DPSX animation count truncated");
        const auto count=word(cursor);cursor+=4;
        if(count>(s.bytes.size()-cursor)/48u)return fail(e,"DPSX animation header count extent");
        for(std::uint32_t i=0;i<count;++i){
            if(++steps>c.max_steps||!room(cursor,48))return fail(e,"DPSX animation header/budget refusal");
            DpsxAnimationSpan m;m.header=static_cast<std::uint32_t>(cursor);const auto h=cursor;cursor+=48;
            m.trigger_count=word(h);m.total_frames=word(h+8);m.position_gate=word(h+12);
            m.frame_gate=word(h+16);m.vertex_groups=word(h+24);m.stored_frames=word(h+32);
            if(!pointer(0x184E8,h+4)||!advance(std::uint64_t(m.trigger_count)*4))return fail(e,"DPSX animation triggers truncated");
            if(m.position_gate==1){if(!store(0x184FC,h+12,0))return false;}
            else if(!pointer(0x18504,h+12)||!advance(std::uint64_t(m.total_frames)*8))return fail(e,"DPSX position deltas truncated");
            if(m.frame_gate&&(!pointer(0x18524,h+20)||!advance(std::uint64_t(m.total_frames)*4)))return fail(e,"DPSX frame table truncated");
            if(!pointer(0x18538,h+28)||!advance(std::uint64_t(m.total_frames)*4))return fail(e,"DPSX pose table truncated");
            if(m.stored_frames){
                if(!pointer(0x18550,h+36)||!advance(std::uint64_t(m.stored_frames)*4)||
                   !store(0x18558,h+44,0)||!store(0x1855C,h+40,0))return fail(e,"DPSX stored pose table truncated");
            }
            for(std::uint32_t frame=0;frame<m.total_frames;++frame){
                if(++steps>c.max_steps)return fail(e,"DPSX animation frame budget refusal");
                if(m.frame_gate){
                    if(!pointer(0x18594,word(h+20)-s.base+std::uint64_t(frame)*4))return fail(e,"DPSX frame pointer extent");
                    const auto stride=frame==0?std::uint64_t(m.frame_gate)*8:
                        (std::uint64_t(m.frame_gate)+(m.frame_gate&1u))*2;
                    if(!advance(stride))return fail(e,"DPSX frame data truncated");
                }
                const auto at=word(h+28)-s.base+std::uint64_t(frame)*4;
                if(!m.stored_frames){
                    if(!pointer(0x185E8,at)||!advance(std::uint64_t(m.vertex_groups)*24))return fail(e,"DPSX full pose data truncated");
                }else if(!store(0x18614,at,0))return fail(e,"DPSX stored pose zero table extent");
            }
            for(std::uint32_t frame=0;frame<m.stored_frames;++frame){
                if(++steps>c.max_steps)return fail(e,"DPSX stored pose budget refusal");
                if(!pointer(0x18654,word(h+36)-s.base+std::uint64_t(frame)*4)||
                   !advance(std::uint64_t(m.vertex_groups)*16))return fail(e,"DPSX stored pose data truncated");
            }
            m.end=static_cast<std::uint32_t>(cursor);s.animations.push_back(m);
        }
        s.writes.push_back({0x18684,0x7918C,60,4});s.cursor=static_cast<std::uint32_t>(cursor);
        s.next_source_address=0x18688;s.generation=c.generation;s.last_sequence=c.sequence;
        SelectedWadStreamAccess::state(na).last_sequence=c.sequence;
        archive=std::move(na);out=std::move(next);return true;
    }catch(const std::bad_alloc&){return fail(e,"DPSX animation native allocation refused before publication");}
}

bool execute_dpsx_terrain_from_stream(const DpsxLoadPrefixProfile& profile,const DpsxTerrainCall& c,
    OwnedSelectedWadStream& archive,OwnedFrontEndHeap& heap,OwnedDpsxLoadPrefix& out,std::string& e){
    e.clear();const auto& old=out.snapshot();const auto& a=archive.snapshot();
    if(!DpsxLoadPrefixAccess::ready(profile)||!old.known||old.next_source_address!=0x18688||
       !a.known||!a.pending||!a.payload_read||a.tag_word!=0x44505358||a.next_source_address!=0x183D8||
       a.payload_offset!=old.payload_offset||a.payload_bytes!=old.declared_bytes||a.cursor!=a.payload_offset+a.payload_bytes||
       DpsxLoadPrefixAccess::image(out)!=SelectedWadStreamAccess::image(archive)||
       !same(heap,DpsxLoadPrefixAccess::witness(out))||!same(heap,SelectedWadStreamAccess::witness(archive))||
       !c.generation||c.generation<=old.generation||!c.sequence||c.sequence<=old.last_sequence||
       c.sequence<=a.last_sequence||c.sequence<=heap.snapshot().last_sequence||!c.max_steps)
        return fail(e,"DPSX terrain owner/current heap/frontier/order unavailable");
    try {
        auto next=out;auto na=archive;auto& s=DpsxLoadPrefixAccess::state(next);
        std::uint64_t cursor=s.cursor,steps=0;
        auto room=[&](std::uint64_t at,std::uint64_t n){return at<=s.bytes.size()&&n<=s.bytes.size()-at;};
        auto word=[&](std::uint64_t at){return std::uint32_t(s.bytes[at])|std::uint32_t(s.bytes[at+1])<<8|
            std::uint32_t(s.bytes[at+2])<<16|std::uint32_t(s.bytes[at+3])<<24;};
        auto half=[&](std::uint64_t at){return std::uint32_t(s.bytes[at])|std::uint32_t(s.bytes[at+1])<<8;};
        auto advance=[&](std::uint64_t n){if(!room(cursor,n))return false;cursor+=n;return true;};
        auto read=[&](std::uint32_t& value){if(!room(cursor,4))return false;value=word(cursor);cursor+=4;return true;};
        auto global=[&](std::uint32_t pc,std::uint32_t coordinate,std::uint32_t value){s.writes.push_back({pc,coordinate,value,4});};
        auto pointer=[&](std::uint32_t pc,std::uint64_t at){if(!room(at,4))return false;
            const auto value=s.base+static_cast<std::uint32_t>(cursor);
            for(unsigned n=0;n<4;++n)s.bytes[at+n]=std::uint8_t(value>>(8*n));
            s.writes.push_back({pc,s.base+static_cast<std::uint32_t>(at),value,4});return true;};
        if(s.flags&0x40000u){
            std::uint32_t raw=0;if(!read(raw))return fail(e,"DPSX optional block count truncated");s.pad_count=raw&0xFFFFu;
            steps+=s.pad_count;if(steps>c.max_steps||!advance(std::uint64_t(s.pad_count)*3072u))return fail(e,"DPSX optional block extent/budget refusal");
        }
        if(!read(s.script_count))return fail(e,"DPSX script count truncated");
        global(0x186CC,0x7918C,72);
        if(s.script_count>(s.bytes.size()-cursor)/4u)return fail(e,"DPSX opaque script header count extent");
        for(std::uint32_t i=0;i<s.script_count;++i){
            if(++steps>c.max_steps)return fail(e,"DPSX opaque script budget refusal");
            DpsxScriptSpan span;span.header=static_cast<std::uint32_t>(cursor);
            if(!read(span.count))return fail(e,"DPSX opaque script word count truncated");
            span.words=static_cast<std::uint32_t>(cursor);
            if(!advance(std::uint64_t(span.count)*4u))return fail(e,"DPSX opaque script word extent refusal");
            span.end=static_cast<std::uint32_t>(cursor);s.scripts.push_back(span);
        }
        if(!read(s.terrain_count))return fail(e,"DPSX terrain count truncated");
        const auto headers=cursor;s.terrain_base=static_cast<std::uint32_t>(cursor);
        global(0x18708,0x78AE8,s.base+s.terrain_base);
        if(!advance(std::uint64_t(s.terrain_count)*104u))return fail(e,"DPSX terrain contiguous headers extent");
        for(std::uint32_t i=0;i<s.terrain_count;++i){
            if(++steps>c.max_steps)return fail(e,"DPSX terrain budget refusal");
            DpsxModelSpan m;m.header=static_cast<std::uint32_t>(headers+std::uint64_t(i)*104u);
            m.vertex_count=word(m.header+72);m.face_count=word(m.header+84);
            m.bound_count=half(m.header+92)+half(m.header+94)+half(m.header+96);
            m.vertices=static_cast<std::uint32_t>(cursor);
            if(!pointer(0x18740,m.header+76)||!advance(std::uint64_t(m.vertex_count)*8u))return fail(e,"DPSX terrain vertex extent");
            m.faces=static_cast<std::uint32_t>(cursor);
            if(!pointer(0x18758,m.header+88)||!advance(std::uint64_t(m.face_count)*12u))return fail(e,"DPSX terrain face extent");
            m.bounds=static_cast<std::uint32_t>(cursor);
            if(!pointer(0x1876C,m.header+100)||!advance(std::uint64_t(m.bound_count)*32u))return fail(e,"DPSX terrain bounds extent");
            m.end=static_cast<std::uint32_t>(cursor);s.terrain_models.push_back(m);
        }
        global(0x18794,0x7918C,84);
        std::uint32_t pool=8;s.particle_count=200;
        if((s.flags&4u)&&!read(pool))return fail(e,"DPSX local pool word truncated");
        global(0x187AC,0x79158,pool);
        if((s.flags&0x10u)&&!read(s.particle_count))return fail(e,"DPSX particle word truncated");
        global(0x187CC,0x79188,s.particle_count);
        // Original unsigned SLL wraps; units are preserved by the earlier write.
        s.local_pool_bytes=pool<<10;global(0x187DC,0x79158,s.local_pool_bytes);
        s.cursor=static_cast<std::uint32_t>(cursor);s.next_source_address=0x187E0;
        s.generation=c.generation;s.last_sequence=c.sequence;
        SelectedWadStreamAccess::state(na).last_sequence=c.sequence;
        archive=std::move(na);out=std::move(next);return true;
    }catch(const std::bad_alloc&){return fail(e,"DPSX terrain native allocation refused before publication");}
}

bool execute_dpsx_map_from_stream(const DpsxLoadPrefixProfile& profile,const DpsxMapCall& c,
    OwnedSelectedWadStream& archive,OwnedFrontEndHeap& heap,OwnedDpsxLoadPrefix& out,std::string& e){
    e.clear();const auto& old=out.snapshot();const auto& a=archive.snapshot();
    if(!DpsxLoadPrefixAccess::ready(profile)||!old.known||old.next_source_address!=0x187E0||
       !a.known||!a.pending||!a.payload_read||a.tag_word!=0x44505358||a.next_source_address!=0x183D8||
       a.payload_offset!=old.payload_offset||a.payload_bytes!=old.declared_bytes||a.cursor!=a.payload_offset+a.payload_bytes||
       DpsxLoadPrefixAccess::image(out)!=SelectedWadStreamAccess::image(archive)||
       !same(heap,DpsxLoadPrefixAccess::witness(out))||!same(heap,SelectedWadStreamAccess::witness(archive))||
       !c.generation||c.generation<=old.generation||!c.sequence||c.sequence<=old.last_sequence||
       c.sequence<=a.last_sequence||c.sequence<=heap.snapshot().last_sequence||!c.max_steps||!c.max_aux_bytes)
        return fail(e,"DPSX map owner/current heap/frontier/order unavailable");
    try {
        auto next=out;auto na=archive;auto nh=heap;auto& s=DpsxLoadPrefixAccess::state(next);auto& m=s.map;
        std::uint64_t cursor=s.cursor,steps=0;
        auto room=[&](std::uint64_t at,std::uint64_t n){return at<=s.bytes.size()&&n<=s.bytes.size()-at;};
        auto word=[&](std::uint64_t at){return std::uint32_t(s.bytes[at])|std::uint32_t(s.bytes[at+1])<<8|
            std::uint32_t(s.bytes[at+2])<<16|std::uint32_t(s.bytes[at+3])<<24;};
        auto advance=[&](std::uint64_t n){if(!room(cursor,n))return false;cursor+=n;return true;};
        auto read=[&](std::uint32_t& value){if(!room(cursor,4))return false;value=word(cursor);cursor+=4;return true;};
        auto record=[&](std::uint32_t pc,std::uint32_t coordinate,std::uint32_t value,unsigned width=4){s.writes.push_back({pc,coordinate,value,width});};
        auto store=[&](std::uint32_t pc,std::uint64_t at,std::uint32_t value){if(!room(at,4))return false;
            for(unsigned n=0;n<4;++n)s.bytes[at+n]=std::uint8_t(value>>(8*n));
            record(pc,s.base+static_cast<std::uint32_t>(at),value);return true;};
        if(!read(m.admission_pieces))return fail(e,"DPSX map admission count truncated");
        if(!m.admission_pieces){s.next_source_address=0x18E64;}
        else {
            m.present=true;if(!read(m.parameter_count))return fail(e,"DPSX map parameter count truncated");
            m.parameters=static_cast<std::uint32_t>(cursor);
            if(!advance(std::uint64_t(m.parameter_count)*4)||!room(cursor,152))return fail(e,"DPSX map parameter/header extent");
            m.header=static_cast<std::uint32_t>(cursor);const auto h=m.header;
            m.cells=word(h+12);m.pieces=word(h);cursor+=152;m.grid=static_cast<std::uint32_t>(cursor);
            if(!store(0x18808,h+40,s.base+m.parameters)||!store(0x1880C,h+64,s.base+m.grid)||
               !advance(std::uint64_t(m.cells)*4))return fail(e,"DPSX map grid extent");
            const auto auxSize=std::uint64_t(m.cells)*2;
            if(auxSize>c.max_aux_bytes||auxSize>0x200000u||auxSize>c.max_steps)return fail(e,"DPSX map auxiliary budget/extent refusal");
            FrontEndHeapCall alloc;alloc.observed=true;alloc.source_address=0x107D4;alloc.argument=m.cells<<1;
            alloc.generation=nh.snapshot().generation;alloc.sequence=c.sequence;FrontEndHeapResult got;
            if(!execute_front_end_heap(DpsxLoadPrefixAccess::profile(profile),alloc,nh,got,e))return false;
            const auto segment=got.value&0xE0000000u;
            if(!got.value||(got.value&3u)||(segment!=0&&segment!=0x80000000u&&segment!=0xA0000000u)||
               std::uint64_t(got.value&0x1FFFFFFFu)+auxSize>0x200000u)return fail(e,"DPSX map native auxiliary backing extent refusal");
            m.aux_coordinate=got.value;m.aux_bytes.assign(static_cast<std::size_t>(auxSize),0);m.aux_known.assign(m.aux_bytes.size(),1);
            record(0x18828,0x7D360,m.aux_coordinate);
            for(std::uint32_t i=0;i<m.cells;++i){if(++steps>c.max_steps)return fail(e,"DPSX map auxiliary loop budget");record(0x18838,m.aux_coordinate+i*2u,0,2);}
            record(0x18860,0x77A6C,0,2);
            m.links=static_cast<std::uint32_t>(cursor);
            if(!store(0x18864,h+68,s.base+m.links)||!advance(std::uint64_t(m.pieces)*8))return fail(e,"DPSX piece link extent");
            for(std::uint32_t i=0;i<m.cells;++i){if(++steps>c.max_steps)return fail(e,"DPSX map grid loop budget");
                const auto at=std::uint64_t(m.grid)+std::uint64_t(i)*4;const auto value=word(at);
                if(!store(value==0xFFFFFFFFu?0x18898:0x188A8,at,value==0xFFFFFFFFu?0:s.base+m.links+value))return false;
            }
            for(std::uint32_t i=0;i<m.pieces;++i){if(++steps>c.max_steps)return fail(e,"DPSX piece link loop budget");
                const auto at=std::uint64_t(m.links)+std::uint64_t(i)*8+4;const auto value=word(at);
                if(!store(value==0xFFFFFFFFu?0x188F4:0x188F8,at,value==0xFFFFFFFFu?0:s.base+m.links+value))return false;
            }
            if(s.flags&0x1000u){
                record(0x18924,0x79194,s.base+static_cast<std::uint32_t>(cursor));
                if(!advance(256)||!read(m.zone_count))return fail(e,"DPSX zone header/count truncated");
                m.zones=static_cast<std::uint32_t>(cursor);
                if(!store(0x18934,h+72,s.base+m.zones)||!advance(std::uint64_t(m.zone_count)*4))return fail(e,"DPSX zone table extent");
            }else{
                m.zones=static_cast<std::uint32_t>(cursor);
                if(!store(0x18944,h+72,s.base+m.zones)||!advance(std::uint64_t(m.pieces)*8))return fail(e,"DPSX alternate zone extent");
            }
            if(!room(cursor,4))return fail(e,"DPSX optional lighting tag truncated");
            if(word(cursor)==0x00777666u){
                cursor+=4;m.lighting=static_cast<std::uint32_t>(cursor);
                record(0x18978,0x79174,s.base+m.lighting);
                // Signed MULT's low32 equals modular unsigned multiplication.
                const std::uint32_t product=word(h+16)*word(h+20);
                m.lighting_bytes=(product>>1)<<2;
                if(!advance(m.lighting_bytes))return fail(e,"DPSX optional lighting extent");
            }else record(0x18990,0x79174,0);
            s.next_source_address=0x18994;
        }
        s.cursor=static_cast<std::uint32_t>(cursor);s.generation=c.generation;s.last_sequence=c.sequence;
        SelectedWadStreamAccess::state(na).last_sequence=c.sequence;SelectedWadStreamAccess::witness(na)=nh;
        DpsxLoadPrefixAccess::witness(next)=nh;heap=nh;archive=std::move(na);out=std::move(next);return true;
    }catch(const std::bad_alloc&){return fail(e,"DPSX map native allocation refused before publication");}
}

bool execute_dpsx_doors_from_stream(const DpsxLoadPrefixProfile& profile,const DpsxDoorCall& c,
    OwnedSelectedWadStream& archive,OwnedFrontEndHeap& heap,OwnedDpsxLoadPrefix& out,std::string& e){
    e.clear();const auto& old=out.snapshot();const auto& a=archive.snapshot();
    if(!DpsxLoadPrefixAccess::ready(profile)||!old.known||old.next_source_address!=0x18994||!old.map.present||
       !a.known||!a.pending||!a.payload_read||a.tag_word!=0x44505358||a.next_source_address!=0x183D8||
       a.payload_offset!=old.payload_offset||a.payload_bytes!=old.declared_bytes||a.cursor!=a.payload_offset+a.payload_bytes||
       DpsxLoadPrefixAccess::image(out)!=SelectedWadStreamAccess::image(archive)||
       !same(heap,DpsxLoadPrefixAccess::witness(out))||!same(heap,SelectedWadStreamAccess::witness(archive))||
       !c.generation||c.generation<=old.generation||!c.sequence||c.sequence<=old.last_sequence||
       c.sequence<=a.last_sequence||c.sequence<=heap.snapshot().last_sequence||!c.max_steps)
        return fail(e,"DPSX door owner/current heap/frontier/order unavailable");
    try {
        auto next=out;auto na=archive;auto& s=DpsxLoadPrefixAccess::state(next);auto& m=s.map;
        std::uint64_t cursor=s.cursor;
        auto room=[&](std::uint64_t at,std::uint64_t n){return at<=s.bytes.size()&&n<=s.bytes.size()-at;};
        auto word=[&](std::uint64_t at){return std::uint32_t(s.bytes[at])|std::uint32_t(s.bytes[at+1])<<8|
            std::uint32_t(s.bytes[at+2])<<16|std::uint32_t(s.bytes[at+3])<<24;};
        auto half=[&](std::uint64_t at){return std::uint32_t(s.bytes[at])|std::uint32_t(s.bytes[at+1])<<8;};
        auto advance=[&](std::uint64_t n){if(!room(cursor,n))return false;cursor+=n;return true;};
        auto store=[&](std::uint32_t pc,std::uint64_t at,std::uint32_t value){if(!room(at,4))return false;
            for(unsigned n=0;n<4;++n)s.bytes[at+n]=std::uint8_t(value>>(8*n));
            s.writes.push_back({pc,s.base+static_cast<std::uint32_t>(at),value,4});return true;};
        const auto h=m.header;if(!room(h,152))return fail(e,"DPSX door map header extent");
        const auto pieces=word(h);m.door_count=half(h+24);m.positions=static_cast<std::uint32_t>(cursor);
        if(!store(0x189A0,h+60,s.base+m.positions)||!advance(std::uint64_t(pieces)*24))return fail(e,"DPSX piece position extent");
        m.model_indices=static_cast<std::uint32_t>(cursor);
        if(!store(0x189B8,h+76,s.base+m.model_indices)||!advance(std::uint64_t(pieces)*4))return fail(e,"DPSX piece model index extent");
        m.doors=static_cast<std::uint32_t>(cursor);
        if(!store(0x189D4,h+28,s.base+m.doors)||!advance(std::uint64_t(m.door_count)*84)||m.door_count>c.max_steps)
            return fail(e,"DPSX raw door extent/budget refusal");
        SceneDoorLoadSnapshot door;door.known=true;door.generation=c.generation;door.last_sequence=c.sequence;
        door.table_coordinate=s.base+m.doors;door.next_data_coordinate=s.base+static_cast<std::uint32_t>(cursor);
        door.records_visited=m.door_count;door.next_source_address=0x18A48;
        std::uint64_t identity=14695981039346656037ULL;for(auto byte:s.original_bytes)identity=(identity^byte)*1099511628211ULL;
        door.map_identity=identity;
        for(std::uint32_t i=0;i<m.door_count;++i){const auto at=std::uint64_t(m.doors)+std::uint64_t(i)*84;
            if(half(at+30)&8u){door.marker_known=true;door.marker=s.base+static_cast<std::uint32_t>(at);
                s.writes.push_back({0x18A10,0x78AD4,door.marker,4});}
            const auto reference=word(at+36);
            if(reference){if(!store(0x18A30,at+36,reference+s.base))return false;++door.references_relocated;}
        }
        // No matching record means incoming78AD4 is unproven; keep it unknown.
        // The child is built from actual loop bytes and current parent ownership,
        // so later recovered scene-helper leaves can consume a real source receipt.
        door.records.assign(s.bytes.begin()+m.doors,s.bytes.begin()+static_cast<std::size_t>(cursor));
        DpsxLoadPrefixAccess::door(next)=std::move(door);
        s.cursor=static_cast<std::uint32_t>(cursor);s.next_source_address=0x18A48;s.generation=c.generation;s.last_sequence=c.sequence;
        SelectedWadStreamAccess::state(na).last_sequence=c.sequence;archive=std::move(na);out=std::move(next);return true;
    }catch(const std::bad_alloc&){return fail(e,"DPSX door native allocation refused before publication");}
}
bool execute_dpsx_scene_marker_from_stream(const DpsxLoadPrefixProfile& profile,
    const SceneMarkerHelperProfile& marker_profile,const SceneAudioControlProfile& audio_profile,
    const DpsxSceneMarkerCall& c,NativeAudioStartupContext& audio,
    OwnedSelectedWadStream& archive,OwnedFrontEndHeap& heap,OwnedDpsxLoadPrefix& out,std::string& e){
    e.clear();const auto& old=out.snapshot();const auto& a=archive.snapshot();const auto& door=out.doors().snapshot();
    std::uint32_t expected=0;
    switch(c.phase){case DpsxSceneMarkerPhase::Begin:expected=0x18A48;break;
        case DpsxSceneMarkerPhase::Color:expected=0x42C68;break;case DpsxSceneMarkerPhase::Audio:expected=0x4C850;break;
        case DpsxSceneMarkerPhase::ResourceBranch:expected=0x42C94;break;case DpsxSceneMarkerPhase::Resource46810:expected=0x46810;break;
        default:return fail(e,"DPSX scene phase unavailable");}
    if(!DpsxLoadPrefixAccess::ready(profile)||!old.known||old.next_source_address!=expected||!old.map.present||old.scene_helper_returned||
       !a.known||!a.pending||!a.payload_read||a.tag_word!=0x44505358||a.next_source_address!=0x183D8||
       a.payload_offset!=old.payload_offset||a.payload_bytes!=old.declared_bytes||a.cursor!=a.payload_offset+a.payload_bytes||
       DpsxLoadPrefixAccess::image(out)!=SelectedWadStreamAccess::image(archive)||
       !same(heap,DpsxLoadPrefixAccess::witness(out))||!same(heap,SelectedWadStreamAccess::witness(archive))||
       !c.generation||c.generation!=old.generation||!c.sequence||c.sequence<=old.last_sequence||c.sequence<=a.last_sequence||
       c.sequence<=heap.snapshot().last_sequence||!door.known||!door.marker_known||door.generation!=old.generation||
       door.table_coordinate!=old.base+old.map.doors||door.next_data_coordinate!=old.base+old.cursor||
       door.next_source_address!=0x18A48||door.records.size()!=std::uint64_t(old.map.door_count)*84||
       old.map.doors>old.bytes.size()||door.records.size()>old.bytes.size()-old.map.doors||
       !std::equal(door.records.begin(),door.records.end(),old.bytes.begin()+old.map.doors)||
       !audio.matches_loaded_scene_stream(archive,heap))
        return fail(e,"DPSX scene current parent/archive/heap/table/order unavailable");
    if(c.phase==DpsxSceneMarkerPhase::Audio){
        const auto at=std::uint64_t(audio.snapshot().tail.engine.coordinate&0x1FFFFFFFu)+0x7C;
        const auto overlaps=[&](std::uint32_t base,std::size_t length){const auto b=std::uint64_t(base&0x1FFFFFFFu);return at<b+length&&b<at+8;};
        if(overlaps(old.base,old.bytes.size())||overlaps(old.map.aux_coordinate,old.map.aux_bytes.size()))
            return fail(e,"DPSX scene audio descriptor effects alias current payload/auxiliary backing");
    }
    try {
        auto next=out;auto na=archive;auto& s=DpsxLoadPrefixAccess::state(next);auto& marker=DpsxLoadPrefixAccess::marker(next);
        SceneMarkerHelperCall call;call.observed=true;call.generation=c.generation;call.sequence=c.sequence;
        if(c.phase==DpsxSceneMarkerPhase::Begin){
            call.source_address=0x18A48;
            if(!execute_scene_marker_helper(marker_profile,call,next.doors(),marker,e))return false;
            const auto& m=marker.snapshot();
            const auto at=std::size_t(m.marker-door.table_coordinate);const auto radius=std::uint32_t(door.records[at+80])|
                std::uint32_t(door.records[at+81])<<8|std::uint32_t(door.records[at+82])<<16|std::uint32_t(door.records[at+83])<<24;
            const std::array<std::uint32_t,8> pcs{{0x42BAC,0x42BBC,0x42BC4,(radius-0x1000u)>0x13000u?0x42BD4u:0x42BECu,
                0x42C34,0x42C4C,0x42C54,0x42C5C}};
            for(std::size_t i=0;i<pcs.size();++i)s.writes.push_back({pcs[i],m.shared_words[i][0],m.shared_words[i][1],4});
        }else if(c.phase==DpsxSceneMarkerPhase::Color){
            call.source_address=0x111CC;if(!continue_scene_marker_color(marker_profile,call,marker,e))return false;
            const auto& m=marker.snapshot();s.writes.push_back({0x111DC,m.color_bytes[0][0],m.color_bytes[0][1],1});
            s.writes.push_back({0x111E0,m.color_bytes[1][0],m.color_bytes[1][1],1});s.writes.push_back({0x11178,0x78D10,m.color_pointer,4});
            const std::array<std::uint32_t,6> pcs{{0x11184,0x11190,0x1119C,0x111A8,0x111B4,0x111C0}};
            for(std::size_t i=0;i<pcs.size();++i)s.writes.push_back({pcs[i],m.color_bytes[i+2][0],m.color_bytes[i+2][1],1});
        }else if(c.phase==DpsxSceneMarkerPhase::Audio){
            if(s.writes.size()>s.writes.max_size()-2)return fail(e,"DPSX scene audio receipt capacity exhausted");
            s.writes.reserve(s.writes.size()+2); //Before actual audio owner commit.
            call.source_address=0x4C850;
            if(!continue_scene_marker_audio(marker_profile,call,audio_profile,audio,next.doors(),marker,e))return false;
            //Exact owner helper has zero/either two stores. Reserved capacity and
            //POD writes make all operations after owner success nonallocating.
            for(const auto& w:audio.snapshot().last_scene_audio_control.writes)
                s.writes.push_back({w.pc,w.coordinate,w.value,w.width});
        }else if(c.phase==DpsxSceneMarkerPhase::ResourceBranch){
            call.source_address=0x42C94;
            if(!continue_scene_marker_resource_branch(marker_profile,call,next.doors(),marker,e))return false;
        }else{
            // r607 item 116: 46810(a0 = marker). Its word stores 46870..468A8 are recorded exactly (0x7D340 / 0x7D348 / 0x7C7A8 / 0x7D344 /
            // 0x7D34C / 0x7C7AC := 0x7D000, 0x7D404 / 0x7C6F0 := 0; ASL selectors 115..118 read / write 7D340 / 7D348 / 7C7A8 / 7D404).
            // NATIVE POLICY (presentation only, documented in HANDOFF 116): its two 140*52-byte GPU packet buffers (7C7CC / 7C7D0,
            // POLY_FT4 / FT3 per resource-model face), the one-time 8x8 VRAM copy of a 1-pixel texel to (1016, 504) and the matching
            // TPSX descriptor rewrite are not composed here; the Windows renderer draws from its own texture/mesh assets.
            call.source_address=0x46810;
            static constexpr std::array<std::array<std::uint32_t,3>,8> stores{{{{0x46870,0x7D340,0x7D000}},{{0x46878,0x7D348,0x7D000}},
                {{0x46880,0x7C7A8,0x7D000}},{{0x46888,0x7D404,0}},{{0x46890,0x7C6F0,0}},{{0x46898,0x7D344,0x7D000}},{{0x468A0,0x7D34C,0x7D000}},
                {{0x468A8,0x7C7AC,0x7D000}}}};
            if(!complete_scene_marker_resource_return(marker_profile,call,marker,e))return false;
            for(const auto& st:stores)s.writes.push_back({st[0],st[1],st[2],4});
        }
        s.next_source_address=marker.snapshot().next_source_address;s.scene_helper_returned=marker.snapshot().returned;
        s.last_sequence=c.sequence;SelectedWadStreamAccess::state(na).last_sequence=c.sequence;
        static_assert(std::is_nothrow_move_assignable_v<OwnedSelectedWadStream>);
        static_assert(std::is_nothrow_move_assignable_v<OwnedDpsxLoadPrefix>);
        static_assert(std::is_nothrow_copy_constructible_v<DpsxWrite>);
        archive=std::move(na);out=std::move(next);return true;
    }catch(const std::bad_alloc&){return fail(e,"DPSX scene allocation refused before publication");}
}

bool execute_dpsx_waypoint_tables_from_stream(const DpsxLoadPrefixProfile& profile,const DpsxWaypointTablesCall& c,
    OwnedSelectedWadStream& archive,OwnedFrontEndHeap& heap,OwnedDpsxLoadPrefix& out,std::string& e){
    e.clear();const auto& old=out.snapshot();const auto& a=archive.snapshot();const auto& scene=out.scene_marker().snapshot();
    if(!DpsxLoadPrefixAccess::ready(profile)||!old.known||old.next_source_address!=0x18A50||!old.map.present||
       old.map.waypoint_tables_known||!old.scene_helper_returned||!scene.returned||scene.pending||
       // r607 item 116: a nonzero marker resource is admitted only after the recorded 46810 return (its last store 468A8).
       (scene.resource_coordinate&&(old.writes.empty()||old.writes.back().pc!=0x468A8))||
       scene.next_source_address!=0x18A50||scene.source_return_instruction!=0x42CC0||
       !a.known||!a.pending||!a.payload_read||a.tag_word!=0x44505358||a.next_source_address!=0x183D8||
       a.payload_offset!=old.payload_offset||a.payload_bytes!=old.declared_bytes||a.cursor!=a.payload_offset+a.payload_bytes||
       DpsxLoadPrefixAccess::image(out)!=SelectedWadStreamAccess::image(archive)||
       !same(heap,DpsxLoadPrefixAccess::witness(out))||!same(heap,SelectedWadStreamAccess::witness(archive))||
       !c.generation||c.generation<=old.generation||!c.sequence||c.sequence<=old.last_sequence||
       c.sequence<=a.last_sequence||c.sequence<=heap.snapshot().last_sequence||!c.max_steps)
        return fail(e,"DPSX waypoint tables genuine scene return/current archive/heap/order unavailable");
    try {
        auto next=out;auto na=archive;auto& s=DpsxLoadPrefixAccess::state(next);auto& m=s.map;
        std::uint64_t cursor=s.cursor,steps=0;
        auto room=[&](std::uint64_t at,std::uint64_t n){return at<=s.bytes.size()&&n<=s.bytes.size()-at;};
        auto word=[&](std::uint64_t at){return std::uint32_t(s.bytes[at])|std::uint32_t(s.bytes[at+1])<<8|
            std::uint32_t(s.bytes[at+2])<<16|std::uint32_t(s.bytes[at+3])<<24;};
        auto half=[&](std::uint64_t at){return std::uint32_t(s.bytes[at])|std::uint32_t(s.bytes[at+1])<<8;};
        auto advance=[&](std::uint64_t n){if(!room(cursor,n))return false;cursor+=n;return true;};
        auto record=[&](std::uint32_t pc,std::uint32_t coordinate,std::uint32_t value){s.writes.push_back({pc,coordinate,value,4});};
        auto store=[&](std::uint32_t pc,std::uint64_t at,std::uint32_t value){if(!room(at,4))return false;
            for(unsigned n=0;n<4;++n){s.bytes[at+n]=std::uint8_t(value>>(8*n));}
            record(pc,s.base+static_cast<std::uint32_t>(at),value);return true;};
        const auto h=m.header;if(!room(h,152))return fail(e,"DPSX waypoint table map header extent");
        m.waypoint_count=word(h+32);m.waypoints=static_cast<std::uint32_t>(cursor);
        if(!store(0x18A54,h+36,s.base+m.waypoints)||!advance(std::uint64_t(m.waypoint_count)*36))
            return fail(e,"DPSX waypoint36 extent refusal");
        m.actor_count=half(h+4);m.actor_records=static_cast<std::uint32_t>(cursor);
        if(!store(0x18A6C,h+48,s.base+m.actor_records)||!advance(std::uint64_t(m.actor_count)*64))
            return fail(e,"DPSX actor64 extent refusal");
        if(!(s.flags&0x800000u)){
            m.extra_piece_records=static_cast<std::uint32_t>(cursor);const auto size=std::uint64_t(word(h))*64;
            if(size>0xFFFFFFFFu||!advance(size))return fail(e,"DPSX optional piece64 extent refusal");
            m.extra_piece_bytes=static_cast<std::uint32_t>(size);
        }
        m.waypoint_tables_known=true;
        if(s.flags&0x200000u){m.actor_graph_pending=true;s.next_source_address=0x18AB0;}
        else {
            record(0x18C6C,0x7D2EC,0);record(0x18C74,0x7BA34,0);
            if(s.flags&0x10000u){
                m.other_records_present=true;m.other_record_count=half(h+26);m.other_records=static_cast<std::uint32_t>(cursor);
                if(!store(0x18C94,h+80,s.base+m.other_records)||!advance(std::uint64_t(m.other_record_count)*24))
                    return fail(e,"DPSX other record24 extent refusal");
                const auto index_base=word(h+76);
                if(index_base!=s.base+m.model_indices)return fail(e,"DPSX other current model-index pointer unavailable");
                for(std::uint32_t j=0;j<m.other_record_count;++j){
                    if(++steps>c.max_steps)return fail(e,"DPSX other record relocation budget refusal");
                    const auto at=std::uint64_t(m.other_records)+std::uint64_t(j)*24+20;
                    if(!store(0x18CC0,at,word(at)+index_base))return false;
                }
                //Actual18CD8 JAL175E4, delayA0=map. Leaf reloads map+50 and
                //packed record+0C, writes its lowhalf to piece24[index].word20.
                //No external call, allocator or GPU acknowledgement is needed.
                const auto positions=word(h+60);const auto count=word(h);
                if(positions!=s.base+m.positions||!room(m.positions,std::uint64_t(count)*24))
                    return fail(e,"DPSX piece-cache current position pointer/extent unavailable");
                for(std::uint32_t j=0;j<m.other_record_count;++j){
                    if(++steps>c.max_steps)return fail(e,"DPSX piece-cache leaf budget refusal");
                    const auto packed=word(std::uint64_t(m.other_records)+std::uint64_t(j)*24+12);
                    const auto index=packed>>16;
                    if(index>=count)return fail(e,"DPSX piece-cache index outside owned position table: modern refusal");
                    if(!store(0x1762C,std::uint64_t(m.positions)+std::uint64_t(index)*24+20,packed&0xFFFFu))return false;
                }
                m.piece_cache_returned=true;m.piece_cache_argument=s.base+h;
                m.piece_cache_return_value=0;m.piece_cache_return_instruction=0x17644;
            }
            s.next_source_address=0x18CE0;
        }
        s.cursor=static_cast<std::uint32_t>(cursor);s.generation=c.generation;s.last_sequence=c.sequence;
        SelectedWadStreamAccess::state(na).last_sequence=c.sequence;
        static_assert(std::is_nothrow_move_assignable_v<OwnedSelectedWadStream>);
        static_assert(std::is_nothrow_move_assignable_v<OwnedDpsxLoadPrefix>);
        archive=std::move(na);out=std::move(next);return true;
    }catch(const std::bad_alloc&){return fail(e,"DPSX waypoint tables allocation refused before publication");}
}

bool execute_dpsx_actor_links_from_stream(const DpsxLoadPrefixProfile& profile,const DpsxActorLinksCall& c,
    OwnedSelectedWadStream& archive,const OwnedFrontEndHeap& heap,OwnedDpsxPreviousWaypoint& previous,
    OwnedDpsxLoadPrefix& out,std::string& e){
    e.clear();const auto& old=out.snapshot();const auto& a=archive.snapshot();const auto& local=previous.snapshot();
    if(!DpsxLoadPrefixAccess::ready(profile)||!old.known||!old.map.present||!old.map.waypoint_tables_known||
       old.map.actor_graph_pending||old.next_source_address!=0x18CE0||!old.scene_helper_returned||
       !a.known||!a.pending||!a.payload_read||a.tag_word!=0x44505358||a.next_source_address!=0x183D8||
       a.payload_offset!=old.payload_offset||a.payload_bytes!=old.declared_bytes||a.cursor!=a.payload_offset+a.payload_bytes||
       DpsxLoadPrefixAccess::image(out)!=SelectedWadStreamAccess::image(archive)||
       !same(heap,DpsxLoadPrefixAccess::witness(out))||!same(heap,SelectedWadStreamAccess::witness(archive))||
       !local.known||local.source_reset_instruction!=0x17764||local.archive_generation!=a.generation||
       DpsxLoadPrefixAccess::image(previous)!=SelectedWadStreamAccess::image(archive)||
       !shares_front_end_heap_identity(heap,DpsxLoadPrefixAccess::witness(previous))||
       heap.snapshot().generation!=DpsxLoadPrefixAccess::witness(previous).snapshot().generation||
       !c.generation||c.generation<=old.generation||!c.sequence||c.sequence<=old.last_sequence||
       c.sequence<=a.last_sequence||c.sequence<=heap.snapshot().last_sequence||c.sequence<=local.last_sequence||!c.max_steps)
        return fail(e,"DPSX actor links require genuine tables/current archive/heap/previous waypoint/order");
    if(old.bytes.size()!=old.known_bytes.size()||old.bytes.size()!=old.declared_bytes||
       std::any_of(old.known_bytes.begin(),old.known_bytes.end(),[](std::uint8_t v){return v==0;}))
        return fail(e,"DPSX actor links require the complete known loaded immutable payload");
    if(local.completed_maps==std::numeric_limits<std::uint64_t>::max())
        return fail(e,"DPSX actor links map ordinal exhausted");
    try {
        auto next=out;auto na=archive;auto np=previous;auto& s=DpsxLoadPrefixAccess::state(next);
        auto& fp=DpsxLoadPrefixAccess::state(np);DpsxActorRelocationResult result;
        if(!relocate_dpsx_actor_links_bounded(s.bytes,s.base,s.map.header,fp.value,c.max_steps,result,e))return false;
        if(result.writes.size()>s.writes.max_size()-s.writes.size())return fail(e,"DPSX actor links receipt capacity exhausted");
        s.writes.reserve(s.writes.size()+result.writes.size());
        for(const auto& w:result.writes)s.writes.push_back({w.source_pc,s.base+w.offset,w.value,4});
        fp.value=result.previous_waypoint;fp.last_sequence=c.sequence;fp.completed_map_payload=s.payload_offset;
        fp.completed_map_base=s.base;++fp.completed_maps;
        DpsxLoadPrefixAccess::map_register(np)={true,s.base+s.map.header,0x187FC,c.sequence};
        s.next_source_address=0x18E64;s.generation=c.generation;s.last_sequence=c.sequence;
        SelectedWadStreamAccess::state(na).last_sequence=c.sequence;
        static_assert(std::is_nothrow_move_assignable_v<OwnedSelectedWadStream>);
        static_assert(std::is_nothrow_move_assignable_v<OwnedDpsxLoadPrefix>);
        static_assert(std::is_nothrow_move_assignable_v<OwnedDpsxPreviousWaypoint>);
        archive=std::move(na);out=std::move(next);previous=std::move(np);return true;
    }catch(const std::bad_alloc&){return fail(e,"DPSX actor links allocation refused before publication");}
}

bool execute_dpsx_tail_streams_from_stream(const DpsxLoadPrefixProfile& profile,const DpsxTailStreamsCall& c,
    OwnedSelectedWadStream& archive,const OwnedFrontEndHeap& heap,const OwnedDpsxPreviousWaypoint& previous,
    OwnedDpsxLoadPrefix& out,DpsxTailStreamsReceipt& receipt,std::string& e){
    e.clear();const auto& old=out.snapshot();const auto& a=archive.snapshot();const auto& local=previous.snapshot();
    if(!DpsxLoadPrefixAccess::ready(profile)||!old.known||old.next_source_address!=0x18E64||!old.map.present||
       !old.map.waypoint_tables_known||old.map.actor_graph_pending||!old.scene_helper_returned||
       !a.known||!a.pending||!a.payload_read||a.tag_word!=0x44505358||a.next_source_address!=0x183D8||
       a.payload_offset!=old.payload_offset||a.payload_bytes!=old.declared_bytes||a.cursor!=a.payload_offset+a.payload_bytes||
       DpsxLoadPrefixAccess::image(out)!=SelectedWadStreamAccess::image(archive)||
       !same(heap,DpsxLoadPrefixAccess::witness(out))||!same(heap,SelectedWadStreamAccess::witness(archive))||
       !local.known||!local.completed_maps||local.completed_map_payload!=old.payload_offset||local.completed_map_base!=old.base||
       local.archive_generation!=a.generation||local.last_sequence>old.last_sequence||
       !c.generation||c.generation<=old.generation||!c.sequence||c.sequence<=old.last_sequence||
       c.sequence<=a.last_sequence||c.sequence<=heap.snapshot().last_sequence||c.sequence<=receipt.sequence||!c.max_steps)
        return fail(e,"DPSX tail streams require genuine actor completion/current archive/heap/order");
    //previous is const: expose private binding through a local copy only, never
    //alter the actual archive-local state at this non-FP source segment.
    auto localOwner=previous;
    if(DpsxLoadPrefixAccess::image(localOwner)!=SelectedWadStreamAccess::image(archive)||
       !shares_front_end_heap_identity(heap,DpsxLoadPrefixAccess::witness(localOwner)))
        return fail(e,"DPSX tail streams previous local belongs to another archive/heap");
    if(old.bytes.size()!=old.known_bytes.size()||old.bytes.size()!=old.declared_bytes||
       std::any_of(old.known_bytes.begin(),old.known_bytes.end(),[](std::uint8_t v){return v==0;}))
        return fail(e,"DPSX tail streams require complete known loaded immutable payload");
    try {
        auto next=out;auto na=archive;auto& s=DpsxLoadPrefixAccess::state(next);const auto& m=s.map;
        DpsxTailStreamsReceipt n;n.generation=c.generation;n.sequence=c.sequence;
        std::uint64_t cursor=s.cursor,steps=0;
        auto room=[&](std::uint64_t at,std::uint64_t size){return at<=s.bytes.size()&&size<=s.bytes.size()-at;};
        auto word=[&](std::uint64_t at){return std::uint32_t(s.bytes[at])|std::uint32_t(s.bytes[at+1])<<8|
            std::uint32_t(s.bytes[at+2])<<16|std::uint32_t(s.bytes[at+3])<<24;};
        auto advance=[&](std::uint64_t bytes){if(!room(cursor,bytes))return false;cursor+=bytes;return true;};
        auto record=[&](std::uint32_t pc,std::uint32_t coord,std::uint32_t value){s.writes.push_back({pc,coord,value,4});};
        auto store=[&](std::uint32_t pc,std::uint64_t at,std::uint32_t value){if(!room(at,4))return false;
            for(unsigned j=0;j<4;++j)s.bytes[at+j]=std::uint8_t(value>>(8*j));
            record(pc,s.base+static_cast<std::uint32_t>(at),value);return true;};
        auto step=[&](){if(steps>=c.max_steps)return false;++steps;return true;};
        const auto h=m.header;if(!room(h,152)||!room(cursor,4))return fail(e,"DPSX tail count32/header truncated");
        record(0x18E68,0x7918C,100);n.records32_count=word(cursor);cursor+=4;n.records32=static_cast<std::uint32_t>(cursor);
        record(0x18E7C,0x79438,s.base+n.records32);
        if(!advance(std::uint64_t(n.records32_count)*32))return fail(e,"DPSX tail record32 extent refused");
        record(0x18E90,0x7C7A0,n.records32_count);
        const auto pieces=word(h),other=std::uint32_t(s.bytes[h+26])|std::uint32_t(s.bytes[h+27])<<8;
        auto model=[&](std::uint32_t index,unsigned field,std::uint32_t& value){
            if(index>=s.terrain_count||s.terrain_models.size()!=s.terrain_count)return false;
            const auto at=std::uint64_t(s.terrain_base)+std::uint64_t(index)*104;
            if(s.terrain_models[index].header!=at||!room(at,104))return false;
            bool genuine=false;for(const auto& w:s.writes)if(w.pc==0x18708&&w.coordinate==0x78AE8&&w.value==s.base+s.terrain_base)genuine=true;
            if(!genuine)return false;
            value=word(at+field);++n.model_reads;return true;};
        const auto indices=word(h+76);
        if(pieces&&(s.flags&(0x8000u|8u))&&(indices!=s.base+m.model_indices||!room(m.model_indices,std::uint64_t(pieces)*4)))
            return fail(e,"DPSX tail current piece-index table unavailable");
        if(s.flags&0x8000u){
            n.geometry_present=true;n.geometry_table=static_cast<std::uint32_t>(cursor);
            const auto total=std::uint64_t(pieces)+((s.flags&0x10000000u)?other:0u);
            if(total>0xFFFFFFFFu||!store(0x18EA4,h+84,s.base+n.geometry_table)||!advance(total*4))
                return fail(e,"DPSX tail geometry count/table extent refused");
            n.geometry_count=static_cast<std::uint32_t>(total);
            for(std::uint32_t j=0;j<pieces;++j){
                if(!step())return fail(e,"DPSX tail geometry operation budget refused");
                const auto at=std::uint64_t(n.geometry_table)+std::uint64_t(j)*4;const auto count=word(at);
                if(!count)continue;
                if(!store(0x18EFC,at,s.base+static_cast<std::uint32_t>(cursor)))return false;
                std::uint32_t vertices=0;if(!model(word(std::uint64_t(m.model_indices)+std::uint64_t(j)*4),72,vertices))
                    return fail(e,"DPSX tail geometry terrain header binding unavailable");
                const auto bytes=static_cast<std::uint32_t>(std::uint64_t(vertices)*(count<<2));
                if(!advance(bytes))return fail(e,"DPSX tail geometry vertex stream extent refused");
            }
            if((s.flags&0x10000000u)&&other){
                if(!m.other_records_present||word(h+80)!=s.base+m.other_records||!room(m.other_records,std::uint64_t(other)*24))
                    return fail(e,"DPSX tail current other-record table unavailable");
                for(std::uint32_t j=0;j<other;++j){
                    if(!step())return fail(e,"DPSX tail other geometry operation budget refused");
                    const auto at=std::uint64_t(n.geometry_table)+(std::uint64_t(pieces)+j)*4;const auto count=word(at);
                    if(!count)continue;
                    if(!store(0x18FA0,at,s.base+static_cast<std::uint32_t>(cursor)))return false;
                    std::uint32_t vertices=0;if(!model(word(std::uint64_t(m.other_records)+std::uint64_t(j)*24+16),72,vertices))
                        return fail(e,"DPSX tail other terrain header binding unavailable");
                    const auto bytes=static_cast<std::uint32_t>(std::uint64_t(vertices)*(count<<2));
                    if(!advance(bytes))return fail(e,"DPSX tail other vertex stream extent refused");
                }
            }
        }
        if(s.flags&8u){
            n.face_streams_present=true;
            for(unsigned pass=0;pass<2;++pass){
                n.face_tables[pass]=static_cast<std::uint32_t>(cursor);record(0x19028,0x7C7D4+pass*4,s.base+n.face_tables[pass]);
                if(!advance(std::uint64_t(pieces)*4))return fail(e,"DPSX tail face table extent refused");
                for(std::uint32_t j=0;j<pieces;++j){
                    if(!step())return fail(e,"DPSX tail face operation budget refused");
                    if(!store(0x19050,std::uint64_t(n.face_tables[pass])+std::uint64_t(j)*4,s.base+static_cast<std::uint32_t>(cursor)))return false;
                    std::uint32_t faces=0;if(!model(word(std::uint64_t(m.model_indices)+std::uint64_t(j)*4),84,faces))
                        return fail(e,"DPSX tail face terrain header binding unavailable");
                    if(!advance(static_cast<std::uint32_t>(std::uint64_t(faces)*52)))return fail(e,"DPSX tail face stream extent refused");
                }
            }
        }
        n.known=true;n.end_cursor=static_cast<std::uint32_t>(cursor);s.cursor=n.end_cursor;
        s.generation=c.generation;s.last_sequence=c.sequence;s.next_source_address=0x190C0;
        SelectedWadStreamAccess::state(na).last_sequence=c.sequence;
        static_assert(std::is_nothrow_move_assignable_v<OwnedDpsxLoadPrefix>);
        static_assert(std::is_nothrow_move_assignable_v<OwnedSelectedWadStream>);
        static_assert(std::is_nothrow_copy_assignable_v<DpsxTailStreamsReceipt>);
        archive=std::move(na);out=std::move(next);receipt=n;return true;
    }catch(const std::bad_alloc&){return fail(e,"DPSX tail streams allocation refused before publication");}
}

bool execute_dpsx_bank_streams_from_stream(const DpsxLoadPrefixProfile& profile,const DpsxBankStreamsCall& call,
    const NativeAudioStartupContext& audio,OwnedSelectedWadStream& archive,const OwnedFrontEndHeap& heap,
    OwnedDpsxLoadPrefix& out,DpsxBankStreamsReceipt& receipt,std::string& error){
    error.clear();const auto& old=out.snapshot();const auto& ar=archive.snapshot();
    if(!DpsxLoadPrefixAccess::ready(profile)||!old.known||old.next_source_address!=0x190C0||
       !old.scene_helper_returned||!old.map.waypoint_tables_known||old.map.actor_graph_pending||
       !ar.known||!ar.pending||!ar.payload_read||ar.tag_word!=0x44505358||ar.next_source_address!=0x183D8||
       ar.payload_offset!=old.payload_offset||ar.payload_bytes!=old.declared_bytes||ar.cursor!=ar.payload_offset+ar.payload_bytes||
       DpsxLoadPrefixAccess::image(out)!=SelectedWadStreamAccess::image(archive)||
       !same(heap,DpsxLoadPrefixAccess::witness(out))||!same(heap,SelectedWadStreamAccess::witness(archive))||
       !call.generation||call.generation<=old.generation||!call.sequence||call.sequence<=old.last_sequence||
       call.sequence<=ar.last_sequence||call.sequence<=heap.snapshot().last_sequence||call.sequence<=receipt.sequence)
        return fail(error,"DPSX bank streams require actual completed tail/current archive/heap/order");
    if(old.bytes.size()!=old.declared_bytes||old.bytes.size()!=old.known_bytes.size()||
       std::any_of(old.known_bytes.begin(),old.known_bytes.end(),[](std::uint8_t v){return v==0;}))
        return fail(error,"DPSX bank streams require complete known owned payload");
    std::uint32_t flags=0;if(!audio.read_loaded_scene_bank_flags(archive,heap,flags,error))return false;
    try{
        auto next=out;auto nextArchive=archive;auto& state=DpsxLoadPrefixAccess::state(next);
        DpsxBankStreamsReceipt n;n.bank_flags=flags;n.generation=call.generation;n.sequence=call.sequence;
        std::uint64_t cursor=state.cursor;
        auto room=[&](std::uint64_t size){return cursor<=state.bytes.size()&&size<=state.bytes.size()-cursor;};
        auto word=[&](){return std::uint32_t(state.bytes[cursor])|std::uint32_t(state.bytes[cursor+1])<<8|
            std::uint32_t(state.bytes[cursor+2])<<16|std::uint32_t(state.bytes[cursor+3])<<24;};
        n.next_source_address=0x19170;
        if(flags&1u){
            n.primary_present=true;n.primary=state.base+static_cast<std::uint32_t>(cursor);
            n.primary_header_bytes=(flags&0x12u)?8u:4u;
            if(!room(n.primary_header_bytes))return fail(error,"DPSX primary bank stream header truncated");
            n.primary_bytes=word();cursor+=n.primary_header_bytes;
            if(!room(n.primary_bytes))return fail(error,"DPSX primary bank stream extent outside owned payload");
            cursor+=n.primary_bytes;
            if(flags&0x12u){
                if(state.flags&0x200u){
                    n.secondary_present=true;n.secondary=state.base+static_cast<std::uint32_t>(cursor);
                    if(!room(4))return fail(error,"DPSX secondary bank stream count truncated");
                    n.secondary_count=word();cursor+=4;
                    const auto bytes=static_cast<std::uint32_t>(std::uint64_t(n.secondary_count)*40);
                    if(!room(bytes))return fail(error,"DPSX secondary bank stream extent outside owned payload");
                    cursor+=bytes;
                }
                n.callee_pending=true;n.next_source_address=0x4D69C;n.caller=0x19128;
                n.return_address=0x19130;n.a0=n.secondary;n.a1=n.primary;
            }else if(state.flags&0x200u){
                n.callee_pending=true;n.next_source_address=0x5B508;n.caller=0x19150;
                n.return_address=0x19158;n.a0=0x779E4;
                // Secondary count is read only AFTER this unknown call returns.
            }
        }
        n.known=true;n.end_cursor=static_cast<std::uint32_t>(cursor);
        state.cursor=n.end_cursor;state.next_source_address=n.next_source_address;
        state.generation=call.generation;state.last_sequence=call.sequence;
        SelectedWadStreamAccess::state(nextArchive).last_sequence=call.sequence;
        static_assert(std::is_nothrow_copy_assignable_v<DpsxBankStreamsReceipt>);
        static_assert(std::is_nothrow_move_assignable_v<OwnedDpsxLoadPrefix>);
        static_assert(std::is_nothrow_move_assignable_v<OwnedSelectedWadStream>);
        archive=std::move(nextArchive);out=std::move(next);receipt=n;return true;
    }catch(const std::bad_alloc&){return fail(error,"DPSX bank streams allocation refused before publication");}
}

bool execute_dpsx_tail_pool_from_stream(const DpsxLoadPrefixProfile& profile,const DpsxTailPoolCall& call,
    OwnedSelectedWadStream& archive,OwnedFrontEndHeap& heap,OwnedDpsxLoadPrefix& out,OwnedDpsxTailPool& pool,std::string& error){
    error.clear();const auto& old=out.snapshot();const auto& ar=archive.snapshot();
    if(!DpsxLoadPrefixAccess::ready(profile)||!old.known||old.next_source_address!=0x19170||
       !old.scene_helper_returned||!old.map.waypoint_tables_known||old.map.actor_graph_pending||
       !ar.known||!ar.pending||!ar.payload_read||ar.tag_word!=0x44505358||ar.next_source_address!=0x183D8||
       ar.payload_offset!=old.payload_offset||ar.payload_bytes!=old.declared_bytes||ar.cursor!=ar.payload_offset+ar.payload_bytes||
       DpsxLoadPrefixAccess::image(out)!=SelectedWadStreamAccess::image(archive)||
       !same(heap,DpsxLoadPrefixAccess::witness(out))||!same(heap,SelectedWadStreamAccess::witness(archive))||
       !call.generation||call.generation<=old.generation||call.generation<=pool.snapshot().generation||
       !call.sequence||call.sequence<=old.last_sequence||call.sequence<=ar.last_sequence||
       call.sequence<=heap.snapshot().last_sequence||call.sequence<=pool.snapshot().sequence||!call.max_pool_bytes)
        return fail(error,"DPSX tail pool requires actual19170/current pending archive/heap/order");
    if(old.bytes.size()!=old.declared_bytes||old.bytes.size()!=old.known_bytes.size()||
       std::any_of(old.known_bytes.begin(),old.known_bytes.end(),[](std::uint8_t v){return v==0;}))
        return fail(error,"DPSX tail pool requires complete known source payload");
    try{
        auto next=out;auto na=archive;auto nh=heap;OwnedDpsxTailPool np;
        auto& state=DpsxLoadPrefixAccess::state(next);auto& ps=DpsxLoadPrefixAccess::state(np);
        std::uint64_t cursor=state.cursor;
        auto room=[&](std::uint64_t size){return cursor<=state.bytes.size()&&size<=state.bytes.size()-cursor;};
        if(state.flags&0x08000000u){if(!room(8))return fail(error,"DPSX tail eight-byte padding truncated");cursor+=8;}
        if(state.flags&0x00100000u){
            ps.padding_blocks=(state.flags&0x01000000u)?7u:((state.flags&0x02000000u)?10u:6u);
            const auto size=std::uint64_t(ps.padding_blocks)*0xC00;
            if(!room(size))return fail(error,"DPSX tail block padding truncated");
            cursor+=size;
        }
        ps.count=512;
        if(state.flags&0x40000000u){
            if(!room(4))return fail(error,"DPSX tail final pool count truncated");
            ps.count=std::uint32_t(state.bytes[cursor])|std::uint32_t(state.bytes[cursor+1])<<8|
                std::uint32_t(state.bytes[cursor+2])<<16|std::uint32_t(state.bytes[cursor+3])<<24;
            //191E0 reads the word WITHOUT advancing the source cursor.
        }
        const auto extent=ps.count<<3;
        if(extent>call.max_pool_bytes)return fail(error,"DPSX tail pool native allocation budget refused");
        FrontEndHeapCall alloc;alloc.observed=true;alloc.source_address=0x107D4;
        alloc.argument=extent;alloc.generation=nh.snapshot().generation;alloc.sequence=call.sequence;
        FrontEndHeapResult result;
        if(!execute_front_end_heap(DpsxLoadPrefixAccess::profile(profile),alloc,nh,result,error))return false;
        const auto segment=result.value&0xE0000000u;
        const auto physical=(segment==0x80000000u||segment==0xA0000000u)?result.value&0x1FFFFFFFu:result.value;
        if(physical>0x200000u||extent>0x200000u-physical)return fail(error,"DPSX tail pool source RAM extent refused");
        ps.coordinate=result.value;ps.bytes.resize(extent);ps.known_bytes.assign(extent,0);
        ps.known=true;ps.generation=call.generation;ps.sequence=call.sequence;ps.end_cursor=static_cast<std::uint32_t>(cursor);
        state.writes.push_back({0x1E04C,0x7943C,ps.count,4});
        state.writes.push_back({0x1E064,0x7B540,ps.coordinate,4});
        state.cursor=ps.end_cursor;state.next_source_address=0x17A1C;
        state.generation=call.generation;state.last_sequence=call.sequence;
        auto& a=SelectedWadStreamAccess::state(na);a.pending=false;a.last_sequence=call.sequence;a.next_source_address=0x17A1C;
        SelectedWadStreamAccess::witness(na)=nh;DpsxLoadPrefixAccess::witness(next)=nh;
        DpsxLoadPrefixAccess::witness(np)=nh;DpsxLoadPrefixAccess::image(np)=SelectedWadStreamAccess::image(na);
        static_assert(std::is_nothrow_copy_assignable_v<OwnedFrontEndHeap>);
        static_assert(std::is_nothrow_move_assignable_v<OwnedDpsxLoadPrefix>);
        static_assert(std::is_nothrow_move_assignable_v<OwnedSelectedWadStream>);
        static_assert(std::is_nothrow_move_assignable_v<OwnedDpsxTailPool>);
        heap=nh;archive=std::move(na);out=std::move(next);pool=std::move(np);return true;
    }catch(const std::bad_alloc&){return fail(error,"DPSX tail pool host allocation refused before publication");}
}

bool execute_dpsx_bank_streams_owned(const DpsxLoadPrefixProfile& profile,const DpsxBankStreamsCall& call,
    const NativeAudioStartupContext& audio,OwnedSelectedWadStream& archive,const OwnedFrontEndHeap& heap,
    OwnedDpsxLoadPrefix& out,DpsxBankStreamsReceipt& receipt,OwnedDpsxGroupPending& pending,std::string& error){
    error.clear();if(pending.snapshot().stream.known)return fail(error,"DPSX group pending owner is already bound");
    try{
        auto next=out;auto na=archive;DpsxBankStreamsReceipt nr=receipt;OwnedDpsxGroupPending np;
        if(!execute_dpsx_bank_streams_from_stream(profile,call,audio,na,heap,next,nr,error))return false;
        DpsxLoadPrefixAccess::state(np).stream=nr;
        DpsxLoadPrefixAccess::image(np)=SelectedWadStreamAccess::image(na);DpsxLoadPrefixAccess::witness(np)=heap;
        static_assert(std::is_nothrow_move_assignable_v<OwnedDpsxGroupPending>);
        static_assert(std::is_nothrow_move_assignable_v<OwnedDpsxLoadPrefix>);
        static_assert(std::is_nothrow_move_assignable_v<OwnedSelectedWadStream>);
        static_assert(std::is_nothrow_copy_assignable_v<DpsxBankStreamsReceipt>);
        out=std::move(next);archive=std::move(na);receipt=nr;pending=std::move(np);return true;
    }catch(const std::bad_alloc&){return fail(error,"DPSX private group binding allocation refused before publication");}
}

bool capture_dpsx_resource_preimage(const DpsxLoadPrefixProfile& profile,const DpsxResourcePreimageCall& call,
    const OwnedSelectedWadStream& archive,const OwnedFrontEndHeap& heap,const OwnedTpsxLoadPrefix& tpsx,
    const OwnedDpsxLoadPrefix& parent,OwnedDpsxResourcePreimage& out,std::string& error){
    error.clear();const auto& s=parent.snapshot();const auto& ar=archive.snapshot();const auto& marker=parent.scene_marker().snapshot();
    const auto& t=tpsx.snapshot();const auto& th=SelectedWadStreamAccess::witness(tpsx).snapshot();const auto& h=heap.snapshot();
    const auto& image=SelectedWadStreamAccess::image(archive);
    if(!DpsxLoadPrefixAccess::ready(profile)||!s.known||s.next_source_address!=0x46810||s.scene_helper_returned||
       !marker.known||!marker.pending||marker.returned||!marker.resource_branch_known||!marker.resource_coordinate||
       marker.next_source_address!=0x46810||marker.callee_argument!=marker.marker||marker.pending_caller_address!=0x42CB0||
       marker.pending_return_address!=0x42CB8||!ar.known||!ar.pending||!ar.payload_read||ar.tag_word!=0x44505358||
       ar.payload_offset!=s.payload_offset||ar.payload_bytes!=s.declared_bytes||ar.cursor!=ar.payload_offset+ar.payload_bytes||
       !image||DpsxLoadPrefixAccess::image(parent)!=image||SelectedWadStreamAccess::selected_image(tpsx)!=image||
       !same(heap,DpsxLoadPrefixAccess::witness(parent))||!same(heap,SelectedWadStreamAccess::witness(archive))||
       !t.known||t.next_source_address!=0x17A1C||t.heap_generation!=h.generation||!th.known||th.execution_stopped||
       !shares_front_end_heap_identity(heap,SelectedWadStreamAccess::witness(tpsx))||th.generation!=h.generation||
       th.lower!=h.lower||th.upper!=h.upper||th.last_sequence>h.last_sequence||th.frontier!=t.heap_frontier||th.frontier>h.frontier||
       !call.generation||call.generation<=out.snapshot().generation||!call.sequence||call.sequence<=out.snapshot().sequence||
       call.sequence<=s.last_sequence||call.sequence<=ar.last_sequence||call.sequence<=h.last_sequence||!call.max_faces)
        return fail(error,"DPSX resource preimage requires actual46810 marker/model/same archive TPSX/heap/order");
    auto room=[](std::size_t at,std::uint64_t size,const std::vector<std::uint8_t>& bytes){return at<=bytes.size()&&size<=bytes.size()-at;};
    auto word=[](const std::vector<std::uint8_t>& bytes,std::size_t at){return std::uint32_t(bytes[at])|std::uint32_t(bytes[at+1])<<8|
        std::uint32_t(bytes[at+2])<<16|std::uint32_t(bytes[at+3])<<24;};
    auto half=[](const std::uint8_t* bytes){return std::uint32_t(bytes[0])|std::uint32_t(bytes[1])<<8;};
    if(s.bytes.size()!=s.known_bytes.size()||s.bytes.size()!=s.declared_bytes||
       std::any_of(s.known_bytes.begin(),s.known_bytes.end(),[](std::uint8_t v){return v==0;})||t.bytes.size()!=t.declared_bytes)
        return fail(error,"DPSX/TPSX resource loaded-byte knownness unavailable");
    if(marker.marker<s.base||!room(marker.marker-s.base,84,s.bytes)||word(s.bytes,marker.marker-s.base+36)!=marker.resource_coordinate)
        return fail(error,"DPSX resource current owned marker+36 binding differs");
    const DpsxModelSpan* model=nullptr;
    for(const auto& m:s.models)if(s.base+m.header==marker.resource_coordinate){if(model)return fail(error,"DPSX resource actor model binding ambiguous");model=&m;}
    if(!model||!room(model->header,104,s.bytes)||word(s.bytes,model->header+84)!=model->face_count||
       word(s.bytes,model->header+88)!=s.base+model->faces||!room(model->faces,std::uint64_t(model->face_count)*20,s.bytes)||
       model->face_count>call.max_faces||model->face_count>140)
        return fail(error,"DPSX resource actual actor-model face span/capacity unavailable");
    bool descriptorPublished=false;
    for(const auto& w:t.writes)if(w.source_pc==0x1812C&&w.address==0x7D368&&w.value==t.chunk_base+t.descriptor_offset)descriptorPublished=true;
    const auto descriptorEnd=std::uint64_t(t.chunk_base)+t.descriptor_offset+std::uint64_t(t.descriptor_count)*12;
    if(!descriptorPublished||!room(t.descriptor_offset,std::uint64_t(t.descriptor_count)*12,t.bytes)||
       descriptorEnd>t.rewind_proposal||descriptorEnd>th.frontier||std::uint64_t(t.chunk_base)+t.descriptor_offset<th.lower||
       s.base<th.frontier)
        return fail(error,"DPSX resource genuine1812C TPSX descriptor table unavailable");
    try{
        OwnedDpsxResourcePreimage next;auto& n=DpsxLoadPrefixAccess::state(next);
        n.generation=call.generation;n.sequence=call.sequence;n.parent_generation=s.generation;n.parent_sequence=s.last_sequence;n.tpsx_generation=t.generation;
        n.marker=marker.marker;n.resource=marker.resource_coordinate;n.faces_coordinate=s.base+model->faces;
        n.face_count=model->face_count;n.descriptor_count=t.descriptor_count;n.descriptor_coordinate=t.chunk_base+t.descriptor_offset;
        n.textures.resize(n.descriptor_count);
        for(std::size_t i=0;i<n.textures.size();++i){std::copy_n(t.bytes.begin()+t.descriptor_offset+i*12,12,n.textures[i].bytes.begin());n.textures[i].known.fill(1);}
        n.faces.resize(n.face_count);
        for(std::size_t i=0;i<n.faces.size();++i){auto& f=n.faces[i];std::copy_n(s.bytes.begin()+model->faces+i*20,20,f.bytes.begin());
            f.selector_fields_known=true;const auto index=half(f.bytes.data()+16),flags=half(f.bytes.data()+18);
            if(index>=n.textures.size())return fail(error,"DPSX resource face texture index outside actual TPSX table");
            if(flags&0x800u){++n.quad_faces;const auto& d=n.textures[index].bytes;const auto diff=int(d[0])-int(d[4]);
                if(diff>-2&&diff<2)++n.near_quad_faces;
            }else ++n.triangle_faces;
        }
        n.special_copy_required=n.near_quad_faces!=0;n.known=true;
        DpsxLoadPrefixAccess::image(next)=image;DpsxLoadPrefixAccess::witness(next)=heap;
        static_assert(std::is_nothrow_move_assignable_v<OwnedDpsxResourcePreimage>);
        out=std::move(next);return true;
    }catch(const std::bad_alloc&){return fail(error,"DPSX resource preimage host allocation refused before publication");}
}

struct NativeSceneResourceInitAccess {static auto& state(OwnedTpsxLoadPrefix& o){return o.state_;}};
bool complete_dpsx_scene_resource_native(const std::filesystem::path& gam,const DpsxLoadPrefixProfile& profile,const SceneMarkerHelperProfile& markerProfile,
 std::uint64_t sequence,RendererD3D11& renderer,const OwnedFrontEndHeap& heap,const OwnedSceneResourceBuffers& buffers,OwnedSelectedWadStream& archive,
 OwnedTpsxLoadPrefix& textures,OwnedDpsxLoadPrefix& scene,OwnedSceneResourceProgram& output,NativeSceneResourceInitReceipt& receipt,std::string& error){
    if(output.snapshot().known||receipt.known||!scene_resource_buffers_belong_to_heap(buffers,heap)){error="Native46810 requires fresh program/current467DC heap owner";return false;}
    try{
        OwnedDpsxResourcePreimage captured;DpsxResourcePreimageCall capture;capture.generation=1;capture.sequence=sequence;capture.max_faces=140;
        if(!capture_dpsx_resource_preimage(profile,capture,archive,heap,textures,scene,captured,error))return false;
        const auto& pre=captured.snapshot();const auto& oldTexture=textures.snapshot();const auto& marker=scene.scene_marker().snapshot();
        if(!oldTexture.gpu_image.snapshot().resident||!renderer.tpsx_image_matches(oldTexture.gpu_image,oldTexture.image)){error="Native46810 current TPSX GPU capability differs";return false;}
        SceneResourceProgramProfile programProfile;if(!prepare_scene_resource_program(gam,programProfile,error))return false;
        SceneResourceProgramInput input;input.nonnull_resource_observed=input.stable_source_memory_observed=input.color_known=true;input.face_count=pre.face_count;input.faces=pre.faces;input.textures=pre.textures;
        std::ifstream imageFile(gam,std::ios::binary);imageFile.seekg(0x78794-0xf800);std::array<unsigned char,4> colour{};if(!imageFile.read(reinterpret_cast<char*>(colour.data()),4)){error="Native46810 source78794 colour unavailable";return false;}for(unsigned j=0;j<4;++j)input.color|=std::uint32_t(colour[j])<<(8*j);
        OwnedSceneResourceProgram program;SceneResourceProgramCall start;start.observed=true;start.source_address=0x46810;start.caller_address=0x42cb0;start.generation=marker.generation;start.sequence=++sequence;
        if(!begin_scene_resource_program(programProfile,start,input,buffers,program,error))return false;
        auto nextTexture=textures;auto& texture=NativeSceneResourceInitAccess::state(nextTexture);NativeSceneResourceInitReceipt result;result.marker=pre.marker;result.resource=pre.resource;result.heap_generation=heap.snapshot().generation;result.buffer_generation=buffers.snapshot().generation;result.gpu_before=oldTexture.gpu_image.snapshot().identity;
        unsigned requests=0;
        while(program.snapshot().driver.pending){const auto request=program.snapshot().driver;
            if(requests>=192||request.ordinal!=requests){error="Native46810 driver order exceeds exact192 request closure";return false;}
            if(request.phase==1){TpsxImage changed;NativeResourceTexelCopy copy;if(!copy_native_resource_texel(texture.image,request,changed,copy,error))return false;OwnedNativeTpsxGpuImage uploaded;if(!renderer.upload_tpsx_image(changed,uploaded,error)||!renderer.tpsx_image_matches(uploaded,changed))return false;texture.image=std::move(changed);texture.gpu_image=std::move(uploaded);result.copies.push_back(copy);++result.gpu_uploads;
            }else{
                if(request.callee_address!=0x58ddc||request.rectangle_argument){error="Native46810 unexpected Sync request";return false;}
                std::vector<std::uint8_t> bytes,known;if(!renderer.readback_tpsx_image(texture.gpu_image,bytes,known,error))return false;
                if(bytes!=texture.image.page||known.size()!=bytes.size()){error="Native46810 Sync GPU bytes differ from current copy image";return false;}for(unsigned j=0;j<known.size();++j){const auto expected=texture.image.page_known.empty()?1u:texture.image.page_known[j];if(known[j]!=expected){error="Native46810 Sync GPU known mask differs";return false;}}
                ++result.syncs;++result.gpu_readbacks;
            }
            SceneResourceDriverReturn returned;returned.observed=returned.callee_effects_observed=returned.stable_source_memory_observed=true;returned.callee_address=request.callee_address;returned.caller_address=request.caller_address;returned.generation=start.generation;returned.sequence=++sequence;returned.request_ordinal=request.ordinal;
            if(!resume_scene_resource_program(programProfile,returned,program,error)){return false;}++requests;
        }
        const auto& finished=program.snapshot();if(!finished.completed||finished.next_source_address!=0x42cb8||(pre.special_copy_required?(requests!=192||result.copies.size()!=64||result.syncs!=128):requests!=0)||finished.textures.size()!=texture.image.descriptors.size()){error="Native46810 completed program/driver closure differs";return false;}
        for(unsigned n=0;n<finished.textures.size();++n){const auto& descriptor=finished.textures[n];if(descriptor.bytes!=texture.image.descriptors[n])++result.descriptor_rows_changed;texture.image.descriptors[n]=descriptor.bytes;const auto at=std::uint64_t(texture.descriptor_offset)+12ull*n;if(at+12>texture.bytes.size()){error="Native46810 actual TPSX descriptor backing outside owner";return false;}for(unsigned j=0;j<12;++j)texture.bytes[at+j]=descriptor.bytes[j];}
        if(result.descriptor_rows_changed){OwnedNativeTpsxGpuImage uploaded;if(!renderer.upload_tpsx_image(texture.image,uploaded,error)||!renderer.tpsx_image_matches(uploaded,texture.image))return false;std::vector<std::array<std::uint8_t,12>> actual;if(!renderer.readback_tpsx_descriptors(uploaded,actual,error)||(actual.size()!=texture.image.stored_descriptor_count||!std::equal(actual.begin(),actual.end(),texture.image.descriptors.begin()))){error="Native46810 final descriptor GPU readback differs";return false;}texture.gpu_image=std::move(uploaded);++result.gpu_uploads;++result.gpu_readbacks;}
        auto nextScene=scene;auto nextArchive=archive;SceneMarkerHelperCall returned;returned.observed=true;returned.source_address=0x46810;returned.generation=marker.generation;returned.sequence=++sequence;
        if(!complete_scene_marker_resource_return(markerProfile,returned,DpsxLoadPrefixAccess::marker(nextScene),error))return false;
        auto& state=DpsxLoadPrefixAccess::state(nextScene);const std::array<std::uint32_t,8> pcs{0x46870,0x46878,0x46880,0x46888,0x46890,0x46898,0x468a0,0x468a8};for(unsigned j=0;j<8;++j)state.writes.push_back({pcs[j],finished.shared_words[j][0],finished.shared_words[j][1],4});
        state.next_source_address=nextScene.scene_marker().snapshot().next_source_address;state.scene_helper_returned=true;state.last_sequence=sequence;texture.last_sequence=sequence;SelectedWadStreamAccess::state(nextArchive).last_sequence=sequence;
        result.sequence=sequence;result.gpu_after=texture.gpu_image.snapshot().identity;result.known=true;
        static_assert(std::is_nothrow_move_assignable_v<OwnedDpsxLoadPrefix>&&std::is_nothrow_move_assignable_v<OwnedTpsxLoadPrefix>&&std::is_nothrow_move_assignable_v<OwnedSceneResourceProgram>&&std::is_nothrow_move_assignable_v<NativeSceneResourceInitReceipt>);
        scene=std::move(nextScene);archive=std::move(nextArchive);textures=std::move(nextTexture);output=std::move(program);receipt=std::move(result);error.clear();return true;
    }catch(const std::exception& ex){error=std::string("Native46810 initialization: ")+ex.what();return false;}
}

}
