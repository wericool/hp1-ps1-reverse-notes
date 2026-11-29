#pragma once
#include "native-source-projection.h"
#include <fstream>
namespace hp1native {
class NativeActorEnvironmentUvProfile {
    bool ready_=false;
    friend bool prepare_native_actor_environment_uv(const std::filesystem::path&,NativeActorEnvironmentUvProfile&,std::string&);
public:bool ready()const noexcept{return ready_;}
};
inline bool prepare_native_actor_environment_uv(const std::filesystem::path& gam,NativeActorEnvironmentUvProfile& out,std::string& error){
    std::ifstream f(gam,std::ios::binary);f.seekg(0x2202c-0xf800);std::uint64_t h=14695981039346656037ull;
    for(unsigned j=0;j<188;++j){const auto v=f.get();if(v<0){error="Environment UV source truncated";return false;}h=(h^std::uint8_t(v))*1099511628211ull;}
    if(h!=3868948785746493400ull){error="Environment UV source differs";return false;}NativeActorEnvironmentUvProfile next;next.ready_=true;out=next;error.clear();return true;
}
// Original2202C..220E4. CPU MULT/ADDU wrap to32 bits BEFORE SAR19.
// Deliberately uses base793D8 columns0/1, not the current group/LLM.
// The original SH writes only this low UV halfword; high bytes stay unknown.
inline std::uint16_t native_actor_environment_uv(const std::array<std::int16_t,9>& base,const std::array<std::int16_t,3>& normal){
    std::array<std::uint32_t,2> xy{};for(unsigned axis=0;axis<2;++axis){std::uint32_t sum=0;for(unsigned j=0;j<3;++j)sum+=std::uint32_t(std::int32_t(base[3*j+axis])*std::int32_t(normal[j]));xy[axis]=(native_frustum_detail::sar(sum,19)+32)&63u;}return std::uint16_t(xy[0]|(xy[1]<<8));
}
}
