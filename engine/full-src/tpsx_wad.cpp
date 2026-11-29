#include "tpsx_wad.h"
#include <cstring>
#include <fstream>
namespace hp1native {
bool load_tpsx_wad(const std::filesystem::path& path,TpsxImage& out,std::string& error){
    std::ifstream input(path,std::ios::binary|std::ios::ate);
    if(!input||input.tellg()<12||input.tellg()>64*1024*1024){error="Cannot read bounded HP1 TPSX WAD";return false;}
    std::vector<std::uint8_t> bytes(static_cast<std::size_t>(input.tellg()));input.seekg(0);
    input.read(reinterpret_cast<char*>(bytes.data()),static_cast<std::streamsize>(bytes.size()));
    if(!input){error="Incomplete TPSX WAD read";return false;}
    std::size_t pos=4;
    for(unsigned section=0;section<128&&pos<bytes.size();++section){
        if(bytes.size()-pos<8){error="Truncated TPSX WAD section";return false;}
        std::uint32_t size=0;for(unsigned j=0;j<4;++j)size|=std::uint32_t(bytes[pos+4+j])<<(8*j);
        if(size>bytes.size()-pos-8){error="TPSX WAD section exceeds file";return false;}
        if(std::memcmp(bytes.data()+pos,"XSPT",4)==0){
            const std::vector<std::uint8_t> payload(bytes.begin()+static_cast<std::ptrdiff_t>(pos+8),bytes.begin()+static_cast<std::ptrdiff_t>(pos+8+size));
            return decode_tpsx_image(payload,out,error);
        }
        if(std::memcmp(bytes.data()+pos," DNE",4)==0)break;
        pos+=8+size;
    }
    error="TPSX section missing from WAD";return false;
}
}
