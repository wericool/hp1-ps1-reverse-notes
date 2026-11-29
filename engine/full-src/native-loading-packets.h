#pragma once
#include "native-loading-scene-lease.h"
#include "native-loading-text.h"
namespace hp1native {
struct NativeLoadingPacketsSnapshot {
    bool prepared=false,GPU_completed=false,published=false;
    std::uint64_t device=0,archive=0,lease_revision=0,ordering_revision=0,inputs_revision=0;
    std::uint32_t index=0,base=0,capacity=0,cursor=0,progress=0,progress_writer=0;
    std::uint32_t scene_gate=0,flags=0,cutoff=0;
    unsigned glyphs=0,emitted=0,cache_misses=0,cutoff_bucket=0;
    bool cutoff_applied=false;
};
// A private candidate for140F0→53D70/53CF8,not proof that53E3C selected
// its text branch or that55B84/11630/141C4/GPU/IRQ have run. No fake actor
// ordinal or ordinary13B50 allocation receipt is attached to this owner.
class OwnedNativeLoadingPackets {
    friend class RendererD3D11;
    struct State {
        NativeLoadingPacketsSnapshot snapshot;
        NativeLoadingSceneLease lease;
        NativeOrderingFramePlan ordering;
        NativePacketStorageSnapshot storage;
        NativeFinuStringPlan text;
        std::uint64_t SDK_fence=0,layout_revision=0,process_revision=0;
    };
    std::shared_ptr<const State> state_;
public:
    NativeLoadingPacketsSnapshot snapshot()const noexcept{return state_?state_->snapshot:NativeLoadingPacketsSnapshot{};}
    const NativeOrderingFramePlan* ordering()const noexcept{return state_?&state_->ordering:nullptr;}
    const NativePacketStorageSnapshot* storage()const noexcept{return state_?&state_->storage:nullptr;}
    const NativeFinuStringPlan* text()const noexcept{return state_?&state_->text:nullptr;}
};
}
