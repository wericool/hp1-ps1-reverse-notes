#include "save_control_store.h"
namespace hp1native {
struct SaveControlStoreAccess {static bool ready(const SaveControlStoreProfile& p){return p.ready_;}};
bool prepare_save_control_store(const std::filesystem::path& gam,SaveControlStoreProfile& out,std::string& error){
    FrontEndHeapProfile source;if(!prepare_front_end_heap(gam,source,error))return false;
    SaveControlStoreProfile next;next.ready_=true;out=next;return true;
}
bool execute_save_control_store(const SaveControlStoreProfile& profile,const SaveControlStoreCall& call,
    const SelectedProgressImage& source,SelectedProgressImage& out,SaveControlStoreResult& result,std::string& error){
    error.clear();
    if(!SaveControlStoreAccess::ready(profile)||!source.generation||call.generation!=source.generation||
       !call.sequence||call.sequence<=source.last_sequence){
        error="Save control store requires qualified profile/current generation/order";return false;
    }
    auto next=source;
    next.dirty_7ba68=1;next.dirty_known=true; //3C7F0 occurs in address selector before value store.
    next.raw_789b8=call.value;next.raw_known=true; //No Q12 shift or signed narrowing.
    next.last_sequence=call.sequence;
    SaveControlStoreResult receipt;receipt.returned=true;receipt.stores=2;
    receipt.dirty_store_pc=0x3C7F0;receipt.value_store_pc=0x3EC6C;receipt.sequence=call.sequence;
    out=next;result=receipt;return true;
}
}
