#pragma once
#include "particle-point-kernel.h"
namespace hp1native {
// Original4E430..4E5AC, before its call to the existing4E0E8 pool/record path.
// Actor+40 is copied by the original but not consumed by4E0E8/4DBC8's final
// output. Only the three known XYZ words participate in this scalar result.
inline bool plan_particle_actor_point(const ParticlePointBytes& payload,
    const std::array<std::uint32_t,3>& actor,NativeRandomState& random,
    std::array<std::uint32_t,3>& point){
    auto next=random;auto out=actor;bool valid=true;
    const auto read=[&](unsigned at,unsigned count){
        std::uint32_t value=0;
        for(unsigned i=0;i<count;++i){valid=payload.known.test(at+i)&&valid;value|=std::uint32_t(payload.bytes[at+i])<<(8*i);}
        return value;
    };
    const bool spread=(read(64,4)&0x80000000u)!=0;
    for(unsigned axis=0;axis<3;++axis){
        const auto half=read(8+2*axis,2);
        const auto offset=std::int32_t(half)-((half&0x8000u)?65536:0);
        out[axis]+=std::uint32_t(offset); // wrapped source ADDU, no SH narrowing
        if(spread){
            const auto width=read(14+2*axis,2);
            if(width){std::uint32_t value=0;if(!next_native_random15(next,value))return false;out[axis]+=value%width;}
        }
    }
    if(!valid)return false;
    point=out;random=next;return true;
}
}
