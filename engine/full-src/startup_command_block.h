#pragma once
#include <array>
#include <cstdint>
namespace hp1native {
struct NativeStartupCommandBlock {
    bool initialized=false;
    std::uint64_t generation=0,last_sequence=0;
    std::array<std::uint8_t,68> bytes{}; //Unknown until actual18B clear.
};
inline bool reset_startup_command_block(std::uint64_t generation,NativeStartupCommandBlock& block){
    if(!generation||(block.initialized&&block.generation!=generation))return false;
    block.bytes.fill(0);block.bytes[35]=block.bytes[36]=block.bytes[37]=0x80;
    block.bytes[46]=0;block.bytes[47]=0x10;block.bytes[44]=0x0f;
    block.generation=generation;block.initialized=true;return true;
}
inline bool append_startup_command_block(std::uint64_t generation,std::uint32_t value,NativeStartupCommandBlock& block){
    if(!block.initialized||!generation||block.generation!=generation)return false;
    std::uint32_t counter=0;for(unsigned j=0;j<4;++j)counter|=std::uint32_t(block.bytes[64+j])<<(8*j);
    const unsigned slot=counter&7u;block.bytes[2*slot]=std::uint8_t(value);block.bytes[2*slot+1]=std::uint8_t(value>>8);
    if(slot<7){++counter;for(unsigned j=0;j<4;++j)block.bytes[64+j]=std::uint8_t(counter>>(8*j));}
    return true;
}
inline bool set_startup_triple(std::uint64_t generation,std::uint8_t first,std::uint8_t second,std::uint8_t third,NativeStartupCommandBlock& block){
    if(!block.initialized||!generation||block.generation!=generation)return false;
    block.bytes[41]=first;block.bytes[42]=second;block.bytes[43]=third;
    std::uint32_t counter=0;for(unsigned j=0;j<4;++j)counter|=std::uint32_t(block.bytes[64+j])<<(8*j);
    counter=(first||second||third)?counter|0x04000000u:counter&0xfbffffffu;
    for(unsigned j=0;j<4;++j)block.bytes[64+j]=std::uint8_t(counter>>(8*j));
    return true;
}

inline bool set_startup_byte44(std::uint64_t generation,std::uint8_t value,NativeStartupCommandBlock& block){
    if(!block.initialized||!generation||block.generation!=generation)return false;
    block.bytes[44]=value;block.bytes[45]=0;return true;
}

inline bool set_startup_half(std::uint64_t generation,std::uint16_t opcode,std::uint16_t value,NativeStartupCommandBlock& block){
    if(!block.initialized||!generation||block.generation!=generation||opcode<0x19c||opcode>0x19f)return false;
    const unsigned field=opcode<0x19e?54u:58u;
    const auto old=std::uint16_t(std::uint16_t(block.bytes[field])|(std::uint16_t(block.bytes[field+1])<<8));
    const bool initialize=opcode==0x19c||opcode==0x19e;
    const auto signedHalf=[](std::uint16_t v){return v<0x8000?std::int32_t(v):std::int32_t(v)-65536;};
    const bool lower=opcode==0x19f?signedHalf(value)<signedHalf(old):value<old;
    const auto difference=initialize?std::uint16_t(0):std::uint16_t(lower?std::uint32_t(old)-value:std::uint32_t(value)-old);
    if(initialize||lower){block.bytes[field]=std::uint8_t(value);block.bytes[field+1]=std::uint8_t(value>>8);}
    block.bytes[field+2]=std::uint8_t(difference);block.bytes[field+3]=std::uint8_t(difference>>8);
    return true;
}

}
