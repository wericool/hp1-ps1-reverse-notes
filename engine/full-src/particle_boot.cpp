#include "particle_boot.h"
#include <limits>
#include <new>
#include <stdexcept>

namespace hp1native {
struct ParticleBootAccess {
    static bool ready(const ParticleBootSource& p) { return p.ready_; }
    static const auto& dpsx(const ParticleBootSource& p) { return p.dpsx_; }
    static auto count(const ParticleBootSource& p) { return p.count_; }
    static auto offset(const ParticleBootSource& p) { return p.count_offset_; }
    static const auto& templates(const ParticleBootSource& p) { return p.templates_; }
    static auto& state(OwnedParticleBoot& p) { return p.state_; }
};
namespace {
bool fail(std::string& e, const char* message) { e = message; return false; }
std::uint32_t word(const std::vector<std::uint8_t>& b, std::size_t at) {
    return std::uint32_t(b.at(at)) | std::uint32_t(b.at(at+1))<<8 |
        std::uint32_t(b.at(at+2))<<16 | std::uint32_t(b.at(at+3))<<24;
}
template<class R> void store(R& r, unsigned at, std::uint32_t value) {
    for (unsigned i=0; i<4; ++i) {
        r.bytes[at+i] = std::uint8_t(value>>(8*i)); r.known.set(at+i);
    }
}
bool layout(const CastleHubLevelRecords& l, std::uint32_t& offset) {
    const auto back = std::uint64_t(12) + std::uint64_t(l.parameters.size())*4;
    if (back+4 > l.map_offset || l.map_offset > l.dpsx.size() || l.dpsx.size()<4) { return false; }
    offset = std::uint32_t(l.map_offset-back);
    return word(l.dpsx,0)==l.dpsx_flags && (l.dpsx_flags&0x10) &&
        word(l.dpsx,offset-4)==l.local_pool_kib && word(l.dpsx,offset)==l.max_particles &&
        word(l.dpsx,offset+4)==l.pieces && word(l.dpsx,offset+8)==l.parameters.size();
}
}
bool prepare_particle_boot_source(const std::filesystem::path& original,
    const CastleHubLevelRecords& l, ParticleBootSource& out, std::string& error) {
    error.clear();
    std::uint32_t offset=0;
    if (!layout(l,offset)) { return fail(error,"Particle boot own DPSX count layout unsupported"); }
    try {
        ParticleBootSource next;
        if (!prepare_particle_template_source(original,next.templates_,error)) { return false; }
        next.dpsx_=l.dpsx; next.count_offset_=offset; next.count_=l.max_particles;
        next.ready_=true; out=std::move(next); return true;
    } catch (const std::bad_alloc&) { return fail(error,"Particle boot source host allocation refused"); }
}
bool apply_particle_boot(const ParticleBootSource& p, const CastleHubLevelRecords& l,
    const ParticleBootCall& c, const std::vector<ParticleLiveRecord>& preimage,
    OwnedParticleBoot& boot, OwnedParticleTemplates& templates,
    ParticleBootResult& result, std::string& error) {
    error.clear();
    const auto& old=ParticleBootAccess::state(boot);
    std::uint32_t offset=0;
    if (!ParticleBootAccess::ready(p) || !layout(l,offset) ||
        offset!=ParticleBootAccess::offset(p) || l.dpsx!=ParticleBootAccess::dpsx(p) ||
        l.max_particles!=ParticleBootAccess::count(p)) {
        return fail(error,"Particle boot own source/count identity mismatch");
    }
    if (!c.observed || c.source_address!=0x4DAB4 || !c.sequence ||
        c.sequence<=old.last_sequence || c.sequence<=templates.snapshot().last_sequence ||
        !c.count_publication_observed || c.count_publication_address!=0x187CC ||
        c.published_count!=l.max_particles || !c.heap_observed || !c.heap_generation) {
        return fail(error,"Particle boot entry/count publication/heap/order unobserved");
    }
    if (old.generation && (c.heap_generation<old.heap_generation ||
        (c.heap_generation==old.heap_generation &&
         (!old.known || c.heap_frontier!=old.heap_frontier)))) {
        return fail(error,"Particle boot heap generation/frontier stale or unknown");
    }
    if (old.generation==std::numeric_limits<std::uint64_t>::max()) {
        return fail(error,"Particle boot native generation exhausted");
    }
    const auto count=c.published_count;
    // Wrapped arithmetic is original; materialising aliased/overlapping storage
    // after overflow is outside this native storage representation.
    const auto physical=c.heap_frontier&0x1FFFFFFFu;
    // Slot storage represents a disjoint original heap allocation. Aliasing
    // executable/BSS state or crossing original RAM is not represented here.
    if ((count && ((c.heap_frontier&3) || physical<0x88744 ||
                   std::uint64_t(physical)+std::uint64_t(count)*68>0x200000)) ||
        count>c.host_record_limit || std::uint64_t(count)*68+3>0xFFFFFFFFULL ||
        std::uint64_t(c.heap_frontier)+std::uint64_t(count)*68>0xFFFFFFFFULL) {
        return fail(error,"Particle boot modern host capacity/address representation refused");
    }
    if (!preimage.empty() && preimage.size()!=count) {
        return fail(error,"Particle boot new allocation preimage count mismatch");
    }
    try {
        auto next=old;
        auto next_templates=templates;
        next.records=preimage.empty() ? std::vector<ParticleLiveRecord>(count) : preimage;
        next.allocation_base=c.heap_frontier;
        const auto bytes=(count*68u+3u)&~3u;
        next.heap_frontier=c.heap_frontier+bytes;
        next.heap_generation=c.heap_generation;
        next.active_head=0; next.free_head=0;
        for (std::uint32_t i=0; i<count; ++i) {
            const auto address=c.heap_frontier+i*68u;
            store(next.records[i],0,next.free_head);
            store(next.records[i],4,0);
            if (i) { store(next.records[i-1],4,address); }
            next.free_head=address;
        }
        ParticleTemplateCall reset;
        reset.observed=reset.admitted=true; reset.sequence=c.sequence;
        reset.operation=ParticleTemplateOperation::ResetPool; reset.source_address=0x4DA58;
        ParticleTemplateResult template_result;
        if (!apply_particle_template_operation(ParticleBootAccess::templates(p),reset,{}, {},
                next_templates,template_result,error)) { return false; }
        for (auto& counter:next.counters) { store(counter,0x234,0); store(counter,0x238,0); }
        next.known=true; ++next.generation; next.last_sequence=c.sequence;
        ParticleBootResult output;
        output.generation=next.generation; output.sequence=c.sequence;
        output.allocated_bytes=bytes; output.count=count;
        output.calls={0x4D9D0,0x4DA58,0x51D18};
        ParticleBootAccess::state(boot)=std::move(next);
        templates=std::move(next_templates); result=output; return true;
    } catch (const std::bad_alloc&) { return fail(error,"Particle boot modern host allocation refused"); }
      catch (const std::length_error&) { return fail(error,"Particle boot modern host length refused"); }
}
void invalidate_particle_boot(OwnedParticleBoot& boot) noexcept {
    auto& s=ParticleBootAccess::state(boot); s.known=false;
    for (auto& r:s.records) { r.known.reset(); }
    for (auto& r:s.counters) { r.known.reset(); }
}
} // namespace hp1native
