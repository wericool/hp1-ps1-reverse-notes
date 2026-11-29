#pragma once
#include "particle_templates.h"
#include <vector>
namespace hp1native {
constexpr std::uint32_t particle_reference_origin=0x18e;
struct ParticleReferenceBank {
    std::uint64_t world_generation=0;
    std::vector<ParticleTemplateHandle> handles; // Immutable tokens; never recycled.
};
struct ParticleReferenceResolver {
    const OwnedParticleTemplates* templates=nullptr;
    const ParticleReferenceBank* references=nullptr;
    std::uint64_t world_generation=0;
    static bool encode(void* user,std::int32_t token,std::uint32_t origin,std::uint32_t& raw)noexcept{
        if(!user||token<=0||origin!=particle_reference_origin)return false;
        const auto& self=*static_cast<ParticleReferenceResolver*>(user);
        if(!self.templates||!self.references||!self.world_generation||self.references->world_generation!=self.world_generation||std::size_t(token)>self.references->handles.size())return false;
        const auto& state=self.templates->snapshot();const auto& h=self.references->handles[std::size_t(token)-1];
        if(!state.pool_known||h.pool_generation!=state.generation)return false;
        if(!h.present){raw=0;return true;}
        if(h.slot>=48||!state.records[h.slot].live||!h.allocation_generation||h.allocation_generation!=state.records[h.slot].allocation_generation)return false;
        raw=0x6b980u+84u*h.slot;return true; // Diagnostic only; no pointer dereference.
    }
    // Writeback of a word that still HOLDS a handle whose template was released (the original keeps the dangling pointer value unchanged):
    // same diagnostic address, no liveness check. Operations that dereference a handle keep using the strict encode().
    static bool encode_historical(void* user,std::int32_t token,std::uint32_t origin,std::uint32_t& raw)noexcept{
        if(!user||token<=0||origin!=particle_reference_origin)return false;
        const auto& self=*static_cast<ParticleReferenceResolver*>(user);
        if(!self.templates||!self.references||!self.world_generation||self.references->world_generation!=self.world_generation||std::size_t(token)>self.references->handles.size())return false;
        const auto& state=self.templates->snapshot();const auto& h=self.references->handles[std::size_t(token)-1];
        if(!state.pool_known||h.pool_generation!=state.generation)return false;
        if(!h.present){raw=0;return true;}
        if(h.slot>=48||!h.allocation_generation||h.allocation_generation>state.records[h.slot].allocation_generation)return false;
        raw=0x6b980u+84u*h.slot;return true;
    }
};
}
