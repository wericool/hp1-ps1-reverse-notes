#pragma once
#include <cstdint>
#include <memory>
namespace hp1native {
class RendererD3D11;
struct NativeTpsxGpuSnapshot {
    bool resident=false;
    std::uint64_t identity=0,fingerprint=0;
    std::uint32_t rows=0,width_words=0,height=0,stored_descriptors=0;
    std::uint32_t page_bytes=0,known_bytes=0;
};
// Immutable level-asset GPU resources, not a PS1 VRAM/device abstraction.
// Only the native renderer can publish a live capability. Snapshot copies
// cannot create one; actual resources stay alive while a capability is held.
class OwnedNativeTpsxGpuImage {
    struct State;
    std::shared_ptr<const State> state_;
    friend class RendererD3D11;
public:
    const NativeTpsxGpuSnapshot& snapshot()const noexcept;
};
}
