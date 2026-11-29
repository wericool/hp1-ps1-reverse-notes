#pragma once
#include "native-actor-reference.h"
#include <cstring>
namespace hp1native {
// Getter29/3CB58: actor13C <<12 plus unsigned actor142, wrapping ADDU.
// No clip138/header or override-context144 access. The callback's actor lease
// qualifies the current subject; these bytes belong to that same staged pool.
inline bool read_native_base_clock29(const ActorPoolBootstrapSnapshot& pool,
    std::uint32_t slot,std::int32_t& out){
    const auto& region=pool.normal;
    if(!pool.known||region.stride!=364||region.bytes.size()!=std::uint64_t(region.count)*364||
       region.byte_known.size()!=region.bytes.size()||slot<region.base||(slot-region.base)%364||
       std::uint64_t(slot-region.base)+364>region.bytes.size())return false;
    const auto at=std::size_t(slot-region.base);
    if(!callback_bytes_known(region.bytes,region.byte_known,at+0x13c,4)||
       !callback_bytes_known(region.bytes,region.byte_known,at+0x142,2))return false;
    const std::uint32_t bits=(callback_read(region.bytes,at+0x13c,4)<<12)+callback_read(region.bytes,at+0x142,2);
    std::int32_t value;std::memcpy(&value,&bits,4);out=value;return true;
}
}
