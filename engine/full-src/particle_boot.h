#pragma once
#include "level_records.h"
#include "particle_templates.h"

namespace hp1native {
// Qualified original function, not an admission of main/initializer/scheduler.
class ParticleBootSource {
    ParticleTemplateSourceProfile templates_;
    std::vector<std::uint8_t> dpsx_;
    std::uint32_t count_offset_ = 0, count_ = 0;
    bool ready_ = false;
    friend struct ParticleBootAccess;
    friend bool prepare_particle_boot_source(const std::filesystem::path&,
        const CastleHubLevelRecords&, ParticleBootSource&, std::string&);
};
struct ParticleLiveRecord {
    std::array<std::uint8_t,68> bytes{};
    std::bitset<68> known;
};
struct ParticleCounterRecord {
    std::array<std::uint8_t,588> bytes{};
    std::bitset<588> known;
};
struct ParticleCounterRegion {
    std::uint64_t process=0;
    std::array<ParticleCounterRecord,4> records;
};
struct ParticleBootSnapshot {
    bool known = false;
    std::uint64_t generation = 0, last_sequence = 0, heap_generation = 0;
    // Diagnostic original coordinates, never host pointers.
    std::uint32_t allocation_base = 0, heap_frontier = 0;
    std::uint32_t active_head = 0, free_head = 0;
    std::vector<ParticleLiveRecord> records;
    std::array<ParticleCounterRecord,4> counters;
    std::uint64_t counter_process=0; // process-global region, transferred with its real preimage
};
class OwnedParticleBoot {
    ParticleBootSnapshot state_;
    friend struct NativeParticlePointAccess;
    friend struct ParticleBootAccess;
    friend void invalidate_particle_boot(OwnedParticleBoot&) noexcept;
public:
    const ParticleBootSnapshot& snapshot() const noexcept { return state_; }
};
struct ParticleBootCall {
    bool observed = false;
    std::uint32_t source_address = 0; // actual 4DAB4 entry
    std::uint64_t sequence = 0;
    bool count_publication_observed = false;
    std::uint32_t count_publication_address = 0; // 187CC
    std::uint32_t published_count = 0;
    bool heap_observed = false;
    std::uint64_t heap_generation = 0;
    std::uint32_t heap_frontier = 0; // actual descriptor78B04+8 at entry
    // Explicit modern host limit, not an original allocation failure branch.
    std::uint32_t host_record_limit = 2000;
};
struct ParticleBootResult {
    std::uint64_t generation = 0, sequence = 0;
    std::uint32_t allocated_bytes = 0, count = 0;
    std::array<std::uint32_t,3> calls{};
};
bool prepare_particle_boot_source(const std::filesystem::path& original,
    const CastleHubLevelRecords&, ParticleBootSource&, std::string&);
// Optional preimages describe the NEW allocation only; empty means unknown.
// All boot/template/result mutation commits together. Existing counters and
// template builder/payload remain intact except for actual source writes.
bool apply_particle_boot(const ParticleBootSource&, const CastleHubLevelRecords&,
    const ParticleBootCall&, const std::vector<ParticleLiveRecord>& allocation_preimage,
    OwnedParticleBoot&, OwnedParticleTemplates&, ParticleBootResult&, std::string&);
void invalidate_particle_boot(OwnedParticleBoot&) noexcept;
} // namespace hp1native
