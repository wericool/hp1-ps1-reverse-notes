#pragma once
#include "native-main-library-check.h"
#include <fstream>
namespace hp1native {
// Observe the original post-McGonagall checkpoint and automatic first-match entry.
class NativeMainFirstQuidditch {
    std::optional<std::uint64_t> last_,control_;
    std::ofstream trace_;std::uint64_t report_=0;
public:
    NativeMainFirstQuidditch(const std::filesystem::path& out,bool enabled){if(enabled){trace_.open(out/"first-quidditch.csv");if(!trace_)throw std::runtime_error("First Quidditch trace unavailable");trace_<<"update,scene,activation,scene_updates,player,script,locals,x,y,z,locked\n";}}
    bool done()const noexcept{return last_&&control_&&*last_>=*control_+90;}
    unsigned input(const NativePcSession& session,const std::filesystem::path& gam){
        const auto update=session.completed_frames();if(last_==update)return 0;last_=update;if(!update||done())return 0;
        const auto* world=session.world();NativeActorUpdateOrder order;NativeActorVmSnapshot player;std::string error;
        if(!world||!world->entry()||!world->actor_pools()||!world->snapshot_actor_update_order(order,error))throw std::runtime_error("First Quidditch world/order unavailable: "+error);
        const auto scene=world->entry()->filename;
        const bool origin=scene=="T1L2M002.WAD"&&session.scene_activations()==0;
        const bool target=scene=="T1L2M007.WAD"&&session.scene_activations()==1;
        if(!origin&&!target)throw std::runtime_error("Unexpected original first-match destination");
        bool won=false,returned=false;if(!world->gameplay_progress()||!hp1_native::gameplay::progress_bit(*world->gameplay_progress(),51,won)||!hp1_native::gameplay::progress_bit(*world->gameplay_progress(),92,returned)||!won||!returned)throw std::runtime_error("First match requires original Remembrall victory/handover");
        const auto primary=world->actor_pools()->shared_words[9][1];const auto member=std::find_if(order.normal.begin(),order.normal.end(),[&](const auto& a){return a.slot==primary;});
        const bool have=member!=order.normal.end()&&world->snapshot_actor_vm(gam,member->record_index,player,error);
        const auto* g=world->actor_globals();const auto* text=world->dialogue_window();const bool locked=g->values[4]||g->values[12]||g->script_frame_counter||text->active;
        if(target&&have&&!locked&&session.scene_completed_frames()>=120&&!control_){control_=update;std::cout<<"PC_MAIN_FIRST_QUIDDITCH_CONTROL update="<<update<<" record="<<player.record_index<<" script="<<player.entry.script_index<<" locals="<<player.state.local_count<<" pos="<<player.state.position_q12[0]<<','<<player.state.position_q12[1]<<','<<player.state.position_q12[2]<<" original_target=127 source_fields_forced=0\n";}
        if(update>=report_){report_=update+60;std::cout<<"PC_MAIN_FIRST_QUIDDITCH_PROGRESS update="<<update<<" scene="<<scene<<" player="<<have<<" script="<<(have?player.entry.script_index:999)<<" locked="<<locked<<" source_fields_forced=0\n";}
        trace_<<update<<','<<scene<<','<<session.scene_activations()<<','<<session.scene_completed_frames()<<','<<have<<','<<(have?player.entry.script_index:999)<<','<<player.state.local_count<<','<<player.state.position_q12[0]<<','<<player.state.position_q12[1]<<','<<player.state.position_q12[2]<<','<<locked<<'\n';trace_.flush();
        if(update>6000)throw std::runtime_error("Original first-match entry/control unfinished");
        if(text->active&&text->choice&&!text->delay_5c9&&!text->close_flag&&update%45<2)return 1u<<4;
        return 0;
    }
};
}
