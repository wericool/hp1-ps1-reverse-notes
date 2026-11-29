#include "selected_save_startup.h"
namespace hp1native {
bool execute_selected_save_new_game(const SelectedProgressResetProfile& profile,
    const SelectedSaveStartupCall& call,const SelectedProgressImage& before,const SelectedSaveSlots& slots,
    SelectedProgressImage& after,SelectedSaveSlots& out_slots,SelectedSaveStartupResult& result,std::string& error){
    error.clear();
    if(!before.generation||!slots.generation||!call.sequence||
       call.sequence<=before.last_sequence||call.sequence<=slots.last_sequence){
        error="Selected-save startup current image/slots/order unavailable";return false;
    }
    const bool all=call.slot_selector==0x100;
    if(!all&&(!call.slot_index_known||(call.slot_index!=0xffffffffu&&call.slot_index>=3))){
        error="Selected-save startup slot index unknown or outside native three slots";return false;
    }
    auto save=before;auto next_slots=slots;SelectedSaveStartupResult next;
    //34098 precedes the slot helper on the fresh A1==0 path.
    for(unsigned i=0;i<4;++i){save.primary[0x56c+i]=0;save.primary_known.set(0x56c+i);}
    const auto clear=[&](unsigned i){
        next_slots.bytes[i].fill(0);next_slots.known[i].set();
        next.cleared_slot_addresses[next.cleared_slots++]=0x813a0+0x580*i;
    };
    if(all){for(unsigned i=0;i<3;++i)clear(i);}
    else if(call.slot_index!=0xffffffffu)clear(call.slot_index);
    SelectedProgressResetCall body;body.observed=true;body.source_address=0x340c4;
    body.argument_s1=0;body.sequence=call.sequence;
    SelectedProgressImage reset;SelectedProgressResetShared shared;SelectedProgressResetResult returned;
    if(!apply_selected_progress_reset(profile,body,save,reset,shared,returned,error))return false;
    if(returned.source_next!=0x34158||!returned.new_game_keys_written||!shared.known){
        error="Selected-save startup body continuation unavailable";return false;
    }
    //3415C/34164 halfword writes.34168 skips33BAC because A1==0.
    next.raw_77848=0;next.raw_7784a=1;next.raw_78adc=shared.raw_78adc;
    next.source_return_site=0x34184;next.source_stack_restore=32;next.returned=true;
    next.sequence=call.sequence;
    next_slots.last_sequence=call.sequence;
    // Copy-only fixed storage publication: every refusal above leaves outputs intact.
    after=reset;out_slots=next_slots;result=next;return true;
}
}
