#pragma once
#include "particle_boot.h"
#include "native-source-projection.h"
#include "native-particle-xz.h"
#include "camera_pose.h"
#include "tpsx_image.h"
namespace hp1native {
struct NativeParticleSprite {
    std::array<std::array<std::int16_t,2>,4> xy{};
    std::array<std::uint8_t,3> colour{};
    std::uint16_t texture=0,depth=0;
    unsigned blend=0;bool semi=false,screen=false,visible=false,untextured=false;
    bool writes_blend=true,inherits_blend=false;
};
inline bool resolve_native_particle_blend(NativeParticleSprite& sprite,bool& known,unsigned& mode,std::string& error){
    if(sprite.writes_blend){if(sprite.blend>3){error="Particle explicit blend outside source domain";return false;}known=true;mode=sprite.blend;}
    else if(sprite.inherits_blend){if(!known){error="Particle inherited draw mode has no preceding explicit command";return false;}sprite.blend=mode;}
    error.clear();return true;
}
// Source 50C24..51984 billboard branch. Logical source XY is retained; the
// client/aspect conversion and drawing belong to the Windows renderer.
inline bool prepare_native_particle_sprite(const ParticleLiveRecord& record,const TpsxImage& image,
    const SourceCameraTables& tables,const NativeSourceProjection& camera,NativeParticleSprite& out,std::string& error){
    using namespace native_cell_detail;
    const auto fail=[&](const char* text){error=text;return false;};
    const auto get=[&](unsigned at,unsigned count,std::uint32_t& value){value=0;if(at>68||count>68-at)return false;for(unsigned i=0;i<count;++i){if(!record.known.test(at+i))return false;value|=std::uint32_t(record.bytes[at+i])<<(8*i);}return true;};
    std::uint32_t flags=0,frame=0,size=0,angle=0,texture=0;std::array<std::uint32_t,3> position{};
    if(!get(0x14,4,flags))return fail("Particle sprite flags unknown");
    const auto half=[](std::uint32_t v){return native_frustum_detail::s16(v);};
    if(flags&0x4000u){
        NativeParticleSprite next;next.untextured=true;next.screen=(flags&0x10000u)!=0;next.semi=!(flags&0x1000000u);
        if(!get(0x38,2,size))return fail("Untextured particle size unknown");
        for(unsigned c=0;c<(next.screen?2u:3u);++c)if(!get(0x18+4*c,4,position[c]))return fail("Untextured particle position unknown");
        std::int16_t x=0,y=0;
        if(next.screen){x=half(sar(position[0],9)+256);auto t=s32(sar((position[1]*3u)<<3,12));if(t<0)t+=3;y=half(128u-sar(std::uint32_t(t),2));}
        else {auto local=camera;local.translation=translated(camera.rotation,camera.translation,position);const auto center=project_native_source_point(local,{0,0,0});
            next.depth=center.depth;if(center.depth<256){out=next;error.clear();return true;}x=center.x;y=half(sar(std::uint32_t(std::int32_t(center.y)),1)+sar(std::uint32_t(std::int32_t(center.y)),3));}
        if(x<0||x>=512||y<0||y>=410){out=next;error.clear();return true;}
        const auto side=size>>12;
        // Only semi-transparent even TILE reaches DR_MODE at50B28. Opaque
        // TILE60 exits at50A88; odd POLY_F4 consumes mode only when semi.
        next.writes_blend=!(side&1u)&&next.semi;next.inherits_blend=(side&1u)&&next.semi;
        next.blend=1;next.xy={{{x,y},{half(std::uint32_t(x)+side),y},{x,half(std::uint32_t(y)+side)},{half(std::uint32_t(x)+side),half(std::uint32_t(y)+side)}}};
        for(unsigned c=0;c<3;++c){std::uint32_t channel=0;if(!get(0x31+c,1,channel))return fail("Untextured particle colour unknown");next.colour[c]=std::uint8_t(channel);}
        next.visible=true;out=next;error.clear();return true;
    }
    if(!(flags&7u)){out=NativeParticleSprite{};error.clear();return true;}
    if(!tables.ready||!get(0x41,1,frame)||!get(0x0c+2*frame,2,texture)||texture>=image.stored_descriptor_count||texture>=image.descriptors.size()||
       !get(0x38,2,size))return fail("Particle sprite frame/size/descriptor unavailable");
    for(unsigned c=0;c<3;++c)if(!get(0x18+4*c,4,position[c]))return fail("Particle sprite position unknown");
    NativeParticleSprite next;next.texture=std::uint16_t(texture);next.screen=(flags&0x10000u)!=0;next.blend=(flags>>21)&3u;next.semi=!(flags&0x1000000u);
    const auto& d=image.descriptors[texture];const auto scale=size>>4;
    if(flags&0x1000u){
        if(!get(0x3c,2,angle))return fail("Particle XZ angle unknown");
        NativeParticlePlaneGeometry plane;
        if(!prepare_native_particle_xz_geometry(position,std::uint16_t(size),std::uint16_t(angle),tables,camera,plane,error))return false;
        next.xy=plane.xy;next.depth=plane.depth;next.screen=false;next.visible=plane.visible;
        if(plane.visible)for(unsigned c=0;c<3;++c){std::uint32_t channel=0;
            if(!get(0x31+c,1,channel))return fail("Particle XZ colour unknown");
            next.colour[c]=std::uint8_t(channel);}
        out=next;error.clear();return true;
    }
    if(next.screen){
        const auto dx=std::uint32_t(std::int32_t(d[8])-d[10])*scale,dy=std::uint32_t(std::int32_t(d[1])-d[11])*scale;
        const auto x0=half(sar(position[0]-dx,9)+256),x1=half(sar(position[0]+dx,9)+256);
        const auto y0=half(128-sar(position[1]-dy,9)),y1=half(128-sar(position[1]+dy,9));
        next.xy={{{x0,y0},{x1,y0},{x0,y1},{x1,y1}}};
    }else{
        NativeSourceProjection local;local.focal=camera.focal;local.offset_x=camera.offset_x;local.offset_y=camera.offset_y;
        local.translation=translated(camera.rotation,camera.translation,position);
        local.rotation={std::int16_t(scale),0,0,0,std::int16_t(scale),0,0,0,std::int16_t(scale)};
        const auto last=project_native_source_point(local,{4096,-4096,0});next.depth=last.depth;
        if(next.depth<256){out=next;error.clear();return true;}
        if(flags&0x400u){const auto radius=scale>>3;
            next.xy={{{half(std::uint32_t(last.x)-radius),half(std::uint32_t(last.y)+radius)},
                      {half(std::uint32_t(last.x)+radius),half(std::uint32_t(last.y)+radius)},
                      {half(std::uint32_t(last.x)-radius),half(std::uint32_t(last.y)-radius)},
                      {half(std::uint32_t(last.x)+radius),half(std::uint32_t(last.y)-radius)}}};
        }else{
            constexpr std::array<std::array<std::int16_t,3>,4> points={{{-4096,4096,0},{4096,4096,0},{-4096,-4096,0},{4096,-4096,0}}};
            for(unsigned i=0;i<4;++i){const auto p=project_native_source_point(local,points[i]);next.xy[i]={p.x,p.y};}
        }
    }
    unsigned clip=0;
    for(const auto& p:next.xy){clip+=(p[0]<0?1u:0u)+(p[0]>=512?16u:0u)+(p[1]<0?256u:0u)+
        (s32(sar(std::uint32_t(std::int32_t(p[1])),1))+s32(sar(std::uint32_t(std::int32_t(p[1])),3))>=410?4096u:0u);}
    if(clip&0x4444u){out=next;error.clear();return true;}
    const auto cx=std::int32_t(next.xy[0][0])+s32(sar(std::uint32_t(std::int32_t(next.xy[1][0])-next.xy[0][0]),1));
    const auto cy=std::int32_t(next.xy[0][1])+s32(sar(std::uint32_t(std::int32_t(next.xy[2][1])-next.xy[0][1]),1));
    if(!get(0x3c,2,angle))return fail("Particle sprite angle unknown");
    const auto a=(0u-angle)&4095u;const auto sine=std::int32_t(tables.eye_sine[a]),cosine=std::int32_t(tables.eye_sine[(a+1024)&4095]);
    for(auto& p:next.xy){const auto x=std::int32_t(p[0])-cx,y=std::int32_t(p[1])-cy;
        auto rx=half(sar(std::uint32_t(x*cosine+y*sine),12)+std::uint32_t(cx));
        auto ry=half(sar(std::uint32_t(y*cosine-x*sine),12)+std::uint32_t(cy));
        if(next.screen)ry=half(std::uint32_t(std::int32_t(ry))-128);
        ry=half(sar(std::uint32_t(std::int32_t(ry)),1)+sar(std::uint32_t(std::int32_t(ry)),3));
        if(next.screen)ry=half(std::uint32_t(std::int32_t(ry))+128);
        p={rx,ry};
    }
    for(unsigned c=0;c<3;++c){std::uint32_t channel=0;if(!get(0x31+c,1,channel))return fail("Particle sprite colour unknown");next.colour[c]=std::uint8_t(channel);}
    next.visible=true;out=next;error.clear();return true;
}
}
