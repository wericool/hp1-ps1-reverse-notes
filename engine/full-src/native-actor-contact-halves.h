#pragma once
#include <cstring>
#include "native-actor-reference.h"
#include "native-base-clock-read.h"
namespace hp1native {
inline bool read_native_actor_signal_word(const ActorPoolBootstrapSnapshot& pool,std::uint32_t slot,std::int32_t& out,unsigned field=0x15c){
    if((field!=0x15c&&field!=0x160)||!pool.known||pool.normal.stride!=364||slot<pool.normal.base||(slot-pool.normal.base)%364||std::uint64_t(slot-pool.normal.base)+364>pool.normal.bytes.size()){return false;}
    const auto at=std::size_t(slot-pool.normal.base)+field;
    if(!callback_bytes_known(pool.normal.bytes,pool.normal.byte_known,at,4)){return false;}
    const auto bits=callback_read(pool.normal.bytes,at,4);std::memcpy(&out,&bits,4);return true;
}
inline bool read_native_actor_contact_half(const ActorPoolBootstrapSnapshot& pools,std::uint32_t slot,std::uint16_t selector,std::int32_t& out){
    if(!pools.known||pools.normal.stride!=364||slot<pools.normal.base||(slot-pools.normal.base)%364||
       std::uint64_t(slot-pools.normal.base)+364>pools.normal.bytes.size()||(selector!=107&&selector!=108)){return false;}
    const auto at=std::size_t(slot-pools.normal.base)+(selector==107?0x130:0x132);
    if(!callback_bytes_known(pools.normal.bytes,pools.normal.byte_known,at,2)){return false;}
    const auto bits=callback_read(pools.normal.bytes,at,2);const auto value=bits<0x8000u?std::int32_t(bits):std::int32_t(bits)-65536;
    out=selector==107?value:value*4096;return true;
}
struct QuantumActorContactHalves {
    QuantumActorReferences* actors;
    static bool read(void* user,std::uint16_t selector,std::int32_t& out){
        if(!user){return false;}const auto& self=*static_cast<QuantumActorContactHalves*>(user);NativeActorReferenceLease lease;
        if(!self.actors||!self.actors->world||!lease_native_actor_reference(*self.actors->world,self.actors->caller,lease)){return false;}
        if(selector==27){return read_native_actor_signal_word(self.actors->pools->snapshot(),self.actors->caller,out,0x160);}
        if(selector==28){return read_native_actor_signal_word(self.actors->pools->snapshot(),self.actors->caller,out);}
        // Reuse the existing scalar-read carrier;29 is the base animation
        // clock, not a contact half and not the override-context clock.
        if(selector==29){return read_native_base_clock29(self.actors->pools->snapshot(),self.actors->caller,out);}
        return read_native_actor_contact_half(self.actors->pools->snapshot(),self.actors->caller,selector,out);
    }
};
}
