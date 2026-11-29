#pragma once
#include <array>
#include <cstdint>
#include <filesystem>
#include <fstream>
#include <string>
#include <vector>
namespace hp1native {
enum class NativeStoryImageKind { Story,Page };
struct NativeStoryImage {
    NativeStoryImageKind kind=NativeStoryImageKind::Story;
    std::uint32_t width=0,height=0;
    std::uint64_t source_fnv1a=0;
    std::array<std::uint16_t,256> palette{};
    std::vector<std::uint8_t> indices,rgba;
};
// Source124A0/125D0: CLUT512 bytes followed by indexed8 pixels.
// Binary alpha/RGB8 are the existing native TPSX projection; raw palette
// retains STP for later primitive blending. No guest VRAM/device is created.
inline bool decode_native_story_image(NativeStoryImageKind kind,const std::vector<std::uint8_t>& bytes,
    NativeStoryImage& out,std::string& error){
    const auto width=kind==NativeStoryImageKind::Story?512u:32u,height=kind==NativeStoryImageKind::Story?240u:32u;
    if(bytes.size()!=512u+std::size_t(width)*height){error="Story IMG exact palette/index extent differs";return false;}
    try{
        NativeStoryImage next;next.kind=kind;next.width=width;next.height=height;next.source_fnv1a=14695981039346656037ull;
        for(auto byte:bytes){next.source_fnv1a=(next.source_fnv1a^byte)*1099511628211ull;}
        for(unsigned colour=0;colour<256;++colour){next.palette[colour]=std::uint16_t(bytes[2*colour])|(std::uint16_t(bytes[2*colour+1])<<8);}
        next.indices.assign(bytes.begin()+512,bytes.end());next.rgba.resize(next.indices.size()*4);
        for(std::size_t pixel=0;pixel<next.indices.size();++pixel){const auto colour=next.palette[next.indices[pixel]];
            for(unsigned channel=0;channel<3;++channel){next.rgba[4*pixel+channel]=std::uint8_t(((((colour>>(5*channel))&31u)*527u)+23u)>>6);}
            next.rgba[4*pixel+3]=colour?255:0;
        }
        out=std::move(next);error.clear();return true;
    }catch(const std::bad_alloc&){error="Story IMG native allocation refused";return false;}
}
inline bool load_native_story_image(const std::filesystem::path& path,NativeStoryImageKind kind,
    NativeStoryImage& out,std::string& error){
    try{
        std::ifstream file(path,std::ios::binary|std::ios::ate);
        const auto size=kind==NativeStoryImageKind::Story?123392:1536;
        if(!file||file.tellg()!=size){error="Story IMG file missing or incorrect exact size";return false;}
        std::vector<std::uint8_t> bytes(static_cast<std::size_t>(size));file.seekg(0);
        if(!file.read(reinterpret_cast<char*>(bytes.data()),size)){error="Story IMG read incomplete";return false;}
        return decode_native_story_image(kind,bytes,out,error);
    }catch(const std::bad_alloc&){error="Story IMG read allocation refused";return false;}
}
}
