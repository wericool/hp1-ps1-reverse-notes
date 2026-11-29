#include "level_globals.h"
#include <cstring>
#include <fstream>
#include <stdexcept>
#include <vector>
namespace hp1native {
bool prepare_level_globals_reset(const std::filesystem::path& path,LevelGlobalsResetProfile& output,std::string& error) {
    error.clear();
    try {
        std::ifstream file(path,std::ios::binary|std::ios::ate);
        if(!file||file.tellg()!=0x69800)throw std::runtime_error("Level globals original extent");
        std::vector<unsigned char> bytes(0x69800);file.seekg(0);
        if(!file.read(reinterpret_cast<char*>(bytes.data()),bytes.size()))throw std::runtime_error("Level globals original read");
        const auto word=[&](std::uint32_t address){
            const auto* p=bytes.data()+address-0xf800;
            return std::uint32_t(p[0])|(std::uint32_t(p[1])<<8)|(std::uint32_t(p[2])<<16)|(std::uint32_t(p[3])<<24);
        };
        if(std::memcmp(bytes.data(),"PS-X EXE",8)||word(0xf818)!=0x10000||word(0xf81c)!=0x69000)
            throw std::runtime_error("Level globals original header");
        constexpr std::uint32_t reset[]={0x00002021,0x3c030008,0x2463c8c8,0xac600000,
            0x24840001,0x2c820100,0x1440fffc,0x24630004,0x03e00008,0};
        if(word(0x36e88)!=0x0c00fa2b||word(0x36e8c)!=0)
            throw std::runtime_error("Level globals loader call differs");
        for(std::uint32_t i=0;i<10;++i)if(word(0x3e8ac+i*4)!=reset[i])
            throw std::runtime_error("Level globals reset words differ");
        LevelGlobalsResetProfile candidate;candidate.ready_=true;output=candidate;return true;
    }catch(const std::exception& ex){error=ex.what();return false;}
}
bool initialize_level_globals(const LevelGlobalsResetProfile& profile,std::uint32_t episode,
    hp1_native::gameplay::Globals& globals,LevelGlobalsContext& context,std::string& error) {
    error.clear();
    if(!profile.ready()||context.ready||episode>255){error="Level globals reset admission";return false;}
    globals.values.fill(0);globals.value_kind.fill(hp1_native::gameplay::ValueKind::Integer);globals.value_origin.fill(0);context={true,static_cast<std::uint8_t>(episode)};return true;
}
} // namespace hp1native
