#pragma once
#include "native-actor-camera-bind.h"
#include "native-post-actor-pairs.h"
namespace hp1native {
inline hp1_native::gameplay::ActorIteratorOutcome native_actor_iterator(const NativeActorCameraBindProfile& profile,
    const NativeActorUpdateOrder& order,std::uint32_t subject,std::uint16_t opcode,bool filtered,
    ActorPoolBootstrapSnapshot& pools,hp1_native::gameplay::ActorState& actor,std::string& error){
    using O=hp1_native::gameplay::ActorIteratorOutcome;using K=hp1_native::gameplay::ValueKind;
    const auto refuse=[&](const char* why,O result=O::Unavailable){error=why;return result;};
    auto& r=pools.normal;
    if(!profile.ready()||!pools.known||!order.known||order.generation!=pools.generation||order.map_identity!=pools.map_identity||
       order.world_revision<pools.last_sequence||r.stride!=364||r.bytes.size()!=std::uint64_t(r.count)*364||r.byte_known.size()!=r.bytes.size()||
       order.normal.size()+order.hosted.size()!=pools.normal_used||pools.shared_words[10][0]!=0x78a34||
       pools.shared_words[10][1]!=(order.normal.empty()?0:order.normal.front().slot)||(opcode!=0x189&&opcode!=0x18a)){
        return refuse("Actor iterator current profile/normal ownership/order unavailable");
    }
    const auto subjectMember=std::find_if(order.normal.begin(),order.normal.end(),[&](const auto& m){return m.slot==subject;});
    if(subjectMember==order.normal.end()){return refuse("Actor iterator subject is not a live normal member",O::BadReference);}
    const auto subjectAt=std::size_t(subject-r.base);
    const auto member=[&](std::uint32_t slot){return std::find_if(order.normal.begin(),order.normal.end(),[&](const auto& m){return m.slot==slot;});};
    const auto read=[&](std::uint32_t slot,unsigned offset,std::uint32_t& value){
        if(member(slot)==order.normal.end()||slot<r.base||(slot-r.base)%364||std::uint64_t(slot-r.base)+364>r.bytes.size()){return false;}
        const auto at=std::size_t(slot-r.base)+offset;if(!callback_bytes_known(r.bytes,r.byte_known,at,4)){return false;}
        value=callback_read(r.bytes,at,4);return true;
    };
    std::uint32_t cursor=0;
    if(opcode==0x189){cursor=pools.shared_words[10][1];}
    else{
        if(!callback_bytes_known(r.bytes,r.byte_known,subjectAt+0xdc,4)){return refuse("Iterator advance consumed DC unknown");}
        cursor=callback_read(r.bytes,subjectAt+0xdc,4);
        if(!cursor){
            //401C0 pushes ZERO without consuming any existing operand.
            if(actor.stack_size>=hp1_native::gameplay::max_stack){return refuse("Null iterator source push exceeds native stack",O::Overflow);}
            auto next=actor;const auto at=next.stack_size++;next.stack[at]=0;next.stack_kind[at]=K::Integer;next.stack_script[at]=0;
            actor=next;error.clear();return O::Applied;
        }
        if(!read(cursor,12,cursor)){return refuse("Iterator predecessor is not an owned live actor",O::BadReference);}
    }
    if(!actor.stack_size){return refuse("Iterator source mask stack underflow",O::Underflow);}
    const auto top=actor.stack_size-1;
    if(actor.stack_kind[top]!=K::Integer){return refuse("Iterator source mask is not an integer",O::BadReference);}
    const auto mask=std::uint32_t(actor.stack[top]);std::uint32_t result=0;unsigned visited=0;
    while(cursor){
        if(++visited>order.normal.size()){return refuse("Iterator cyclic/unowned source list",O::BadReference);}
        std::uint32_t category=0,flags=0;
        if(!read(cursor,0xa4,category)){return refuse("Iterator consumed candidate category unknown");}
        bool eligible=(!mask||(category&mask))&&cursor!=subject;
        if(eligible&&filtered){
            if(!read(cursor,0xa0,flags)){return refuse("Iterator filtered candidate A0 unknown");}
            eligible=(flags&0x18000u)!=0x18000u&&(flags&0x880u)!=0x880u;
        }
        if(eligible){if(!read(cursor,0x9c,flags)){return refuse("Iterator consumed candidate flags unknown");}eligible=!(flags&4u);}
        if(eligible){result=4096;break;}
        if(!read(cursor,12,cursor)){return refuse("Iterator consumed next link unknown");}
    }
    // All required reads succeeded; publish only DC and replaced mask slot.
    for(unsigned b=0;b<4;++b){r.bytes[subjectAt+0xdc+b]=std::uint8_t(cursor>>(8*b));r.byte_known[subjectAt+0xdc+b]=1;}
    actor.stack[top]=std::int32_t(result);actor.stack_kind[top]=K::Integer;actor.stack_script[top]=0;
    error.clear();return O::Applied;
}
}
