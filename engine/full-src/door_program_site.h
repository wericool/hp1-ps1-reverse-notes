#pragma once
#include "actor_instances.h"
#include "level_records.h"
#include <array>
#include <cstdint>
#include <string>
namespace hp1native {
// r71: THE DOOR FAMILY AS ONE CONCEPT.
//
// Six modules (door_controller_startup, door_contact108_adapter,
// door_controller_postcontact, door_controller_loop, door_type32_callback,
// door_post_type32_loop) each carried their own copy of the SAME constants, and
// every one of them was T1L1M001's own data promoted into a rule: the bank script
// index 49, the bank payload offset 0x8EE00, the whole-script FNV-1a
// 0x672FD54ABD31E02B, the child entry dpsx 0x90390, the child entry word
// 0x1590/4, the model/animation dpsx ids 0x1F30/0x25008/0x251D8, and the
// actors[4]/scripts[49] record identities.
//
// MEASURED over the 59 shipped maps (analysis/native/door-family-r71/probe_pre.json,
// gates.json, identical_ranges.txt), with the accepted r70 resolver as the locator:
//
//   * 21 maps carry exactly one bank whose own NUL-terminated ASCII debug name is
//     "Door"; in all 21 the bank is 35 words and words 6, 9, 12, 27 are the map's
//     own 0xB1 operands.  The bank program (bytes 0..0x8C) holds byte-identically
//     in all 21, and the four resources the operands name are loadable in all 21.
//   * In all 21 the bank's D9 child-entry operand names an entry at word 0x564
//     (byte 0x1590) of a DIFFERENT script, and that script's payload offset plus
//     0x1590 IS the child-entry dpsx offset the operand names.  The child program
//     is 5888 bytes and 5870 of those 5888 bytes are IDENTICAL in all 21 - only
//     18 bytes (map operands) differ.  That is why the door family did not need
//     "which map": the whole program is the same code, and the map supplies its
//     OWN bank record, its OWN child record and its OWN three resource ids.
//   * The map-derived quantities all live on ONE side; the shared child program's
//     internal call/site offsets (0x1010, 0x1590, 0x15E4, 0x168C, 0x1694, 0x16A8,
//     0x16F0) are constants of that shared program and are pinned as such.
//
// The bank's OWN payload offset is the record the bank lives in (T1L1M001: 0x8EE00,
// which is also the address the original loads that record at); any other map reads
// it from its own script table.  NOTHING here is a first-map datum.
struct DoorProgramSite {
    std::uint32_t bank_script = 0;      // map's own Door bank script index
    std::uint32_t bank_payload = 0;     // that bank record's dpsx offset
    std::uint32_t carrier_actor = 0;    // first record entering the bank
    std::uint32_t carrier_count = 0;    // all records entering the bank
    std::array<std::int32_t, 8> carrier_parameters{}; // carrier[0]'s own 8 params
    std::array<std::uint32_t, 3> resource_dpsx{};     // bank 0xB1 operands 6/9/12
    std::uint32_t child_entry_dpsx = 0; // bank operand 27
    std::uint32_t child_script = 0;     // script owning the child entry
    std::uint32_t child_word = 0;       // entry word offset inside that script
    std::uint32_t child_payload = 0;    // that script record's dpsx offset
    std::uint32_t child_payload_size = 0;
    // The shared child program's own constant site offsets, relative to
    // child_payload.  Verified identical over the 21 carrying maps.
    static constexpr std::uint32_t child_site_1010 = 0x1010;
    static constexpr std::uint32_t child_site_1014 = 0x1014;
    static constexpr std::uint32_t child_site_1030 = 0x1030;
    static constexpr std::uint32_t child_site_1050 = 0x1050;
    static constexpr std::uint32_t child_site_1010_1030_1050 = 0xC0;
    static constexpr std::uint32_t child_entry_byte = 0x1590;
    static constexpr std::uint32_t child_trigger_table_byte = 0x15E4;
    static constexpr std::uint32_t child_site_168C = 0x168C;
    static constexpr std::uint32_t child_site_1694 = 0x1694;
    static constexpr std::uint32_t child_site_169C = 0x169C;
    static constexpr std::uint32_t child_site_16A0 = 0x16A0;
    static constexpr std::uint32_t child_site_16A8 = 0x16A8;
    static constexpr std::uint32_t child_site_16F0 = 0x16F0;
    static constexpr std::uint32_t child_site_16F8 = 0x16F8;
    static constexpr std::uint32_t child_site_170 = 0x170;
    static constexpr std::uint32_t bank_program_bytes = 0x8C;
    static constexpr std::uint32_t bank_d9_word = 0x70 / 4;   // bank word 28
    static constexpr std::uint32_t child_trigger_count = 14;
    static constexpr std::uint32_t child_local_count = 28;
    static constexpr std::uint32_t child_parameter_count = 12;
    static constexpr std::uint32_t child_extra_raw = 0x8000;
    // Bank program shape: words 6, 9, 12, 27 are the map's own 0xB1 operands.
    static constexpr std::array<std::uint32_t, 35> bank_program_shape{{
        0x726F6F44u,0xCDCDCD00u,0x000000CFu,0x000000E2u,0xFFFFFFECu,
        0x000000B1u,0u,0x00080041u,
        0x000000B1u,0u,0x00090041u,
        0x000000B1u,0u,0x000A0041u,
        0x00080004u,0x00090004u,0x000A0004u,0x00000004u,
        0x00010004u,0x00020004u,0x00030004u,0x00040004u,
        0x00050004u,0x00060004u,0x00070004u,
        0x00000044u,0x000000B1u,0u,0x000000D9u,0x0000000Cu,
        0x0000001Cu,0x0000000Eu,0x00008000u,0x00000000u,0x000000B3u}};
    static constexpr std::array<std::uint32_t, 4> bank_operand_words{{6,9,12,27}};
};
// Named refusals only.  BankAbsent / BankAmbiguous / BankShapeDiffers come from
// the accepted r70 resolver and keep its exact NUL-terminated-"Door" identity.
enum class DoorProgramSiteStatus {
    Present, BankAbsent, BankAmbiguous, BankShapeDiffers, BankOperandAbsent,
    CarrierShapeDiffers, ChildEntryUnresolved, ChildProgramShapeDiffers
};
DoorProgramSiteStatus discover_door_program_site(const CastleHubLevelRecords&,
    DoorProgramSite&, std::string& reason);
// Named reason for every non-Present status.  Never empty when not Present.
const char* door_program_site_status_name(DoorProgramSiteStatus);
// The child program's constant bytes, compared against the map's own copy.
// Every door module refuses by name if the map's program is not the shared one.
bool door_child_program_shape_matches(const CastleHubLevelRecords&, const DoorProgramSite&,
    std::string& reason);
// ---------------------------------------------------------------------------
// r72: THE RELATION the r71 stage correctly REFUSED to guess, now read from the
// ORIGINAL ASL 0x0C register_trigger handler's own instructions (EURO1.GAM
// 0x3B8B4: dispatch word 0x6B82C -> 0x3B8B4, extent 0x178, FNV-1a
// 0xDD10295764442F11 - the same handler the accepted r70 startup module pins).
// The handler, entered with its pc on the FIRST operand word, does:
//   operand1 = (int32)word[op+1]        signed WORD displacement
//   operand2 =        word[op+2]        the actor+0xA8 trigger slot (16 B each)
//   base     = op+2                     the SECOND operand word, not the new pc
//   record   = base + operand1          type/operand/displacement word triple
//   callback = base + (int32)word[record+2]   signed WORD index in this script
//   slot[2]  = the script image base + 4*callback
// So the ABSOLUTE address is THIS map's own child record payload offset plus
// 4*callback.  The relation itself is map-independent (it is the shared child
// program's own arithmetic); the only per-map quantity is the child payload
// offset.  The r71 regression came from a SECOND, invented copy of this rule
// inside door_controller_loop.cpp that took the low halfword of the
// displacement as a byte offset.  Hence ONE accessor, used by every module.
// Reading + raw disassembly: analysis/native/door-family-r72/
// ASL_0C_register_trigger_disasm.txt ; the port's own counterpart is
// recovered_gameplay.cpp:641-666 and :997-1021.
// ---------------------------------------------------------------------------
struct DoorChildTrigger {
    std::uint32_t slot = 0;          // operand2: the original's own actor+0xA8 slot
    std::uint32_t create_word = 0;   // opcode word index of this 0x0C record
    std::uint32_t type = 0;          // record[0]
    std::uint32_t value = 0;         // record[1], raw
    std::uint32_t argument = 0;      // record[1] after the handler's type rewrite
    std::uint32_t pending = 0;       // slot[3]: record[1], forced 0 for type8
    std::int32_t displacement = 0;   // (int32) record[2]
    std::uint32_t callback_word = 0; // base + displacement
    std::uint32_t callback_byte = 0; // 4*callback_word, relative to child payload
    std::uint32_t callback_dpsx = 0; // child_payload + callback_byte
};
// Applies the ORIGINAL 0x3B8B4 arithmetic to the MAP'S OWN child record: the
// 0x0C record, its operand words and the record triple all come from that map's
// bytes.  A map whose child record is not the shared one already refused in
// discover_door_program_site(); this function refuses BY NAME if the record is
// malformed or if the type needs the original's runtime random draw (0x10).
bool derive_door_child_triggers(const CastleHubLevelRecords&, const DoorProgramSite&,
    std::array<DoorChildTrigger, DoorProgramSite::child_trigger_count>&, std::string& reason);
}
