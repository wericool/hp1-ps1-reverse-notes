#pragma once
#include "front_end_heap.h"
#include "native-scene-reuse.h"

namespace hp1native {
bool shares_front_end_heap_identity(const OwnedFrontEndHeap&,const OwnedFrontEndHeap&) noexcept;
struct NativeSceneHeapBoundarySnapshot {
    bool captured=false,reclaimed=false;
    // This is the actual native bootstrap layout's observed boundary. It
    // qualifies106E4/106EC and10054/10058, not all of10604/106CC/10044.
    bool native_boot_layout_policy=true,whole_original_boot_qualified=false;
    std::uint32_t saved_frontier=0,frontier_before_reclaim=0;
    std::uint64_t generation=0,capture_sequence=0,reclaim_sequence=0;
    std::uint32_t capture_pc=0,reclaim_pc=0;
    bool reclaim_mode_known=false;
    std::uint32_t reclaim_mode=0;
};
class OwnedNativeSceneHeapBoundary {
    NativeSceneHeapBoundarySnapshot state_;
    OwnedFrontEndHeap witness_; // immutable identity/descriptor witness, not a second live allocator
    friend bool capture_native_scene_heap_boundary(const FrontEndHeapProfile&,std::uint64_t,OwnedFrontEndHeap&,OwnedNativeSceneHeapBoundary&,std::string&);
    friend bool reclaim_native_scene_heap_boundary(const FrontEndHeapProfile&,const NativeSceneReuseProfile&,std::uint64_t,OwnedFrontEndHeap&,OwnedNativeSceneHeapBoundary&,std::string&);
    friend bool reclaim_native_scene_heap_boundary(const FrontEndHeapProfile&,const NativeSceneReuseProfile&,const NativeSceneReuseState&,std::uint64_t,OwnedFrontEndHeap&,OwnedNativeSceneHeapBoundary&,std::string&);
    friend bool inherit_native_scene_heap_boundary(const OwnedNativeSceneHeapBoundary&,const OwnedFrontEndHeap&,OwnedNativeSceneHeapBoundary&,std::string&);
public:
    const NativeSceneHeapBoundarySnapshot& snapshot()const noexcept{return state_;}
};
// Native owner handoff after a real10058 reclaim. Preserve the original
//106EC capture rather than replaying the boot getter/save for every scene.
// This rearms only the next native reclaim receipt; no source RAM is written.
inline bool inherit_native_scene_heap_boundary(const OwnedNativeSceneHeapBoundary& old,
    const OwnedFrontEndHeap& heap,OwnedNativeSceneHeapBoundary& out,std::string& error){
    const auto& saved=old.state_;const auto& current=heap.snapshot();
    if(&old==&out||out.state_.captured||!saved.captured||!saved.reclaimed||
       !current.known||current.execution_stopped||current.generation!=saved.generation||
       current.frontier!=saved.saved_frontier||current.last_sequence<saved.reclaim_sequence||
       !shares_front_end_heap_identity(heap,old.witness_)){
        error="Scene heap inheritance requires actual same-heap completed reclaim and unused owner";return false;
    }
    auto next=old;next.state_.reclaimed=false;next.state_.frontier_before_reclaim=0;
    next.state_.reclaim_sequence=0;next.state_.reclaim_pc=0;
    next.state_.reclaim_mode_known=false;next.state_.reclaim_mode=0;
    out=std::move(next);error.clear();return true;
}
// Source106E4->10804 and106EC's save. There is no caller-selected frontier.
inline bool capture_native_scene_heap_boundary(const FrontEndHeapProfile& profile,std::uint64_t sequence,
    OwnedFrontEndHeap& heap,OwnedNativeSceneHeapBoundary& out,std::string& error){
    if(out.state_.captured||!heap.snapshot().known||heap.snapshot().execution_stopped||
       sequence<=heap.snapshot().last_sequence){error="Scene heap boundary needs actual fresh native bootstrap/current heap";return false;}
    auto staged=heap;FrontEndHeapCall call;call.observed=true;call.source_address=0x10804;
    call.generation=heap.snapshot().generation;call.sequence=sequence;FrontEndHeapResult read;
    if(!execute_front_end_heap(profile,call,staged,read,error))return false;
    if(read.value<staged.snapshot().lower||read.value>staged.snapshot().upper){error="Observed boot heap boundary outside owned descriptor";return false;}
    NativeSceneHeapBoundarySnapshot next;next.captured=true;next.saved_frontier=read.value;next.generation=call.generation;
    next.capture_sequence=sequence;next.capture_pc=0x106ec;
    out.witness_=staged;out.state_=next;heap=std::move(staged);error.clear();return true;
}
// Fresh10044/10054/10058 branch for the actual caller mode, on the SAME heap.
// Actual GPU/audio/actor quiescence is enforced by the private live caller.
inline bool reclaim_native_scene_heap_boundary(const FrontEndHeapProfile& profile,const NativeSceneReuseProfile& reuse,
    const NativeSceneReuseState& current,std::uint64_t sequence,OwnedFrontEndHeap& heap,OwnedNativeSceneHeapBoundary& boundary,std::string& error){
    const auto& before=heap.snapshot();const auto& saved=boundary.state_;const auto& witness=boundary.witness_.snapshot();
    if(!saved.captured||saved.reclaimed||!shares_front_end_heap_identity(heap,boundary.witness_)||!before.known||before.execution_stopped||
       before.generation!=saved.generation||before.lower!=witness.lower||before.upper!=witness.upper||
       before.frontier<saved.saved_frontier||sequence<=before.last_sequence||sequence<=saved.capture_sequence){
        error="Scene heap reclaim has foreign/stale/already reclaimed boot boundary";return false;
    }
    NativeSceneReuseState after;NativeSceneReuseReceipt probe;
    if(!probe_native_scene_reuse(reuse,current,after,probe,error))return false;
    if(probe.reuses_scene){error="Heap reset refused on actual retained-scene branch";return false;}
    auto staged=heap;FrontEndHeapCall call;call.observed=true;call.source_address=0x1082c;call.argument=saved.saved_frontier;
    call.generation=before.generation;call.sequence=sequence;FrontEndHeapResult result;
    if(!execute_front_end_heap(profile,call,staged,result,error)||result.value||staged.snapshot().frontier!=saved.saved_frontier){
        if(error.empty())error="Original10058 heap setter rejected actual saved boot boundary";
        return false;
    }
    auto next=saved;next.reclaimed=true;next.frontier_before_reclaim=before.frontier;next.reclaim_sequence=sequence;next.reclaim_pc=0x10058;
    next.reclaim_mode_known=true;next.reclaim_mode=current.mode;
    heap=std::move(staged);boundary.state_=next;error.clear();return true;
}
// Compatibility for historical mode3 research callers. Live callers pass
// their current mode explicitly; this overload must never stand in for8.
inline bool reclaim_native_scene_heap_boundary(const FrontEndHeapProfile& profile,const NativeSceneReuseProfile& reuse,
    std::uint64_t sequence,OwnedFrontEndHeap& heap,OwnedNativeSceneHeapBoundary& boundary,std::string& error){
    NativeSceneReuseState mode;mode.mode_known=true;mode.mode=3;
    return reclaim_native_scene_heap_boundary(profile,reuse,mode,sequence,heap,boundary,error);
}
}
