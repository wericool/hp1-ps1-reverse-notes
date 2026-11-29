#pragma once
#include <cstdint>
namespace hp1_native::gameplay {
// Original source bodies are exactly JR RA / NOP; explicit source-table bindings only.
inline constexpr bool original_empty_asl(std::uint16_t op)noexcept {
    switch(op){
    case 0x84:
    case 0x8E:
    case 0x91:
    case 0x92:
    case 0xBF:
    case 0xC8:
    case 0xCB:
    case 0xCD:
    case 0xCE:
    case 0xDA:
    case 0xE4:
    case 0xF0:
    case 0xF3:
    case 0xFD:
    case 0x100:
    case 0x101:
    case 0x102:
    case 0x104:
    case 0x105:
    case 0x108:
    case 0x110:
    case 0x111:
    case 0x112:
    case 0x113:
    case 0x114:
    case 0x11C:
    case 0x11F:
    case 0x120:
    case 0x122:
    case 0x129:
    case 0x12D:
    case 0x130:
    case 0x131:
    case 0x132:
    case 0x134:
    case 0x139:
    case 0x13B:
    case 0x13C:
    case 0x13F:
    case 0x140:
    case 0x141:
    case 0x142:
    case 0x145:
    case 0x14E:
    case 0x156:
    case 0x178:
    case 0x179:
    case 0x17F:
    case 0x1EB:
        return true;
    default:return false;
    }
}
}
