#pragma once
#include "finu_load_prefix.h"
#include <fstream>
namespace hp1native {
inline bool birth_native_story_mesh(const std::filesystem::path& gam,const FrontEndHeapProfile& source,
    std::uint64_t sequence,OwnedFrontEndHeap& owner,FinuRegion& vectors,FinuRegion& projected,std::string& error){
    constexpr std::array<std::uint32_t,11> program{{0x27bdffe8,0xafbf0010,0x0c0041f5,0x24040288,0xaf8218dc,
        0x0c0041f5,0x240403cc,0x8fbf0010,0xaf8218e0,0x03e00008,0x27bd0018}};
    std::ifstream file(gam,std::ios::binary);file.seekg(0x15cbc-0xf800);
    for(const auto word:program)for(unsigned j=0;j<4;++j)if(file.get()!=int((word>>(8*j))&255)){
        error="15CBC source program differs";return false;
    }
    if(!sequence||sequence>=UINT64_MAX-1||sequence<=owner.snapshot().last_sequence){
        error="15CBC allocation sequence stale";return false;
    }
    auto heap=owner;std::array<FinuRegion,2> buffers;constexpr std::array<unsigned,2> sizes{{0x288,0x3cc}};
    for(unsigned j=0;j<2;++j){
        FrontEndHeapCall call;call.observed=true;call.source_address=0x107d4;call.argument=sizes[j];
        call.generation=heap.snapshot().generation;call.sequence=sequence+j;FrontEndHeapResult allocation;
        if(!execute_front_end_heap(source,call,heap,allocation,error))return false;
        if(allocation.division_break||allocation.value<heap.snapshot().lower||
           std::uint64_t(allocation.value)+sizes[j]>heap.snapshot().upper){error="15CBC buffer outside source heap";return false;}
        buffers[j].coordinate=allocation.value;buffers[j].bytes.resize(sizes[j]);buffers[j].known.assign(sizes[j],0);
    }
    owner=std::move(heap);vectors=std::move(buffers[0]);projected=std::move(buffers[1]);error.clear();return true;
}
}
