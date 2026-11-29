#pragma once
#include <array>
#include <cstdint>
#include <string>
#include <vector>
namespace hp1native {
struct AudioBankRange {std::uint32_t offset=0,size=0;}; // Relative to XSPS read buffer.
struct AudioSampleBankLayout {
    bool source_upload_called=false,rounded_read_extent_available=false;
    std::uint32_t index=0,count=0,declared_bytes=0,rounded_bytes=0;
    AudioBankRange table,samples;
    std::vector<std::array<std::uint8_t,20>> descriptors;
};
struct AudioBankLayout {
    std::uint32_t wad_payload_offset=0,declared_chunk_bytes=0,flags=0;
    std::uint32_t auxiliary_count=0,directory_count=0,rewind_relative_offset=0;
    AudioBankRange auxiliary,directory;
    std::array<AudioSampleBankLayout,2> banks{};
    // Declared XSPS bytes only. No later WAD section/heap alignment padding
    // is silently made part of the actual17F48 read.
    std::vector<std::uint8_t> declared_chunk;
};
// Native raw data parsing following the actual17F50..1809C cursor arithmetic.
// Does not execute107D4/10CDC, resource/header mutations, upload or1082C.
// Complete standard selected-map WAD chain required; atomic host refusal.
bool parse_audio_bank_layout(const std::uint8_t*,std::size_t,AudioBankLayout&,std::string&);
}
