#pragma once

#include <cstddef>
#include <cstdint>
#include <string>
#include <vector>

// Asset decoding and recovered text controls. This module has no guest CPU,
// device, GPU, Windows, SDL, timing, or input dependency.
namespace hp1_native::text {

inline constexpr std::size_t glyph_count = 208;
inline constexpr std::size_t max_input_words = 4096;

struct GlyphMetric {
    std::uint16_t unicode;
    std::uint8_t advance, height;
    bool blank;
};
// Exact asset-derived identity tables, copied from the verified EU/RU FINU
// tables. advance is retained for legacy duration/format decoding only;
// modern shaping/layout must use its own measured advances.
const GlyphMetric* glyph_metric(std::uint16_t id, bool russian) noexcept;

// The resource's 15 icon records overwrite this original glyph-ID table in
// order. Duplicate glyph35 belongs to the last record11, not record10.
int original_icon_owner(std::uint16_t id) noexcept;

enum class DecodeMode { Raw, SkipHashFourWords, CenterLastBackslash, Paragraph };
enum class StoryKind { None, Hint, Subtitle };
enum class IconPolicy { OriginalAssignments, MonoOnly };
enum class TokenKind { Text, InlineIcon, LineBreak, Control };
enum class ControlKind { None, SkipHashFourWords, VoicePrefix, NumericCue, HideHint };
enum class DecodeStatus {
    Ok, InvalidArgument, TooLong, Unterminated, TruncatedControl,
    UnsupportedControl, UnknownGlyph, UnsupportedGlyphFlags, AllocationFailure
};

struct Options {
    bool russian = false;
    DecodeMode mode = DecodeMode::Raw;
    StoryKind story = StoryKind::None;
    IconPolicy icons = IconPolicy::OriginalAssignments;
    // Optional copied original record+7 values. If supplied, exactly208 are
    // required. 0x41 is a monochrome glyph; other values require a known icon
    // owner. The decoder never reads the game, RAM, or a live renderer.
    const std::uint8_t* glyph_flags = nullptr;
    std::size_t glyph_flags_count = 0;
};

struct Token {
    TokenKind kind = TokenKind::Text;
    ControlKind control = ControlKind::None;
    std::uint16_t glyph_id = 0, unicode = 0;
    std::int16_t icon_owner = -1;
    std::uint32_t value = 0;
    std::size_t source_word = 0, source_words = 0, unicode_offset = 0;
};

struct Decoded {
    std::u16string unicode;
    std::vector<Token> tokens;
    std::size_t words_consumed = 0;
    bool hidden_hint = false;
};

// Input consists of little-endian u16 GLYPH IDs already parsed/copied by the
// asset loader, not UTF-16 codepoints or UTF-8 bytes. NUL terminates it.
// Text tokens map to Unicode; icons become U+FFFC semantic placeholders.
// A layout backend must supply actual inline-object dimensions/images.
// Controls remain typed metadata and never start audio or advance a scene.
// On refusal output is byte-for-byte logically unchanged.
DecodeStatus decode(const std::uint16_t* words, std::size_t available_words,
                    const Options& options, Decoded& output) noexcept;

} // namespace hp1_native::text
