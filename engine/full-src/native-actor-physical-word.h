#pragma once
#include "native-actor-camera-bind.h"
#include "native-actor-reference.h"
namespace hp1native {
// Original39834 SW actor14C,39850 LHU/SH actor150 and37858 LHU/SH rate140.
// These writes do not
// read the old field; overwritten bytes become known, all other bytes stay as-is.
inline bool store_native_actor_physical_word(const NativeActorCameraBindProfile& source,
    std::uint32_t slot,std::uint16_t op,std::uint32_t value,ActorPoolBootstrapSnapshot& pool,std::string& error){
    error.clear();
    if(!source.ready()||!pool.known||!pool.generation||(op!=0x59&&op!=0x5a&&op!=0xff&&op!=0x55&&op!=0x56&&op!=0x57&&op!=0x58)){
        error="Physical word source/pool/opcode unavailable";return false;
    }
    const auto& region=pool.normal;
    if(slot<region.base||region.stride!=364||(slot-region.base)%364||
       (slot-region.base)/364>=region.count||std::uint64_t(slot-region.base)+364>region.bytes.size()||region.bytes.size()!=region.byte_known.size()){
        error="Physical word current actor extent unavailable";return false;
    }
    if(op>=0x56&&op<=0x58){
        // Sources 0x3BE08/0x3BE24/0x3BE40: the popped word's low half is stored to ONE scale halfword actor+0xD0/0xD2/0xD4.
        const auto base=std::size_t(slot-region.base)+0xd0+2*(op-0x56);
        for(unsigned b=0;b<2;++b){pool.normal.bytes[base+b]=std::uint8_t(value>>(8*b));pool.normal.byte_known[base+b]=1;}
        return true;
    }
    if(op==0x55){
        // Source 0x3BDE0: the popped word's low half is stored to all three scale halfwords actor+0xD0/0xD2/0xD4.
        const auto base=std::size_t(slot-region.base)+0xd0;
        for(unsigned k=0;k<3;++k){for(unsigned b=0;b<2;++b){pool.normal.bytes[base+2*k+b]=std::uint8_t(value>>(8*b));pool.normal.byte_known[base+2*k+b]=1;}}
        return true;
    }
    const auto field=op==0x59?0x14cu:op==0xff?0x140u:0x150u;const auto width=op==0x59?4u:2u;
    const auto offset=std::size_t(slot-region.base)+field;
    for(unsigned b=0;b<width;++b){pool.normal.bytes[offset+b]=std::uint8_t(value>>(8*b));pool.normal.byte_known[offset+b]=1;}
    return true;
}
struct QuantumPhysicalWords {
    const NativeActorCameraBindProfile* source;
    const NativeLocalReferenceWorld* world;OwnedActorPoolBootstrap* pools;
    std::uint32_t runtime,slot;
    static bool store(void* p,std::uint16_t op,std::uint32_t value){
        if(!p)return false;
        auto& self=*static_cast<QuantumPhysicalWords*>(p);
        try{
            NativeActorReferenceLease lease;
            if(!self.source||!self.world||!self.pools||self.world->pools!=self.pools||
               !lease_native_actor_reference(*self.world,self.slot,lease)||lease.owner!=self.runtime)return false;
            std::string error;return store_native_actor_physical_word(*self.source,self.slot,op,value,NativeActorFramePrefixAccess::pools(*self.pools),error);
        }catch(...){return false;}
    }
};
}
