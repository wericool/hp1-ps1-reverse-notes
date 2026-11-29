#pragma once
#include "tpsx_image.h"
#include <array>
#include <filesystem>
namespace hp1native {
class NativeTextureUploadProfile {
    bool ready_=false;
    std::array<std::array<std::uint16_t,4>,4> rectangles_{};
    friend struct NativeTextureWordAccess;
    friend bool prepare_native_texture_upload(const std::filesystem::path&,NativeTextureUploadProfile&,std::string&);
};
struct NativeTextureWordSnapshot {
    bool allocated=false;
    std::uint64_t generation=0,last_sequence=0;
    std::vector<std::uint16_t> words;
    std::vector<std::uint8_t> known;
};
class OwnedNativeTextureWords {
    NativeTextureWordSnapshot state_;
    friend struct NativeTextureWordAccess;
public: const NativeTextureWordSnapshot& snapshot()const noexcept{return state_;}
};
struct NativeTextureWritePolicy {
    bool known=false,force_high_bit=false,protect_high_bit=false;
};
struct NativeTextureUploadCall {
    bool decoded_source_observed=false,captured_rect_table_matches_shipped=false;
    std::uint64_t generation=0,sequence=0;
    NativeTextureWritePolicy policy;
};
struct NativeTextureWordCopy {
    unsigned source_x=0,source_y=0,destination_x=0,destination_y=0;
    std::uint64_t generation=0,sequence=0;
    NativeTextureWritePolicy policy;
};
// Data storage for the native backend, NOT guest RAM/GPU/MMIO/command execution.
// Initial contents are unknown. Placeholder values never establish source data.
bool allocate_native_texture_words(std::uint64_t generation,std::uint64_t sequence,
    OwnedNativeTextureWords&,std::string&);
// Full shipped Europe GAM qualification + exact r129 table decode. Does not
// establish live loaded-image writer history, transfer timing or driver binding.
bool prepare_native_texture_upload(const std::filesystem::path&,NativeTextureUploadProfile&,std::string&);
// Bounded native upload replacement: place decoded256x256word chunks in qualified
// rectangles. Retain unknown/unloaded areas and prior contents. All-or-nothing
// host failure policy, not original GPU partial-transfer or count behavior.
bool upload_native_texture_words(const NativeTextureUploadProfile&,const NativeTextureUploadCall&,
    const TpsxImage&,OwnedNativeTextureWords&,std::string&);
// Dedicated1word operation for source46810's64 ordered1x1copies. No implicit sync,
// fabricated driver returns or generic GPU command interpreter. Caller supplies
// explicit native policy; unknown required source/protected destination refuses.
bool copy_native_texture_word(const NativeTextureWordCopy&,OwnedNativeTextureWords&,std::string&);
bool read_native_texture_word(const OwnedNativeTextureWords&,unsigned x,unsigned y,
    std::uint16_t&,std::string&);
}
