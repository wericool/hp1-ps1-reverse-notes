#pragma once
#include <cstdint>
namespace hp1native {
// Source 0x4D0EC: distance attenuation then angular pan on a 44-byte request.
// In/out words are request+0x14 (left) and request+0x18 (right); inputs request+0x20
// (near), request+0x24 (far), distance (a1) and signed angle (a2). Pure leaf: no RAM
// beyond those words. MIPS MULT keeps LO (low 32 bits), SRA 10 is arithmetic.
struct NativeSoundPanVolume {std::uint32_t left=0,right=0;};
inline std::uint32_t native_pan_mult_sra10(std::uint32_t a,std::uint32_t b){
    const auto lo=std::uint32_t(std::int64_t(std::int32_t(a))*std::int64_t(std::int32_t(b)));
    return std::uint32_t(std::int32_t(lo)>>10);
}
inline NativeSoundPanVolume native_sound_pan_volume(std::uint32_t left,std::uint32_t right,std::uint32_t nearWord,std::uint32_t farWord,
    std::uint32_t distance,std::int32_t angle){
    (void)left;(void)right; // both words are overwritten before any read
    NativeSoundPanVolume v;
    if(farWord<distance){v.left=v.right=0;}
    else if(distance<nearWord){v.left=v.right=127;}
    else{
        const auto span=farWord-nearWord;
        if(!span){v.left=v.right=127;}
        else{const auto remaining=farWord-distance;const std::uint32_t scaled=(remaining<<7)-remaining;v.left=v.right=scaled/span;}
    }
    if(!angle)return v;
    const auto a=std::uint32_t(angle);
    switch(angle>>10){ // MIPS SRA
    case 0:v.right=native_pan_mult_sra10(v.right,1024u-a);break;
    case 1:{const auto oldLeft=v.left;v.right=native_pan_mult_sra10(v.right,a-1024u);v.left=0u-oldLeft;break;}
    case 2:{const auto oldRight=v.right;v.left=native_pan_mult_sra10(v.left,3072u-a);v.right=0u-oldRight;break;}
    default:v.left=native_pan_mult_sra10(v.left,a-3072u);break;
    }
    return v;
}
}
