#pragma once
#include "dpsx_load_prefix.h"
#include "tpsx_image.h"
#include "particle_boot.h"
#include <array>
namespace hp1native {
// Order-independent proof for a preceding native opaque geometry batch. Every
// possible material writer must agree. Mixed/unknown writers require the full
// source primitive order; there is no guessed initial draw mode.
struct NativeWorldBlendDomain {
    unsigned mask=0,writers=0;bool uncertain=false;
    unsigned unbounded_mask=0;
    std::array<unsigned,1024> possible{},definite{};
    void observe_tpage(std::uint16_t tpage)noexcept{const auto bit=1u<<((tpage>>5)&3u);mask|=bit;unbounded_mask|=bit;++writers;}
    void observe_ordered_tpage(std::uint16_t tpage,unsigned bucket)noexcept{
        if(bucket>=possible.size()){uncertain=true;return;}
        const auto bit=1u<<((tpage>>5)&3u);mask|=bit;possible[bucket]|=bit;definite[bucket]|=bit;++writers;
    }
    bool select(unsigned& mode)const noexcept{
        if(uncertain||!writers||!mask||(mask&(mask-1)))return false;
        for(unsigned i=0;i<4;++i)if(mask==(1u<<i)){mode=i;return true;}
        return false;
    }
    // OT traversal descends. A definite world writer STRICTLY above target
    // or a preceding explicit particle establishes the state. Union every
    // possible intervening world writer, including equal-bucket ties whose
    // insertion order is not yet composed. Unbounded materials may occur
    // anywhere; they never establish existence in the mixed-mode proof.
    bool select_before(unsigned target,bool particle_known,unsigned particle_mode,unsigned particle_bucket,unsigned& mode)const noexcept{
        if(uncertain||target>=possible.size()||(particle_known&&(particle_mode>3||particle_bucket<target)))return false;
        unsigned horizon=particle_known?particle_bucket:1024u,bits=particle_known?1u<<particle_mode:0u;
        for(unsigned b=target+1;b<possible.size()&&b<horizon;++b)if(definite[b]){horizon=b;bits=definite[b];break;}
        if(!bits)return false;
        bits|=unbounded_mask;
        for(unsigned b=target;b<possible.size()&&b<=horizon;++b)bits|=possible[b];
        if(bits&(bits-1))return false;
        for(unsigned i=0;i<4;++i)if(bits==(1u<<i)){mode=i;return true;}
        return false;
    }
};
// 2183C..21DD8, A0 bit10 clear: a fading face prepends its darkening
// packet to the SAME OT bucket, linked directly to its textured packet.
// GPU order is darkening -> textured -> old bucket head. The textured
// suffix therefore restores the descriptor TPAGE, including on the
// flag4 quad branch which uses a second textured darkening packet.
// No other submission can occur between these two linked packets.
// The A0 bit10 first pass (21440..21838) remains a separate proof domain.
inline bool native_actor_material_suffix_known(bool fade_observed,std::uint32_t fade,std::uint32_t flags_a0)noexcept{
    return fade_observed&&(fade==4096||(fade<4096&&!(flags_a0&0x10u)));
}
inline bool observe_native_map_blends(const DpsxLoadPrefixSnapshot& scene,const std::vector<std::array<std::uint8_t,12>>& descriptors,
    NativeWorldBlendDomain& domain,std::string& error){
    auto next=domain;
    for(const auto& model:scene.terrain_models){
        const auto end=std::uint64_t(model.faces)+12ull*model.face_count;
        if(end>scene.bytes.size()){error="World blend terrain face range unavailable";return false;}
        for(std::uint32_t i=0;i<model.face_count;++i){const auto at=model.faces+12ull*i+8;
            const auto id=std::uint16_t(scene.bytes[at]|unsigned(scene.bytes[at+1])<<8);
            if(id>=descriptors.size()){error="World blend terrain descriptor unavailable";return false;}
            const auto& d=descriptors[id];next.observe_tpage(std::uint16_t(d[6]|unsigned(d[7])<<8));
        }
    }
    domain=next;error.clear();return true;
}
inline bool native_counter_effects_empty(const ParticleBootSnapshot& particles)noexcept{
    for(const auto& c:particles.counters)for(unsigned at=0x234;at<0x238;++at)if(!c.known.test(at)||c.bytes[at])return false;
    return true;
}
}
