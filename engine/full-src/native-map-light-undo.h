#pragma once
#include "dpsx_load_prefix.h"
#include "native-actor-light.h"
#include <cstring>
namespace hp1native {
// Original 1E2FC. Prepare reverse restoration of (saved word, target address)
// pairs, then clear only the four owner words. The caller at 1E3D0 resets the
// count separately. Preparation is read-only; unknown entries are not zeros.
struct NativeMapLightUndoWrite {std::uint32_t address=0,value=0;};
struct NativeMapLightUndoPlan {
    std::vector<NativeMapLightUndoWrite> writes;
    NativeActorLightTable lights{};
};
inline bool prepare_native_map_light_undo(const DpsxLoadPrefixSnapshot& scene,
    const DpsxTailPoolSnapshot& pool,std::uint32_t raw_count,
    const NativeActorLightTable& lights,NativeMapLightUndoPlan& out,std::string& error){
    std::int32_t count=0;std::memcpy(&count,&raw_count,4);
    NativeMapLightUndoPlan next;next.lights=lights;
    if(count>0){
        if(!scene.known||scene.bytes.size()!=scene.known_bytes.size()||
           !pool.known||pool.bytes.size()!=pool.known_bytes.size()||
           std::uint64_t(raw_count)*8>pool.bytes.size()){
            error="Map light undo source extent unavailable";return false;}
        next.writes.reserve(raw_count);
        const auto word=[&](std::size_t at){std::uint32_t v=0;for(unsigned i=0;i<4;++i)v|=std::uint32_t(pool.bytes[at+i])<<(8*i);return v;};
        for(std::uint32_t i=raw_count;i;--i){
            const auto at=std::size_t(i-1)*8;
            for(unsigned j=0;j<8;++j)if(pool.known_bytes[at+j]!=1){error="Map light undo source pair unknown";return false;}
            const auto value=word(at),address=word(at+4);
            if((address&3u)||address<scene.base||std::uint64_t(address-scene.base)+4>scene.bytes.size()){
                error="Map light undo target outside current owned DPSX";return false;}
            // SW does not consume the old target word. It may establish knownness.
            next.writes.push_back({address,value});
        }
    }
    for(auto& light:next.lights)light.owner=0;
    out=std::move(next);error.clear();return true;
}
}
