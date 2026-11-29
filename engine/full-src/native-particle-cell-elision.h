#pragma once
#include "particle_boot.h"
#include "dpsx_load_prefix.h"
#include "native-source-projection.h"
#include "native-particle-sprite.h"
namespace hp1native {
// Only the world billboard body, with no independent trail/XZ/flat primitive.
// The source body reaches 513E8 and emits no packet when SZ3 < 256. Its last
// RTPS point has z=0 and a diagonal billboard matrix, so depth is the translated
// centre depth, independent of size/texture/angle/colour. The 4FD2C lookup has
// no stores: either result therefore leads to exactly the same empty output.
// This proves an irrelevant read; it does not guess visibility or RAM bytes.
inline bool native_particle_cell_read_irrelevant(const ParticleLiveRecord& record,
    const NativeSourceProjection& camera,bool& irrelevant)noexcept{
    const auto get=[&](unsigned at,unsigned n,std::uint32_t& value){value=0;for(unsigned i=0;i<n;++i){if(!record.known.test(at+i))return false;value|=std::uint32_t(record.bytes[at+i])<<(8*i);}return true;};
    std::uint32_t flags=0;if(!get(0x14,4,flags))return false;
    if(!(flags&7u)||(flags&(0x10000u|0x20000u|0x4000u|0x1000u))){irrelevant=false;return true;}
    std::array<std::uint32_t,3> position{};for(unsigned i=0;i<3;++i)if(!get(0x18+4*i,4,position[i]))return false;
    auto local=camera;local.translation=native_cell_detail::translated(camera.rotation,camera.translation,position);
    irrelevant=project_native_source_point(local,{0,0,0}).depth<256;return true;
}
// Qualify the skipped source LHU as a real, aligned read inside this world's
// allocated tail pool. Other missing resources/read domains still refuse.
inline bool native_particle_cell_has_tail_owner(const DpsxLoadPrefixSnapshot& scene,
    const DpsxTailPoolSnapshot& pool,const ParticleLiveRecord& record)noexcept{
    if(!scene.known||!scene.map.present||scene.bytes.size()!=scene.known_bytes.size()||
       std::uint64_t(scene.map.header)+20>scene.bytes.size()||!pool.known||
       pool.bytes.size()!=pool.known_bytes.size()||std::uint64_t(pool.count)*8!=pool.bytes.size())return false;
    std::uint32_t columns=0,x=0,z=0;
    for(unsigned i=0;i<4;++i){const auto at=scene.map.header+16+i;if(scene.known_bytes[at]!=1||!record.known.test(0x18+i)||!record.known.test(0x20+i))return false;
        columns|=std::uint32_t(scene.bytes[at])<<(8*i);x|=std::uint32_t(record.bytes[0x18+i])<<(8*i);z|=std::uint32_t(record.bytes[0x20+i])<<(8*i);}
    const auto sar12=[](std::uint32_t v){return(v>>12)|((v&0x80000000u)?0xfff00000u:0u);};
    const auto address=scene.map.aux_coordinate+2u*(columns*sar12(z)+sar12(x));
    if((address&1)||address<pool.coordinate||std::uint64_t(address-pool.coordinate)+2>pool.bytes.size()||
       std::uint64_t(address&0x1fffffffu)+2>0x200000u)return false;
    return true;
}
inline bool native_particle_tail_cell_read_irrelevant(const DpsxLoadPrefixSnapshot& scene,
    const DpsxTailPoolSnapshot& pool,const ParticleLiveRecord& record,
    const NativeSourceProjection& camera,bool& irrelevant)noexcept{
    bool hidden=false;if(!native_particle_cell_read_irrelevant(record,camera,hidden))return false;
    if(!hidden){irrelevant=false;return true;}
    if(!native_particle_cell_has_tail_owner(scene,pool,record))return false;
    irrelevant=true;return true;
}
// The same proof also applies to original 51500/51504 all-corner rejection,
// before angle/colour/draw-mode packets. Independent geometry is excluded.
inline bool native_particle_tail_cell_body_empty(const DpsxLoadPrefixSnapshot& scene,
    const DpsxTailPoolSnapshot& pool,const ParticleLiveRecord& record,
    const TpsxImage& image,const SourceCameraTables& tables,
    const NativeSourceProjection& camera,bool& empty){
    bool near=false;if(native_particle_tail_cell_read_irrelevant(scene,pool,record,camera,near)&&near){empty=true;return true;}
    if(!native_particle_cell_has_tail_owner(scene,pool,record))return false;
    std::uint32_t flags=0;for(unsigned i=0;i<4;++i){if(!record.known.test(0x14+i))return false;flags|=std::uint32_t(record.bytes[0x14+i])<<(8*i);}
    if(!(flags&7u)||(flags&(0x10000u|0x20000u|0x4000u|0x1000u))){empty=false;return true;}
    NativeParticleSprite sprite;std::string detail;
    if(!prepare_native_particle_sprite(record,image,tables,camera,sprite,detail))return false;
    empty=!sprite.visible;return true;
}
}
