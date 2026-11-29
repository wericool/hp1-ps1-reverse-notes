#include "recovered_text.h"

#include <algorithm>
#include <cmath>
#include <new>
#include <utility>

namespace hp1_native::text {
namespace {
Decoded slice_run(const Decoded& source, std::size_t first, std::size_t end) {
    Decoded out;
    for (const auto& token : source.tokens) {
        if (token.unicode_offset < first || token.unicode_offset >= end || token.kind == TokenKind::LineBreak) continue;
        Token copy = token;
        copy.unicode_offset = out.unicode.size();
        if (copy.kind != TokenKind::Control) out.unicode.push_back(char16_t(copy.unicode));
        out.tokens.push_back(copy);
    }
    out.words_consumed = source.words_consumed;
    return out;
}
bool finite_coordinate(float value) noexcept { return std::isfinite(value) && std::abs(value) <= 1'000'000.0f; }
bool punctuation(std::uint16_t id) noexcept { return id == '.' || id == '!' || id == '?' || id == ';' || id == ':'; }
} // namespace

DecodeStatus prepare_print(const std::uint16_t* words, std::size_t available,
                           const Options& options, const PrintSpec& spec,
                           MeasureRun measure, void* context,
                           std::vector<DisplayLine>& output) noexcept {
    if (!measure || !finite_coordinate(spec.x) || !finite_coordinate(spec.baseline_y) ||
        !finite_coordinate(spec.width) || !finite_coordinate(spec.line_pitch) || spec.width < 0 || spec.line_pitch < 0)
        return DecodeStatus::InvalidArgument;
    Options decoding = options;
    decoding.story = StoryKind::None;
    switch (spec.kind) {
    case PrintKind::CenterInWidth: decoding.mode = DecodeMode::CenterLastBackslash; break;
    case PrintKind::Positioned: decoding.mode = DecodeMode::SkipHashFourWords; break;
    case PrintKind::CenterAtX: case PrintKind::LeftOrRightAtX: case PrintKind::CounterCentered:
        decoding.mode = DecodeMode::Raw; break;
    default: return DecodeStatus::InvalidArgument;
    }
    //53CF8 measures with19704 but draws raw. No coherent interpretation of
    // an embedded hash has been established; decline that unusual input.
    if (spec.kind == PrintKind::CounterCentered && words)
        for (std::size_t i = 0; i < std::min(available, max_input_words) && words[i]; ++i)
            if (words[i] == '#') return DecodeStatus::UnsupportedControl;
    Decoded decoded;
    const auto status = decode(words, available, decoding, decoded);
    if (status != DecodeStatus::Ok) return status;
    try {
        std::vector<DisplayLine> lines;
        std::size_t first = 0;
        for (std::size_t end = 0; end <= decoded.unicode.size(); ++end) {
            if (end != decoded.unicode.size() && std::none_of(decoded.tokens.begin(), decoded.tokens.end(),
                [end](const Token& token) { return token.kind == TokenKind::LineBreak && token.unicode_offset == end; })) continue;
            DisplayLine line;
            line.run = slice_run(decoded, first, end);
            line.measured_width = measure(line.run, context);
            if (!std::isfinite(line.measured_width) || line.measured_width < 0 || line.measured_width > 1'000'000.0f)
                return DecodeStatus::InvalidArgument;
            switch (spec.kind) {
            case PrintKind::CenterInWidth: line.x = (spec.width - line.measured_width) * 0.5f; break;
            case PrintKind::CenterAtX: case PrintKind::CounterCentered: line.x = spec.x - line.measured_width * 0.5f; break;
            case PrintKind::LeftOrRightAtX: line.x = spec.x - (spec.right_aligned ? line.measured_width : 0); break;
            case PrintKind::Positioned: line.x = spec.x; break;
            }
            line.baseline_y = spec.baseline_y + float(lines.size()) * spec.line_pitch;
            line.red = spec.red; line.green = spec.green; line.blue = spec.blue;
            lines.push_back(std::move(line));
            first = end + 1;
        }
        output = std::move(lines);
        return DecodeStatus::Ok;
    } catch (const std::bad_alloc&) { return DecodeStatus::AllocationFailure; }
}

std::uint32_t selection_rgb(SelectionStyle style, bool selected, std::uint32_t flags, PulseState& pulse) noexcept {
    std::uint32_t gray;
    if (style == SelectionStyle::Gray140Or80) gray = selected ? 140u : 80u;
    else if (style == SelectionStyle::Gray128Or64) gray = selected ? 128u : 64u;
    else if (!selected || (flags & 4u)) gray = selected ? 128u : 64u;
    else {
        if (pulse.update_requested) {
            if (pulse.rising) {
                pulse.brightness += 3u;
                if (pulse.brightness >= 145u) { pulse.brightness = 144; pulse.rising = false; }
            } else {
                pulse.brightness -= 3u;
                if (pulse.brightness < 96u) { pulse.brightness = 96; pulse.rising = true; }
            }
            pulse.update_requested = false;
        }
        gray = pulse.brightness & 0xFFu;
    }
    return gray | (gray << 8) | (gray << 16);
}

DecodeStatus wrap_original(const std::uint16_t* words, std::size_t available,
                           const std::array<std::uint8_t, glyph_count>& advance,
                           bool french, OriginalWrap& output) noexcept {
    if (!words || !available) return DecodeStatus::InvalidArgument;
    if (available > max_input_words) return DecodeStatus::TooLong;
    std::size_t length = 0;
    while (length < available && words[length]) {
        if (words[length] >= glyph_count) return DecodeStatus::UnknownGlyph;
        ++length;
    }
    if (length == available) return DecodeStatus::Unterminated;
    try {
        OriginalWrap out;
        std::size_t start = 0, offset = 0, last_space = 0, previous_space = 0;
        std::uint32_t width = 0;
        for (;;) {
            if (start + offset > length) return DecodeStatus::Unterminated;
            const std::uint16_t id = words[start + offset];
            if (id == ' ') { previous_space = last_space; last_space = offset; }
            else if (id == 0 || id == 10) last_space = offset;
            if (id != 0 && id != 10) width += advance[id];
            const bool cut = id == 0 || id == 10 || width > 452 || offset >= 79;
            if (!cut) { ++offset; continue; }
            bool keep_current = false;
            if (!last_space) {
                last_space = offset;
                keep_current = width > 452 || offset >= 79;
            }
            if (french && start + last_space + 1 <= length && punctuation(words[start + last_space + 1]))
                last_space = previous_space;
            if (out.lines.size() >= 9) return DecodeStatus::TooLong;
            WrappedLine line;
            line.source_start = start; line.source_end = start + last_space;
            line.glyphs.assign(words + start, words + start + last_space);
            line.explicit_break_after = words[start + last_space] == 10;
            out.lines.push_back(std::move(line));
            if (!id) { out.final_scanned_width = width; break; }
            const std::size_t next = start + last_space + (keep_current ? 0 : 1);
            // A single source glyph wider than the format can make the
            // original loop non-progressing. Refuse instead of hanging.
            if (next <= start) return DecodeStatus::UnsupportedControl;
            start = next; offset = last_space = previous_space = 0; width = 0;
        }
        output = std::move(out);
        return DecodeStatus::Ok;
    } catch (const std::bad_alloc&) { return DecodeStatus::AllocationFailure; }
}

bool select_page(std::size_t line_count, std::size_t first, bool choices, PageSelection& output) noexcept {
    if (line_count > 9 || first > line_count) return false;
    PageSelection next;
    next.first = first; next.maximum_lines = choices ? 2 : 3;
    next.count = std::min(line_count - first, next.maximum_lines);
    output = next; return true;
}
bool next_page(std::size_t line_count, const PageSelection& current, PageSelection& output) noexcept {
    if ((current.maximum_lines != 2 && current.maximum_lines != 3) || current.count > current.maximum_lines ||
        current.first > line_count || current.count > line_count - current.first || !current.count) return false;
    return select_page(line_count, current.first + current.count, current.maximum_lines == 2, output);
}

DecodeStatus decode_visible_page(const OriginalWrap& wrapped, const PageSelection& page,
                                 const Options& options, Decoded& output) noexcept {
    if ((page.maximum_lines != 2 && page.maximum_lines != 3) || page.count > page.maximum_lines ||
        page.first > wrapped.lines.size() || page.count > wrapped.lines.size() - page.first)
        return DecodeStatus::InvalidArgument;
    try {
        std::vector<std::uint16_t> words;
        for (std::size_t i = 0; i < page.count; ++i) {
            const auto& line = wrapped.lines[page.first + i];
            if (line.glyphs.size() > 79) return DecodeStatus::TooLong;
            words.insert(words.end(), line.glyphs.begin(), line.glyphs.end());
            if (i + 1 < page.count) words.push_back(line.explicit_break_after ? 10 : ' ');
        }
        words.push_back(0);
        Options decoding = options;
        decoding.story = StoryKind::None; decoding.mode = DecodeMode::Paragraph;
        return decode(words.data(), words.size(), decoding, output);
    } catch (const std::bad_alloc&) { return DecodeStatus::AllocationFailure; }
}

std::uint16_t original_initial_duration(std::size_t count) noexcept { return std::uint16_t(30u + 3u * count); }
std::uint16_t original_next_duration(std::uint32_t width) noexcept { return std::uint16_t(30u + 2u * width); }
} // namespace hp1_native::text
