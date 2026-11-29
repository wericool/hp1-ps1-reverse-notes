#pragma once
#include "native-cell-visibility.h"
namespace hp1native {
struct NativeSourceProjection {
    std::array<std::int16_t,9> rotation{};
    std::array<std::uint32_t,3> translation{};
    std::uint16_t focal=0;
    std::int32_t offset_x=0,offset_y=0; // original signed16.16 offsets
};
struct NativeSourceProjectedPoint {
    std::int16_t x=0,y=0;
    std::uint16_t depth=0;
    std::uint32_t factor=0;
};
// Source projection uses the PS1 reciprocal rounding. This scalar number
// function has no CPU/COP2 registers, instruction dispatcher or emulated state.
inline std::uint32_t native_source_projection_factor(std::uint16_t focal,std::uint16_t depth){
    if(std::uint32_t(depth)*2<=focal)return 131071;
    unsigned shift=0;for(auto n=std::uint32_t(depth);n<32768;n<<=1){++shift;}
    const auto denominator=std::uint32_t(depth)<<shift,numerator=std::uint32_t(focal)<<shift;
    const auto index=((denominator&32767)+64)>>7;
    // Closed-form normalized reciprocal seed; last table entry clamps to0.
    const auto seed=std::max(0,int((262144u/(256+index)+1)/2)-257)+257;
    const auto error=(std::int64_t(denominator)*-seed+128);
    const auto floor8=[](std::int64_t v){return v>=0?v/256:-((-v+255)/256);};
    const auto refined=floor8(std::int64_t(seed)*(131072+floor8(error))+128);
    const auto result=(std::uint64_t(numerator)*std::uint64_t(refined)+32768)>>16;
    return std::uint32_t(std::min<std::uint64_t>(131071,result));
}
// Consumed RTPS(sf12,lm0) results only: signed screen XY and unsigned depth.
// MAC/IR/FLAG scratch and the old depth FIFO are not part of the game port API.
inline NativeSourceProjectedPoint project_native_source_point(const NativeSourceProjection& in,
    const std::array<std::int16_t,3>& point){
    using namespace native_cell_detail;
    std::array<std::int32_t,3> transformed;
    for(unsigned row=0;row<3;++row){std::int64_t sum=std::int64_t(s32(in.translation[row]))*4096;
        for(unsigned col=0;col<3;++col)sum+=std::int64_t(in.rotation[3*row+col])*point[col];
        // Intermediate44-bit wrapping changes sf12 by a multiple of2^32;
        // source consumes the signed low32 MAC before IR/depth clamping.
        transformed[row]=s32(std::uint32_t(floor12(sum)));}
    NativeSourceProjectedPoint out;out.depth=std::uint16_t(std::max(0,std::min(65535,transformed[2])));
    out.factor=native_source_projection_factor(in.focal,out.depth);
    const auto screen=[&](unsigned axis,std::int32_t offset){
        const auto ir=std::max(-32768,std::min(32767,transformed[axis]));
        const auto raw=std::int64_t(offset)+std::int64_t(ir)*out.factor;
        const auto pixel=raw>=0?raw/65536:-((-raw+65535)/65536);
        return std::int16_t(std::max<std::int64_t>(-1024,std::min<std::int64_t>(1023,pixel)));};
    out.x=screen(0,in.offset_x);out.y=screen(1,in.offset_y);return out;
}
// Original1B3BC..1B404. Signed16 screen extraction has the same six mask bits
// as the source's unsigned-half/sign-bit implementation. Comparisons inclusive
// at X0..511/Y0..409/Z512..far_clip. Source ANDs masks across nine bbox points.
inline std::uint32_t native_source_cell_clip_mask(const NativeSourceProjectedPoint& p,std::uint32_t far_clip){
    return(p.x>511?1u:0u)|(p.x<0?2u:0u)|(p.y>409?4u:0u)|(p.y<0?8u:0u)|
        (p.depth<512?16u:0u)|(native_cell_detail::s32(far_clip)<p.depth?32u:0u);
}
}
