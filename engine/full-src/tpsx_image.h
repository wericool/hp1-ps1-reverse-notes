#pragma once
#include <array>
#include <cstddef>
#include <cstdint>
#include <string>
#include <vector>

namespace hp1native {
// CPU-only HP1 image data. The final16 descriptor slots belong to the future
// frame overlay; decoding immutable bytes does not initialize that journal.
struct TpsxImage {
    std::uint32_t flags=0, rows=0, stored_descriptor_count=0;
    std::vector<std::array<std::uint8_t,12>> descriptors;
    std::vector<std::uint8_t> page;
    // Empty mask means every stored byte is known. Otherwise one flag per byte;
    // original1764C may leave the final halfword unwritten. Placeholder bytes
    // with mask0 are not decoded zeros or original heap preimages.
    std::vector<std::uint8_t> page_known;
    std::uint32_t decoded_word_count=0;
};
struct TpsxPixel {
    std::uint16_t source_word=0;
    bool stp=false;
    std::array<std::uint8_t,4> rgba{};
};
// Payload begins with flags, immediately after XSPT tag+size.
// No disk/GPU/guest code. All failures leave output unchanged.
bool decode_tpsx_image(const std::vector<std::uint8_t>& payload,
                       TpsxImage& out,std::string& error);
// Exact stored row extent; unencoded VRAM is not synthesized.
bool valid_tpsx_image_extent(const TpsxImage& image) noexcept;
bool known_tpsx_image_bytes(const TpsxImage& image,std::size_t offset,std::size_t count) noexcept;
// Exact local page texel coordinates; no exporter ceil-to-even rounding.
// Binary alpha/RGB are a Windows projection; raw STP remains available.
bool sample_tpsx_pixel(const TpsxImage& image,
                       const std::array<std::uint8_t,12>& descriptor,
                       unsigned x,unsigned y,TpsxPixel& out,std::string& error);
}
