#include "front_end_mode1.h"
namespace hp1native {
struct FrontEndMode1Access {
    static bool ready(const FrontEndMode1Profile& p){return p.ready_;}
    static auto& state(OwnedFrontEndMode1& o){return o.state_;}
};
bool prepare_front_end_mode1(const std::filesystem::path& gam,FrontEndMode1Profile& out,std::string& error){
    FrontEndHeapProfile source;if(!prepare_front_end_heap(gam,source,error)){return false;}
    FrontEndMode1Profile next;next.ready_=true;out=next;return true;
}
bool execute_front_end_mode1(const FrontEndMode1Profile& profile,const FrontEndMode1Call& call,
    OwnedFrontEndMode1& owner,std::string& error){
    error.clear();const auto& old=owner.snapshot();
    if(!FrontEndMode1Access::ready(profile)||!call.observed||!call.dispatch_mode_observed||
        call.dispatch_address!=0x101F8||call.callback_address!=0x243E8||call.dispatch_mode!=1||
        !call.generation||call.generation<old.generation||!call.sequence||call.sequence<=old.last_sequence){
        error="Front-end mode1 exact dispatch/source/order unavailable";return false;
    }
    FrontEndMode1Snapshot next;next.known=true;next.generation=call.generation;next.last_sequence=call.sequence;
    next.mode=11; //243F0 SW775F8
    next.entry_state=2; //243FC SB7BA48, one byte only
    next.selector=0; //24404 SW7D320: genuine callback producer, not map default
    next.mode_counter=0; //2440C SW775FC
    next.returned_value=1; //JR delay24414
    next.next_source_address=0x10200; //Observed101F8 JALR +8
    FrontEndMode1Access::state(owner)=next;return true;
}
}
