#pragma once
#include "native-source-projection.h"
namespace hp1native {
struct NativeParticlePlaneGeometry {
    std::array<std::array<std::int16_t,2>,4> xy{};
    std::uint16_t depth=0;
    bool visible=false;
};
// Original 50D94..50E9C: camera rotation times the scaled XZ basis. The
// source stores clamped IR halves, not the unbounded matrix dot products.
inline std::array<std::int16_t,9> native_particle_xz_basis(
    const std::array<std::int16_t,9>& view,const SourceCameraTables& tables,
    std::uint16_t size,std::uint16_t angle){
    using namespace native_cell_detail;
    const auto scale=std::int32_t(size>>4);
    const auto sine=s32(sar(std::uint32_t(std::int32_t(tables.eye_sine[angle&4095])*scale),12));
    const auto cosine=s32(sar(std::uint32_t(std::int32_t(tables.eye_sine[(angle+1024)&4095])*scale),12));
    const std::array<std::int16_t,9> basis{s16(std::uint32_t(sine)),0,s16(0u-std::uint32_t(cosine)),
        0,std::int16_t(scale),0,s16(std::uint32_t(cosine)),0,s16(std::uint32_t(sine))};
    std::array<std::int16_t,9> result{};
    for(unsigned row=0;row<3;++row)for(unsigned col=0;col<3;++col){
        std::int64_t sum=0;
        for(unsigned k=0;k<3;++k)sum+=std::int64_t(view[row*3+k])*basis[k*3+col];
        result[row*3+col]=std::int16_t(std::max<std::int64_t>(-32768,std::min<std::int64_t>(32767,floor12(sum))));
    }
    return result;
}
// Original 50C88..5104C. XZ takes precedence over the screen flag: source
// always projects these four world-plane points, then averages all depths.
inline bool prepare_native_particle_xz_geometry(const std::array<std::uint32_t,3>& position,
    std::uint16_t size,std::uint16_t angle,const SourceCameraTables& tables,
    const NativeSourceProjection& camera,NativeParticlePlaneGeometry& out,std::string& error){
    using namespace native_cell_detail;
    if(!tables.ready){error="Particle XZ source trigonometry unavailable";return false;}
    auto local=camera;
    local.translation=translated(camera.rotation,camera.translation,position);
    local.rotation=native_particle_xz_basis(camera.rotation,tables,size,angle);
    // Original static SVECTOR data at78944, copied to the draw stack at4FECC.
    constexpr std::array<std::array<std::int16_t,3>,4> points={{{-4096,0,4096},{4096,0,4096},
        {-4096,0,-4096},{4096,0,-4096}}};
    NativeParticlePlaneGeometry next;unsigned depth=0;
    for(unsigned c=0;c<4;++c){const auto p=project_native_source_point(local,points[c]);
        next.xy[c]={p.x,p.y};depth+=p.depth;}
    next.depth=std::uint16_t(depth>>2);
    if(next.depth<256){out=next;error.clear();return true;}
    unsigned clip=0;
    for(auto& p:next.xy){const auto y=std::uint32_t(std::int32_t(p[1]));p[1]=s16(sar(y,1)+sar(y,3));
        clip+=(p[0]<0?1u:0u)+(p[0]>=512?16u:0u)+(p[1]<0?256u:0u)+(p[1]>=410?4096u:0u);}
    next.visible=!(clip&0x4444u);out=next;error.clear();return true;
}
}
