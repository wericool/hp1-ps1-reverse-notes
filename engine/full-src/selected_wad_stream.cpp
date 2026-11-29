#include "selected_wad_stream_detail.h"
#include "front_end_heap_identity.h"
#include <algorithm>
#include <fstream>
#include <limits>
#include <new>
#include <utility>
namespace hp1native {
namespace {
bool fail(std::string& e,const char* message){e=message;return false;}
std::uint32_t word(const std::vector<std::uint8_t>& b,std::size_t at){
    return std::uint32_t(b[at])|std::uint32_t(b[at+1])<<8|
        std::uint32_t(b[at+2])<<16|std::uint32_t(b[at+3])<<24;
}
bool same_heap(const OwnedFrontEndHeap& a,const OwnedFrontEndHeap& b){
    const auto& x=a.snapshot();const auto& y=b.snapshot();
    return x.known&&!x.execution_stopped&&x.generation==y.generation&&x.last_sequence==y.last_sequence&&
        x.lower==y.lower&&x.upper==y.upper&&x.frontier==y.frontier&&shares_front_end_heap_identity(a,b);
}
}
std::uint32_t selected_wad_handler_entry(std::uint32_t tag)noexcept {
    switch(tag){
    case 0x504F5254:return 0x17EB4; // TROP
    case 0x454E4420:return 0x17AE0; // space DNE
    case 0x44505358:return 0x183D8; // XSPD
    case 0x4C505358:return 0x17E54; // XSPL
    case 0x54505358:return 0x180B0; // XSPT
    case 0x53505358:return 0x17F30; // XSPS
    case 0x554E4946:return 0x17B1C; // FINU
    default:return 0x191F4;
    }
}
bool prepare_selected_wad_stream(const std::filesystem::path& gam,SelectedWadStreamProfile& out,std::string& e){
    SelectedWadStreamProfile next;if(!prepare_front_end_heap(gam,next.source_,e))return false;
    next.ready_=true;out=next;return true;
}
bool open_selected_wad_stream(const SelectedWadStreamProfile& p,const std::filesystem::path& file,
    std::uint64_t generation,std::uint64_t sequence,std::uint64_t max_file_bytes,
    const OwnedFrontEndHeap& heap,OwnedSelectedWadStream& out,std::string& e){
    e.clear();const auto& hs=heap.snapshot();const auto& old=out.snapshot();
    if(!SelectedWadStreamAccess::ready(p)||!hs.known||hs.execution_stopped||!generation||generation<=old.generation||
       !sequence||sequence<=hs.last_sequence||sequence<=old.last_sequence||!max_file_bytes)
        return fail(e,"Selected WAD source/current heap/generation/order unavailable");
    try {
        std::ifstream input(file,std::ios::binary|std::ios::ate);const auto size=input.tellg();
        if(size<4||std::uint64_t(size)>max_file_bytes||std::uint64_t(size)>256u*1024u*1024u)
            return fail(e,"Selected WAD file/prefix/modern budget refused");
        std::vector<std::uint8_t> bytes(static_cast<std::size_t>(size));input.seekg(0);
        if(!input.read(reinterpret_cast<char*>(bytes.data()),bytes.size()))return fail(e,"Selected WAD immutable file read failed");
        OwnedSelectedWadStream next;auto& s=SelectedWadStreamAccess::state(next);
        s.known=true;s.generation=generation;s.last_sequence=sequence;s.file_bytes=bytes.size();s.cursor=4;
        s.prefix_word=word(bytes,0);s.termination_word=0;s.next_source_address=0x17A1C;
        SelectedWadStreamAccess::image(next)=std::make_shared<const std::vector<std::uint8_t>>(std::move(bytes));
        SelectedWadStreamAccess::witness(next)=heap;
        static_assert(noexcept(out=std::move(next)),"Archive publication must not throw");
        out=std::move(next);return true;
    }catch(const std::bad_alloc&){return fail(e,"Selected WAD owned file allocation refused");}
}
bool dispatch_selected_wad_section(const SelectedWadStreamProfile& p,std::uint64_t sequence,
    const OwnedFrontEndHeap& heap,OwnedSelectedWadStream& out,std::string& e){
    e.clear();const auto& old=out.snapshot();const auto& bytes=SelectedWadStreamAccess::image(out);
    if(!SelectedWadStreamAccess::ready(p)||!old.known||old.pending||old.next_source_address!=0x17A1C||!bytes||
       !sequence||sequence<=old.last_sequence||sequence<=heap.snapshot().last_sequence||
       !same_heap(heap,SelectedWadStreamAccess::witness(out)))
        return fail(e,"Selected WAD dispatch phase/current heap/order unavailable");
    auto next=old;
    if(old.termination_word){next.next_source_address=0x19238;next.last_sequence=sequence;
        SelectedWadStreamAccess::state(out)=next;return true;}
    if(old.cursor>bytes->size()||bytes->size()-old.cursor<8)return fail(e,"Selected WAD next8-byte header truncated");
    next.header_offset=old.cursor;next.tag_word=word(*bytes,static_cast<std::size_t>(old.cursor));
    next.payload_bytes=word(*bytes,static_cast<std::size_t>(old.cursor+4));next.cursor=old.cursor+8;
    next.payload_offset=next.cursor;next.next_source_address=selected_wad_handler_entry(next.tag_word);
    next.pending=true;next.payload_read=false;next.tpsx_generation=0;next.tpsx_chunk_base=0;next.last_sequence=sequence;
    SelectedWadStreamAccess::state(out)=next;return true;
}
bool complete_selected_wad_tpsx(const SelectedWadStreamProfile& p,std::uint64_t sequence,
    const OwnedFrontEndHeap& heap,const OwnedTpsxLoadPrefix& context,OwnedSelectedWadStream& out,std::string& e){
    e.clear();const auto& old=out.snapshot();const auto& t=context.snapshot();const auto& bytes=SelectedWadStreamAccess::image(out);
    if(!SelectedWadStreamAccess::ready(p)||!old.known||!old.pending||!old.payload_read||old.tag_word!=0x54505358||
       old.next_source_address!=0x180B0||!bytes||!t.known||t.next_source_address!=0x17A1C||
       t.generation!=old.tpsx_generation||t.chunk_base!=old.tpsx_chunk_base||t.declared_bytes!=old.payload_bytes||
       !sequence||sequence<=old.last_sequence||sequence<=t.last_sequence||sequence<=heap.snapshot().last_sequence||
       !same_heap(heap,SelectedWadStreamAccess::witness(context))||
       !shares_front_end_heap_identity(heap,SelectedWadStreamAccess::witness(out))||
       old.payload_offset>bytes->size()||old.payload_bytes>bytes->size()-old.payload_offset||
       t.bytes.size()!=old.payload_bytes||!std::equal(t.bytes.begin(),t.bytes.end(),bytes->begin()+static_cast<std::size_t>(old.payload_offset)))
        return fail(e,"Selected WAD actual completed TPSX/current byte/heap ownership unavailable");
    auto next=old;next.pending=false;next.last_sequence=sequence;next.next_source_address=0x17A1C;
    SelectedWadStreamAccess::state(out)=next;SelectedWadStreamAccess::witness(out)=heap;return true;
}
}
