#pragma once
#include "recovered_gameplay.h"
#include <fstream>
#include <filesystem>
#include <iterator>
#include <vector>
#include <cstring>
namespace hp1native {
class NativeDistance12CProfile {
    bool ready_=false;
    std::array<std::int16_t,512> table_{};
    friend bool prepare_native_distance12c(const std::filesystem::path&,NativeDistance12CProfile&,std::string&);
    friend bool native_distance12c(const NativeDistance12CProfile&,const hp1_native::gameplay::ActorState&,std::int32_t,std::int32_t,std::int32_t&);
    friend bool native_sqrt_q12_word(const NativeDistance12CProfile&,std::uint32_t,std::int32_t&);
    friend bool native_sqrt_5e2e4_word(const NativeDistance12CProfile&,std::uint32_t,std::uint32_t&);
};
inline bool prepare_native_distance12c(const std::filesystem::path& path,NativeDistance12CProfile& out,std::string& error){
    std::ifstream file(path,std::ios::binary);std::vector<std::uint8_t> bytes((std::istreambuf_iterator<char>(file)),{});
    std::uint64_t hash=14695981039346656037ull;for(auto byte:bytes)hash=(hash^byte)*1099511628211ull;
    if(!file||bytes.size()!=0x69800||hash!=0x01AC5FBD8197D1C9ull){error="Distance12C Europe full executable differs";return false;}
    NativeDistance12CProfile next;
    //192 sqrt entries and all preceding bytes addressed by signed overflow in
    //5DA54's LZCS/SRAV normalization. Same immutable original-ROM table owner.
    for(unsigned i=0;i<512;++i){const auto at=0x70d0c-0xf800+2*i;const auto value=std::uint16_t(bytes[at])|(std::uint16_t(bytes[at+1])<<8);next.table_[i]=value<32768?std::int16_t(value):std::int16_t(int(value)-65536);}
    next.ready_=true;out=next;error.clear();return true;
}
inline bool native_sqrt_q12_word(const NativeDistance12CProfile& profile,std::uint32_t value,std::int32_t& out){
    if(!profile.ready_)return false;
    auto bits=(value&0x80000000u)?~value:value;unsigned leading=0;
    for(;leading<32&&!(bits&0x80000000u);bits<<=1)++leading;
    if(leading==32){out=0;return true;} // Source zero AND minus1 LZCR32.
    const auto even=leading&~1u;const int shift=24-int(even);std::uint32_t normalized=0;
    if(shift<0)normalized=value<<unsigned(-shift);
    else if(!shift)normalized=value;
    else normalized=(value>>unsigned(shift))|((value&0x80000000u)?(~std::uint32_t(0)<<(32-unsigned(shift))):0u);
    std::int32_t index=0;std::memcpy(&index,&normalized,4);index+=256;
    if(index<0||index>=512)return false;
    const auto q=std::uint32_t(std::int32_t(profile.table_[unsigned(index)]));
    const int delta=19-int(even);const int exponent=delta>=0?delta/2:-((-delta+1)/2);
    const auto result=exponent>=0?q<<unsigned(exponent):q>>unsigned(-exponent);
    std::memcpy(&out,&result,4);return true;
}
inline bool native_distance12c(const NativeDistance12CProfile& profile,const hp1_native::gameplay::ActorState& actor,std::int32_t x,std::int32_t z,std::int32_t& out){
    return native_sqrt_q12_word(profile,std::uint32_t(hp1_native::gameplay::squared_distance_q12({{actor.position_q12[0],0,actor.position_q12[2]}},{{x,0,z}})),out);
}
//5E2E4 uses the same ROM table as5DA54, but a different scaling and the
//actual wrapped SLLV THEN logical SRL12. Do not replace with float sqrt.
inline bool native_sqrt_5e2e4_word(const NativeDistance12CProfile& profile,std::uint32_t value,std::uint32_t& out){
    if(!profile.ready_)return false;
    auto bits=(value&0x80000000u)?~value:value;unsigned leading=0;
    for(;leading<32&&!(bits&0x80000000u);bits<<=1)++leading;
    if(leading==32){out=0;return true;}
    const auto even=leading&~1u;const int shift=24-int(even);
    const auto normalized=shift<0?value<<unsigned(-shift):shift==0?value:
        (value>>unsigned(shift))|((value&0x80000000u)?(~std::uint32_t(0)<<(32-unsigned(shift))):0u);
    std::int32_t index=0;std::memcpy(&index,&normalized,4);index+=256;
    if(index<0||index>=512)return false;
    const auto q=std::uint32_t(std::int32_t(profile.table_[unsigned(index)]));
    out=(q<<((31-even)>>1))>>12;return true;
}
}
