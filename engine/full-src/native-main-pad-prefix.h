#pragma once
#include "native-pad.h"
#include <filesystem>
#include <fstream>
namespace hp1native {
inline bool qualify_native_main_pad_prefix(const std::filesystem::path& gam,std::string& error){
    std::ifstream f(gam,std::ios::binary);f.seekg(0x10710-0xf800);std::uint64_t hash=14695981039346656037ull;
    for(unsigned n=0;n<64;++n){const auto b=f.get();if(b<0){error="Main10710 source truncated";return false;}hash=(hash^std::uint8_t(b))*1099511628211ull;}
    if(hash!=6647131460598552362ull){error="Main10710 source differs";return false;}error.clear();return true;
}
struct NativeMainPadPrefixReceipt;
struct NativeMainPadPrefixCall {
    void* context=nullptr;
    bool (*poll)(void*,std::string&)=nullptr;
    const NativeMainPadPrefixReceipt* (*snapshot)(void*)=nullptr;
};
struct NativeMainPadPrefixReceipt {
    bool returned=false,disconnected_reset=false;
    std::uint64_t ordinal=0,pool_generation=0,receive_generation=0,total_polls=0;
    std::uint32_t source_call=0x10720,source_return=0x10728;
    NativePadContext context;
    NativePadWords before,after;
};
}
