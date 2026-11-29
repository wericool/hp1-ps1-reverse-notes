#pragma once
#include <cstdint>
namespace hp1native {
// Source4D7CC..4D96C, original3879C-clamped input domain only.
// Signed MULT hi/lo concatenation then logical shift reproduces low32 floor.
inline bool native_sound_pitch_factor(std::int32_t pitch,std::uint32_t& out){
    if(pitch<-40960||pitch>40960)return false;
    if(!pitch){out=4096;return true;}
    const auto mul=[](std::uint32_t a,std::uint32_t b){
        const auto signedWord=[](std::uint32_t bits){return bits<0x80000000u?std::int64_t(bits):std::int64_t(bits)-0x100000000ll;};
        const auto product=signedWord(a)*signedWord(b);
        return std::uint32_t(std::uint64_t(product)>>12);
    };
    const auto x=pitch<0?0u-std::uint32_t(pitch):std::uint32_t(pitch);
    const auto square=mul(x,x),cube=mul(x,square);
    const auto polynomial=4096u+mul(x,2839)+mul(square,984)+mul(cube,227);
    // Positive denominator is proven for every admitted3879C-clamped integer.
    if(!polynomial||polynomial>0x7fffffffu)return false;
    out=pitch<0?(1048576u/polynomial)<<4:polynomial;return true;
}
}
