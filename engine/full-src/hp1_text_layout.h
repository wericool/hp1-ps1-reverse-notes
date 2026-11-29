#pragma once

#include <cstdint>
#include <string>
#include <vector>

// Host text only. This module reads no guest/GPU/input/settings state.
// Coordinates and measurements are square DIPs; the caller maps game anchors
// and clipping to that space. pixels_per_dip is a uniform raster scale, never
// an independent horizontal glyph stretch.
namespace hp1_text {

enum class Alignment { left, center, right };
enum class Error {
    none, invalid_input, invalid_utf16, allocation, factory, font_missing,
    layout, metrics, raster, raster_bounds, unsupported_draw
};

struct Request {
    std::u16string text;
    std::u16string family = u"Georgia"; // OS font; no redistributed font file.
    float font_size = 26.0f;
    float max_width = 2048.0f;
    float max_height = 512.0f;
    float pixels_per_dip = 1.0f;
    bool bold = false;
    bool wrap = true;
    Alignment alignment = Alignment::left;
};

struct Line {
    std::uint32_t text_start = 0, text_length = 0;
    std::uint32_t trailing_whitespace_length = 0, newline_length = 0;
    float left = 0, top = 0, width = 0, width_including_trailing_whitespace = 0;
    float height = 0, baseline = 0; // baseline is absolute within the layout.
};

struct Cluster {
    std::uint32_t text_start = 0, text_length = 0, line = 0;
    float left = 0, top = 0, width = 0, height = 0;
    float leading_x = 0, leading_y = 0;
    bool whitespace = false, newline = false, can_wrap_after = false;
    bool right_to_left = false;
};

struct Result {
    Error error = Error::none;
    std::int32_t hresult = 0;
    float left = 0, top = 0, width = 0, height = 0;
    float width_including_trailing_whitespace = 0, baseline = 0;
    bool overflow_x = false, overflow_y = false;
    std::vector<Line> lines;
    std::vector<Cluster> clusters;

    // Integer physical-pixel ink bounds relative to the layout origin.
    // Bearings may make ink_left/top negative. Empty ink has zero dimensions.
    int ink_left = 0, ink_top = 0, ink_width = 0, ink_height = 0;
    std::vector<std::uint8_t> alpha; // tightly packed A8, white straight RGB.
    std::uint32_t glyph_runs = 0;
};

// One IDWriteTextLayout supplies measurement, cluster positions AND raster.
// Bounded to 32768 UTF-16 units; physical layout and raster edges <=8192,
// <=16Mi pixels. OpenType kerning and standard ligatures are enabled.
// Complete ink is returned; the caller applies its explicit viewport clip.
// max_height overflow is reported, not silently clipped or reported as fit.
// Failure replaces output with an empty result plus the exact error/HRESULT.
bool layout(const Request& request, Result& output) noexcept;
const char* error_name(Error error) noexcept;

} // namespace hp1_text
