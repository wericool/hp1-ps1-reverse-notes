#pragma once
#include "particle_boot.h"
#include "native-source-projection.h"
namespace hp1native {
struct NativeParticleTrail {
    std::array<std::array<std::int16_t,2>,2> xy{};
    std::array<std::uint8_t,3> colour{};
    std::uint16_t depth=0;
    bool visible=false,screen=false,semi=false;
};
// Original50058..50580 emits a LINE_F2 before continuing to the independent
// particle body. World near rejection skips this line, not the body.
inline bool prepare_native_particle_trail(const ParticleLiveRecord& record,
    const NativeSourceProjection& camera,NativeParticleTrail& out,std::string& error){
    using namespace native_cell_detail;
    const auto get=[&](unsigned at,unsigned count,std::uint32_t& value){
        value=0;if(at>68||count>68-at)return false;
        for(unsigned i=0;i<count;++i){if(!record.known.test(at+i))return false;value|=std::uint32_t(record.bytes[at+i])<<(8*i);}
        return true;
    };
    std::uint32_t flags=0;
    if(!get(0x14,4,flags)){error="Particle trail flags unknown";return false;}
    NativeParticleTrail next;
    if(!(flags&0x20000u)){out=next;error.clear();return true;}
    next.screen=(flags&0x10000u)!=0;next.semi=!(flags&0x1000000u);
    std::array<std::uint32_t,3> position{},previous{};
    for(unsigned k=0;k<3;++k){std::uint32_t velocity=0;
        if(!get(0x18+4*k,4,position[k])||!get(0x28+2*k,2,velocity)){
            error="Particle trail position or velocity unknown";return false;}
        const auto delta=std::uint32_t(std::int32_t(s16(velocity)));
        previous[k]=position[k]-((flags&0x10000000u)?delta*2u:delta);
    }
    if(next.screen){
        for(unsigned c=0;c<2;++c){const auto& p=c?previous:position;
            next.xy[c]={s16(sar(p[0],9)+256),s16(128u-sar(p[1],10))};}
    }else{
        unsigned depth=0;
        for(unsigned c=0;c<2;++c){auto local=camera;
            local.translation=translated(camera.rotation,camera.translation,c?previous:position);
            const auto p=project_native_source_point(local,{0,0,0});
            depth+=p.depth;const auto y=std::uint32_t(std::int32_t(p.y));
            next.xy[c]={p.x,s16(sar(y,1)+sar(y,3))};
        }
        next.depth=std::uint16_t(depth>>1);
        if(next.depth<256){out=next;error.clear();return true;}
    }
    for(unsigned c=0;c<3;++c){std::uint32_t value=0;
        if(!get(0x31+c,1,value)){error="Particle trail colour unknown";return false;}
        next.colour[c]=std::uint8_t(value);
    }
    next.visible=true;out=next;error.clear();return true;
}
}
