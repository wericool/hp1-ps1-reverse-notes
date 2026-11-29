#pragma once
#include <array>
#include <bitset>
#include <cstdint>
#include "native_random.h"
namespace hp1native {
// Research/native candidate for 4E0E8 -> 4DBC8 scalar record construction.
// Does NOT publish a pool allocation, mutate list links, or claim VM integration.
// Caller must bind live owner/template/point and atomically publish pool + RNG.
struct ParticlePointBytes {
    std::array<std::uint8_t,68> bytes{};
    std::bitset<68> known;
};
inline bool plan_particle_point_record(const ParticlePointBytes& payload,
    const std::array<std::uint32_t,3>& point,std::uint32_t actor_identity,
    std::uint16_t yaw,bool yaw_known,bool available,
    NativeRandomState& random,ParticlePointBytes& record,const std::array<std::int32_t,3>* given=nullptr) {
    auto next=random;auto output=record;bool valid=true;
    const auto read=[&](unsigned at,unsigned n) {
        std::uint32_t value=0;
        for(unsigned i=0;i<n;++i){valid=valid&&payload.known.test(at+i);value|=std::uint32_t(payload.bytes[at+i])<<(8*i);}
        return value;
    };
    const auto write=[&](unsigned at,std::uint32_t value,unsigned n) {
        for(unsigned i=0;i<n;++i){output.bytes[at+i]=std::uint8_t(value>>(8*i));output.known.set(at+i);}
    };
    const auto draw=[&]() {
        std::uint32_t value=0;valid=next_native_random15(next,value)&&valid;return value;
    };
    const auto signed_half=[](std::uint32_t value) {
        const auto low=value&65535u;return std::int32_t(low)-((low&32768u)?65536:0);
    };
    const auto flags=read(64,4);
    // r607: with `given`, this is the bare 0x4DBC8 constructor (ASL 0x1A6 passes the vector halves itself): the 4E0E8 template vector and
    // its spread draws are skipped; everything from the mandatory first draw on is unchanged.
    std::array<std::int32_t,3> vector{};
    if(given)vector=*given;
    else for(unsigned i=0;i<3;++i){
        auto value=read(20+2*i,2);
        if(flags&0x40000000u){const auto width=read(26+2*i,2);if(width)value+=draw()%width;}
        vector[i]=signed_half(value);
    }
    auto bits=draw(); // mandatory even when pool is exhausted
    if(!available){if(!valid)return false;random=next;return true;}
    write(8,actor_identity,4);write(12,read(0,4),4);write(16,read(4,4),4);
    write(20,flags,4);
    for(unsigned i=0;i<3;++i)write(24+4*i,point[i],4);
    write(36,read(62,2),4);
    if(!(flags&0x800u)&&((flags&0x08000000u)||vector[0]||vector[1]||vector[2]))write(20,flags|0x10000000u,4);
    if(flags&0x20000u){for(unsigned i=0;i<3;++i)write(24+4*i,point[i]+std::uint32_t(vector[i]),4);}
    for(unsigned i=0;i<3;++i){
        auto value=read(35+i,1);
        if(flags&0x20000000u){const auto width=read(38+i,1);if(width)value+=bits%width;}
        write(49+i,value,1);
    }
    if(flags&0x20000000u)bits>>=8;
    const auto ranged=[&](unsigned base,unsigned width_at,unsigned n){
        auto value=read(base,n);const auto width=read(width_at,n);if(width)value+=draw()%width;return value;
    };
    if(flags&0x8000u){valid=yaw_known&&valid;write(60,yaw,2);}
    else {write(60,ranged(54,56,2),2);}
    write(56,ranged(46,48,2),2);
    auto value=read(44,1);const auto width=read(45,1);if(width)value+=bits%width;write(55,value,1);
    write(65,((flags&0x2000u)||(flags&7u)<2)?0u:(bits>>8)&((flags&7u)-1u),1);
    for(unsigned i=0;i<3;++i){write(40+2*i,std::uint32_t(vector[i]),2);write(46+i,read(32+i,1),1);write(52+i,read(41+i,1),1);}
    write(58,read(50,2),2);write(64,ranged(52,53,1),1);write(62,ranged(58,60,2),2);
    if(!valid)return false;
    random=next;record=output;return true;
}
}
