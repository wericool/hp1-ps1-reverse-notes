#pragma once
// SHARED NPC-BANK DISCOVERY for the eight npc_* modules.
//
// The accepted scene's NPC startup program (the debug-named "Ron" bank, entry
// byte 0x15E4 inside its own script bank) is identified by its 16-word
// callback80 program shape at bank word 0x80/4. Measured over all 59 shipped
// maps with the independent level-format oracle:
//
//   * the shape exists in EXACTLY ONE bank in 14 of the 59 maps;
//   * in all 14 the bank is 1933 words / 7732 payload bytes and the shape sits
//     at the SAME bank word 0x80/4;
//   * the 16 words are IDENTICAL in all 14 except THREE LOCAL-INDEX operands at
//     shape words 3/8/13 (T1L1M001 0x81E/0x81F/0x820 vs T1L1M004
//     0x8BA/0x8BB/0x8BC), and those three are always consecutive (n, n+1, n+2);
//   * the NPC's own model and clip references live in the same bank, read from
//     the B1 operands at words 0x17C0/0x17F4/0x1800.
//
// The other thirteen shape words and the reference site stay EXACT. Every
// per-map value (the three operands, the DPSX references) is READ from the map;
// nothing is fabricated. Absence or ambiguity refuses BY NAME. Uniqueness of
// every resolution is mandatory.
#include "level_records.h"
#include <algorithm>
#include <array>
#include <cstddef>
#include <cstdint>
#include <string>

namespace hp1native {

inline constexpr std::size_t npc_callback80_site = 0x80;           // byte offset in the bank
inline constexpr std::size_t npc_callback80_words = 16;
inline constexpr std::size_t npc_program_entry_offset = 0x15E4;    // NPC program entry in the bank
inline constexpr std::size_t npc_model_reference_site = 0x17C0;    // B1 operand: NPC model
inline constexpr std::size_t npc_clip_reference_site = 0x17F4;     // B1 operand: NPC first clip
inline constexpr std::size_t npc_restart_clip_reference_site = 0x1800; // B1 operand: second clip

// The accepted shape. Words 3/8/13 are LOCAL INDEX operands and are read from
// the map; the remaining thirteen are compared EXACTLY.
inline constexpr std::array<std::uint32_t, npc_callback80_words> npc_callback80_shape{{
    0x45u, 0x89000u, 0x45u, 0x81Eu, 0x1FCu, 0x45u, 0x87000u, 0x45u,
    0x81Fu, 0x1FCu, 0x45u, 0x83000u, 0x45u, 0x820u, 0x1FCu, 0xB2u}};
inline constexpr std::array<std::size_t, 3> npc_callback80_local_words{{3u, 8u, 13u}};

enum class NpcBankDiscoveryStatus {
    Ok,
    ScriptBanksUnavailable,
    CallbackShapeAbsent,
    CallbackShapeAmbiguous,
    BankWordsDiffer,
    ShapeOperandsNotConsecutive,
    ReferenceSiteUnavailable,
    ModelReferenceUnresolved,
    ClipReferenceUnresolved,
    RestartClipReferenceUnresolved,
};

inline const char* npc_bank_discovery_reason(NpcBankDiscoveryStatus status) noexcept {
    switch (status) {
    case NpcBankDiscoveryStatus::Ok: return "ok";
    case NpcBankDiscoveryStatus::ScriptBanksUnavailable: return "NPC bank script list unavailable";
    case NpcBankDiscoveryStatus::CallbackShapeAbsent: return "NPC bank callback80 program shape absent";
    case NpcBankDiscoveryStatus::CallbackShapeAmbiguous: return "NPC bank callback80 program shape ambiguous";
    case NpcBankDiscoveryStatus::BankWordsDiffer: return "NPC bank words differ from the owned DPSX bytes";
    case NpcBankDiscoveryStatus::ShapeOperandsNotConsecutive: return "NPC bank callback80 local operands are not consecutive";
    case NpcBankDiscoveryStatus::ReferenceSiteUnavailable: return "NPC bank model/clip reference site unavailable";
    case NpcBankDiscoveryStatus::ModelReferenceUnresolved: return "NPC bank model reference unresolved";
    case NpcBankDiscoveryStatus::ClipReferenceUnresolved: return "NPC bank first clip reference unresolved";
    case NpcBankDiscoveryStatus::RestartClipReferenceUnresolved: return "NPC bank second clip reference unresolved";
    }
    return "unknown";
}

struct NpcBankDiscovery {
    bool ready = false;
    std::size_t script_index = 0;                    // index into level.scripts
    std::size_t callback80_site = npc_callback80_site;
    std::array<std::uint32_t, npc_callback80_words> callback80{};
    std::array<std::uint32_t, 3> callback_locals{};  // shape words 3/8/13, read from the map
    std::uint32_t model_dpsx_offset = 0, clip_dpsx_offset = 0, restart_clip_dpsx_offset = 0;
    std::size_t model_index = 0, clip_index = 0, restart_clip_index = 0;
    // 4 of the 14 NPC-carrying maps store a literal ZERO for the second clip
    // operand (T1L2M002, T1L2M003, T1L4M002, T1L4M005). That is the map's own
    // typed absence (original B1 reads scene base + 0), NOT a reference to be
    // guessed, so it is recorded instead of resolved or fabricated.
    bool restart_clip_absent = false;
};

namespace npc_bank_detail {
inline bool words_equal_dpsx(const CastleHubLevelRecords& level, const LevelScriptRecord& script,
                             std::string& error) {
    if (script.payload.size != script.words.size() * 4u) {
        error = "NPC bank script payload extent differs";
        return false;
    }
    if (script.payload.offset > level.dpsx.size() ||
        script.payload.size > level.dpsx.size() - script.payload.offset) {
        error = "NPC bank script payload is outside the owned DPSX payload";
        return false;
    }
    for (std::size_t i = 0; i < script.words.size(); ++i) {
        const std::uint8_t* p = level.dpsx.data() + script.payload.offset + i * 4u;
        const std::uint32_t raw = std::uint32_t(p[0]) | (std::uint32_t(p[1]) << 8) |
                                  (std::uint32_t(p[2]) << 16) | (std::uint32_t(p[3]) << 24);
        if (script.words[i] != raw) {
            error = "NPC bank words differ from the owned DPSX bytes";
            return false;
        }
    }
    return true;
}
inline bool resolve_model(const CastleHubLevelRecords& level, const LevelScriptRecord& script,
                          std::size_t word_index, std::size_t& index, std::uint32_t& offset, std::string& error) {
    if (word_index >= script.words.size()) {
        error = "NPC bank model/clip reference site unavailable";
        return false;
    }
    offset = script.words[word_index];
    std::size_t found = level.models.size();
    unsigned hits = 0;
    for (std::size_t i = 0; i < level.models.size(); ++i)
        if (level.models[i].header.offset == offset) { found = i; ++hits; }
    if (hits != 1u) {
        error = hits ? "NPC bank model reference ambiguous" : "NPC bank model reference unresolved";
        return false;
    }
    const auto& model = level.models[found];
    if (model.header.offset > level.dpsx.size() ||
        model.raw_header.size() > level.dpsx.size() - model.header.offset ||
        !std::equal(model.raw_header.begin(), model.raw_header.end(), level.dpsx.begin() + model.header.offset)) {
        error = "NPC bank model reference header provenance differs";
        return false;
    }
    index = found;
    return true;
}
inline bool resolve_clip(const CastleHubLevelRecords& level, const LevelScriptRecord& script,
                         std::size_t word_index, const char* ambiguity, std::size_t& index,
                         std::uint32_t& offset, std::string& error) {
    if (word_index >= script.words.size()) {
        error = "NPC bank model/clip reference site unavailable";
        return false;
    }
    offset = script.words[word_index];
    std::size_t found = level.animations.size();
    unsigned hits = 0;
    for (std::size_t i = 0; i < level.animations.size(); ++i)
        if (level.animations[i].entire.offset == offset) { found = i; ++hits; }
    if (hits != 1u) {
        error = hits ? ambiguity : "NPC bank clip reference unresolved";
        return false;
    }
    const auto& clip = level.animations[found];
    if (clip.entire.offset > level.dpsx.size() || clip.entire.size > level.dpsx.size() - clip.entire.offset ||
        clip.raw_header.size() > level.dpsx.size() - clip.entire.offset ||
        !std::equal(clip.raw_header.begin(), clip.raw_header.end(), level.dpsx.begin() + clip.entire.offset) ||
        clip.total_frames == 0u) {
        error = "NPC bank clip reference header provenance differs";
        return false;
    }
    index = found;
    return true;
}
} // namespace npc_bank_detail

// Locate THE NPC program bank. The output is only written on Ok.
inline NpcBankDiscoveryStatus discover_npc_bank(const CastleHubLevelRecords& level,
                                                NpcBankDiscovery& output, std::string& error) {
    error.clear();
    if (level.scripts.empty()) {
        error = npc_bank_discovery_reason(NpcBankDiscoveryStatus::ScriptBanksUnavailable);
        return NpcBankDiscoveryStatus::ScriptBanksUnavailable;
    }
    const std::size_t site = npc_callback80_site / 4u;
    std::size_t hit = 0;
    unsigned hits = 0;
    for (std::size_t bank = 0; bank < level.scripts.size(); ++bank) {
        const auto& script = level.scripts[bank];
        if (script.words.size() < site + npc_callback80_words) continue;
        bool exact = true;
        for (std::size_t i = 0; i < npc_callback80_words && exact; ++i) {
            if (i == npc_callback80_local_words[0] || i == npc_callback80_local_words[1] ||
                i == npc_callback80_local_words[2]) continue;
            if (script.words[site + i] != npc_callback80_shape[i]) exact = false;
        }
        if (exact) { hit = bank; ++hits; }
    }
    if (hits == 0u) {
        error = npc_bank_discovery_reason(NpcBankDiscoveryStatus::CallbackShapeAbsent);
        return NpcBankDiscoveryStatus::CallbackShapeAbsent;
    }
    if (hits > 1u) {
        error = npc_bank_discovery_reason(NpcBankDiscoveryStatus::CallbackShapeAmbiguous);
        return NpcBankDiscoveryStatus::CallbackShapeAmbiguous;
    }
    const auto& script = level.scripts[hit];
    if (!npc_bank_detail::words_equal_dpsx(level, script, error))
        return NpcBankDiscoveryStatus::BankWordsDiffer;
    const std::uint32_t first = script.words[site + 3], second = script.words[site + 8],
                        third = script.words[site + 13];
    if (!(second > first && third > second && second - first == 1u && third - second == 1u)) {
        error = npc_bank_discovery_reason(NpcBankDiscoveryStatus::ShapeOperandsNotConsecutive);
        return NpcBankDiscoveryStatus::ShapeOperandsNotConsecutive;
    }
    NpcBankDiscovery candidate;
    candidate.script_index = hit;
    candidate.callback80_site = npc_callback80_site;
    std::copy_n(script.words.begin() + static_cast<std::ptrdiff_t>(site), npc_callback80_words,
                candidate.callback80.begin());
    candidate.callback_locals = {{first, second, third}};
    if (!npc_bank_detail::resolve_model(level, script, npc_model_reference_site / 4u,
                                        candidate.model_index, candidate.model_dpsx_offset, error))
        return NpcBankDiscoveryStatus::ModelReferenceUnresolved;
    if (!npc_bank_detail::resolve_clip(level, script, npc_clip_reference_site / 4u,
                                       "NPC bank first clip reference ambiguous",
                                       candidate.clip_index, candidate.clip_dpsx_offset, error))
        return NpcBankDiscoveryStatus::ClipReferenceUnresolved;
    const std::size_t restart_word = npc_restart_clip_reference_site / 4u;
    if (restart_word >= script.words.size()) {
        error = npc_bank_discovery_reason(NpcBankDiscoveryStatus::ReferenceSiteUnavailable);
        return NpcBankDiscoveryStatus::ReferenceSiteUnavailable;
    }
    if (script.words[restart_word] == 0u) {
        candidate.restart_clip_absent = true;
    } else if (!npc_bank_detail::resolve_clip(level, script, restart_word,
                                              "NPC bank second clip reference ambiguous",
                                              candidate.restart_clip_index,
                                              candidate.restart_clip_dpsx_offset, error)) {
        return NpcBankDiscoveryStatus::RestartClipReferenceUnresolved;
    }
    candidate.ready = true;
    output = candidate;
    error.clear();
    return NpcBankDiscoveryStatus::Ok;
}

// The port implements ONE NPC instance of the discovered program. The original
// scene may place several actors on the same program entry (T1L1M001 places
// five: 6/11/12/55/72); the accepted r56 instance is the LOWEST-index actor that
// enters the discovered bank at the program entry. This is a native selection
// policy, not map data: no pose, parameter or placement value is assumed.
inline bool npc_program_actor_index(const CastleHubLevelRecords& level,
                                    const NpcBankDiscovery& bank, std::size_t& index) {
    if (!bank.ready) return false;
    for (std::size_t i = 0; i < level.actors.size(); ++i) {
        const auto& actor = level.actors[i];
        if (actor.script_index == bank.script_index && actor.entry_byte_offset == npc_program_entry_offset) {
            index = i;
            return true;
        }
    }
    return false;
}

} // namespace hp1native
