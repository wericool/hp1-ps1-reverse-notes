#pragma once
#include "native-actor-82-field.h"
namespace hp1native {
inline bool native_read_save6f(const NativeActorCameraBindProfile& source,const SelectedProgressImage& raw,std::uint32_t offset,std::uint32_t& out){
    if(!source.ready()||!raw.observed||!raw.generation||offset!=0x560)return false;
    std::uint32_t value=0;
    for(unsigned b=0;b<4;++b){if(!raw.primary_known[offset+b])return false;value|=std::uint32_t(raw.primary[offset+b])<<(8*b);}
    out=value;return true;
}
}
