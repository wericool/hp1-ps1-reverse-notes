#include "xspl_load.h"
#include "selected_wad_stream_detail.h"
#include "front_end_heap_identity.h"
#include <algorithm>
#include <limits>
#include <new>
#include <type_traits>
namespace hp1native {
struct XsplLoadAccess {
    static bool ready(const XsplLoadProfile& p){return p.ready_;}
    static const auto& profile(const XsplLoadProfile& p){return p.heap_;}
    static auto& state(OwnedXsplLoad& p){return p.state_;}
    static auto& witness(OwnedXsplLoad& p){return p.heap_witness_;}
    static auto& image(OwnedXsplLoad& p){return p.image_;}
};
namespace {
bool fail(std::string& e,const char* s){e=s;return false;}
std::uint32_t word(const std::vector<std::uint8_t>& b,std::size_t at){return std::uint32_t(b[at])|std::uint32_t(b[at+1])<<8|std::uint32_t(b[at+2])<<16|std::uint32_t(b[at+3])<<24;}
bool current(const OwnedFrontEndHeap& a,const OwnedFrontEndHeap& b){const auto& x=a.snapshot();const auto& y=b.snapshot();
    return x.known&&y.known&&!x.execution_stopped&&!y.execution_stopped&&x.generation==y.generation&&x.last_sequence==y.last_sequence&&
        x.lower==y.lower&&x.upper==y.upper&&x.frontier==y.frontier&&shares_front_end_heap_identity(a,b);}
bool backing(std::uint32_t coordinate,std::uint64_t count){const auto seg=coordinate&0xE0000000u;
    return coordinate&&!(coordinate&3u)&&(seg==0||seg==0x80000000u||seg==0xA0000000u)&&std::uint64_t(coordinate&0x1FFFFFFFu)+count<=0x200000u;}
}
bool prepare_xspl_load(const std::filesystem::path& gam,XsplLoadProfile& out,std::string& e){
    XsplLoadProfile next;if(!prepare_front_end_heap(gam,next.heap_,e))return false;next.ready_=true;out=next;return true;}
bool execute_xspl_from_stream(const XsplLoadProfile& profile,const XsplLoadCall& c,
    OwnedSelectedWadStream& archive,OwnedFrontEndHeap& heap,OwnedXsplLoad& out,std::string& e){
    e.clear();const auto& a=archive.snapshot();const auto& image=SelectedWadStreamAccess::image(archive);
    if(!XsplLoadAccess::ready(profile)||!a.known||!a.pending||a.payload_read||a.tag_word!=0x4C505358||a.next_source_address!=0x17E54||
       a.cursor!=a.payload_offset||!image||!c.generation||c.generation<=out.snapshot().generation||
       !c.sequence||c.sequence<=a.last_sequence||c.sequence<=heap.snapshot().last_sequence||c.sequence<=out.snapshot().last_sequence||
       !c.max_owned_bytes||a.payload_bytes>c.max_owned_bytes||a.payload_bytes<8||a.payload_offset>image->size()||a.payload_bytes>image->size()-a.payload_offset||
       !current(heap,SelectedWadStreamAccess::witness(archive)))return fail(e,"XSPL actual pending stream/current heap/selector/order unavailable");
    try {
        auto nh=heap;auto na=archive;OwnedXsplLoad next;auto& s=XsplLoadAccess::state(next);
        s.generation=c.generation;s.heap_generation=heap.snapshot().generation;s.payload_offset=a.payload_offset;s.declared_bytes=a.payload_bytes;
        s.source.bytes.assign(image->begin()+static_cast<std::size_t>(a.payload_offset),image->begin()+static_cast<std::size_t>(a.payload_offset+a.payload_bytes));
        s.source.known.assign(a.payload_bytes,1);
        s.columns=word(s.source.bytes,0)+1u;s.rows=word(s.source.bytes,4);
        s.selector_read=s.columns&&s.rows;
        if(s.selector_read&&(!c.selector_observed||c.selector_source!=0x1964C))return fail(e,"XSPL1964C actual selector observation unavailable");
        if(s.selector_read)s.selector=c.selector;
        const auto grid_count=std::uint64_t(s.columns)*s.rows;
        const auto grid_bytes=grid_count*4u;
        if(grid_count>c.max_owned_bytes/4u||(grid_count&&(s.source.bytes.size()<12||grid_bytes>s.source.bytes.size()-12))||
           std::uint64_t(s.rows)*4u>c.max_owned_bytes||std::uint64_t(s.rows)*4u>0x200000u)return fail(e,"XSPL table/iteration extent: native atomic refusal");
        std::uint64_t sequence=c.sequence;bool exhausted=false;
        auto allocate=[&](std::uint32_t amount,std::uint32_t pc,std::uint32_t& returned){
            if(exhausted)return fail(e,"XSPL native receipt sequence exhausted");
            FrontEndHeapCall call;call.observed=true;call.source_address=0x107D4;call.argument=amount;call.generation=nh.snapshot().generation;call.sequence=sequence;
            FrontEndHeapResult got;const auto before=nh.snapshot().frontier;
            if(!execute_front_end_heap(XsplLoadAccess::profile(profile),call,nh,got,e))return false;
            if(!backing(got.value,amount))return fail(e,"XSPL native allocation extent refused");
            returned=got.value;s.heap_calls.push_back({pc,amount,got.value,before,nh.snapshot().frontier});
            exhausted=sequence==std::numeric_limits<std::uint64_t>::max();if(!exhausted)++sequence;return true;
        };
        if(!allocate(a.payload_bytes,0x17E58,s.first_allocation)||!allocate(a.payload_bytes,0x17E64,s.second_allocation))return false;
        s.source.coordinate=s.second_allocation;
        if(exhausted)return fail(e,"XSPL native receipt sequence exhausted");
        FrontEndHeapCall rewind;rewind.observed=true;rewind.source_address=0x1082C;rewind.argument=s.first_allocation;rewind.generation=nh.snapshot().generation;rewind.sequence=sequence;
        FrontEndHeapResult rewound;const auto before=nh.snapshot().frontier;
        if(!execute_front_end_heap(XsplLoadAccess::profile(profile),rewind,nh,rewound,e))return false;
        s.heap_calls.push_back({0x17E70,s.first_allocation,rewound.value,before,nh.snapshot().frontier});
        exhausted=sequence==std::numeric_limits<std::uint64_t>::max();if(!exhausted)++sequence;
        s.writes={{0x17E90,0x79170,s.columns,4},{0x17E9C,0x79184,s.second_allocation+12u,4},{0x17EA0,0x79160,s.rows,4}};
        s.string_blob=s.second_allocation+12u+static_cast<std::uint32_t>(grid_bytes);
        if(!allocate(12,0x1960C,s.discarded.coordinate))return false;
        s.discarded.bytes.resize(12);s.discarded.known.assign(12,0);
        if(!allocate(s.rows*4u,0x1961C,s.pointers.coordinate))return false;
        s.pointers.bytes.resize(std::size_t(s.rows)*4u);s.pointers.known.assign(s.pointers.bytes.size(),0);
        s.writes.push_back({0x1962C,0x79184,s.pointers.coordinate,4});
        // Original scans every column but only reads/copies the selected one.
        // Closed form skips iterations with no effects; counts remain bounded.
        std::uint64_t owned=a.payload_bytes+12ull+s.pointers.bytes.size();
        if(owned>c.max_owned_bytes)return fail(e,"XSPL native owned byte budget refused");
        const auto source_end=std::uint64_t(s.second_allocation)+s.declared_bytes;
        if(s.selector_read&&s.selector<s.columns&&std::uint64_t(s.pointers.coordinate)<source_end&&
           std::uint64_t(s.pointers.coordinate)+s.pointers.bytes.size()>s.second_allocation)
            return fail(e,"XSPL pointer writes overlap live source: native atomic refusal");
        if(s.selector_read&&s.selector<s.columns)for(std::uint32_t row=0;row<s.rows;++row){
            const auto offset_at=12ull+(std::uint64_t(row)*s.columns+s.selector)*4u;
            const auto relative=std::uint64_t(word(s.source.bytes,static_cast<std::size_t>(offset_at))&0xFFFFFFFEu);
            const auto start=12ull+grid_bytes+relative;
            if(start>s.source.bytes.size()||s.source.bytes.size()-start<2)return fail(e,"XSPL selected UTF16 start outside source");
            auto end=start;for(;;){if(end>s.source.bytes.size()||s.source.bytes.size()-end<2)return fail(e,"XSPL selected UTF16 terminator outside source");
                const bool zero=s.source.bytes[static_cast<std::size_t>(end)]==0&&s.source.bytes[static_cast<std::size_t>(end+1)]==0;end+=2;if(zero)break;}
            const auto length=end-start;if(length>c.max_owned_bytes-owned)return fail(e,"XSPL selected string native byte budget refused");
            XsplRegion text;if(!allocate(static_cast<std::uint32_t>(length),0x19678,text.coordinate))return false;
            if(std::uint64_t(text.coordinate)<source_end&&std::uint64_t(text.coordinate)+length>s.second_allocation)
                return fail(e,"XSPL destination overlaps live source: native atomic refusal");
            text.bytes.assign(s.source.bytes.begin()+static_cast<std::size_t>(start),s.source.bytes.begin()+static_cast<std::size_t>(end));text.known.assign(text.bytes.size(),1);
            for(std::size_t n=0;n<text.bytes.size();n+=2){const auto value=std::uint16_t(text.bytes[n])|(std::uint16_t(text.bytes[n+1])<<8);
                s.writes.push_back({n+2==text.bytes.size()?0x195C4u:0x195ACu,text.coordinate+static_cast<std::uint32_t>(n),static_cast<std::uint32_t>(value),2});}
            const auto at=std::size_t(row)*4u;for(unsigned n=0;n<4;++n){s.pointers.bytes[at+n]=std::uint8_t(text.coordinate>>(8*n));s.pointers.known[at+n]=1;}
            s.writes.push_back({0x19690,s.pointers.coordinate+row*4u,text.coordinate,4});owned+=length;s.strings.push_back(std::move(text));
        }
        s.known=s.handler_returned=true;s.last_sequence=nh.snapshot().last_sequence;s.next_source_address=0x17A1C;
        auto& ar=SelectedWadStreamAccess::state(na);ar.cursor=a.payload_offset+a.payload_bytes;ar.payload_read=true;ar.pending=false;ar.last_sequence=s.last_sequence;ar.next_source_address=0x17A1C;
        SelectedWadStreamAccess::witness(na)=nh;XsplLoadAccess::witness(next)=nh;XsplLoadAccess::image(next)=image;
        static_assert(std::is_nothrow_move_assignable<OwnedSelectedWadStream>::value,"XSPL stream publication must not allocate");
        static_assert(std::is_nothrow_move_assignable<OwnedXsplLoad>::value,"XSPL publication must not allocate");
        heap=nh;archive=std::move(na);out=std::move(next);return true;
    }catch(const std::bad_alloc&){return fail(e,"XSPL native allocation refused before publication");}
}
}
