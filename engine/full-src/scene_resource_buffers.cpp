#include "scene_resource_buffers.h"
#include "front_end_heap_identity.h"
#include <limits>
#include <new>
namespace hp1native {
struct SceneResourceBufferAccess {
    static bool ready(const SceneResourceBufferProfile& p){return p.ready_;}
    static const auto& heap(const SceneResourceBufferProfile& p){return p.heap_;}
    static auto& state(OwnedSceneResourceBuffers& b){return b.state_;}
    static auto& witness(OwnedSceneResourceBuffers& b){return b.heap_witness_;}
};
namespace {bool fail(std::string& e,const char* s){e=s;return false;}
bool backing(std::uint32_t a){const auto segment=a&0xE0000000u;return a&&(a&3u)==0&&
    (segment==0||segment==0x80000000u||segment==0xA0000000u)&&std::uint64_t(a&0x1FFFFFFFu)+0x1C70<=0x200000;}}
bool prepare_scene_resource_buffers(const std::filesystem::path& gam,SceneResourceBufferProfile& out,std::string& error){
    SceneResourceBufferProfile next;if(!prepare_front_end_heap(gam,next.heap_,error)){return false;}next.ready_=true;out=next;return true;
}
bool initialize_scene_resource_buffers(const SceneResourceBufferProfile& p,const SceneResourceBufferCall& c,
    OwnedFrontEndHeap& heap,OwnedSceneResourceBuffers& buffers,std::string& error){
    error.clear();const auto& hs=heap.snapshot();const auto& old=buffers.snapshot();
    if(!SceneResourceBufferAccess::ready(p)||!c.observed||c.source_address!=0x467DC||c.caller_address!=0x10068||
        !hs.known||hs.execution_stopped||!c.generation||c.generation<=old.generation||c.heap_generation!=hs.generation||
        !c.sequence||c.sequence<=hs.last_sequence||c.sequence<=old.last_sequence||c.sequence==std::numeric_limits<std::uint64_t>::max()){
        return fail(error,"Scene packet buffer source/caller/heap/order unavailable");}
    try{
        auto next_heap=heap;SceneResourceBufferSnapshot next;next.generation=c.generation;next.heap_generation=c.heap_generation;
        FrontEndHeapCall call;call.observed=true;call.source_address=0x107D4;call.argument=0x1C70;call.generation=c.heap_generation;
        for(unsigned i=0;i<2;++i){call.sequence=c.sequence+i;FrontEndHeapResult allocated;
            if(!execute_front_end_heap(SceneResourceBufferAccess::heap(p),call,next_heap,allocated,error)){return false;}
            if(!backing(allocated.value)){return fail(error,"Scene packet buffer RAM/NULL: modern atomic refusal");}
            auto& buffer=next.buffers[i];buffer.coordinate=allocated.value;buffer.bytes.resize(0x1C70);buffer.known.resize(0x1C70);
        }
        next.known=true;next.last_sequence=c.sequence+1;next.next_caller_address=0x10070;
        SceneResourceBufferAccess::witness(buffers)=next_heap;heap=std::move(next_heap);SceneResourceBufferAccess::state(buffers)=std::move(next);return true;
    }catch(const std::bad_alloc&){return fail(error,"Scene packet buffer host allocation refused");}
}
bool scene_resource_buffers_belong_to_heap(const OwnedSceneResourceBuffers& buffers,const OwnedFrontEndHeap& heap)noexcept{
 const auto& b=buffers.state_;const auto& h=heap.snapshot();return b.known&&h.known&&!h.execution_stopped&&b.heap_generation==h.generation&&h.last_sequence>=b.last_sequence&&shares_front_end_heap_identity(buffers.heap_witness_,heap)&&std::uint64_t(b.buffers[1].coordinate)+0x1c70<=h.frontier;
}

}
