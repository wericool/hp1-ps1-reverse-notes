#pragma once
#include "native-soft-reset-post.h"
#include <array>
namespace hp1native {
struct NativeGameplayModePostWords {
    bool known=false,fade_complete_known=false;
    std::uint32_t callback=0,requested=0,current=0,next=0,counter=0,controller=0,direction=0,fade_complete=0;
};
struct NativeGameplayModePostPlan {
    bool returned=false,cleanup=false;
    std::uint32_t return_value=0;
    NativeGameplayModePostWords before,after;
    struct Call {std::uint32_t pc=0,target=0,argument=0;};
    struct Store {std::uint32_t pc=0,address=0,value=0;};
    std::array<Call,2> calls{};unsigned call_count=0;
    std::array<Store,4> stores{};unsigned store_count=0;
};
//Whole24790 control/data effects.2A2C8's effects belong to its shared child;
//28734's observed result is a required input when the active callback is read.
inline bool plan_native_gameplay_mode_post(const NativeSoftResetPostProfile& profile,const NativeGameplayModePostWords& before,
    NativeGameplayModePostPlan& out,std::string& error){
    if(!profile.ready()||!before.known||(before.callback&&!before.fade_complete_known)){
        error="Mode post requires qualified24790 and actual owned input/clock/fade words";return false;
    }
    NativeGameplayModePostPlan p;p.before=p.after=before;
    const auto call=[&](std::uint32_t pc,std::uint32_t target,std::uint32_t arg=0){p.calls[p.call_count++]={pc,target,arg};};
    const auto store=[&](std::uint32_t pc,std::uint32_t address,std::uint32_t value){p.stores[p.store_count++]={pc,address,value};};
    if(!before.callback){
        std::uint32_t target=0,pc=0,arg=1;
        switch(before.requested){
        case 1:target=7;pc=0x247c4;arg=8;break;
        case 2:target=8;pc=0x247ec;break;
        case 8:target=2;pc=0x24814;break;
        case 11:target=14;pc=0x24838;break;
        case 10:target=12;pc=0x24860;break;
        case 3:target=9;pc=0x24888;break;
        case 5:target=3;pc=0x248b0;break;
        case 9:target=10;pc=0x248d4;break;
        }
        if(pc){call(pc,0x2a2c8,arg);p.after.next=target;store(pc+((before.requested==8||before.requested==5||before.requested==9)?12:16),0x77600,target);}
        NativeSoftResetPostReceipt counter;
        if(!plan_native_soft_reset_counter(profile,0,before.controller,before.direction,before.counter,counter,error))return false;
        p.after.counter=counter.after;store(before.controller>=2&&(before.direction&9)==9?0x24928:0x24950,0x77614,p.after.counter);
        if(counter.fade_requested){call(0x24934,0x2a2c8,1);p.after.next=2;store(0x24940,0x77600,2);}
    }else{
        call(0x2495c,0x28734);
        if(before.fade_complete){
            call(0x2496c,0x2a55c);p.cleanup=true;store(0x2a560,0x789d0,0);
            const auto forced=before.requested==8?2u:before.requested==10?12u:before.requested==11?14u:0u;
            if(forced){p.after.next=p.after.current=forced;store(0x249bc,0x77600,forced);store(0x249c4,0x775f8,forced);p.return_value=1;}
            else if(before.requested!=6){p.after.current=before.next;store(0x249e4,0x775f8,before.next);p.return_value=1;}
        }
    }
    p.returned=true;out=p;error.clear();return true;
}
}
