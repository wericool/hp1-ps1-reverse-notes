#pragma once

#include "text_decode.h"
#include <cstddef>
#include <cstdint>
#include <filesystem>
#include <vector>

namespace hp1native {

inline constexpr std::size_t max_level_strings_section_bytes = 8u * 1024u * 1024u;
inline constexpr std::size_t max_level_strings_wad_bytes = 64u * 1024u * 1024u;
inline constexpr std::size_t max_level_strings_entries = 100000;

struct LevelGlyphString {
    std::uint32_t blob_byte_offset = 0, section_byte_offset = 0;
    std::uint32_t payload_bytes = 0;
    std::size_t content_words = 0; // words before the first terminating NUL
    // Exact original little-endian glyph IDs, including NUL/padding, never
    // assumed Unicode. Voice/page controls and inline icons remain intact.
    std::vector<std::uint16_t> glyphs;
};
struct LevelStrings {
    std::filesystem::path source;
    std::size_t source_bytes = 0;
    std::uint32_t wad_prefix = 0, xspl_file_offset = 0;
    std::uint32_t language_count = 0, string_count = 0, slots_per_string = 0;
    std::uint32_t word_count_header = 0, glyph_blob_offset = 0;
    bool from_wad = false;
    // Preserve the complete XSPL payload. Its third header word is opaque:
    // original files and the existing localized_xspl writer do not use it
    // as the actual u16 blob size.
    std::vector<std::uint8_t> xspl;
    // Original order: ID0 language0..languageN-1, dummy, then ID1, etc.
    // The extra slot is retained, but is not a selectable language.
    std::vector<LevelGlyphString> entries;
};
enum class LevelStringsStatus {
    Ok, InvalidArgument, TooLarge, IoFailure, Truncated, UnsupportedWad,
    InvalidHeader, InvalidOffset, Unterminated, AllocationFailure
};
struct LevelStringsError {
    LevelStringsStatus status = LevelStringsStatus::Ok;
    std::size_t file_offset = 0, entry_index = 0;
    const char* stage = ""; // static literal
};

// XSPL: <u32 languages, IDs, opaque_word_count>, then
// (languages+1)*IDs u32 BYTE offsets relative to the following u16 glyph blob.
// Counts are read from the level, not the 204-entry menu BIN convention.
// Refusal leaves output unchanged. Structural parsing does not decode text.
LevelStringsStatus parse_xspl_strings(const std::uint8_t*, std::size_t,
                                     LevelStrings&, LevelStringsError* = nullptr) noexcept;
// Supports the standard HP1 XSPT/XSPS/FINU/XSPL/XSPD/TROP/END WAD chain,
// including the EU T1L1M001 and supplied Russian US donor. No region/language
// name is inferred: EU slots are EN/FR/DE; donor slots are RU/FR/ES.
LevelStringsStatus parse_level_strings_wad(const std::uint8_t*, std::size_t,
                                          LevelStrings&, LevelStringsError* = nullptr) noexcept;
LevelStringsStatus load_level_strings(const std::filesystem::path&, LevelStrings&,
                                     LevelStringsError* = nullptr) noexcept;

const LevelGlyphString* find_level_string(const LevelStrings&, std::size_t language,
                                        std::size_t string_id) noexcept;
// Explicit caller-selected glyph/font/control policy; no scene/audio effect.
hp1_native::text::DecodeStatus decode_level_string(const LevelStrings&, std::size_t language,
                                                 std::size_t string_id,
                                                 const hp1_native::text::Options&,
                                                 hp1_native::text::Decoded&) noexcept;
} // namespace hp1native
