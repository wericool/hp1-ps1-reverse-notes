#pragma once
#include "front_end_heap.h"
#include <array>
#include <fstream>
#include <vector>
#include <limits>
#include <new>
namespace hp1native {
class RendererD3D11;
struct NativeSourceImageCall {
    bool observed=false;
    std::uint64_t sequence=0;
    // Caller binds the host filename to its original filename argument.
    // This leaf does not prove that the caller entered Main mode8.
    std::string filename;
    std::uint32_t filename_coordinate=0,width=0,height=0,x=0,y=0;
};
struct NativeSourceImageSnapshot {
    bool planned=false,returned=false,gpu_published=false,scratch_rewound=false;
    std::uint64_t sequence=0,heap_generation=0,device=0,fence=0;
    std::uint32_t scratch=0,read_bytes=0,nonzero_pixels=0;
    std::array<std::uint16_t,4> rectangle{};
    std::array<std::uint32_t,8> child_pcs{{0x11c78,0x11c94,0x11ca4,0x11cf4,0x11d00,0x11d08,0x11d10,0x11d18}};
    std::array<std::uint32_t,8> child_targets{{0x10af8,0x107d4,0x10cdc,0x58ddc,0x59088,0x58ddc,0x10cac,0x1082c}};
};
class NativeSourceImageProfile;
class NativeSourceImagePlan {
    NativeSourceImageSnapshot state_;
    OwnedFrontEndHeap after_heap_;
    std::vector<std::uint16_t> words_;
    friend bool plan_native_source_image_11c44(const NativeSourceImageProfile&,const NativeSourceImageCall&,const std::vector<std::uint8_t>&,const OwnedFrontEndHeap&,NativeSourceImagePlan&,std::string&);
    friend class RendererD3D11;
public:
    const NativeSourceImageSnapshot& snapshot()const noexcept{return state_;}
    const std::vector<std::uint16_t>& words()const noexcept{return words_;}
    const OwnedFrontEndHeap& heap_after()const noexcept{return after_heap_;}
};
class NativeSourceImageProfile {
    bool ready_=false;FrontEndHeapProfile heap_;
    friend bool prepare_native_source_image_11c44(const std::filesystem::path&,NativeSourceImageProfile&,std::string&);
    friend bool plan_native_source_image_11c44(const NativeSourceImageProfile&,const NativeSourceImageCall&,const std::vector<std::uint8_t>&,const OwnedFrontEndHeap&,NativeSourceImagePlan&,std::string&);
};
inline bool prepare_native_source_image_11c44(const std::filesystem::path& gam,NativeSourceImageProfile& out,std::string& error){
    NativeSourceImageProfile next;if(!prepare_front_end_heap(gam,next.heap_,error))return false;
    std::ifstream file(gam,std::ios::binary);file.seekg(0x11c44-0xf800);std::uint64_t hash=14695981039346656037ull;
    for(unsigned pc=0x11c44;pc<0x11d4c;++pc){const int c=file.get();if(c<0){error="Source image11C44 truncated";return false;}hash=(hash^std::uint8_t(c))*1099511628211ull;}
    if(hash!=5836131752887779124ull){error="Source image11C44 differs";return false;}
    next.ready_=true;out=next;error.clear();return true;
}
// Whole11C44 scalar/heap/pixel preparation. Archive IO and LoadImage/DrawSync
// execute in RendererD3D11::load_source_image_11c44; this plan alone confers no
// native GPU completion. Unknown/unsupported extents are not silently clipped.
inline bool plan_native_source_image_11c44(const NativeSourceImageProfile& profile,const NativeSourceImageCall& call,
    const std::vector<std::uint8_t>& bytes,const OwnedFrontEndHeap& heap,NativeSourceImagePlan& out,std::string& error){
    const auto& before=heap.snapshot();
    const unsigned width=call.width&65535,height=call.height&65535,x=call.x&65535,y=call.y&65535;
    if(!profile.ready_||!call.observed||!call.sequence||call.sequence==UINT64_MAX||call.sequence<=before.last_sequence||
       !before.known||before.execution_stopped||!width||!height||x+width>1024||y+height>512||
       bytes.size()!=std::uint64_t(width)*height*2){error="Source image11C44 requires current heap, observed call and exact bounded read";return false;}
    try{
        NativeSourceImagePlan next;auto& s=next.state_;s.sequence=call.sequence;s.heap_generation=before.generation;
        s.rectangle={std::uint16_t(x),std::uint16_t(y),std::uint16_t(width),std::uint16_t(height)};s.read_bytes=unsigned(bytes.size());
        auto staged=heap;FrontEndHeapCall alloc;alloc.observed=true;alloc.source_address=0x107d4;alloc.argument=s.read_bytes;
        alloc.generation=before.generation;alloc.sequence=call.sequence;FrontEndHeapResult result;
        if(!execute_front_end_heap(profile.heap_,alloc,staged,result,error))return false;
        s.scratch=result.value;
        if(result.value<before.lower||result.value%4||staged.snapshot().frontier>before.upper||
           std::uint64_t(result.value)+bytes.size()>0x200000){error="Source image11C44 scratch exceeds owned native heap";return false;}
        next.words_.resize(std::size_t(width)*height);
        for(unsigned i=0;i<next.words_.size();++i){auto word=std::uint16_t(unsigned(bytes[2*i])|(unsigned(bytes[2*i+1])<<8));if(word){word|=0x8000;++s.nonzero_pixels;}next.words_[i]=word;}
        // Plan the trailing1082C now, but publish it only after LoadImage,
        // completed DrawSync and host-file close, in original source order.
        alloc.source_address=0x1082c;alloc.argument=s.scratch;alloc.sequence=call.sequence+1;
        if(!execute_front_end_heap(profile.heap_,alloc,staged,result,error)||result.value||staged.snapshot().frontier!=before.frontier){if(error.empty())error="Source image11C44 scratch rewind differs";return false;}
        next.after_heap_=staged;s.planned=true;out=std::move(next);error.clear();return true;
    }catch(const std::bad_alloc&){error="Source image11C44 host allocation refused";return false;}
}
}
