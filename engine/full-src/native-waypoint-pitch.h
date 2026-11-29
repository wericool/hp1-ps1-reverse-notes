#pragma once
#include "native-distance12c.h"
#include "source_angles.h"
namespace hp1native {
// Original45548 ->5FAB8: lwc2 sign-extends each LOW16 word into IR, SQR sf1
// writes MAC=(IR*IR)>>12. Only MAC1+MAC3 feed5DA54; atan2 uses FULL deltaY.
// GTE arithmetic follows psx-spx SQR(sf), not a hardware capture.
inline bool native_waypoint_pitch(const SourceAngleTable& angles,const NativeDistance12CProfile& roots,
    const std::array<std::int32_t,3>& delta,std::int32_t& out){
    const auto square=[](std::int32_t word){const auto low=std::uint32_t(word)&65535u;const std::int64_t v=low<32768u?std::int64_t(low):std::int64_t(low)-65536;return std::uint32_t((v*v)>>12);};
    std::int32_t horizontal=0,angle=0;
    if(!native_sqrt_q12_word(roots,square(delta[0])+square(delta[2]),horizontal)||!source_atan2(angles,delta[1],horizontal,angle)){return false;}
    const auto raw=(std::uint32_t(angle)&4095u)<<12;std::memcpy(&out,&raw,4);return true;
}
}
