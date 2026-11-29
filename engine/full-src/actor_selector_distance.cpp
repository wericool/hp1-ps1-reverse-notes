#include "actor_selector_distance.h"
#include "recovered_gameplay.h"
#include <fstream>
namespace hp1native { namespace {
struct Word {std::uint32_t address,value;};
constexpr Word guards[]={
    {0x45424u,0x27BDFFC8u},
    {0x45428u,0xAFBF0030u},
    {0x4542Cu,0x8C820000u},
    {0x45430u,0x8CA30000u},
    {0x45434u,0xAFA00014u},
    {0x45438u,0x00431023u},
    {0x4543Cu,0x00021183u},
    {0x45440u,0xAFA20010u},
    {0x45444u,0x8C820008u},
    {0x45448u,0x27A40010u},
    {0x4544Cu,0x8CA30008u},
    {0x45450u,0x27A50020u},
    {0x45454u,0x00431023u},
    {0x45458u,0x00021183u},
    {0x4545Cu,0x0C017F56u},
    {0x45460u,0xAFA20018u},
    {0x45464u,0x8FA30020u},
    {0x45468u,0x8FA20028u},
    {0x4546Cu,0x8FBF0030u},
    {0x45470u,0x00621021u},
    {0x45474u,0x03E00008u},
    {0x45478u,0x27BD0038u},
    {0x5FD58u,0xC8890000u},
    {0x5FD5Cu,0xC88A0004u},
    {0x5FD60u,0xC88B0008u},
    {0x5FD64u,0x00000000u},
    {0x5FD68u,0x4AA00428u},
    {0x5FD6Cu,0xE8B90000u},
    {0x5FD70u,0xE8BA0004u},
    {0x5FD74u,0xE8BB0008u},
    {0x5FD78u,0x03E00008u},
    {0x5FD7Cu,0x00A01021u},
};
}
bool prepare_actor_selector_distance(const std::filesystem::path& path,
    ActorSelectorDistanceProfile& output,std::string& error) {
    error.clear();std::ifstream file(path,std::ios::binary);
    if(!file){error="Cannot open original horizontal selector source";return false;}
    for(const auto& guard:guards) {
        file.seekg(0x800+guard.address-0x10000);unsigned char bytes[4]{};
        if(!file.read(reinterpret_cast<char*>(bytes),4)){error="Truncated horizontal selector source";return false;}
        const auto value=std::uint32_t(bytes[0])|(std::uint32_t(bytes[1])<<8)|
            (std::uint32_t(bytes[2])<<16)|(std::uint32_t(bytes[3])<<24);
        if(value!=guard.value){error="Original horizontal selector source mismatch at "+std::to_string(guard.address);return false;}
    }
    output.ready=true;return true;
}
bool actor_selector_distance(const ActorSelectorDistanceProfile& profile,
    const std::array<std::int32_t,3>& candidate,const std::array<std::int32_t,3>& parent,
    std::int32_t& output) noexcept {
    if(!profile.ready)return false;
    // Existing exact scalar4534C arithmetic also implements each SQR lane.
    // Original45424 explicitly substitutes zero for the Y lane before squaring.
    output=hp1_native::gameplay::squared_distance_q12(
        {{candidate[0],0,candidate[2]}},{{parent[0],0,parent[2]}});
    return true;
}
}
