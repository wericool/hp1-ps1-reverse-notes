#pragma once
#include "native-trigger-event.h"
namespace hp1native {
struct NativeActiveTriggerExtraServices {void* user=nullptr;bool (*animation_mask)(void*,std::uint16_t&)=nullptr;bool (*root_distance)(void*,std::uint32_t&)=nullptr;void* random_user=nullptr;bool (*random15)(void*,std::uint32_t&)=nullptr;};
struct NativeActiveTriggerPlan {
    hp1_native::gameplay::ActorState state;
    std::vector<std::pair<std::uint32_t,std::uint32_t>> writes;
    unsigned callbacks=0;
};
template<class Read,class Collision>
bool plan_native_active_triggers(std::uint8_t count,Read&& read,Collision&& collision,std::uint32_t scriptStart,
    const hp1_native::gameplay::ScriptView& script,const hp1_native::gameplay::ActorState& actor,
    NativeActiveTriggerPlan& out,std::string& error,const NativeActiveTriggerExtraServices* extra=nullptr){
    using K=hp1_native::gameplay::ValueKind;NativeActiveTriggerPlan plan;plan.state=actor;
    const auto refuse=[&](const char* why){error=why;return false;};
    const auto fire=[&](std::uint32_t coordinate){
        if(coordinate<scriptStart||(coordinate-scriptStart)%4||std::uint64_t(coordinate-scriptStart)>=4ull*script.count){return refuse("Trigger continuation outside current script");}
        if(plan.state.stack_size>=20||plan.state.cursor>script.count){return refuse("Trigger source stack/cursor capacity unavailable");}
        const auto stack=plan.state.stack_size++;plan.state.stack[stack]=std::int32_t(plan.state.cursor);
        plan.state.stack_kind[stack]=K::ScriptReturn;plan.state.stack_script[stack]=script.dpsx_byte_offset;
        plan.state.cursor=(coordinate-scriptStart)/4;++plan.callbacks;return true;
    };
    if(actor.stack_size>20){return refuse("Trigger initial source stack capacity unavailable");}
    for(unsigned slot=0;slot<count;++slot){
        const auto word=4*slot;std::uint32_t type=0,fourth=0,second=0,third=0;
        if(!read(word,type)){return refuse("Trigger consumed type unknown");}
        if(type==0){continue;}
        bool pending=false;
        if(type==2){
            if(!read(word+3,fourth)){return refuse("Timer consumed fourth unknown");}
            fourth-=4096u;
            if(!fourth){if(!read(word+1,second)){return refuse("Expired timer reload unknown");}fourth=second;pending=true;}
            plan.writes.emplace_back(word+3,fourth);
        }else if(type==4){
            //35A04: consume exactly the04000000 event flag once, in slot order.
            pending=(plan.state.flags&0x04000000u)!=0;
            if(pending)plan.state.flags&=0xfbffffffu;
        }else if(type==16){
            //35AA0: unsigned post-decrement<3 fires; only<2 reloads from RNG.
            if(!read(word+1,second))return refuse("Random trigger countdown unknown");
            second-=1u;plan.writes.emplace_back(word+1,second);pending=second<3u;
            if(second<2u){std::uint32_t draw=0;
                if(!extra||!extra->random15||!extra->random15(extra->random_user,draw)||draw>32767)return refuse("Random trigger SAME process draw unavailable");
                plan.writes.emplace_back(word+1,draw%90u+2u);
            }
        }else if(type==32){
            //35B2C: exact zero countdown, then disable this slot before callback.
            //Unlike type2, source never reloads or reads the second word.
            if(!read(word+3,fourth)){return refuse("One-shot timer consumed fourth unknown");}
            fourth-=4096u;plan.writes.emplace_back(word+3,fourth);
            if(!fourth){plan.writes.emplace_back(word,0);pending=true;}
        }else if(type==8){
            if(!read(word+3,fourth)){return refuse("Event consumed fourth unknown");}
            if(!fourth){continue;}
            if(fourth>20-plan.state.stack_size){return refuse("Event callbacks exceed source stack capacity");}
            if(!read(word+2,third)){return refuse("Event continuation unknown");}
            for(unsigned i=0;i<fourth;++i){if(!fire(third)){return false;}}
            plan.writes.emplace_back(word+3,0);continue;
        }else if(type==64){
            //35B64: animation event bit; SRAV uses low5 shift bits. Mask not consumed.
            std::uint16_t mask=0;if(!extra||!extra->animation_mask||!extra->animation_mask(extra->user,mask)){return refuse("Animation trigger consumed114 mask unknown");}
            if(!read(word+1,second)){return refuse("Animation trigger bit index unknown");}
            pending=((std::uint32_t(mask)>>(second&31u))&1u)!=0;
        }else if(type==128||type==256){
            //35BAC/35BF0: actor-minus-78A1C root, 4534C truncated GTE squares.
            //Threshold is a full word; MULT takes low32, comparisons are UNSIGNED.
            std::uint32_t distance=0;if(!extra||!extra->root_distance||!extra->root_distance(extra->user,distance)){return refuse("Distance trigger current root/pose unknown");}
            if(!read(word+1,second)){return refuse("Distance trigger threshold unknown");}
            const auto squared=std::uint32_t(std::uint64_t(second)*second);
            pending=type==128?distance<=squared:distance>=squared;
        }else if(type==512){
            std::uint16_t flags=0;if(!collision(flags)){return refuse("Collision trigger consumed binding/flags unknown");}
            pending=(flags&12u)!=0;
        }else{continue;} // r607: 0x35964/0x35980/0x359A4/0x359C0: every other type word (e.g. 0xE-suspended bit 31) jumps to 35C54 with no effect
        if(pending){if(!read(word+2,third)){return refuse("Trigger continuation unknown");}if(!fire(third)){return false;}}
    }
    out=std::move(plan);error.clear();return true;
}
}
