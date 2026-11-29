#include "scene-entry-caller-original-oracle.h"
#include "full-src/native-modal-primary-input.h"
#include "full-src/process_frame_budget.cpp"
static unsigned checks=0;
static void ck(bool ok,const char* why){++checks;if(!ok)throw std::runtime_error(why);}
int main(int argc,char** argv){try{
    ck(argc==2,"English GAM required");std::string error;NativeModalPrimaryInputProfile profile;ProcessFrameBudgetProfile budget;
    ck(prepare_native_modal_primary_input(argv[1],profile,error)&&prepare_process_frame_budget(argv[1],budget,error),error.c_str());
    SceneEntryCallerOriginal cpu(argv[1]);std::mt19937 random(0x27724);unsigned zero=0,retained=0;
    for(unsigned n=0;n<512;++n){
        OwnedProcessFrameBudget process;ck(initialize_process_frame_budget(budget,{true,0x5b2d0,9,1},process,error),error.c_str());
        ck(produce_process_frame_budget(budget,{{true,0x53fec,9,2},true,true,n%4,0},process,error),error.c_str());
        auto step=begin_process_budget_step(budget,{{true,0x2764c,9,3},true,true,0,3},process,error);ck(step!=ProcessBudgetStepResult::Refused,error.c_str());
        std::uint64_t sequence=4;
        while(step==ProcessBudgetStepResult::Ready){ck(finish_process_budget_step(budget,{true,0x276b8,9,sequence++},true,process,error),error.c_str());
            if(!process.snapshot().loop_open)break;step=continue_process_budget_step(budget,{true,0x276d8,9,sequence++},process,error);ck(step==ProcessBudgetStepResult::Ready,error.c_str());}
        if(n%4==0){
            ck(produce_process_frame_budget(budget,{{true,0x53fec,9,sequence++},true,true,n%4,1},process,error),error.c_str());
            ck(begin_process_budget_step(budget,{{true,0x2764c,9,sequence++},true,true,0,3},process,error)==ProcessBudgetStepResult::NoStep,"genuine control-held zero budget enters no-step batch zero");
        }
        const auto before_budget=process.snapshot();ck(!before_budget.step_open&&!before_budget.loop_open&&before_budget.batch_index_known,"genuine completed/no-step process boundary");
        before_budget.batch_index_7ba6c?++retained:++zero;
        NativePrimaryInputState state;state.initialized=true;state.owner=9;state.lifetime=7;state.visited=n&1;state.last_ordinal=random();
        state.previous=random();state.secondary_previous=random();state.secondary_pressed=random();state.auxiliary_reset_known=true;state.auxiliary_reset_words={random(),random(),random()};
        NativePadWords pad;pad.connected=true;pad.held=random();pad.direction=random();pad.axis_x=signed_word(random());pad.axis_y=signed_word(random());
        NativeModePadEdgesReceipt mode;mode.returned=true;mode.scene=1;mode.ordinal=n+1;mode.after=pad;const auto secondary=random();
        cpu.reset({});cpu.extra_spans={{0x13a64,0x13ab8}};cpu.r[28]=0x775f8;
        cpu.write(0x78e10,pad.held);cpu.write(0x78e14,state.previous);cpu.write(0x78e24,state.secondary_previous);cpu.write(0x78e28,secondary);cpu.write(0x78de0,state.secondary_pressed);cpu.write(0x7ba6c,before_budget.batch_index_7ba6c);
        cpu.write_events.clear();cpu.write_pcs.clear();cpu.call(0x13a64);
        NativeModalPrimaryInputReceipt out;ck(plan_native_modal_primary_input(profile,mode,1+n%2,process,state,pad,true,secondary,out,error),error.c_str());
        ck(cpu.write_events.size()==out.write_count,"original modal store count");
        for(unsigned j=0;j<out.write_count;++j){const auto [at,width,value]=cpu.write_events[j];const auto& w=out.writes[j];ck(at==w.address&&width==4&&value==w.value&&cpu.write_pcs[j]==w.pc,"entire original primary words/store order/PC");}
        ck(out.after.visited==state.visited&&out.after.last_ordinal==state.last_ordinal&&out.after.owner==state.owner&&out.after.lifetime==state.lifetime,"source calls do not advance host actor metadata");
        ck(process.snapshot().last_sequence==before_budget.last_sequence&&process.snapshot().budget==before_budget.budget&&process.snapshot().batch_index_7ba6c==before_budget.batch_index_7ba6c&&!process.snapshot().step_open&&!process.snapshot().loop_open,"no fabricated process admission or budget/batch store");
        ck(out.after.auxiliary_reset_words==state.auxiliary_reset_words,"13A64 leaves13A20 auxiliary words alone");
        const auto priorHeld=random();auto beforeSnapshot=out.snapshot;beforeSnapshot.pressed=random();beforeSnapshot.released=random();
        NativePauseResumeInputPlan resume;ck(plan_native_pause_resume_input(profile,priorHeld,state,beforeSnapshot,pad,resume,error),error.c_str());
        cpu.reset({});cpu.extra_spans={{0x275ac,0x275d4}};cpu.leaf_stubs={0x4c6f8};cpu.r[28]=0x775f8;
        cpu.write(0x77604,priorHeld);cpu.write(0x78e08,beforeSnapshot.pressed);cpu.write(0x78e14,state.previous);cpu.write(0x78e10,pad.held);
        cpu.write_events.clear();cpu.write_pcs.clear();cpu.call(0x275ac,0x275d4);ck(cpu.write_events.size()==3,"original resume exactly three stores");
        for(unsigned j=0;j<3;++j){const auto [at,width,value]=cpu.write_events[j];const auto& w=resume.writes[j];ck(at==w.address&&width==4&&value==w.value&&cpu.write_pcs[j]==w.pc,"resume restore/clear stores equal original275AC");}
        ck(resume.snapshot.released==beforeSnapshot.released&&resume.input.auxiliary_reset_words==state.auxiliary_reset_words&&resume.input.last_ordinal==state.last_ordinal,"resume leaves released/auxiliary/actor metadata unchanged");
        auto sentinel=out;ck(!plan_native_modal_primary_input(profile,mode,0,process,state,pad,true,secondary,out,error)&&out.after.previous==sentinel.after.previous,"control zero cannot impersonate27724");
        if(!before_budget.batch_index_7ba6c)ck(!plan_native_modal_primary_input(profile,mode,1,process,state,pad,false,secondary,out,error),"unknown secondary on batch zero refuses");
    }
    ck(zero&&retained,"both actual batch branches covered");
    std::cout<<"MODAL_PRIMARY_ORIGINAL cases=512 batch_zero="<<zero<<" retained_batch="<<retained<<" checks="<<checks<<" failures=0 original_steps="<<original_instructions<<" same13A64_kernel=1 actor_epochs_forced=0\n";return 0;
}catch(const std::exception& e){std::cerr<<"MODAL_PRIMARY_FAIL checks="<<checks<<" error="<<e.what()<<'\n';return 1;}}
