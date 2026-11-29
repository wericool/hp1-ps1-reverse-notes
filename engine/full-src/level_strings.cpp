#include "level_strings.h"

#include <array>
#include <cstring>
#include <fstream>
#include <new>
#include <utility>

namespace hp1native {
namespace {
std::uint16_t little16(const std::uint8_t* p) noexcept {
    return std::uint16_t(p[0]) | (std::uint16_t(p[1]) << 8);
}
std::uint32_t little32(const std::uint8_t* p) noexcept {
    return std::uint32_t(p[0]) | (std::uint32_t(p[1]) << 8) |
           (std::uint32_t(p[2]) << 16) | (std::uint32_t(p[3]) << 24);
}
LevelStringsStatus fail(LevelStringsStatus status, std::size_t offset,
                        std::size_t entry, const char* stage, LevelStringsError* error) noexcept {
    if (error) *error = {status, offset, entry, stage};
    return status;
}
} // namespace

LevelStringsStatus parse_xspl_strings(const std::uint8_t* bytes, std::size_t size,
                                     LevelStrings& output, LevelStringsError* error) noexcept {
    if (!bytes) return fail(LevelStringsStatus::InvalidArgument, 0, 0, "input", error);
    if (size > max_level_strings_section_bytes)
        return fail(LevelStringsStatus::TooLarge, 0, 0, "section_size", error);
    if (size < 12) return fail(LevelStringsStatus::Truncated, size, 0, "xspl_header", error);
    try {
        LevelStrings candidate;
        candidate.source_bytes = size;
        candidate.language_count = little32(bytes);
        candidate.string_count = little32(bytes + 4);
        candidate.word_count_header = little32(bytes + 8);
        if (candidate.language_count > 16 || candidate.string_count > 100000)
            return fail(LevelStringsStatus::InvalidHeader, 0, 0, "xspl_counts", error);
        candidate.slots_per_string = candidate.language_count + 1;
        const std::uint64_t number64 = std::uint64_t(candidate.slots_per_string) * candidate.string_count;
        if (number64 > max_level_strings_entries)
            return fail(LevelStringsStatus::TooLarge, 4, 0, "entry_count", error);
        const std::size_t number = static_cast<std::size_t>(number64);
        const std::size_t start = 12 + 4 * number;
        if (start > size)
            return fail(LevelStringsStatus::Truncated, 12, 0, "xspl_offsets", error);
        candidate.glyph_blob_offset = static_cast<std::uint32_t>(start);
        const std::size_t blob_bytes = size - start;
        if (blob_bytes & 1)
            return fail(LevelStringsStatus::InvalidHeader, size - 1, 0, "odd_glyph_blob", error);

        std::vector<std::uint32_t> offsets;
        offsets.reserve(number);
        for (std::size_t i = 0; i < number; ++i) {
            const auto value = little32(bytes + 12 + 4 * i);
            if ((i == 0 && value != 0) || (value & 1) || value > blob_bytes ||
                (i != 0 && value < offsets.back()))
                return fail(LevelStringsStatus::InvalidOffset, 12 + 4 * i, i, "glyph_offset", error);
            offsets.push_back(value);
        }
        candidate.entries.reserve(number);
        for (std::size_t i = 0; i < number; ++i) {
            const std::size_t first = offsets[i];
            const std::size_t last = i + 1 < number ? offsets[i + 1] : blob_bytes;
            if (last - first < 2)
                return fail(LevelStringsStatus::InvalidOffset, 12 + 4 * i, i, "empty_glyph_span", error);
            if (little16(bytes + start + last - 2) != 0)
                return fail(LevelStringsStatus::Unterminated, start + last - 2, i, "glyph_terminator", error);
            LevelGlyphString entry;
            entry.blob_byte_offset = static_cast<std::uint32_t>(first);
            entry.section_byte_offset = static_cast<std::uint32_t>(start + first);
            entry.payload_bytes = static_cast<std::uint32_t>(last - first);
            entry.content_words = (last - first) / 2;
            entry.glyphs.reserve(entry.content_words);
            bool terminated = false;
            for (std::size_t p = first; p < last; p += 2) {
                const auto word = little16(bytes + start + p);
                if (word == 0 && !terminated) {
                    entry.content_words = entry.glyphs.size();
                    terminated = true;
                }
                entry.glyphs.push_back(word);
            }
            candidate.entries.push_back(std::move(entry));
        }
        candidate.xspl.assign(bytes, bytes + size);
        output = std::move(candidate);
        if (error) *error = {};
        return LevelStringsStatus::Ok;
    } catch (const std::bad_alloc&) {
        return fail(LevelStringsStatus::AllocationFailure, 0, 0, "allocation", error);
    } catch (...) {
        return fail(LevelStringsStatus::InvalidArgument, 0, 0, "unexpected", error);
    }
}

LevelStringsStatus parse_level_strings_wad(const std::uint8_t* bytes, std::size_t size,
                                          LevelStrings& output, LevelStringsError* error) noexcept {
    if (!bytes) return fail(LevelStringsStatus::InvalidArgument, 0, 0, "input", error);
    if (size > max_level_strings_wad_bytes)
        return fail(LevelStringsStatus::TooLarge, 0, 0, "wad_size", error);
    if (size < 4) return fail(LevelStringsStatus::Truncated, size, 0, "wad_prefix", error);
    try {
        constexpr std::array<const char*, 7> tags{{"XSPT", "XSPS", "FINU", "XSPL", "XSPD", "TROP", " DNE"}};
        std::size_t position = 4, xspl_offset = 0, xspl_size = 0;
        for (const auto* tag : tags) {
            if (size - position < 8)
                return fail(LevelStringsStatus::Truncated, position, 0, "wad_section_header", error);
            if (std::memcmp(bytes + position, tag, 4) != 0)
                return fail(LevelStringsStatus::UnsupportedWad, position, 0, "wad_section_order", error);
            const auto length = little32(bytes + position + 4);
            position += 8;
            if (length > size - position)
                return fail(LevelStringsStatus::Truncated, position, 0, "wad_section_payload", error);
            if (std::memcmp(tag, "XSPL", 4) == 0) {
                xspl_offset = position;
                xspl_size = length;
            }
            position += length;
        }
        if (position != size)
            return fail(LevelStringsStatus::UnsupportedWad, position, 0, "wad_trailing_data", error);
        LevelStrings candidate;
        LevelStringsError section_error;
        const auto status = parse_xspl_strings(bytes + xspl_offset, xspl_size, candidate, &section_error);
        if (status != LevelStringsStatus::Ok)
            return fail(status, xspl_offset + section_error.file_offset, section_error.entry_index,
                        section_error.stage, error);
        candidate.from_wad = true;
        candidate.wad_prefix = little32(bytes);
        candidate.xspl_file_offset = static_cast<std::uint32_t>(xspl_offset);
        candidate.source_bytes = size;
        output = std::move(candidate);
        if (error) *error = {};
        return LevelStringsStatus::Ok;
    } catch (const std::bad_alloc&) {
        return fail(LevelStringsStatus::AllocationFailure, 0, 0, "allocation", error);
    } catch (...) {
        return fail(LevelStringsStatus::InvalidArgument, 0, 0, "unexpected", error);
    }
}

LevelStringsStatus load_level_strings(const std::filesystem::path& path, LevelStrings& output,
                                     LevelStringsError* error) noexcept {
    try {
        std::ifstream file(path, std::ios::binary | std::ios::ate);
        if (!file) return fail(LevelStringsStatus::IoFailure, 0, 0, "open", error);
        const auto end = file.tellg();
        if (end < 0) return fail(LevelStringsStatus::IoFailure, 0, 0, "size", error);
        if (static_cast<std::uint64_t>(end) > max_level_strings_wad_bytes)
            return fail(LevelStringsStatus::TooLarge, 0, 0, "wad_size", error);
        std::vector<std::uint8_t> bytes(static_cast<std::size_t>(end));
        file.seekg(0);
        if (!bytes.empty() && !file.read(reinterpret_cast<char*>(bytes.data()), static_cast<std::streamsize>(bytes.size())))
            return fail(LevelStringsStatus::IoFailure, 0, 0, "read", error);
        if (bytes.empty()) return fail(LevelStringsStatus::Truncated, 0, 0, "wad_prefix", error);
        LevelStrings candidate;
        const auto status = parse_level_strings_wad(bytes.data(), bytes.size(), candidate, error);
        if (status == LevelStringsStatus::Ok) {
            candidate.source = path;
            output = std::move(candidate);
        }
        return status;
    } catch (const std::bad_alloc&) {
        return fail(LevelStringsStatus::AllocationFailure, 0, 0, "allocation", error);
    } catch (...) {
        return fail(LevelStringsStatus::IoFailure, 0, 0, "filesystem", error);
    }
}

const LevelGlyphString* find_level_string(const LevelStrings& table, std::size_t language,
                                        std::size_t string_id) noexcept {
    if (language >= table.language_count || string_id >= table.string_count ||
        table.slots_per_string != table.language_count + 1 || table.language_count > 16)
        return nullptr;
    const std::uint64_t index = std::uint64_t(string_id) * table.slots_per_string + language;
    return index < table.entries.size() ? &table.entries[static_cast<std::size_t>(index)] : nullptr;
}
hp1_native::text::DecodeStatus decode_level_string(const LevelStrings& table, std::size_t language,
                                                 std::size_t string_id,
                                                 const hp1_native::text::Options& options,
                                                 hp1_native::text::Decoded& output) noexcept {
    const auto* entry = find_level_string(table, language, string_id);
    if (!entry) return hp1_native::text::DecodeStatus::InvalidArgument;
    return hp1_native::text::decode(entry->glyphs.data(), entry->glyphs.size(), options, output);
}
} // namespace hp1native
