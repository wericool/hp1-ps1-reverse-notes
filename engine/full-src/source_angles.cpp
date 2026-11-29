#include "source_angles.h"
#include <fstream>
#include <limits>
#include <cstring>

namespace hp1native {
bool load_source_angle_table(const std::filesystem::path& path,SourceAngleTable& out,std::string& error) {
    error.clear();
    std::ifstream file(path,std::ios::binary);
    std::array<unsigned char,28> header{};
    if(!file.read(reinterpret_cast<char*>(header.data()),header.size()) ||
       std::memcmp(header.data(),"PS-X EXE",8)!=0 || header[24]!=0 || header[25]!=0 || header[26]!=1 || header[27]!=0) {
        error="Original EU angle executable header/load base differs";return false;
    }
    constexpr std::streamoff offset=0x800+0x6fe14-0x10000;
    std::array<unsigned char,2050> bytes{};
    file.seekg(offset);
    if(!file.read(reinterpret_cast<char*>(bytes.data()),bytes.size())) {
        error="Original EU angle table is truncated or missing";return false;
    }
    SourceAngleTable next;
    for(std::size_t i=0;i<next.values.size();++i) {
        const unsigned raw=unsigned(bytes[i*2])|(unsigned(bytes[i*2+1])<<8);
        if(raw>512 || (i && raw<unsigned(next.values[i-1]))) {
            error="Original EU angle table is outside admitted range/order";return false;
        }
        next.values[i]=static_cast<std::int16_t>(raw);
    }
    if(next.values.front()!=0 || next.values.back()!=512) {
        error="Original EU angle table endpoints differ";return false;
    }
    next.ready=true;out=next;return true;
}
bool source_atan2(const SourceAngleTable& table,std::int32_t x,std::int32_t z,std::int32_t& out) noexcept {
    if(!table.ready || x==std::numeric_limits<std::int32_t>::min() || z==std::numeric_limits<std::int32_t>::min())return false;
    const bool negative_x=x<0,negative_z=z<0;
    const auto ax=static_cast<std::uint32_t>(negative_x?-x:x);
    const auto az=static_cast<std::uint32_t>(negative_z?-z:z);
    if(!ax && !az){out=0;return true;}
    const bool x_smaller=ax<az;
    const auto numerator=x_smaller?ax:az,denominator=x_smaller?az:ax;
    // The original high-bit test chooses division before shifting to prevent
    // a signed32 overflow. Keep both integer truncations, including near ties.
    const auto index=(numerator&0x7fe00000u)?numerator/(denominator>>10):(numerator<<10)/denominator;
    if(index>=table.values.size())return false;
    std::int32_t angle=table.values[index];
    if(!x_smaller)angle=1024-angle;
    if(negative_z)angle=2048-angle;
    if(negative_x)angle=-angle;
    out=angle;return true;
}
}
