#include "text_decode.h"

#include <iterator>
#include <new>
#include <utility>

namespace hp1_native::text {
namespace {
#include "text_glyph_data.inc"
static_assert(std::size(k_font_en) == glyph_count);
static_assert(std::size(k_font_ru) == glyph_count);
constexpr std::uint16_t icon_ids[] = {93, 60, 62, 91, 36, 38, 94, 95, 123, 125, 35, 35, 124, 92, 64};

// 52580 tests the original ctype table's0x44 bits, then applies c-0x37
// even for lower-case hex. Keep that recovered conversion rather than
// silently assigning the conventional lower-case numeric value.
int original_hex_value(std::uint16_t word) noexcept {
    if (word > 0xFF) return -1;
    if (word >= '0' && word <= '9') return int(word - '0');
    if ((word >= 'A' && word <= 'F') || (word >= 'a' && word <= 'f')) return int(word - 0x37);
    return -1;
}

void append_control(Decoded& out, ControlKind kind, std::size_t start,
                    std::size_t count, std::uint32_t value = 0) {
    Token token{};
    token.kind = TokenKind::Control; token.control = kind;
    token.source_word = start; token.source_words = count;
    token.unicode_offset = out.unicode.size(); token.value = value;
    out.tokens.push_back(token);
}
} // namespace

const GlyphMetric* glyph_metric(std::uint16_t id, bool russian) noexcept {
    return id < glyph_count ? (russian ? k_font_ru : k_font_en) + id : nullptr;
}

int original_icon_owner(std::uint16_t id) noexcept {
    for (std::size_t i = std::size(icon_ids); i != 0; --i)
        if (icon_ids[i - 1] == id) return int(i - 1);
    return -1;
}

DecodeStatus decode(const std::uint16_t* words, std::size_t available,
                    const Options& options, Decoded& output) noexcept {
    if (!words || !available ||
        (options.glyph_flags && options.glyph_flags_count != glyph_count) ||
        (!options.glyph_flags && options.glyph_flags_count)) return DecodeStatus::InvalidArgument;
    if (available > max_input_words) return DecodeStatus::TooLong;
    std::size_t count = 0;
    while (count < available && words[count]) ++count;
    if (count == available) return DecodeStatus::Unterminated;

    try {
        Decoded out;
        out.words_consumed = count + 1;
        out.unicode.reserve(count); out.tokens.reserve(count);
        std::size_t start = 0;
        if (options.story != StoryKind::None && start < count && words[start] == '#') {
            const std::size_t first = start++;
            std::uint32_t value = 0;
            std::size_t digits = 0;
            while (start < count) {
                const int digit = original_hex_value(words[start]);
                if (digit < 0) break;
                if (++digits > 8) return DecodeStatus::UnsupportedControl;
                value = (value << 4) | std::uint32_t(digit);
                ++start;
            }
            if (start == count) return DecodeStatus::TruncatedControl;
            // The original parser consumes the first non-hex word. Only
            // the asset's verified #HEX# format is admitted by this API.
            if (!digits || words[start] != '#') return DecodeStatus::UnsupportedControl;
            ++start;
            append_control(out, ControlKind::VoicePrefix, first, start - first, value);
        }
        if (options.story != StoryKind::None && start < count && words[start] == '$') {
            if (count - start < 3) return DecodeStatus::TruncatedControl;
            if (words[start+1] < '0' || words[start+1] > '9' || words[start+2] < '0' || words[start+2] > '9')
                return DecodeStatus::UnsupportedControl;
            const std::uint32_t value = (words[start+1]-'0')*10u + words[start+2]-'0';
            append_control(out, ControlKind::NumericCue, start, 3, value);
            start += 3;
        }
        if (options.story == StoryKind::Hint && start < count && words[start] == '*') {
            append_control(out, ControlKind::HideHint, start, 1);
            out.hidden_hint = true;
            output = std::move(out);
            return DecodeStatus::Ok;
        }

        std::size_t last_backslash = count;
        if (options.mode == DecodeMode::CenterLastBackslash)
            for (std::size_t i = start; i < count; ++i) if (words[i] == 0x5C) last_backslash = i;
        for (std::size_t i = start; i < count;) {
            const std::uint16_t id = words[i];
            if (options.mode == DecodeMode::SkipHashFourWords && id == '#') {
                if (count - i < 4) return DecodeStatus::TruncatedControl;
                append_control(out, ControlKind::SkipHashFourWords, i, 4);
                i += 4; continue;
            }
            Token token{};
            token.glyph_id = id; token.source_word = i++; token.source_words = 1;
            token.unicode_offset = out.unicode.size();
            if (token.source_word == last_backslash || (options.mode == DecodeMode::Paragraph && id == 10)) {
                token.kind = TokenKind::LineBreak; token.unicode = '\n';
            } else {
                const auto* metric = glyph_metric(id, options.russian);
                if (!metric) return DecodeStatus::UnknownGlyph;
                const int owner = original_icon_owner(id);
                const bool icon = options.glyph_flags ? options.glyph_flags[id] != 0x41 :
                    options.icons == IconPolicy::OriginalAssignments && owner >= 0;
                if (icon && owner < 0) return DecodeStatus::UnsupportedGlyphFlags;
                if (icon) {
                    token.kind = TokenKind::InlineIcon; token.icon_owner = std::int16_t(owner);
                    token.unicode = 0xFFFC;
                } else {
                    token.kind = TokenKind::Text; token.unicode = metric->unicode;
                }
            }
            out.unicode.push_back(char16_t(token.unicode));
            out.tokens.push_back(token);
        }
        output = std::move(out);
        return DecodeStatus::Ok;
    } catch (const std::bad_alloc&) {
        return DecodeStatus::AllocationFailure;
    }
}

} // namespace hp1_native::text
