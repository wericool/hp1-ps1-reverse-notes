#pragma once
#include "audio_engine_bootstrap.h"
#include <array>
#include <utility>
#include <cstring>
namespace hp1native {
struct NativeSoundPositionMemory {
    const AudioEngineRegion* manager=nullptr;const AudioEngineRegion* logical=nullptr;
    const AudioEngineRegion* streams=nullptr;const AudioEngineRegion* physical=nullptr;
    bool read(std::uint32_t address,unsigned width,std::uint32_t& out)const{
        if(!width||width>4)return false;
        const AudioEngineRegion* owner=nullptr;
        for(const auto* region:{manager,logical,streams,physical}){
            if(!region||region->bytes.size()!=region->known.size()||address<region->coordinate||std::uint64_t(address-region->coordinate)+width>region->bytes.size())continue;
            if(owner)return false;
            owner=region;
        }
        if(!owner)return false;
        const auto at=std::size_t(address-owner->coordinate);std::uint32_t value=0;
        for(unsigned b=0;b<width;++b){if(owner->known[at+b]!=1)return false;value|=std::uint32_t(owner->bytes[at+b])<<(8*b);}
        out=value;return true;
    }
    bool logical_slot(std::uint32_t address)const{return logical&&address>=logical->coordinate&&(address-logical->coordinate)%76==0&&std::uint64_t(address-logical->coordinate)+76<=logical->bytes.size();}
    bool service_slot(std::uint32_t address)const{
        unsigned owners=0;for(const auto& pair:{std::pair<const AudioEngineRegion*,unsigned>{streams,104},{physical,84}}){const auto* region=pair.first;
            if(region&&address>=region->coordinate&&(address-region->coordinate)%pair.second==0&&std::uint64_t(address-region->coordinate)+pair.second<=region->bytes.size())++owners;
        }return owners==1;
    }
};
struct NativeSoundPositionResult {bool active=false,written=false;std::uint32_t position=0,member=0;};
// Exact4C14C flags10 ->4B448 ->4B4D8. No wall clock, PCM estimate or fake cursor.
inline bool read_native_sound_position(const NativeSoundPositionMemory& memory,std::uint32_t group,std::int32_t rawChannel,NativeSoundPositionResult& out){
    NativeSoundPositionResult next;
    if(!memory.manager||!group){out=next;return true;}
    std::uint32_t node=0;if(!memory.read(memory.manager->coordinate+0x18,4,node))return false;
    const auto low=std::uint32_t(rawChannel)&65535u;const auto channel=low<32768u?std::int32_t(low):std::int32_t(low)-65536;
    unsigned matching=0;std::size_t steps=0;
    while(node){
        if(!memory.logical_slot(node)||++steps>memory.logical->bytes.size()/76)return false;
        std::uint32_t owner=0;if(!memory.read(node+12,4,owner))return false;
        if(owner==group){
            if(channel==-1){next.member=group;break;}
            std::uint32_t stored=0;if(!memory.read(node+0x38,2,stored))return false;
            if(std::int32_t(stored)==channel){next.member=node;break;}
            std::uint32_t count=0;if(!memory.logical_slot(group)||!memory.read(group+0x3d,1,count))return false;
            if(++matching==count)break;
        }
        if(!memory.read(node,4,node))return false;
    }
    if(!next.member){out=next;return true;}
    if(!memory.logical_slot(next.member))return false;
    std::uint32_t flags=0,service=0;
    if(!memory.read(next.member+0x1c,4,flags)||!memory.read(next.member+0x18,4,service))return false;
    if((flags&8u)&&service){
        std::uint32_t kind=0;if(!memory.service_slot(service)||!memory.read(service+8,4,kind))return false;
        if(kind&1u){
            std::uint32_t end=0,cursor=0,length=0,buffer=0;
            if(!memory.read(service+0x10,4,end)||!memory.read(service+0x14,4,cursor)||!memory.read(service+0x18,4,length)||!memory.read(service+0x4c,4,buffer))return false;
            const auto delta=length-(end-cursor)-(buffer<<1);
            if(!(delta&0x80000000u)&&delta<length)next.position=delta>>11;
        }
    }
    next.written=true;next.active=(flags&0x28u)==8u;out=next;return true;
}
}
