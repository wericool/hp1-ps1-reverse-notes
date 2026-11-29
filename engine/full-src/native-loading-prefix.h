#pragma once
#include "native-graphics-game-frame.h"
#include <memory>
namespace hp1native {
class RendererD3D11;
struct NativeLoadingPrefixSnapshot {
    bool gpu_completed=false,published=false;
    std::uint64_t device=0,fence=0,layout_revision=0,ordering_revision=0,ordinary_frames=0;
    unsigned display_index=0,ordering_index=0,known_pixels=0;
};
// Immutable private11630 candidate. Preparing it cannot publish a loading IRQ,
// alter live display/OT/SDK,clear VRAM or manufacture a completed game frame.
// A future live loading caller must supply its own loader/FINU/arena lifetime.
class OwnedNativeLoadingPrefix {
    struct State;std::shared_ptr<const State> state_;
    friend class RendererD3D11;
public:
    const NativeLoadingPrefixSnapshot& snapshot()const noexcept;
    const NativeGraphicsGameFramePlan* plan()const noexcept;
};
}
