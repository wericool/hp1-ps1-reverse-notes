#pragma once
#include "camera_pose.h"
namespace hp1native {
// Exact397BC/397F4 index bits: source SRA/mask, cosine phase+1024.
// Low12 bits of angle>>12 are identical for signed/unsigned shift.
inline bool read_native_source_trigonometry(void* user,std::int32_t angle,bool cosine,std::int32_t& out){
    if(!user){return false;}const auto& tables=*static_cast<const SourceCameraTables*>(user);
    if(!tables.ready){return false;}
    const auto index=((std::uint32_t(angle)>>12)+(cosine?1024u:0u))&4095u;
    out=tables.eye_sine[index];return true;
}
}
