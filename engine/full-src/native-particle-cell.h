#pragma once
#include "dpsx_load_prefix.h"
namespace hp1native {
// Original4FD2C: signed cell shifts, wrapping flattened address, LHU, stamp
// comparison. There are no separate x/z bounds checks in the source. A cell
// before aux may alias the adjoining owned DPSX tail; consume its real bytes.
inline bool native_particle_cell_visible(const DpsxLoadPrefixSnapshot& scene,
    std::uint32_t raw_x,std::uint32_t raw_z,std::uint16_t stamp,bool& visible,std::string& error){
    const auto fail=[&](const char* text){error=text;return false;};
    if(!scene.known||!scene.map.present||scene.bytes.size()!=scene.known_bytes.size()||
       scene.map.aux_bytes.size()!=scene.map.aux_known.size()||
       std::uint64_t(scene.map.header)+20>scene.bytes.size())return fail("Particle cell source map owner unavailable");
    std::uint32_t columns=0;for(unsigned i=0;i<4;++i){const auto at=scene.map.header+16+i;
        if(scene.known_bytes[at]!=1)return fail("Particle cell source columns unknown");
        columns|=std::uint32_t(scene.bytes[at])<<(8*i);}
    const auto sar12=[](std::uint32_t v){return (v>>12)|((v&0x80000000u)?0xfff00000u:0u);};
    const auto address=scene.map.aux_coordinate+2u*(columns*sar12(raw_z)+sar12(raw_x));
    const auto read=[&](std::uint32_t base,const auto& bytes,const auto& known,std::uint16_t& value){
        if(address<base||std::uint64_t(address-base)+2>bytes.size())return false;
        const auto at=address-base;if(known[at]!=1||known[at+1]!=1)return false;
        value=std::uint16_t(bytes[at]|unsigned(bytes[at+1])<<8);return true;};
    std::uint16_t actual=0;
    if(!read(scene.map.aux_coordinate,scene.map.aux_bytes,scene.map.aux_known,actual)&&
       !read(scene.base,scene.bytes,scene.known_bytes,actual)){
        error="Particle cell source half outside known owned DPSX/aux address="+std::to_string(address);return false;}
    visible=actual==stamp;error.clear();return true;
}
}
