#pragma once
#include <array>
#include <cstdint>
#include <cstring>
namespace hp1native {
// Pure recovered scalar leaf, NOT a source visibility producer/owner. Caller
// must supply admitted current cell/zone/stamp/eye observations. No runtime
// integration or all-cells-visible policy is provided by this research module.
enum class NativeRenderVisibilityBranch { Zone, Cell, Range, Admitted };
struct NativeRenderVisibilityPrefixInput {
    std::uint32_t flags_a0=0;
    bool trop_enabled=false;
    std::uint8_t camera_zone=0,actor_zone=0;
    std::uint16_t current_stamp=0,cell_stamp=0;
    std::array<std::uint32_t,3> position{},eye{};
    std::uint32_t range_word=0;
};
struct NativeRenderVisibilityPrefixPlan {
    NativeRenderVisibilityBranch branch=NativeRenderVisibilityBranch::Cell;
    std::array<std::uint32_t,2> flags_writes{};
};
inline std::int32_t native_visibility_signed(std::uint32_t bits)noexcept{
    std::int32_t value;std::memcpy(&value,&bits,4);return value;
}
// Original23140..231C8: unsigned word arithmetic followed by signed compares.
// Inclusive axis cube, including wrap/negative range. Not length or a frustum.
inline bool native_render_outside_range(const std::array<std::uint32_t,3>& position,
    const std::array<std::uint32_t,3>& eye,std::uint32_t range)noexcept{
    const auto positive=native_visibility_signed(range),negative=native_visibility_signed(0u-range);
    for(unsigned i=0;i<3;++i){const auto delta=native_visibility_signed(position[i]-eye[i]);
        if(positive<delta||delta<negative)return true;}
    return false;
}
// Normal1F7A8..1F8BC uses cached78XYZ; special21E00..21F1C uses actual34XYZ.
// Coordinates are deliberately supplied by caller rather than conflated here.
inline NativeRenderVisibilityPrefixPlan native_render_visibility_prefix(
    const NativeRenderVisibilityPrefixInput& in)noexcept{
    NativeRenderVisibilityPrefixPlan out;out.flags_writes.fill(in.flags_a0|0x800u);
    if(in.trop_enabled&&in.actor_zone!=in.camera_zone){
        out.branch=NativeRenderVisibilityBranch::Zone;out.flags_writes[1]=in.flags_a0|0x8800u;
    }else if(in.cell_stamp!=in.current_stamp){out.branch=NativeRenderVisibilityBranch::Cell;
    }else if(native_render_outside_range(in.position,in.eye,in.range_word+2048u)){
        out.branch=NativeRenderVisibilityBranch::Range;out.flags_writes[1]|=0x8000u;
    }else{out.branch=NativeRenderVisibilityBranch::Admitted;out.flags_writes[1]=in.flags_a0&~0x8800u;}
    return out;
}
// Original1A7E4/1A838/1A83C: wraps as SH, no invented auxiliary-array reset.
inline std::uint16_t native_render_next_cell_stamp(std::uint16_t previous)noexcept{
    return std::uint16_t(std::uint32_t(previous)+1u);
}
// Original21F3C..21F7C consumes ONE process rand observation unconditionally.
// This leaf only plans its effect; it does not own, seed or draw a second RNG.
inline std::uint32_t native_render_tail_word(std::uint32_t previous,
    std::uint32_t word_77610,std::uint16_t observed_random15)noexcept{
    return (observed_random15&1u)&&!word_77610?(previous+1u)&3u:previous;
}
}
