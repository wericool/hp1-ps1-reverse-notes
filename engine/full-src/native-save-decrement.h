#pragma once
#include "native-save-word6f.h"
namespace hp1native {
// Opcode48/3EBA0 on the canonical address issued for field156 (primary+3E4).
// Source raw32 wrapping arithmetic. Same selected image; unknown bytes refuse.
inline bool native_decrement_save_q12(const NativeActorCameraBindProfile& source,
    SelectedProgressImage& raw,std::uint32_t offset){
    // r607 item 169: + 0x3D8 (0x0B selector 114 = 0x827F8, house points): T1L2M001 PointDeductor (script 64 word 26) 0x48 = 3EBA0 lw/addiu -4096/sw.
    if(!source.ready()||!raw.observed||!raw.generation||(offset!=0x3e4&&offset!=0x3d8))return false;
    std::uint32_t value=0;
    for(unsigned i=0;i<4;++i){if(!raw.primary_known[offset+i])return false;value|=std::uint32_t(raw.primary[offset+i])<<(8*i);}
    value-=4096u;
    for(unsigned i=0;i<4;++i)raw.primary[offset+i]=std::uint8_t(value>>(8*i));
    return true;
}
}
