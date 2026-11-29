#pragma once
#include "text_decode.h"
#include <array>

namespace hp1_native::text {

// Recovered argument order and alignment from196E4..1A114/53CF8, expressed
// as ordinary native data. Coordinates use the original512-unit UI space.
enum class PrintKind { CenterInWidth, CenterAtX, LeftOrRightAtX, Positioned, CounterCentered };
struct PrintSpec {
    PrintKind kind = PrintKind::Positioned;
    float x = 0, baseline_y = 0, width = 512, line_pitch = 16;
    bool right_aligned = false;
    std::uint8_t red = 128, green = 128, blue = 128;
};
struct DisplayLine {
    Decoded run;
    float x = 0, baseline_y = 0, measured_width = 0;
    std::uint8_t red = 128, green = 128, blue = 128;
};
// Whole-run shaping/measurement callback, including measured inline objects.
// The recovered code does not substitute old glyph advances for this result.
using MeasureRun = float (*)(const Decoded&, void*) noexcept;
DecodeStatus prepare_print(const std::uint16_t* words, std::size_t available,
                           const Options&, const PrintSpec&, MeasureRun,
                           void* context, std::vector<DisplayLine>& output) noexcept;

enum class SelectionStyle { Gray140Or80, Gray128Or64, Pulse96To144 };
struct PulseState { std::uint32_t brightness = 128; bool rising = false, update_requested = false; };
// Original19F44 pulse state is updated at most once after its request latch.
// No hidden timer/frame/clock is advanced by preparing a display request.
std::uint32_t selection_rgb(SelectionStyle, bool selected,
                            std::uint32_t flags, PulseState&) noexcept;

struct WrappedLine {
    std::vector<std::uint16_t> glyphs; // excludes NUL/dropped delimiter
    bool explicit_break_after = false;
    std::size_t source_start = 0, source_end = 0;
};
struct OriginalWrap {
    std::vector<WrappedLine> lines;
    std::uint32_t final_scanned_width = 0;
};
// Restored bounded52804 line splitting, separated from its speech/state
// effects. Uses passed asset widths;452/79/9 are source format limits.
// Modern visible-page layout can reflow the resulting logical page with its
// own font metrics while page selection and audio remain separate concerns.
DecodeStatus wrap_original(const std::uint16_t*, std::size_t available,
                          const std::array<std::uint8_t, glyph_count>& advances,
                          bool french_punctuation_rule, OriginalWrap&) noexcept;

struct PageSelection { std::size_t first = 0, count = 0, maximum_lines = 3; };
bool select_page(std::size_t line_count, std::size_t first,
                 bool choices, PageSelection&) noexcept;
bool next_page(std::size_t line_count, const PageSelection&, PageSelection&) noexcept;
// Build one typed paragraph from selected logical lines. Soft wraps join with
// a space; original explicit newlines remain actual LineBreak tokens.
DecodeStatus decode_visible_page(const OriginalWrap&, const PageSelection&,
                                 const Options&, Decoded&) noexcept;
// These are the original u16 timer calculations, not modern visual widths
// and not milliseconds. They deliberately have no clock/audio side effect.
std::uint16_t original_initial_duration(std::size_t visible_glyph_words) noexcept;
std::uint16_t original_next_duration(std::uint32_t legacy_width_sum) noexcept;

} // namespace hp1_native::text
