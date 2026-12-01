#pragma once
#include <fstream>
#include "actor_pool_bootstrap.h"
#include "native-visibility-resource-read.h"
namespace hp1native {
class NativeActorZoneMaskProfile {
    bool ready_=false;
    friend bool prepare_native_actor_zone_mask(const std::filesystem::path&,NativeActorZoneMaskProfile&,std::string&);
public:bool ready()const noexcept{return ready_;}
};
inline bool prepare_native_actor_zone_mask(const std::filesystem::path& gam,NativeActorZoneMaskProfile& out,std::string& error){
    std::ifstream f(gam,std::ios::binary);
    for(const auto& span:std::array<std::array<std::uint64_t,3>,2>{{{{0x42a48,0xe8,17837018195147440443ull}},{{0x56000,0xe8,7272242798304917817ull}}}}){
        f.seekg(span[0]-0xf800);std::uint64_t h=14695981039346656037ull;
        for(unsigned n=0;n<span[1];++n){const int c=f.get();if(c<0){error="Actor zone source truncated";return false;}h=(h^std::uint8_t(c))*1099511628211ull;}
        if(h!=span[2]){error="Actor zone source differs";return false;}
    }
    NativeActorZoneMaskProfile next;next.ready_=true;out=next;error.clear();return true;
}
struct NativeActorZoneMaskStore {std::uint32_t pc=0,address=0,value=0,known_bits=0xffffffffu;};
struct NativeActorZoneMaskInput {
    const ActorPoolBootstrapSnapshot* pools=nullptr;
    NativeVisibilitySourceRegion source;
    std::uint32_t map=0,masks=0;
    std::array<std::uint32_t,3> eye{};
    bool map_known=false,masks_known=false,eye_known=false;
};
struct NativeActorZoneMaskPlan {
    bool returned=false;
    ActorPoolBootstrapSnapshot pools;
    std::uint32_t mask=0xffffffffu;
    unsigned visited=0,skipped=0,forced=0,outside=0,matched=0,unmatched=0,partial_words=0;
    std::vector<NativeActorZoneMaskStore> writes;
};
// Whole42A48 +56000. Unknown bits in the mixed scale/flags+D4 word are
// preserved;only bit40000 is learned by its AND/OR. Never turn its other
// unknown bits into known zero. Exact ordered full-word source stores remain
// available with per-bit knowledge;the pool's byte mask stays conservative.
inline bool plan_native_actor_zone_mask(const NativeActorZoneMaskProfile& source,const NativeActorZoneMaskInput& in,
    NativeActorZoneMaskPlan& out,std::string& error){
    if(!source.ready()||!in.pools||!in.pools->known||!in.pools->generation||!in.map_known||!in.map||!in.eye_known||
       in.pools->normal.stride!=364||in.pools->normal.bytes.size()!=364ull*in.pools->normal.count||
       in.pools->normal.bytes.size()!=in.pools->normal.byte_known.size()||in.pools->shared_words[10][0]!=0x78a34||
       std::uint64_t(in.pools->normal.base)+in.pools->normal.bytes.size()>0x200000u){error="Actor zone pass requires actual live map/eye/normal list";return false;}
    try{
        NativeActorZoneMaskPlan next;next.pools=*in.pools;
        const auto read=[&](std::uint32_t at){return read_native_visibility_resource({in.source},at,4);};
        next.writes.push_back({0x42a50,0x7c7f8,0xffffffffu});
        const auto x=native_portal_detail::sar(in.eye[0],12),z=native_portal_detail::sar(in.eye[2],12);
        if(native_portal_detail::s32(x)>=0&&x<read(in.map+16)&&native_portal_detail::s32(z)>=0&&z<read(in.map+20)){
            if(!in.masks_known){error="Actor zone pass consumed unknown79194";return false;}
            if(in.masks){const auto cell=read(read(in.map+72)+4*(read(in.map+16)*z+x));
                next.mask=read(in.masks+8*cell);next.writes.push_back({0x42ae8,0x7c7f8,next.mask});}
        }
        if(!next.mask){next.mask=0xffffffffu;next.writes.push_back({0x42b04,0x7c7f8,next.mask});}
        //56000 reads width/height/zone pointer before its first actor.
        const auto width=read(in.map+16),height=read(in.map+20),zones=read(in.map+72);
        auto& region=next.pools.normal;auto node=next.pools.shared_words[10][1];
        if(!node){error="56000 empty-head low-memory branch uncomposed";return false;}
        std::vector<std::uint32_t> seen;
        const auto offset=[&](std::uint32_t actor,unsigned off){if(actor<region.base||(actor-region.base)%364||std::uint64_t(actor-region.base)+364>region.bytes.size())throw std::runtime_error("56000 actor outside current normal allocation");return std::size_t(actor-region.base)+off;};
        const auto bits=[&](std::uint32_t actor,unsigned off){const auto at=offset(actor,off);std::array<std::uint32_t,2> r{};
            for(unsigned j=0;j<4;++j){r[0]|=std::uint32_t(region.bytes[at+j])<<(8*j);if(region.byte_known[at+j])r[1]|=0xffu<<(8*j);}return r;};
        const auto known=[&](std::uint32_t actor,unsigned off){const auto r=bits(actor,off);if(r[1]!=0xffffffffu)throw std::runtime_error("56000 consumed unknown actor field:"+std::to_string(off));return r[0];};
        const auto store=[&](unsigned pc,std::uint32_t actor,std::uint32_t value,std::uint32_t mask){const auto at=offset(actor,0xd4);
            for(unsigned j=0;j<4;++j){region.bytes[at+j]=std::uint8_t(value>>(8*j));region.byte_known[at+j]=((mask>>(8*j))&255u)==255u;}
            next.writes.push_back({pc,actor+0xd4,value,mask});};
        while(node){
            if(seen.size()>=region.count||std::find(seen.begin(),seen.end(),node)!=seen.end())throw std::runtime_error("56000 cyclic/unbounded actor list");
            seen.push_back(node);++next.visited;
            const auto flags=bits(node,0xd0);if(!(flags[1]&4u))throw std::runtime_error("56000 unknown flag4");
            if(flags[0]&4u)++next.skipped;
            else{
                if(!(flags[1]&0x800u))throw std::runtime_error("56000 unknown flag800");
                const auto before=bits(node,0xd4);const auto mask=before[1]|0x40000u;
                if(mask!=0xffffffffu)++next.partial_words;
                if(flags[0]&0x800u){store(0x56038,node,before[0]|0x40000u,mask);++next.forced;}
                else{
                    const auto ax=native_portal_detail::sar(known(node,0x38),12),az=native_portal_detail::sar(known(node,0x40),12);
                    const auto cleared=before[0]&~0x40000u;store(0x5605c,node,cleared,mask);
                    if(ax>=width||az>=height){store(0x560cc,node,cleared|0x40000u,mask);++next.outside;}
                    else{const auto cell=read(zones+4*(width*az+ax));
                        if(next.mask&(1u<<(cell&31u))){store(0x560a8,node,cleared|0x40000u,mask);++next.matched;}else ++next.unmatched;}
                }
            }
            node=known(node,12);
        }
        next.returned=true;out=std::move(next);error.clear();return true;
    }catch(const std::exception& ex){error=ex.what();return false;}
}
struct NativeActorZoneMaskReceipt {
    bool returned=false;std::uint64_t process=0,ordinal=0,sequence=0,pool_generation=0;
    std::uint32_t scene=0,mask=0,next_pc=0x2734c,next_target=0x36a60;
    unsigned visited=0,skipped=0,forced=0,outside=0,matched=0,unmatched=0,partial_words=0;
    std::vector<NativeActorZoneMaskStore> writes;
};
}
