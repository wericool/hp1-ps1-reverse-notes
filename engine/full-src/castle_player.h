#pragma once
#include "level_records.h"
#include "actor_asset.h"
#include <string>
namespace hp1native {
// TYPED ABSENCE, measured: ASL 0xB1 (handler0x3E810; the disassembly is
// 0x3E824 lw base from global0x7B528, 0x3E830 addu operand, 0x3E834 sw back)
// has NO zero branch, so a stored operand of literally 0 becomes DPSX_base+0.
// No animation in any shipped map starts at DPSX offset 0 (measured minimum
// 39760, analysis/native/player-binding-r66/binding_operands.json), so the
// reference is UNBOUND - not a clip that exists and not a clip to invent.
// Consumers that must index the archive refuse BY NAME; consumers that only
// compare against it proceed, because "no such clip" is what the value means.
inline constexpr std::uint32_t unbound_player_clip = 0xFFFFFFFFu;
struct CastlePlayerClipReference {
    std::uint32_t local_slot=0,animation_id=0,header_offset=0,reference_instruction_offset=0;
    // True when the operand stored at this site is 0. animation_id is then
    // unbound_player_clip and header_offset is the raw 0 read from the map.
    bool unbound=false;
};
struct CastlePlayerBinding {
    std::uint32_t actor_id=0,script_id=0,model_id=0;
    std::uint32_t model_header_offset=0,reference_instruction_offset=0;
    std::uint32_t store_instruction_offset=0,model_consumer_offset=0;
    LevelSourcePose source_pose;
    std::array<CastlePlayerClipReference,5> clip_references{};
    // Publishes how many of the five startup clip references this map leaves
    // unbound, so a consumer refusal and the report both name and count it.
    std::uint32_t unbound_clip_references=0;
    // Decoded original Harry startup ASL setters, not map flags.
    std::uint32_t startup_collision_flags=0,collision_flags_instruction_offset=0;
    std::int32_t collision_radius=0,collision_height=0;
    std::int16_t collision_vertical_offset=0;
    std::uint32_t collision_setup_instruction_offset=0;
    bool startup_interaction_enabled=false;
    std::uint32_t interaction_instruction_offset=0;
};
// Qualified EU CastleHub startup anchors. Does not execute/skips no unknown VM
// commands; verifies the previously recovered model-reference/consumer chain.
// Controller, animation selection and original world transform are separate.
bool resolve_castle_player(const CastleHubLevelRecords&,const ActorArchive&,
                          CastlePlayerBinding&,std::string& error);
}
