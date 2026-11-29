#include "npc_floor_domain.h"
#include <algorithm>
#include <cstring>
#include <fstream>
#include <stdexcept>
#include <unordered_map>

namespace hp1native { namespace {
std::uint64_t fnv(const std::uint8_t* p,std::size_t n,std::uint64_t h=14695981039346656037ull){
    while(n--)h=(h^*p++)*1099511628211ull;
    return h;
}
std::int32_t signed_bits(std::uint32_t x){std::int32_t y;std::memcpy(&y,&x,4);return y;}
bool same(NpcFloorDomainOwnerToken a,NpcFloorDomainOwnerToken b){return a.owner==b.owner&&a.generation==b.generation;}
NpcFloorDomainStatus fail(NpcFloorDomainStatus status,std::string& error,const char* text){error=text;return status;}
} // namespace
bool prepare_npc_floor_domain(const std::filesystem::path& executable,
    const CastleHubLevelRecords& level,NpcFloorDomainProfile& output,std::string& error){
    error.clear();
    try{
        std::ifstream f(executable,std::ios::binary|std::ios::ate);
        if(!f||f.tellg()!=432128)throw std::runtime_error("Original floor-domain executable size/open");
        std::vector<std::uint8_t> bytes(432128);f.seekg(0);
        if(!f.read(reinterpret_cast<char*>(bytes.data()),std::streamsize(bytes.size()))||std::memcmp(bytes.data(),"PS-X EXE",8))
            throw std::runtime_error("Original floor-domain executable read/header");
        struct Body{std::uint32_t pc,size;std::uint64_t hash;};
        for(const auto& b:{Body{0x39934,0x90,0x7d3da60702afb673ull},Body{0x42e20,0x24,0xd3f012b7e9cb77c0ull},
            Body{0x43a78,0x5f0,0xe546a06095a9bd48ull},Body{0x42cc8,0x808,0xcf3f77e46fb6e5d3ull}})
            if(fnv(bytes.data()+0x800+b.pc-0x10000,b.size)!=b.hash)throw std::runtime_error("Original floor-domain traversal changed");
        // The profile is built from THIS map's own actor-model table. The former
        // whole-scene counts (33/120/64 and max_actors>=120) and the whole-header
        // FNV-1a 0x5cf30030c2365998 were one scene's DATA, so both are gone. The
        // surviving invariant is per-model provenance: every actor-model header is
        // the map's own byte range inside the owned DPSX payload, and the three
        // collision bound-count leaves are read from that header at word byte
        // offsets 0x5C/0x5E/0x60. Nothing is fabricated and no constant was widened
        // into a list; the capacity is the map's own actor-model count.
        NpcFloorDomainProfile candidate;
        candidate.counts_.resize(level.models.size());
        candidate.model_offsets_.resize(level.models.size());
        for(std::size_t i=0;i<level.models.size();++i){const auto& m=level.models[i];
            if(m.header.offset>level.dpsx.size()||m.raw_header.size()>level.dpsx.size()-m.header.offset||
                !std::equal(m.raw_header.begin(),m.raw_header.end(),level.dpsx.begin()+m.header.offset))
                throw std::runtime_error("Original floor-domain model header provenance differs");
            candidate.model_offsets_[i]=m.header.offset;
            for(unsigned j=0;j<3;++j){const auto off=0x5c+2*j;candidate.counts_[i][j]=std::uint16_t(unsigned(m.raw_header[off])|(unsigned(m.raw_header[off+1])<<8));}
        }
        candidate.max_actors_=level.max_actors;candidate.ready_=true;output=candidate;return true;
    }catch(const std::exception& ex){error=ex.what();return false;}
}
NpcFloorDomainStatus admit_npc_floor_domain(const NpcFloorDomainProfile& profile,
    const NpcFloorDomainPoolObservation& pool,const NpcFloorDomainQueryObservation& query,
    NpcFloorDomainResult& output,std::string& error){
    using S=NpcFloorDomainStatus;error.clear();
    try{
        if(!profile.ready_)return fail(S::InvalidSourceOrModel,error,"Qualified floor-domain source profile required");
        if(!pool.snapshot_token.owner||!pool.snapshot_token.generation||!same(pool.snapshot_token,pool.current_owner_token)||!same(pool.snapshot_token,query.owner_token))
            return fail(S::StaleSnapshot,error,"Current owner generation and query snapshot differ");
        if(!pool.complete||pool.normal_actors.empty()||pool.normal_head_actor_id<0||pool.normal_actors.size()>profile.max_actors_)
            return fail(S::IncompleteNormalDomain,error,"Complete nonempty normal pool required");
        if(query.actor_id<0||!query.probe_observed||!query.flags_observed)
            return fail(S::InvalidQuery,error,"Observed query identity, probe and flags required");
        std::unordered_map<std::int32_t,std::size_t> indices;
        for(std::size_t i=0;i<pool.normal_actors.size();++i){const auto& a=pool.normal_actors[i];
            if(a.actor_id<0||!a.normal_member_observed||!indices.emplace(a.actor_id,i).second)
                return fail(S::IncompleteNormalDomain,error,"Normal actor membership/identity differs");}
        std::vector<const NpcFloorDomainActorObservation*> ordered;
        auto cursor=pool.normal_head_actor_id,previous=-1;bool query_found=false;
        while(cursor!=-1){const auto it=indices.find(cursor);
            if(it==indices.end()||ordered.size()>=pool.normal_actors.size())return fail(S::IncompleteNormalDomain,error,"Normal links are missing or cyclic");
            const auto& a=pool.normal_actors[it->second];
            if(a.previous_actor_id!=previous)return fail(S::IncompleteNormalDomain,error,"Normal previous link is not reciprocal");
            ordered.push_back(&a);
            if(a.actor_id==query.actor_id){query_found=true;
                if(!a.flags_observed||a.flags_9c!=query.flags_9c||a.flags_a0!=query.flags_a0)
                    return fail(S::StaleSnapshot,error,"Query flags are stale relative to normal pool");}
            previous=cursor;cursor=a.next_actor_id;
        }
        if(ordered.size()!=pool.normal_actors.size()||!query_found)return fail(S::IncompleteNormalDomain,error,"Normal pool disconnected or query absent");
        NpcFloorDomainResult result;result.owner_token=pool.snapshot_token;result.visited_actors=ordered.size();result.dynamic_bypassed=(query.flags_9c&0x400)!=0;
        if(!result.dynamic_bypassed)for(const auto* p:ordered){const auto& a=*p;
            if(a.actor_id==query.actor_id)continue;
            if(!a.flags_observed)return fail(S::MissingObservation,error,"Dynamic candidate flags are unobserved");
            if(!(a.flags_a0&0x20))continue;
            if(!a.scales_observed)return fail(S::MissingObservation,error,"Dynamic candidate scales are unobserved");
            if(!a.scale[0]&&!a.scale[2])continue;
            if(!a.position_observed)return fail(S::MissingObservation,error,"Dynamic candidate position is unobserved");
            const auto dx=std::uint32_t(query.probe[0])-std::uint32_t(a.position[0]);
            const auto dz=signed_bits(std::uint32_t(query.probe[2])-std::uint32_t(a.position[2]));
            if(dx+4096u>=8193u||dz>4096||dz<-4096)continue;
            if(!a.model_observed)return fail(S::MissingObservation,error,"Position-passing dynamic model is unobserved");
            if(a.model_index<0||std::size_t(a.model_index)>=profile.counts_.size())return fail(S::InvalidSourceOrModel,error,"Position-passing dynamic model binding is invalid");
            const auto& counts=profile.counts_[std::size_t(a.model_index)];
            if(unsigned(counts[0])+counts[1]+counts[2]==0)continue;
            result.geometry_candidates.push_back({a.actor_id,a.model_index,profile.model_offsets_[std::size_t(a.model_index)],counts});
        }
        result.complete_empty=result.geometry_candidates.empty();const auto status=result.complete_empty?S::NoDynamicCandidates:S::DynamicGeometryRequired;
        output=std::move(result);return status;
    }catch(const std::exception& ex){error=ex.what();return S::IncompleteNormalDomain;}
}
} // namespace hp1native
