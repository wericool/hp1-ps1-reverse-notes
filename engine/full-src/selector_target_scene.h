#pragma once
#include "level_records.h"
#include <cstddef>
#include <cstdint>
#include <string>

namespace hp1native {
// THE SELECTOR-TARGET SCENE IS ONE CONCEPT, AND IT IS OPTIONAL.
//
// Six modules used to pin the SAME scene as six sets of literals:
// scripts[26] / actors[63] / entry byte 0x3F8 / DPSX entry 0x86264 / the
// post-prefix source byte 0x418, plus payload 0x85E6C/0x458 and metadata
// 0x85EB8. Every one of those is T1L1M001 data. This header is the ONE home
// for the map-derived replacement; the family modules read the site from here
// instead of restating it.
//
// WHAT IS SCENE DATA (read from the map):
//   bank index, payload offset/size, entry byte, and the actors entering it.
// WHAT IS AN ASSET INVARIANT (kept literal):
//   the nine startup program words themselves, and the bank byte offsets of the
//   scene program (metadata 0x4C, callback entry 0x1B0, resume cursors 0x268/
//   0x324/0x374/0x384/0x3E0/0x450) - those are the program layout, not one map
//   numbers.
//
// PRESENCE IS DETERMINED FROM THE MAP, by the exact nine-word program, and it
// must be UNIQUE in the whole map, be the entry_byte_offset of a map actor and
// have that bank words equal the map OWN DPSX bytes.
//
// OPTIONALITY IS OURS, NOT RECOVERED: 45 of the 59 shipped maps do not contain
// the program at all, so the original cannot require it unconditionally. We
// INFER that no program in this map means this scene does not run here. We have
// NOT verified against the original code that absence is the real condition;
// the original might gate on something else. ProgramAbsent is therefore a
// NAMED, COUNTED skip, never a silent one, and it never substitutes another map
// values.
struct SelectorTargetSceneSite {
    // Asset layout of the scene program inside its bank payload (constants).
    static constexpr std::uint32_t metadata_byte = 0x4Cu;   // source metadata record
    static constexpr std::uint32_t prefix_bytes  = 0x20u;   // entry + 8 words = the ED word
    static constexpr std::uint32_t suspended_bytes = 0x58u; // entry + 0x58 = the suspended cursor

    bool present = false;          // the program occurs in this map (any status but ProgramAbsent)
    bool program_ready = false;    // == (status == ProgramPresent)
    std::size_t script_index = 0;  // index into level.scripts
    std::uint32_t entry_byte = 0;  // program start, a BANK byte offset
    std::uint32_t payload_offset = 0, payload_size = 0;
    std::size_t entry_actors = 0;  // map actors entering that exact site
    std::size_t actor_index = 0;   // lowest such actor; meaningful only when entry_actors >= 1

    // The scene program addresses are BANK bytes; its stored bytes are DPSX
    // bytes. These accessors keep the two frames apart instead of restating a
    // first-map absolute offset.
    std::uint32_t dpsx_offset(std::uint32_t bank_byte) const noexcept { return payload_offset + bank_byte; }
    std::uint32_t entry_dpsx_offset() const noexcept { return payload_offset + entry_byte; }
    std::uint32_t metadata_dpsx_offset() const noexcept { return payload_offset + metadata_byte; }
    std::uint32_t cursor_after_prefix() const noexcept { return entry_byte + prefix_bytes; }
    // The two cursors the scene state machine compares its source byte against
    // (the former 0x418 and 0x450) are the program own layout past its start.
    std::uint32_t cursor_suspended() const noexcept { return entry_byte + suspended_bytes; }
};

enum class SelectorTargetSceneStatus {
    ProgramPresent,         // unique, map-actor entry, bank words verified against DPSX
    ProgramAbsent,          // ZERO occurrences of the program in the whole map -> absence
    ProgramAmbiguous,       // more than one occurrence -> no map-derived way to choose
    EntryActorAbsent,       // the occurrence is not any map actor entry
    EntryActorShapeDiffers, // an entering actor shape contradicts the scene own record
    EntryActorAmbiguous,    // several distinct map actors enter the one site
    BankPayloadMalformed,   // payload size / DPSX bytes contradict the bank words
};

// Static, named reason for a status. Never a silent skip.
const char* selector_target_scene_reason(SelectorTargetSceneStatus status) noexcept;

// Locates the selector-target scene inside THIS map own script banks. The
// output is always filled from the map. On a refusal the error text is the
// named reason and no other map values are substituted.
SelectorTargetSceneStatus discover_selector_target_scene(const CastleHubLevelRecords& level,
    SelectorTargetSceneSite& output, std::string& error);
}
