#pragma once
#include "native-actor-camera-bind.h"
#include "native-base-clock-read.h"
#include <cstring>
namespace hp1native {
// Read table 0x76750 bodies shared by every target-actor reader (0x1C root, 0x1A parent, 0x24 iterator): flags 13: 9C&8, 15: 9C&0x400000,
// 16: 9C&0x800000; words 10/11/12: +44/+48/+4C &0xFFFFFF, 18: +134, 26: +A4, 28: +15C, 30: +138; halves 19,21: +D2, 20: +D0, 22: +D4 (signed).
inline bool native_target_family_selector(std::int32_t selector)noexcept{
    return (selector>=10&&selector<=13)||selector==15||selector==16||selector==18||(selector>=19&&selector<=22)||selector==26||selector==28||selector==30||selector==138; // r607 item 163: 138 = 0x3D718
}
// Caller authenticates target runtime membership and current allocation lifetime.
inline bool native_read_root_field(const NativeActorCameraBindProfile& source,
    const ActorPoolBootstrapSnapshot& pools,std::uint32_t caller,std::int32_t selector,
    const hp1_native::gameplay::ActorState& executing,std::int32_t& out,std::uint32_t binding=0x78a1c){
    if(!source.ready()||selector<0||(selector>9&&selector!=14&&selector!=29&&selector!=77&&selector!=78&&!native_target_family_selector(selector)))return false;
    if(selector==0){out=1;return true;}
    if(!pools.known||pools.normal.stride!=364)return false;
    const auto found=std::find_if(pools.shared_words.begin(),pools.shared_words.end(),[&](const auto& w){return w[0]==binding;});
    if((binding!=0x78a1c&&binding!=0x78a24)||found==pools.shared_words.end()||std::count_if(pools.shared_words.begin(),pools.shared_words.end(),[&](const auto& w){return w[0]==binding;})!=1)return false;
    const auto slot=(*found)[1];
    if(!slot||slot<pools.normal.base||(slot-pools.normal.base)%364||
       std::uint64_t(slot-pools.normal.base)+364>pools.normal.bytes.size()||
       pools.normal.byte_known.size()!=pools.normal.bytes.size())return false;
    if(selector==77||selector==78){
        // 3D0EC->4534C TARGET root minus pending CALLER, not caller-minus-root.
        // r607 item 194: the caller may be a SPECIAL actor (200-byte pool): only its typed position (executing) is read.
        const bool normalCaller=!(caller<pools.normal.base||(caller-pools.normal.base)%364||std::uint64_t(caller-pools.normal.base)+364>pools.normal.bytes.size());
        const bool specialCaller=pools.special.stride==200&&!(caller<pools.special.base||(caller-pools.special.base)%200||std::uint64_t(caller-pools.special.base)+200>pools.special.bytes.size());
        if(!normalCaller&&!specialCaller)return false;
        auto there=executing.position_q12;
        if(slot!=caller){
            const auto at=std::size_t(slot-pools.normal.base)+0x34;
            for(unsigned axis=0;axis<3;++axis){
                if(selector==78&&axis==1){continue;}
                std::uint32_t bits=0;
                for(unsigned byte=0;byte<4;++byte){
                    if(pools.normal.byte_known[at+4*axis+byte]!=1)return false;
                    bits|=std::uint32_t(pools.normal.bytes[at+4*axis+byte])<<(8*byte);
                }
                std::memcpy(&there[axis],&bits,4);
            }
        }
        auto here=executing.position_q12;if(selector==78){here[1]=0;there[1]=0;}
        out=hp1_native::gameplay::squared_distance_q12(there,here);return true;
    }
    if(selector==14){
        if(slot==caller){out=std::int32_t(executing.flags_a0&2u);return true;}
        const auto at=std::size_t(slot-pools.normal.base)+0xa0;
        if(pools.normal.byte_known[at]!=1)return false;
        out=std::int32_t(pools.normal.bytes[at]&2u);return true;
    }
    // r607: 0x3CB58 selector 29 on the ROOT target: (+13C << 12) + u16 +142, the same base clock word as the self read.
    if(selector==29){return read_native_base_clock29(pools,slot,out);}
    if(native_target_family_selector(selector)){
        const auto base=std::size_t(slot-pools.normal.base);
        const auto word=[&](unsigned field,unsigned width,std::uint32_t& value){
            value=0;for(unsigned i=0;i<width;++i){if(!pools.normal.byte_known[base+field+i])return false;value|=std::uint32_t(pools.normal.bytes[base+field+i])<<(8*i);}return true;};
        std::uint32_t value=0;
        if(selector==13||selector==15||selector==16||selector==138){ // r607 item 163: 0x3D718 = target+9C & 0x4000
            if(slot==caller){
                value=executing.flags;
            }else if(!word(0x9c,4,value)){
                return false;
            }
            value&=selector==13?8u:selector==15?0x400000u:selector==138?0x4000u:0x800000u;
        }else if(selector==26){
            if(slot==caller&&executing.field_a4_known){
                value=std::uint32_t(executing.field_a4);
            }else if(slot==caller||!word(0xa4,4,value)){
                return false;
            }
        }else if(selector>=19&&selector<=22){
            const unsigned field=selector==20?0xd0u:selector==22?0xd4u:0xd2u;
            if(!word(field,2,value)){
                return false;
            }
            value=std::uint32_t(std::int32_t(std::int16_t(value)));
        }else{
            const unsigned field=selector==10?0x44u:selector==11?0x48u:selector==12?0x4cu:selector==18?0x134u:selector==28?0x15cu:0x138u;
            if(!word(field,4,value))return false;
            if(selector>=10&&selector<=12)value&=0x00ffffffu;
        }
        std::memcpy(&out,&value,4);return true;
    }
    if(slot==caller&&selector<=6)return selector<=3?hp1_native::gameplay::read_position_field(executing,std::uint16_t(selector),out):hp1_native::gameplay::read_rotation_field(executing,std::uint16_t(selector),out);
    const auto at=std::size_t(slot-pools.normal.base)+(selector>=7?0x54u+4u*unsigned(selector-7):selector<=3?0x34u+4u*unsigned(selector-1):0x24u+4u*unsigned(selector-4));
    std::uint32_t value=0;
    for(unsigned i=0;i<(selector>=4&&selector<=6?3u:4u);++i){if(!pools.normal.byte_known[at+i])return false;value|=std::uint32_t(pools.normal.bytes[at+i])<<(8*i);}
    if(selector>=4&&selector<=6)value&=0x00ffffffu;
    std::memcpy(&out,&value,4);return true;
}
inline bool native_read_player_field(const NativeActorCameraBindProfile& source,
    const ActorPoolBootstrapSnapshot& pools,std::uint32_t caller,std::int32_t selector,
    const hp1_native::gameplay::ActorState& executing,std::int32_t& out){
    if(!source.ready()||selector<0||(selector>9&&selector!=14))return false;
    if(selector==0){out=1;return true;}
    if(!pools.known||pools.shared_words[9][0]!=0x78a30||pools.normal.stride!=364)return false;
    const auto slot=pools.shared_words[9][1];
    if(!slot||slot<pools.normal.base||(slot-pools.normal.base)%364||
       std::uint64_t(slot-pools.normal.base)+364>pools.normal.bytes.size()||
       pools.normal.byte_known.size()!=pools.normal.bytes.size())return false;
    if(selector==14){
        if(slot==caller){out=std::int32_t(executing.flags_a0&2u);return true;}
        const auto at=std::size_t(slot-pools.normal.base)+0xa0;
        if(pools.normal.byte_known[at]!=1)return false;
        out=std::int32_t(pools.normal.bytes[at]&2u);return true;
    }
    if(slot==caller&&selector<=6)return selector<=3?hp1_native::gameplay::read_position_field(executing,std::uint16_t(selector),out):hp1_native::gameplay::read_rotation_field(executing,std::uint16_t(selector),out);
    const auto at=std::size_t(slot-pools.normal.base)+(selector>=7?0x54u+4u*unsigned(selector-7):selector<=3?0x34u+4u*unsigned(selector-1):0x24u+4u*unsigned(selector-4));
    std::uint32_t value=0;
    for(unsigned i=0;i<(selector>=4&&selector<=6?3u:4u);++i){if(!pools.normal.byte_known[at+i])return false;value|=std::uint32_t(pools.normal.bytes[at+i])<<(8*i);}
    if(selector>=4&&selector<=6)value&=0x00ffffffu;
    std::memcpy(&out,&value,4);return true;
}
}
