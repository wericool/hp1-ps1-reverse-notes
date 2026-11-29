#pragma once
#include <array>
#include <cstdint>
#include <filesystem>
#include <fstream>
#include <string>
#include <vector>
namespace hp1native {
// Immutable bytes loaded by103FC->11804 before2309C uploads the rectangles.
// This is native asset storage, not mutable guest RAM or another Globals bank.
struct NativeReflectionSource {
    bool known=false;
    std::uint64_t fingerprint=0;
    std::array<std::uint8_t,0x1020> bytes{};
    std::array<std::uint16_t,16> palette{};
    std::vector<std::uint16_t> bitmap;
};
inline bool load_native_reflection_source(const std::filesystem::path& gam,const std::filesystem::path& asset,NativeReflectionSource& out,std::string& error){
    std::ifstream source(gam,std::ios::binary);source.seekg(0x11804-0xf800);std::uint64_t h=14695981039346656037ull;
    for(unsigned j=0;j<56;++j){const auto v=source.get();if(v<0){error="Reflection loader source truncated";return false;}h=(h^std::uint8_t(v))*1099511628211ull;}
    if(h!=7003626665003856263ull){error="Reflection11804 source differs";return false;}
    source.seekg(0x77704-0xf800);std::array<char,12> name{};source.read(name.data(),name.size());
    if(!source||std::string(name.data(),11)!="REFLECT.DAT"||name[11]){error="Reflection103FC filename source differs";return false;}
    std::ifstream file(asset,std::ios::binary|std::ios::ate);if(!file||file.tellg()!=0x1020){error="REFLECT.DAT must contain original4128 bytes";return false;}
    try{NativeReflectionSource next;file.seekg(0);file.read(reinterpret_cast<char*>(next.bytes.data()),next.bytes.size());if(!file){error="REFLECT.DAT read failed";return false;}
        h=14695981039346656037ull;for(auto v:next.bytes)h=(h^v)*1099511628211ull;
        if(h!=17907472716184338537ull){error="Europe reflection asset differs";return false;}
        const auto word=[&](unsigned at){return std::uint16_t(next.bytes[at])|std::uint16_t(next.bytes[at+1])<<8;};
        for(unsigned j=0;j<16;++j)next.palette[j]=std::uint16_t(word(2*j));
        next.bitmap.resize(1024);for(unsigned j=0;j<1024;++j)next.bitmap[j]=std::uint16_t(word(32+2*j));
        next.fingerprint=h;next.known=true;out=std::move(next);error.clear();return true;
    }catch(const std::exception& e){error=e.what();return false;}
}
}
