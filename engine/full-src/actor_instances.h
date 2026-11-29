#pragma once

#include "level_records.h"
#include <array>
#include <cstddef>
#include <cstdint>
#include <filesystem>
#include <vector>

namespace hp1native {

// Recovered SLES03662 D9 -> 3E314/346B0 normal-pool data initialization.
// These IDs and DPSX offsets are owned asset references, never old/host pointers.
struct ActorScriptEntry {
    std::uint32_t script_index = 0, word_offset = 0, dpsx_offset = 0;
};
struct ActorResourceReference {
    enum class Kind { Model, Animation };
    Kind kind = Kind::Model;
    std::uint32_t index = 0, dpsx_offset = 0;
};
struct ActorInstancePose {
    std::array<std::int32_t, 3> angles_q12{};
    std::uint32_t rotation_padding = 0;
    std::array<std::int32_t, 3> position{};
    std::uint32_t position_padding = 0;
    bool rotation_padding_known = false; // static map padding is not written
};
struct ActorInstanceBackupPose {
    std::array<std::int32_t, 3> angles_q12{}, position{};
};
struct ActorWaypointLinks {
    std::int32_t first = -1, last = -1, current = -1;
};
struct ActorParentSnapshot {
    bool available = false;
    std::int32_t actor_id = -1, next_actor_id = -1;
    std::uint32_t flags_a0 = 0;
    ActorInstancePose pose;
    ActorWaypointLinks waypoints;
};
struct ActorD9Descriptor {
    std::uint32_t source_script_index = 0, instruction_word = 0;
    ActorScriptEntry entry;
    // 3E230 consumes these five inline words, in this order. Only the low byte
    // of trigger_count_raw and low30 bits of collision_words_raw are allocated.
    std::uint32_t parameter_count = 0, local_count = 0, trigger_count_raw = 0;
    std::uint32_t extra_raw = 0, collision_words_raw = 0;
    std::uint32_t next_source_word = 0, parent_stack_values_consumed = 0;
    // r607: the spawn opcode and the constructor record flag +0x14 it passes (0x3E2AC/0x93: 0 = insert at the list head;
    // 0x3E314/0xD9: 1 = insert after the parent; 0x3E380/0x1E8: 2 = append at the tail). Same 3E230 + 346B0 otherwise.
    std::uint32_t opcode = 0xd9; std::uint16_t placement = 1;
};
struct ActorInstantiationProfile { bool ready = false; };
inline constexpr std::uint32_t max_instance_locals = 256;
inline constexpr std::uint32_t max_instance_extra_words = 65536;
inline constexpr std::uint32_t instance_stack_words = 20;

struct ActorInstanceCollision {
    std::uint16_t flags = 0;       // coll+6, explicit3485C zero
    std::int16_t floor_piece = -2; // coll+C
    std::int32_t height = 4096;    // coll+10
    std::int16_t vertical_offset = 0; // coll+26
    std::int32_t radius = 1024;       // coll+28
    std::uint8_t wall_material = 0;   // coll+1E
    // The constructor does not set coll+0/+24. A first native query is required;
    // zero values are storage defaults, not claimed original initialized data.
    bool floor_height_known = false, wall_angle_known = false;
    std::int32_t floor_height = 0;
    std::int16_t wall_angle = 0;
};
// Native resolution of original actor+E4. Normal34850 points to that actor's
// own inline primary collision record. Unknown/unported pointer writers must
// invalidate this binding; no address is serialized or converted to a pointer.
struct ActorCollisionContextBinding {
    enum class Kind { Unknown, OwnPrimaryCollision };
    Kind kind=Kind::Unknown;
    std::int32_t owner_actor_id=-1;
    std::uint64_t generation=0;
};
struct ActorInstance {
    std::int32_t actor_id = -1, parent_actor_id = -1;
    std::int32_t previous_actor_id = -1, next_actor_id = -1;
    ActorScriptEntry entry;
    ActorInstancePose pose, previous_pose;
    ActorInstanceBackupPose backup_pose; // 3B624 copies six fields, no padding
    ActorWaypointLinks waypoints;
    std::int32_t animation_waypoint = -1; // actor+148 <- parent current
    std::vector<std::int32_t> locals;
    std::array<std::uint32_t, instance_stack_words> stack{};
    std::vector<std::array<std::uint32_t, 4>> triggers;
    std::vector<std::uint32_t> collision_extra_words;
    std::uint32_t allocation_word_count = 0;
    std::uint32_t flags_9c = 0, flags_a0 = 0, opaque_extra_raw = 0;
    std::uint32_t trigger_count_raw = 0, collision_words_raw = 0;
    bool collision_extra_descriptor_present = false; // raw !=0, even if low30=0
    std::uint16_t wait = 0, animation_rate = 4096;
    std::int32_t model_index = -1, animation_index = -1; // C8/CC null
    std::int32_t animation_frame = 0; // 13C; 138 is the animation header pointer
    bool animation_context_present = false; // 144 null
    std::array<std::int16_t, 3> scale{{4096, 4096, 4096}}; // D0/D2/D4
    std::int32_t raw_134 = 4096, raw_b0 = 4096, raw_b4 = 32768;
    // Normal348A4/348C0 initialize these raw fields. Special constructor
    // skips the producer; default zero is not a qualified observation.
    std::uint32_t stream_field_15c=0,selector_field_160=0;
    bool stream_selector_fields_known=false;
    std::uint8_t raw_c0 = 127, raw_c1 = 0;
    ActorInstanceCollision collision;
    ActorCollisionContextBinding collision_context;
    // Static36B5C selects the special pool when the map locals word's high16
    // is nonzero.346B0 then sets A0=20000 and skips3484C..34978. Storage
    // defaults in the fields above are NOT qualified normal ctor values then.
    enum class ConstructionPool { Normal, Special } construction_pool = ConstructionPool::Normal;
    bool normal_defaults_initialized = true;
    std::uint32_t map_locals_raw = 0;
    // Matrix34528/environment colour/runtime event/ASL execution are separate.
};
struct ActorD9LinkEffects {
    // Caller applies these to its owned list only after all initialization succeeds.
    std::int32_t insert_after_actor = -1, following_actor = -1;
    bool set_parent_last_child = false; // original parent+DC unless A0&20000
    bool set_update_new_actor_cursor = true; // B590 at34C88
};
struct ActorInstantiationCapacity {
    std::uint32_t active_actor_count = 0;
    bool free_slot_available = false;
    std::int32_t new_actor_id = -1;
    // Host-owned local pool admission, explicitly supplied, not forged free RAM.
    std::uint32_t available_storage_words = 0;
    // Stable host handles are distinct from active normal pool slots. Zero retains fixture bounds.
    std::uint32_t normal_handle_capacity = 0;
};
enum class ActorInstantiationStatus {
    Ok, InvalidArgument, UnsupportedSource, IoFailure, InvalidLevel,
    InvalidEntry, InvalidResource, UnsupportedOpcode, TruncatedDescriptor,
    InvalidDescriptor, UnsupportedStorage, InvalidParent, InvalidWaypoint,
    InvalidParameters, ActorCapacity, StorageCapacity, AllocationFailure, Skipped
};
struct ActorInstantiationError {
    ActorInstantiationStatus status = ActorInstantiationStatus::Ok;
    std::uint32_t source_offset = 0;
    const char* stage = "";
};

// Read-only qualification of exact original EU dispatch/descriptor/constructor
// words. Refusal leaves profile unchanged; no MIPS execution/device dependency.
ActorInstantiationStatus load_actor_instantiation_profile(const std::filesystem::path&,
    ActorInstantiationProfile&, ActorInstantiationError* = nullptr) noexcept;
ActorInstantiationStatus resolve_actor_script_entry(const CastleHubLevelRecords&,
    std::uint32_t dpsx_offset, ActorScriptEntry&, ActorInstantiationError* = nullptr) noexcept;
ActorInstantiationStatus resolve_actor_resource_reference(const CastleHubLevelRecords&,
    ActorResourceReference::Kind, std::uint32_t dpsx_offset,
    ActorResourceReference&, ActorInstantiationError* = nullptr) noexcept;
ActorInstantiationStatus decode_actor_d9(const CastleHubLevelRecords&,
    std::uint32_t source_script_index, std::uint32_t instruction_word,
    std::uint32_t target_dpsx_offset, ActorD9Descriptor&,
    ActorInstantiationError* = nullptr) noexcept;
// r607: the same descriptor for the spawn twins 0x93 / 0x1E8 (opcode must be 0xd9, 0x93 or 0x1e8).
ActorInstantiationStatus decode_actor_spawn(const CastleHubLevelRecords&,
    std::uint32_t source_script_index, std::uint32_t instruction_word,
    std::uint32_t target_dpsx_offset, std::uint32_t opcode, ActorD9Descriptor&,
    ActorInstantiationError* = nullptr) noexcept;

// Parameters are in natural source order. VM caller pops entry first, then N
// values top-down into params[N-1..0]; this API consumes no caller stack/cursor.
// Normal D9 pool only. A live parent and stable fresh native ID are mandatory.
// Refusal changes neither output nor link effects/parent/level/capacity.
ActorInstantiationStatus instantiate_actor_d9(const ActorInstantiationProfile&,
    const CastleHubLevelRecords&, const ActorD9Descriptor&, const ActorParentSnapshot&,
    const std::int32_t* parameters, std::size_t parameter_count,
    const ActorInstantiationCapacity&, ActorInstance&, ActorD9LinkEffects&,
    ActorInstantiationError* = nullptr) noexcept;

// Initial map pose conversion uses original36C58 LH/<<12; D9 itself copies all
// eight32bit pose words unchanged. Only map parent data, no script init executed.
ActorInstantiationStatus actor_parent_from_map(const CastleHubLevelRecords&,
    std::uint32_t actor_record_index, ActorParentSnapshot&,
    ActorInstantiationError* = nullptr) noexcept;

// Original36B5C ->346B0 static map data constructor. ID remains mapIndex;
// links are deliberately absent (caller owns the admitted complete native list).
// flags400 returns Skipped without changing output. Low16 is the locals count;
// high16 chooses the special pool and is retained. Actual actor waitAC=0;
// record+3E/+3F feed C0/C1, not wait. No ASL/model/matrix/script init is run.
// Allocation budget/admitted list order remain the caller's responsibility.
ActorInstantiationStatus instantiate_actor_from_map(const ActorInstantiationProfile&,
    const CastleHubLevelRecords&, std::uint32_t mapIndex, ActorInstance&,
    ActorInstantiationError* = nullptr) noexcept;

} // namespace hp1native
