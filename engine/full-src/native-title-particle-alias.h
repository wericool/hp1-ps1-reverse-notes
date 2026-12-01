#pragma once
#include "native-title-pictures.h"
#include "particle_boot.h"
#include <algorithm>
namespace hp1native {
//1183C mode2 rewinds to scratch-512. The next allocation therefore inherits
// real IMG bytes inside the still-live16504 projected-logo extent. Allocation
// alone writes no payload;4DAB4's actual stores must be visible to both views.
inline bool title_particle_allocation_preimage(const NativeTitleProcessState& title,
    std::uint32_t base,std::uint32_t count,std::vector<ParticleLiveRecord>& out,std::string& error){
    if(!title.known||!title.logo_prepared||!title.process||
       std::uint64_t(base)+68ull*count>0x200000u){error="Title particle alias requires live logo and native allocation extent";return false;}
    for(const auto* b:{&title.vectors,&title.projected})
        if(b->bytes.size()!=b->known.size()||std::uint64_t(b->coordinate)+b->bytes.size()>0x200000u){
            error="Title logo alias extent/knownness differs";return false;}
    std::vector<ParticleLiveRecord> next(count);
    for(const auto* b:{&title.vectors,&title.projected}){
        const auto first=std::max<std::uint64_t>(base,b->coordinate);
        const auto end=std::min<std::uint64_t>(std::uint64_t(base)+68ull*count,std::uint64_t(b->coordinate)+b->bytes.size());
        for(auto at=first;at<end;++at){auto& r=next[(at-base)/68];const auto n=(at-base)%68;
            r.bytes[n]=b->bytes[at-b->coordinate];r.known[n]=b->known[at-b->coordinate]!=0;}
    }
    out=std::move(next);error.clear();return true;
}
inline bool project_title_particle_allocation(const ParticleBootSnapshot& particles,
    NativeTitleProcessState& title,std::size_t& overlap,std::string& error){
    std::vector<ParticleLiveRecord> validation;
    if(!particles.known||std::uint64_t(particles.allocation_base)+68ull*particles.records.size()!=particles.heap_frontier||
       particles.counter_process!=title.process||
       particles.heap_generation!=title.logo_heap_generation||
       !title_particle_allocation_preimage(title,particles.allocation_base,unsigned(particles.records.size()),validation,error)){
        if(error.empty())error="Title particle alias has foreign process/heap";
        return false;
    }
    overlap=0;
    for(auto* b:{&title.vectors,&title.projected}){
        const auto first=std::max<std::uint64_t>(particles.allocation_base,b->coordinate);
        const auto end=std::min<std::uint64_t>(particles.heap_frontier,std::uint64_t(b->coordinate)+b->bytes.size());
        for(auto at=first;at<end;++at){const auto& r=particles.records[(at-particles.allocation_base)/68];const auto n=(at-particles.allocation_base)%68;
            b->bytes[at-b->coordinate]=r.bytes[n];b->known[at-b->coordinate]=r.known[n]?1:0;++overlap;}
    }
    error.clear();return true;
}
// Later logo stores are visible in the SAME RAM. The overlapping writer is
//16870's colour table at projected+0x908,not16588's XY/IR0 tables.
template<class Writes>
inline bool project_title_logo_writes_to_particles(const NativeTitleProcessState& title,const Writes& writes,
    ParticleBootSnapshot& particles,std::size_t& overlap,std::string& error){
    if(!title.known||!title.logo_prepared||!particles.known||particles.counter_process!=title.process||
       particles.heap_generation!=title.logo_heap_generation||particles.heap_frontier>0x200000u||
       std::uint64_t(particles.allocation_base)+68ull*particles.records.size()!=particles.heap_frontier){
        error="Logo writes require same live particle/RAM process and heap";return false;}
    // Preflight every consumed write extent before mutating either projection.
    for(const auto& w:writes)if(w.width>4||!w.width||std::uint64_t(w.address)+w.width>0x200000u){error="Logo source write extent invalid";return false;}
    overlap=0;
    for(const auto& w:writes)for(unsigned n=0;n<w.width;++n){const auto at=w.address+n;
        if(at<particles.allocation_base||at>=particles.heap_frontier)continue;
        const auto i=at-particles.allocation_base;auto& r=particles.records[i/68];
        if(w.known)r.bytes[i%68]=std::uint8_t(w.value>>(8*n));
        r.known[i%68]=w.known;++overlap;
    }
    error.clear();return true;
}

}
