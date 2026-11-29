#pragma once
#include <cstdint>
#include <cstring>
#include <vector>
namespace hp1native {
// Original getter18/3CA8C and address18/3C5FC(delay3C600): raw actor+134.
// Source SW replaces all four bytes, even when previous storage was unknown.
inline bool read_native_actor_word134(const std::vector<std::uint8_t>& bytes,
    const std::vector<std::uint8_t>& known,std::size_t at,std::int32_t& out){
    if(bytes.size()!=known.size()||at>bytes.size()||bytes.size()-at<364)return false;
    std::uint32_t value=0;
    for(unsigned i=0;i<4;++i){if(known[at+0x134+i]!=1)return false;value|=std::uint32_t(bytes[at+0x134+i])<<(8*i);}
    std::memcpy(&out,&value,4);return true;
}
inline bool store_native_actor_word134(std::vector<std::uint8_t>& bytes,
    std::vector<std::uint8_t>& known,std::size_t at,std::uint32_t value){
    if(bytes.size()!=known.size()||at>bytes.size()||bytes.size()-at<364)return false;
    for(unsigned i=0;i<4;++i){bytes[at+0x134+i]=std::uint8_t(value>>(8*i));known[at+0x134+i]=1;}
    return true;
}
}
