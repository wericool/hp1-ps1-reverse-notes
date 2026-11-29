#pragma once
#include <array>
#include <cstdint>
#include <memory>
#include <vector>
namespace hp1native {
class RendererD3D11;
struct NativeFontPaletteSnapshot {
    bool resident=false;
    std::uint64_t identity=0;
    std::uint16_t source_x=0,source_y=0;
    std::uint32_t width=0,height=0;
};
// Immutable native asset texture. Source coordinates are diagnostic layout,
// not a PS1 VRAM/device or SDK execution capability.
class OwnedNativeFontPalette {
    struct State;
    std::shared_ptr<const State> state_;
    friend class RendererD3D11;
public:const NativeFontPaletteSnapshot& snapshot()const noexcept;
};
using NativeFontBitmapSnapshot=NativeFontPaletteSnapshot;
// Immutable packed 4bpp asset words in a native R16_UINT texture.
class OwnedNativeFontBitmap {
    struct State;
    std::shared_ptr<const State> state_;
    friend class RendererD3D11;
public:const NativeFontBitmapSnapshot& snapshot()const noexcept;
};
}
