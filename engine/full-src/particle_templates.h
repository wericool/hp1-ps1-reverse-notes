#pragma once
#include <array>
#include <bitset>
#include <cstdint>
#include <filesystem>
#include <string>
#include <vector>

namespace hp1native {
class ParticleTemplateSourceProfile {
    bool ready_ = false;
    friend struct ParticleTemplateAccess;
    friend bool prepare_particle_template_source(const std::filesystem::path&,
        ParticleTemplateSourceProfile&, std::string&);
};
// Original function entries identify recovered operations, never runtime code.
enum class ParticleTemplateOperation : std::uint32_t {
    ResetPool = 0x4DA58, ResetBuilder = 0x4E5DC, ClearTextures = 0x4E624,
    CopyTemplate = 0x4E63C, Release = 0x4E684, Texture = 0x4E708,
    PrimaryVector = 0x4ED5C, PrimaryVectorRange = 0x4EDD0,
    Vector = 0x4E748, VectorRange = 0x4E77C,
    ColorOffset = 0x4E868, Color = 0x4E8BC, ColorRange = 0x4E8F0,
    ColorDelta = 0x4E9C8, Scale = 0x4EA18, ScaleRange = 0x4EA28,
    Scalar3A = 0x4EA5C, Lifetime = 0x4EA68, LifetimeRange = 0x4EA78,
    SignedScalar = 0x4EAAC, SignedScalarRange = 0x4EABC,
    Count = 0x4EAF8, CountRange = 0x4EB08, FlagsSet = 0x4EB3C,
    FlagsClear = 0x4EB54, Normalize = 0x4D970,
    Intern = 0x4EBE0, AllocateUnique = 0x4EC90,
    Spread34 = 0x4F1A8,      // ASL 0x19A: builder b[53]=0, b[52]=(u8)(popped>>12)
    Spread34Range = 0x4F1D0, // ASL 0x19B: builder b[52]/b[53] range pair from the popped word
    Half3E = 0x4F384 // ASL 0x188: builder halfword at +62 (= gp+0x1306 = 0x788FE) := low16 of the popped word
};
struct ParticleTemplateOwner {
    std::int32_t actor_id = -1;
    std::uint64_t lifetime = 0;
    std::uint32_t source_identity = 0; // diagnostic original owner, not host pointer
};
struct ParticleTemplateCall {
    bool observed = false, admitted = false, owner_observed = false;
    ParticleTemplateOperation operation = ParticleTemplateOperation::ResetPool;
    std::uint32_t source_address = 0;
    std::uint64_t sequence = 0;
    ParticleTemplateOwner owner;
    bool clear_matching_owner = false; // ASL 0x18F (0x4ECDC): clear record+8 first when it equals the executing actor
};
struct ParticleTemplateHandle {
    bool present = false;
    std::uint64_t pool_generation = 0, allocation_generation = 0;
    std::uint32_t slot = 0;
};
enum class ParticleTemplateOutcome { Written, Allocated, Reused, Released,
    Retained, ExhaustedExisting, ExhaustedNull };
struct ParticleTemplateResult {
    ParticleTemplateOutcome outcome = ParticleTemplateOutcome::Written;
    ParticleTemplateHandle handle;
    std::uint64_t sequence = 0;
};
struct ParticleTemplateRecord {
    std::array<std::uint8_t, 84> bytes{};
    std::bitset<84> known;
    bool live = false;
    std::uint64_t allocation_generation = 0;
    ParticleTemplateOwner owner;
};
struct ParticleTemplateSnapshot {
    bool pool_known = false, builder_known = false, null_link_known = false;
    std::uint64_t generation = 0, last_sequence = 0;
    // Source-coordinate list links, translated to native slots; no dereference.
    std::uint32_t live_head = 0, free_head = 0, null_link_word4 = 0;
    std::array<std::uint8_t, 68> builder{};
    std::array<ParticleTemplateRecord, 48> records;
};
class OwnedParticleTemplates {
    ParticleTemplateSnapshot state_;
    friend struct NativeParticlePointAccess;
    friend struct ParticleTemplateAccess;
    friend void invalidate_particle_templates(OwnedParticleTemplates&) noexcept;
    friend bool apply_particle_template_operation(const ParticleTemplateSourceProfile&,
        const ParticleTemplateCall&, const std::vector<std::uint32_t>&,
        const ParticleTemplateHandle&, OwnedParticleTemplates&, ParticleTemplateResult&,
        std::string&);
public:
    const ParticleTemplateSnapshot& snapshot() const noexcept { return state_; }
};
bool prepare_particle_template_source(const std::filesystem::path&,
    ParticleTemplateSourceProfile&, std::string&);
// Unported shared writers/reset/destructor paths revoke current knowledge.
// Retains historical bytes; reset alone cannot restore builder/payload knowledge.
void invalidate_particle_templates(OwnedParticleTemplates&) noexcept;
// Arguments are original leaf-function arguments AFTER ASL wrapper conversion.
// PrimaryVector/Range use the three popped low16 values in original push order.
// ResetPool covers 4DA58 alone, NOT the selected 4DAB4 bootstrap/live pool.
// Unknown builder, stale handles/calls and source/owner mismatch refuse atomically.
// Exhaustion faithfully returns the live head without increment/allocation.
bool apply_particle_template_operation(const ParticleTemplateSourceProfile&,
    const ParticleTemplateCall&, const std::vector<std::uint32_t>& arguments,
    const ParticleTemplateHandle& input, OwnedParticleTemplates&,
    ParticleTemplateResult&, std::string&);
} // namespace hp1native
