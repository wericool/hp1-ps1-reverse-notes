#pragma once

#include "text_decode.h"
#include <array>
#include <filesystem>

namespace hp1_native::text {

inline constexpr std::size_t game_string_count = 204;
inline constexpr std::size_t max_game_strings_bytes = 1024 * 1024;

struct GameString {
    std::size_t file_offset = 0; // offset of the u32 byte-length field
    std::uint32_t payload_bytes = 0;
    // Exact original little-endian u16 glyph words, including NUL and any
    // in-record zero padding. They are not Unicode codepoints.
    std::vector<std::uint16_t> glyphs;
};
struct GameStrings {
    std::array<GameString, game_string_count> entries;
    std::size_t source_bytes = 0, trailing_zero_bytes = 0;
};

enum class GameStringsStatus {
    Ok, InvalidArgument, TooLarge, TruncatedLength, InvalidLength,
    TruncatedPayload, Unterminated, NonzeroPadding, TrailingData,
    IoFailure, AllocationFailure
};
struct GameStringsError {
    GameStringsStatus status = GameStringsStatus::Ok;
    std::size_t string_id = 0, file_offset = 0;
};

// The original 19418 loader consumes exactly204 sequential records:
// <u32 payload_byte_length><payload little-endian u16 glyph words>.
// No global count or offset table is invented. On refusal table is unchanged.
// Parsing is structural; Unicode/icon/control interpretation belongs to decode.
GameStringsStatus parse_game_strings(const std::uint8_t* bytes, std::size_t size,
                                    GameStrings& table, GameStringsError* = nullptr) noexcept;
GameStringsStatus load_game_strings(const std::filesystem::path& path,
                                   GameStrings& table, GameStringsError* = nullptr) noexcept;
DecodeStatus decode_game_string(const GameStrings&, std::size_t string_id,
                                const Options&, Decoded&) noexcept;

} // namespace hp1_native::text
