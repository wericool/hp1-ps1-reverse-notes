#pragma once
// r607 item 112: shared arithmetic of read-table selectors ported from their original case bodies, so the field services and the
// oracle check (r607-selector112-check) run the SAME code.
#include <cstdint>
#include "native-distance12c.h"
#include "source_angles.h"
namespace hp1native {
// Read selector 158 (0x3D9DC -> 0x454CC(a0, a1)): d = *a0 - *a1 (full words); 5FAB8 = GTE SQR sf=1 on IR1..3 loaded by LWC2
// (IR = int16(d)), MAC = IR^2 >> 12; 5DA54 sqrt(MAC1 + MAC3); 5D734 ratan2(d.y, root); result (angle & 0xFFF) << 12.
inline bool native_selector_pitch158(const NativeDistance12CProfile& roots,const SourceAngleTable& angles,const std::int32_t (&d)[3],std::int32_t& out){
    const auto sqr=[](std::int32_t v){const std::int64_t ir=std::int16_t(std::uint16_t(std::uint32_t(v)));return std::int32_t((ir*ir)>>12);};
    std::int32_t horizontal=0,angle=0;
    if(!native_sqrt_q12_word(roots,std::uint32_t(sqr(d[0]))+std::uint32_t(sqr(d[2])),horizontal)||!source_atan2(angles,d[1],horizontal,angle))return false;
    out=std::int32_t((std::uint32_t(angle)&0xFFFu)<<12);return true;
}
// Read selector 110 (0x3D440): index = (x >> 12) + width * (z >> 12) in 32-bit wrapping arithmetic (SRA, MULT low word, ADDU),
// width = map header +0x10; the byte of the 0x7B5FC table at that index, then << 12.
inline std::uint32_t native_selector_cell_index110(std::uint32_t width,std::int32_t x,std::int32_t z){
    return std::uint32_t(x>>12)+width*std::uint32_t(z>>12);
}
}
