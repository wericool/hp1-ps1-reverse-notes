#pragma once
#include <cstdint>
#include <memory>
namespace hp1native {
struct NativePacketDrawSnapshot {
    bool loading_candidate=false;
    std::uint64_t device=0;std::uint32_t scene_owner=0;
    unsigned nodes=0,commands=0,primitives=0,triangles=0,textured=0,semi=0,known_pixels=0;
    unsigned draw_index=0;bool gpu_completed=false,whole_frame_completed=false;
    unsigned framebuffer_feedback=0,framebuffer_bit15_pixels=0;
};
class OwnedNativePacketDraw {
    struct State;std::shared_ptr<const State> state_;friend class RendererD3D11;
public:const NativePacketDrawSnapshot& snapshot()const noexcept;
};
}
