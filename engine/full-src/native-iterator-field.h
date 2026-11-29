#pragma once
#include "native-base-clock-read.h"
#include "native-actor-iterator.h"
#include "native-distance12c.h"
#include <cstring>
namespace hp1native {
// 24/3DE94 selects callerDC;1A/3DCC4 selects callerD8. Getter bodies share only the field semantics.
// selector27->3CB38 reads target160.
// It is the same fullword scalar set by startup40/27, not an actor address.
inline bool native_read_linked_actor_field(const NativeActorCameraBindProfile& profile,const NativeActorUpdateOrder& order,
    const ActorPoolBootstrapSnapshot& pools,std::uint32_t caller,std::uint16_t linkField,std::int32_t selector,std::int32_t& out,
    const std::array<std::int32_t,3>* executingPosition=nullptr,const hp1_native::gameplay::ActorState* executing=nullptr,
    const NativeDistance12CProfile* sqrtProfile=nullptr){
    // Selectors 75 (0x452CC) and 76 (0x453C4) are the source square roots (5DA54) of the 3D / XZ squared sums of selectors 77 / 78.
    // Selectors 77 (0x4534C) and 78 (0x45424) are the squared q12>>6 distance between the caller's pending pose and the
    // target's +34/38/3C; 78 zeroes Y in both vectors. Same 5FD58 squares as native field 0x12C; the caller supplies its
    // current pending position (typed executing state), the target is read from the staged pool and must be fully known.
    const bool rooted=(selector==75||selector==76)&&sqrtProfile!=nullptr;
    const bool distance=(selector==77||selector==78||rooted)&&executingPosition!=nullptr;
    const bool pose=selector>=1&&selector<=6;
    // Read table 0x76750 bodies that only push a masked field of the TARGET actor (tails 0x3DC3C/0x3DC44/0x3DBFC push the value as is):
    // 13: 9C&8, 14: A0&2, 15: 9C&0x400000, 16: 9C&0x800000; 7/8/9: words +54/+58/+5C; 10/11/12: words +44/+48/+4C &0xFFFFFF;
    // 18: word +134; 19,21: half +D2; 20: half +D0; 22: half +D4 (signed). 17/23/24 are not value reads and stay refused.
    // Selectors 47/52/56/58 (0x3CD18/0x3CD90/0x3CDD0/0x3CE00): word at [target+0xE4]+{0,0x10,0x14,0x18}; the pointer must be the target's own record+0xE8.
    const bool collisionSelector=selector==47||selector==52||selector==56||selector==58;
    const bool c5Selector=selector>=81&&selector<=83; // r607 item 137: 0x3D14C/15C/16C raw words +124/+128/+12C of the target (as 0x1C, item 112)
    const bool linkedFlagSelector=selector>=13&&selector<=16;
    const bool linkedWordSelector=(selector>=7&&selector<=12)||selector==18||(selector>=19&&selector<=22)||selector==26||selector==28||selector==29/* r607 item 188 */||selector==30;
    if((linkField!=0xd8&&linkField!=0xdc)||!profile.ready()||(selector!=27&&selector!=25&&!distance&&!pose&&!linkedFlagSelector&&!linkedWordSelector&&!collisionSelector&&!c5Selector)||!pools.known||!order.known||order.generation!=pools.generation||
       order.map_identity!=pools.map_identity||order.world_revision<pools.last_sequence||pools.normal.stride!=364||
       pools.normal.bytes.size()!=std::uint64_t(pools.normal.count)*364||pools.normal.byte_known.size()!=pools.normal.bytes.size()||
       order.normal.size()+order.hosted.size()!=pools.normal_used){return false;}
    const auto member=[&](std::uint32_t slot){return slot>=pools.normal.base&&(slot-pools.normal.base)%364==0&&
        std::uint64_t(slot-pools.normal.base)+364<=pools.normal.bytes.size()&&
        std::count_if(order.normal.begin(),order.normal.end(),[&](const auto& m){return m.slot==slot;})==1;};
    if(!member(caller)){return false;}
    const auto cursorAt=std::size_t(caller-pools.normal.base)+linkField;
    if(!callback_bytes_known(pools.normal.bytes,pools.normal.byte_known,cursorAt,4)){return false;}
    const auto target=callback_read(pools.normal.bytes,cursorAt,4);
    if(!target||!member(target)){return false;}
    if(pose){
        const bool rotation=selector>=4;const auto axis=unsigned(selector-(rotation?4:1));
        if(target==caller){
            // This actor has not written its pending VM pose back to the pool.
            if(!executing){return false;}
            if(!rotation){out=executing->position_q12[axis];return true;}
            for(unsigned b=0;b<3;++b)if(executing->rotation_known[4*axis+b]!=1){return false;}
            const auto value=executing->rotation_words[axis]&0xffffffu;std::memcpy(&out,&value,4);return true;
        }
        const auto at=std::size_t(target-pools.normal.base)+(rotation?0x24u:0x34u)+4*axis;
        const unsigned bytes=rotation?3u:4u;
        if(!callback_bytes_known(pools.normal.bytes,pools.normal.byte_known,at,bytes)){return false;}
        const auto value=callback_read(pools.normal.bytes,at,bytes);std::memcpy(&out,&value,4);return true;
    }
    if(c5Selector){
        if(target==caller){return false;} // the executing actor's pending C5 point is not in the pool yet
        const auto at=std::size_t(target-pools.normal.base)+0x124u+4u*unsigned(selector-81);
        if(!callback_bytes_known(pools.normal.bytes,pools.normal.byte_known,at,4)){return false;}
        const auto value=callback_read(pools.normal.bytes,at,4);std::memcpy(&out,&value,4);return true;
    }
    if(collisionSelector){
        const auto base=std::size_t(target-pools.normal.base);std::uint32_t binding=0;
        if(!callback_bytes_known(pools.normal.bytes,pools.normal.byte_known,base+0xe4,4)){return false;}
        binding=callback_read(pools.normal.bytes,base+0xe4,4);
        if(binding!=target+0xe8){return false;}
        const unsigned offset=selector==47?0u:selector==52?0x10u:selector==56?0x14u:0x18u;
        const auto at=base+0xe8+offset;
        if(!callback_bytes_known(pools.normal.bytes,pools.normal.byte_known,at,4)){return false;}
        const auto value=callback_read(pools.normal.bytes,at,4);std::memcpy(&out,&value,4);return true;
    }
    if(linkedFlagSelector){
        const bool useA0=selector==14;
        std::uint32_t flags=0;
        if(target==caller){
            if(!executing){return false;}
            flags=useA0?executing->flags_a0:executing->flags;
        }else{
            const auto at=std::size_t(target-pools.normal.base)+(useA0?0xa0u:0x9cu);
            if(!callback_bytes_known(pools.normal.bytes,pools.normal.byte_known,at,4)){return false;}
            flags=callback_read(pools.normal.bytes,at,4);
        }
        const std::uint32_t mask=selector==13?8u:selector==14?2u:selector==15?0x400000u:0x800000u;
        out=std::int32_t(flags&mask);return true;
    }
    if(selector==29){return read_native_base_clock29(pools,target,out);} // r607 item 188: 0x3CB58 on the linked actor
    if(linkedWordSelector){
        unsigned offset=0,bytes=4;bool half=false;std::uint32_t mask=0xffffffffu;
        switch(selector){
        case 7:offset=0x54;break;case 8:offset=0x58;break;case 9:offset=0x5c;break;
        case 10:offset=0x44;mask=0xffffffu;break;case 11:offset=0x48;mask=0xffffffu;break;case 12:offset=0x4c;mask=0xffffffu;break;
        case 18:offset=0x134;break;
        case 26:offset=0xa4;break;case 28:offset=0x15c;break;case 30:offset=0x138;break; // 0x3CB28/0x3CB48/0x3CB70: plain word loads
        case 19:case 21:offset=0xd2;bytes=2;half=true;break;
        case 20:offset=0xd0;bytes=2;half=true;break;
        default:offset=0xd4;bytes=2;half=true;break;
        }
        const auto at=std::size_t(target-pools.normal.base)+offset;
        if(!callback_bytes_known(pools.normal.bytes,pools.normal.byte_known,at,bytes)){return false;}
        auto value=callback_read(pools.normal.bytes,at,bytes)&mask;
        if(half&&value>=0x8000u){value|=0xffff0000u;}
        std::memcpy(&out,&value,4);return true;
    }
    if(selector==25){
        // Read table 0x76750[25] = 0x3CB0C: sltiu ((target+0xA0) & 0x8800), 1 -> 1 when neither bit is set. The caller's own
        // pending A0 (typed state) is used when the link points at the caller itself.
        std::uint32_t flags=0;
        if(target==caller){
            if(!executing){return false;}
            flags=executing->flags_a0;
        }else{
            const auto at=std::size_t(target-pools.normal.base)+0xa0;
            if(!callback_bytes_known(pools.normal.bytes,pools.normal.byte_known,at,4)){return false;}
            flags=callback_read(pools.normal.bytes,at,4);
        }
        out=(flags&0x8800u)==0?1:0;return true;
    }
    if(distance){
        if(target==caller){out=0;return true;} // Both original pointers read the SAME pending position (sqrt(0)==0 too).
        const auto base=std::size_t(target-pools.normal.base)+0x34;std::array<std::int32_t,3> there{};
        for(unsigned axis=0;axis<3;++axis){
            if((selector==78||selector==76)&&axis==1){continue;} // 45424/453C4 never read Y.
            if(!callback_bytes_known(pools.normal.bytes,pools.normal.byte_known,base+4*axis,4)){return false;}
            const auto bits=callback_read(pools.normal.bytes,base+4*axis,4);std::memcpy(&there[axis],&bits,4);
        }
        std::array<std::int32_t,3> here=*executingPosition;
        if(selector==78||selector==76){here[1]=0;there[1]=0;}
        const auto squared=hp1_native::gameplay::squared_distance_q12(there,here);
        if(rooted)return native_sqrt_q12_word(*sqrtProfile,std::uint32_t(squared),out);
        out=squared;return true;
    }
    const auto fieldAt=std::size_t(target-pools.normal.base)+0x160;
    if(!callback_bytes_known(pools.normal.bytes,pools.normal.byte_known,fieldAt,4)){return false;}
    const auto bits=callback_read(pools.normal.bytes,fieldAt,4);std::memcpy(&out,&bits,4);return true;
}
inline bool native_read_iterator_field(const NativeActorCameraBindProfile& profile,const NativeActorUpdateOrder& order,
    const ActorPoolBootstrapSnapshot& pools,std::uint32_t caller,std::int32_t selector,std::int32_t& out,
    const std::array<std::int32_t,3>* executingPosition=nullptr,const hp1_native::gameplay::ActorState* executing=nullptr){
    return native_read_linked_actor_field(profile,order,pools,caller,0xdc,selector,out,executingPosition,executing);
}
inline bool native_read_parent_field(const NativeActorCameraBindProfile& profile,const NativeActorUpdateOrder& order,
    const ActorPoolBootstrapSnapshot& pools,std::uint32_t caller,std::int32_t selector,std::int32_t& out,
    const std::array<std::int32_t,3>* executingPosition=nullptr,const hp1_native::gameplay::ActorState* executing=nullptr){
    return native_read_linked_actor_field(profile,order,pools,caller,0xd8,selector,out,executingPosition,executing);
}
}
