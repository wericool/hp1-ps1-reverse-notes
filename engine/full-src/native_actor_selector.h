#pragma once
#include "actor_selector_distance.h"
#include "level_records.h"
#include <cstddef>
#include <cstdint>
#include <string>
#include <vector>
namespace hp1native {
// SHARED SELECTOR-SCRIPT DISCOVERY.
//
// The accepted stage compared ONE SCENE'S script index (13) and that scene's
// payload offset (0x78594) against a literal 34-word routine at word 0x98/4.
// Both of those are T1L1M001 data. Measured over all 59 shipped maps, the
// structural invariant that replaces them is:
//
//   * the routine sits at a script bank's PROGRAM START - immediately after the
//     bank's own debug-name table terminator 0xCDCDCDCD;
//   * 16 of the 59 maps carry it; 14 carry it in exactly ONE bank, and the two
//     maps that carry it in TWO banks (T1L1M001 banks 0 and 13, T1L3M003 banks
//     1 and 21) are resolved by the map's own cutscene-trigger actor: the actor
//     entering ITS OWN script bank at byte 0x12C (T1L1M001 actor 15 -> script
//     13, T1L3M003 actor 84 -> script 21). That entry value is the original
//     program's shape, not scene data; WHICH bank it uses is read from the map.
//   * the bank's words are verified against the map's own DPSX bytes, and the
//     routine itself is still compared word-for-word, EXACTLY.
//
// Absence and ambiguity refuse BY NAME. Nothing is fabricated and no constant is
// widened into a list of constants.
struct SelectorScriptSite {
    bool ready = false;
    std::size_t script_index = 0; // index into level.scripts
    std::size_t routine_word = 0; // word index of the routine inside that bank
};
enum class SelectorScriptStatus {
    Ok,
    ScriptBanksUnavailable,
    RoutineSiteAbsent,
    RoutineSiteAmbiguous,
    ScriptWordsDiffer,
};
const char* selector_script_reason(SelectorScriptStatus status) noexcept;
// Locates the selector script inside THIS map's own script banks. The output is
// only written on Ok.
SelectorScriptStatus discover_selector_script(const CastleHubLevelRecords& level,
    SelectorScriptSite& output, std::string& error);
struct NativeActorSelectorProfile {
    bool ready=false;
    ActorSelectorDistanceProfile distance;
    // Map-derived selector site; the former index13/0x78594 anchors are gone.
    std::size_t script_index=0,routine_word=0;
    std::uint32_t script_payload_offset=0;
    // TYPED ABSENCE (r67). The 34-word routine is the FIRST PROGRAM of a cutscene
    // bank. MEASURED over all 59 parsed maps: it occurs in exactly 16, and in the
    // other 43 it occurs at NO offset of NO bank - their cutscene bank carries a
    // DIFFERENT first program (the universal 217-word "CutScene" driver, 53/59
    // maps, byte-identical in 216/217 words). So the routine has no second version
    // and its absence is a property of the MAP, not a defect: the presence decision
    // below is made by the SAME exact whole-word search, and a map is never
    // credited with a routine its own bytes do not contain.
    // absent_reason is one of selector_script_reason()'s static literals.
    bool trigger_program_present=false;
    const char* absent_reason="";
};
struct NativeActorSelectorCandidate {
    std::int32_t actor_id=-1,next_actor_id=-1;
    std::uint32_t flags_9c=0;
    bool category_known=false,selector_field_known=false;
    std::uint32_t category_a4=0,selector_field_160=0;
    std::array<std::int32_t,3> position{};
};
struct NativeActorSelectorObservation {
    // Caller must provide the entire actual normal pool at this dispatch.
    // Constructor-only data cannot certify later script-produced fields.
    bool complete_current_normal_pool=false;
    std::int32_t normal_head=-1,parent_actor_id=-1;
    std::array<std::int32_t,3> parent_position{};
    std::vector<NativeActorSelectorCandidate> actors;
};
enum class NativeActorSelectorStatus {
    Ok,InvalidProfile,IncompletePool,InvalidList,MissingCategory,MissingSelectorField
};
struct NativeActorSelectorResult {
    std::int32_t selected_actor_id=-1,selected_metric=0,final_cursor=-1;
    bool selected_metric_written=false; // local12 is untouched if no target
    std::uint32_t visited=0,distance_calls=0;
};
bool prepare_native_actor_selector(const std::filesystem::path&,
    const CastleHubLevelRecords&,NativeActorSelectorProfile&,std::string& error);
// The located routine's 189/18A filter0, field27 and horizontal field78, run
// natively. Strict comparisons retain the earlier candidate on ties. No host
// mutation.
NativeActorSelectorStatus select_native_actor(const NativeActorSelectorProfile&,
    const NativeActorSelectorObservation&,NativeActorSelectorResult&,std::string& error);
}
