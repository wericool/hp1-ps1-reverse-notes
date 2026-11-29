#pragma once
#include "actor_asset.h"
#include <cstdint>
#include <filesystem>
#include <string>

namespace hp1native {
class ActorAnimationContextProfile {
    bool ready_=false;
    friend struct ActorAnimationContextAccess;
    friend bool prepare_actor_animation_context(const std::filesystem::path&,ActorAnimationContextProfile&,std::string&);
};
struct ActorAnimationContextOwner {std::int32_t actor_id=-1;std::uint64_t lifetime=0;};
struct ActorAnimationContextOwnerObservation {bool observed=false;ActorAnimationContextOwner current;};
enum class ActorAnimationContextAllocation {Unknown,SourceKnownAbsent,OwnedPresent};
struct ActorAnimationLayerReference {
    enum class Kind {Unknown,Null,ArchiveClip};
    Kind kind=Kind::Unknown;
    std::uint32_t archive_clip=0,source_header=0; // typed archive binding; no guest address
};
template<class T> struct ActorAnimationContextField {bool known=false;T value{};};
struct OwnedActorAnimationContext {
    ActorAnimationContextOwner owner;
    ActorAnimationContextAllocation allocation=ActorAnimationContextAllocation::Unknown;
    std::uint64_t allocation_generation=0,last_call_sequence=0;
    ActorAnimationLayerReference primary,secondary;
    ActorAnimationContextField<std::uint32_t> primary_frame,secondary_frame;
    ActorAnimationContextField<std::uint16_t> primary_rate,primary_fraction,secondary_rate,secondary_fraction;
    ActorAnimationContextField<std::uint32_t> source_word_0c,blend_weight;
};
enum class ActorAnimationContextCallKind {NormalConstructor34930,Ensure344AC,ClearSecondary1D8,ReadPrimary8C,SecondaryWriter1D5,SecondaryWriter1ED,MaskWriter1D4,ClearPrimary1D1,SecondarySeek1D6,SecondaryRate1D9,ReadSecondaryTotal145,WriteSecondaryBlend146,ReadSecondaryBlend146,PrimaryWriter1CE,PrimaryRate1D2};
struct ActorAnimationContextCallReceipt {
    bool observed=false,admitted=false,normal_constructor_admitted=false,context_ensure_observed=false;
    ActorAnimationContextOwner owner;
    ActorAnimationContextCallKind kind=ActorAnimationContextCallKind::Ensure344AC;
    std::uint32_t source_address=0;
    std::uint64_t sequence=0;
};
// Explicit host inline-slot capacity policy. Retail42858 heap exhaustion has
// no graceful344AC guard; this service refuses atomically before creating an
// invalid native object. This policy is not a retail allocator emulation.
struct ActorAnimationContextHostCapacity {
    bool observed=false,inline_slot_available=false;
    ActorAnimationContextOwner owner;
    std::uint64_t policy_generation=0,reservations=0;
    std::uint32_t available_bytes=0;
};
struct ActorAnimationContextFlagsObservation {
    bool observed=false;
    ActorAnimationContextOwner owner;
    std::uint32_t flags_9c=0;
};
struct ActorAnimationContextResult {
    ActorAnimationContextOwner owner;
    ActorAnimationContextCallKind call_kind=ActorAnimationContextCallKind::Ensure344AC;
    std::uint64_t call_sequence=0,allocation_generation=0;
    std::uint32_t source_address=0,known_bytes=0;
    bool allocated=false,secondary_cleared=false,secondary_writer_invalidated=false;
    bool mask_written=false;
    std::uint32_t mask_first_bit=0,mask_value=0;
};
struct ActorAnimationContextMaskArgument {
    bool observed=false;
    ActorAnimationContextOwner owner;
    std::uint32_t raw_q12=0;
};
enum class ActorAnimationContextStatus {
    Applied,Retained,UnqualifiedSource,NotAdmitted,InvalidOwner,InvalidCall,
    InvalidState,UnknownLifetime,UnknownPrimary,CapacityRefused,InvalidAsset,InvalidFlags
};
inline constexpr std::uint32_t actor_animation_context_constructor_known_bytes=0xF30FF30Fu;
bool prepare_actor_animation_context(const std::filesystem::path& original_executable,
    ActorAnimationContextProfile&,std::string&);
ActorAnimationContextStatus initialize_actor_animation_context_absence(const ActorAnimationContextProfile&,
    const ActorAnimationContextCallReceipt&,const ActorAnimationContextOwnerObservation&,
    OwnedActorAnimationContext&,ActorAnimationContextResult&,std::string&);
ActorAnimationContextStatus ensure_actor_animation_context(const ActorAnimationContextProfile&,
    const ActorAnimationContextCallReceipt&,const ActorAnimationContextOwnerObservation&,
    ActorAnimationContextHostCapacity&,OwnedActorAnimationContext&,ActorAnimationContextResult&,std::string&);
// Actual1D4 pops an unsigned raw word, logically shifts it12, ensures context,
// then replaces context+0C with bits[first,31]. first>=32 writes zero.
// The argument is an observed decoded source operand; this API does not claim
// to execute an ASL stack pop or admit the enclosing startup program.
ActorAnimationContextStatus write_actor_animation_context_mask(const ActorAnimationContextProfile&,
    const ActorAnimationContextCallReceipt&,const ActorAnimationContextOwnerObservation&,
    const ActorAnimationContextMaskArgument&,ActorAnimationContextHostCapacity&,
    OwnedActorAnimationContext&,ActorAnimationContextResult&,std::string&);
ActorAnimationContextStatus clear_actor_secondary_animation_context(const ActorAnimationContextProfile&,
    const ActorAnimationContextCallReceipt&,const ActorAnimationContextOwnerObservation&,
    const ActorAnimationContextFlagsObservation&,ActorAnimationContextHostCapacity&,
    OwnedActorAnimationContext&,std::uint32_t& current_flags_9c,ActorAnimationContextResult&,std::string&);
// Actual 1D1/0x41348: ensure context (0x344AC), primary layer pointer := NULL (context+0), actor 9C &= ~0x4000.
ActorAnimationContextStatus clear_actor_primary_animation_context(const ActorAnimationContextProfile&,
    const ActorAnimationContextCallReceipt&,const ActorAnimationContextOwnerObservation&,
    const ActorAnimationContextFlagsObservation&,ActorAnimationContextHostCapacity&,
    OwnedActorAnimationContext&,std::uint32_t& current_flags_9c,ActorAnimationContextResult&,std::string&);
ActorAnimationContextStatus read_actor_primary_animation_context(const ActorAnimationContextProfile&,
    const ActorAnimationContextCallReceipt&,const ActorAnimationContextOwnerObservation&,
    const ActorArchive&,ActorAnimationContextHostCapacity&,OwnedActorAnimationContext&,
    ActorAnimationLayerReference&,ActorAnimationContextResult&,std::string&);
// Knowledge invalidation after an admitted nonnull1D5/1ED native writer group.
// This conservatively invalidates secondary values and blend observations,
// even fields retained by a particular writer; primary storage stays intact.
ActorAnimationContextStatus mark_actor_secondary_animation_writer_unknown(const ActorAnimationContextProfile&,
    const ActorAnimationContextCallReceipt&,const ActorAnimationContextOwnerObservation&,
    ActorAnimationContextHostCapacity&,OwnedActorAnimationContext&,ActorAnimationContextResult&,std::string&);
std::uint32_t actor_animation_context_known_bytes(const OwnedActorAnimationContext&) noexcept;
// Nonnull41540 writer. NULL is handled before context admission by the caller.
// Nonzero vertex streams require22B28 and explicitly refuse here.
ActorAnimationContextStatus start_actor_secondary_animation_context(const ActorAnimationContextProfile&,
    const ActorAnimationContextCallReceipt&,const ActorAnimationContextOwnerObservation&,
    const ActorArchive&,const ActorAnimationLayerReference&,const ActorAnimationContextFlagsObservation&,
    ActorAnimationContextHostCapacity&,OwnedActorAnimationContext&,std::uint32_t&,
    ActorAnimationContextResult&,std::string&);
// r607: nonnull 0x4117C writer (ASL 0x1CE), the PRIMARY twin of 41540: +0 clip, +4 frame 0, +A fraction 0, +8 rate 0x1000, 9C |= 0x4000.
ActorAnimationContextStatus start_actor_primary_animation_context(const ActorAnimationContextProfile&,
    const ActorAnimationContextCallReceipt&,const ActorAnimationContextOwnerObservation&,
    const ActorArchive&,const ActorAnimationLayerReference&,const ActorAnimationContextFlagsObservation&,
    ActorAnimationContextHostCapacity&,OwnedActorAnimationContext&,std::uint32_t&,
    ActorAnimationContextResult&,std::string&);
ActorAnimationContextStatus seek_actor_secondary_animation_context(const ActorAnimationContextProfile&,
    const ActorAnimationContextCallReceipt&,const ActorAnimationContextOwnerObservation&,
    const ActorArchive&,std::uint32_t,ActorAnimationContextHostCapacity&,OwnedActorAnimationContext&,
    ActorAnimationContextResult&,std::string&);
ActorAnimationContextStatus set_actor_secondary_animation_rate(const ActorAnimationContextProfile&,
    const ActorAnimationContextCallReceipt&,const ActorAnimationContextOwnerObservation&,
    std::uint32_t,ActorAnimationContextHostCapacity&,OwnedActorAnimationContext&,
    ActorAnimationContextResult&,std::string&);
// r607: ASL 0x1D2 (0x41388), the primary twin of 0x1D9: after 344AC, ctx+8 (primary rate) := the popped value's low 16 bits.
ActorAnimationContextStatus set_actor_primary_animation_rate(const ActorAnimationContextProfile&,
    const ActorAnimationContextCallReceipt&,const ActorAnimationContextOwnerObservation&,
    std::uint32_t,ActorAnimationContextHostCapacity&,OwnedActorAnimationContext&,
    ActorAnimationContextResult&,std::string&);
ActorAnimationContextStatus read_actor_secondary_animation_total(const ActorAnimationContextProfile&,
    const ActorAnimationContextCallReceipt&,const ActorAnimationContextOwnerObservation&,
    const ActorArchive&,ActorAnimationContextHostCapacity&,OwnedActorAnimationContext&,
    std::int32_t&,ActorAnimationContextResult&,std::string&);
ActorAnimationContextStatus write_actor_secondary_animation_blend(const ActorAnimationContextProfile&,
    const ActorAnimationContextCallReceipt&,const ActorAnimationContextOwnerObservation&,
    std::uint32_t,ActorAnimationContextHostCapacity&,OwnedActorAnimationContext&,
    ActorAnimationContextResult&,std::string&);
ActorAnimationContextStatus read_actor_secondary_animation_blend(const ActorAnimationContextProfile&,
    const ActorAnimationContextCallReceipt&,const ActorAnimationContextOwnerObservation&,
    ActorAnimationContextHostCapacity&,OwnedActorAnimationContext&,
    std::int32_t&,ActorAnimationContextResult&,std::string&);
// Unknown/unported writer invalidation preserves identity and consumed-call
// ledger. It does not create known absence or free/reuse the inline slot.
void invalidate_actor_animation_context(OwnedActorAnimationContext&) noexcept;
}

namespace hp1native {
// actor+138 BASE reference, separate from the context+0 override layer.
// Frames/fractions are not constructor writers and remain outside this receipt.
struct OwnedActorBaseAnimation {
    ActorAnimationContextOwner owner;
    ActorAnimationLayerReference reference;
    ActorAnimationContextField<std::uint16_t> rate;
    bool constructor_null_observed=false,clock_visited=false;
    std::uint64_t last_call_sequence=0,last_clock_quantum=0;
};
enum class ActorBaseAnimationCallKind {NormalConstructor34928,InactiveClock3534C};
struct ActorBaseAnimationCallReceipt {
    bool observed=false,admitted=false,normal_constructor_admitted=false;
    ActorAnimationContextOwner owner;
    ActorBaseAnimationCallKind kind=ActorBaseAnimationCallKind::InactiveClock3534C;
    std::uint32_t source_address=0;
    std::uint64_t sequence=0,quantum=0;
};
struct ActorBaseAnimationObservation {
    bool observed=false,no_intervening_base_writer=false;
    ActorAnimationContextOwner owner;
    ActorAnimationLayerReference reference;
    bool flags_observed=false,rate_observed=false,triggers_observed=false;
    std::uint32_t flags_9c=0;
    std::uint16_t rate=0,trigger_flags=0;
    std::uint64_t last_base_call_sequence=0;
};
struct ActorBaseAnimationResult {
    ActorAnimationContextOwner owner;
    std::uint64_t sequence=0,quantum=0;
    std::uint32_t source_address=0;
    std::uint16_t trigger_flags_before=0,trigger_flags_after=0;
    bool constructor_null=false,inactive_clock=false;
};
ActorAnimationContextStatus initialize_actor_base_animation_null(
    const ActorAnimationContextProfile&,const ActorBaseAnimationCallReceipt&,
    const ActorAnimationContextOwnerObservation&,OwnedActorBaseAnimation&,
    ActorBaseAnimationResult&,std::string&);
// Exact inactive NULL-base3534C lane: clears114, skips all animation/context
// clocks. Requires current observed NULL and preserved constructor provenance.
ActorAnimationContextStatus tick_actor_inactive_null_base_animation(
    const ActorAnimationContextProfile&,const ActorBaseAnimationCallReceipt&,
    const ActorAnimationContextOwnerObservation&,const ActorBaseAnimationObservation&,
    OwnedActorBaseAnimation&,std::uint16_t& current_trigger_flags,
    ActorBaseAnimationResult&,std::string&);
// A different/unported primary writer makes the base unknown, not NULL.
void invalidate_actor_base_animation(OwnedActorBaseAnimation&) noexcept;
}

namespace hp1native {
// Current actor138/13C/140/142 observation, copied to context10/14/18/1A.
// Unknown source fields remain unknown rather than becoming constructor zeros.
struct ActorPreviousBaseAnimationObservation {
    bool observed=false;ActorAnimationContextOwner owner;
    ActorAnimationLayerReference reference;
    ActorAnimationContextField<std::uint32_t> frame;
    ActorAnimationContextField<std::uint16_t> rate,fraction;
};
ActorAnimationContextStatus capture_actor_previous_base_animation_context(
    const ActorAnimationContextProfile&,const ActorAnimationContextCallReceipt&,
    const ActorAnimationContextOwnerObservation&,const ActorPreviousBaseAnimationObservation&,
    ActorAnimationContextHostCapacity&,OwnedActorAnimationContext&,
    ActorAnimationContextResult&,std::string&);
}
