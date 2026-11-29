#pragma once
#include "native-main-library-check.h"
#include <fstream>
namespace hp1native {
// Ordinary approach to the original post-brain trigger, then observe source transitions.
class NativeMainSlothReturn {
    std::ofstream trace_;std::optional<std::uint64_t> last_,walk_,control_;
    bool house_=false,house_request_=false;unsigned mask_=0;
public:
    NativeMainSlothReturn(const std::filesystem::path& out,bool enabled){if(enabled){trace_.open(out/"sloth-return.csv");if(!trace_)throw std::runtime_error("Sloth return trace unavailable");trace_<<"update,scene,activation,scene_updates,locked,walking,input,checkpoint,request\n";}}
    bool done()const noexcept{return last_&&control_&&*last_>=*control_+90;}
    unsigned input(const NativePcSession& session,const std::filesystem::path& gam){
        const auto u=session.completed_frames();const auto* w=session.world();if(!w||!w->entry())return 0;
        const auto scene=w->entry()->filename;const auto* request=w->scene_transition_request();
        if(scene=="T1L3M008.WAD"&&request&&request->handler_effects_complete&&!house_request_){house_request_=true;std::cout<<"PC_MAIN_SLOTH_HOUSE_REQUEST update="<<u<<" target="<<request->target<<" source_fields_forced=0\n";}
        if(last_==u)return mask_;
        last_=u;mask_=0;if(!u||done())return 0;
        bool b21=false,b35=false;if(!w->gameplay_progress()||!hp1_native::gameplay::progress_bit(*w->gameplay_progress(),21,b21)||!hp1_native::gameplay::progress_bit(*w->gameplay_progress(),35,b35)||!b21||!b35)throw std::runtime_error("Sloth return requires actual retained brain21/35");
        if(scene=="T1L3M008.WAD"&&!house_){house_=true;std::cout<<"PC_MAIN_SLOTH_HOUSE_ENTER update="<<u<<" activation="<<session.scene_activations()<<" source_fields_forced=0\n";}
        const auto* g=w->actor_globals();const auto* text=w->dialogue_window();if(!g||!text)throw std::runtime_error("Sloth return source locks unavailable");
        NativeActorVmSnapshot player;NativeActorUpdateOrder order;std::string error;bool walking=false;
        if(w->actor_pools()&&w->snapshot_actor_update_order(order,error)){const auto primary=w->actor_pools()->shared_words[9][1];const auto m=std::find_if(order.normal.begin(),order.normal.end(),[&](const auto& a){return a.slot==primary;});walking=m!=order.normal.end()&&w->snapshot_actor_vm(gam,m->record_index,player,error)&&player.state.local_count>63;}
        const bool locked=g->values[4]||g->values[12]||g->script_frame_counter||text->active||(walking&&player.state.locals[63]);
        if(scene=="T1L2M003.WAD"&&session.scene_activations()==0){
            if(u>=150&&!walk_&&walking&&!locked)walk_=u;
            if(walk_&&u<*walk_+61&&walking&&!locked)mask_=1u;
        }else if(scene!="T1L3M008.WAD"){
            if(!house_||!house_request_||session.scene_activations()<2)throw std::runtime_error("Sloth destination lacks original house-points request");
            if(locked)control_.reset();
            else if(walking&&session.scene_completed_frames()>=120&&!control_){control_=u;std::cout<<"PC_MAIN_SLOTH_DESTINATION_CONTROL update="<<u<<" scene="<<scene<<" activation="<<session.scene_activations()<<" record="<<player.record_index<<" source_fields_forced=0\n";}
        }
        if(u%60==0)std::cout<<"PC_MAIN_SLOTH_RETURN_PROGRESS update="<<u<<" scene="<<scene<<" activation="<<session.scene_activations()<<" locked="<<locked<<" walking="<<walking<<" source_fields_forced=0\n";
        trace_<<u<<','<<scene<<','<<session.scene_activations()<<','<<session.scene_completed_frames()<<','<<locked<<','<<walking<<','<<mask_<<','<<unsigned(w->gameplay_progress()->scalars[0])<<','<<(request?request->target:0)<<'\n';trace_.flush();
        if(u>6000)throw std::runtime_error("Original post-brain storyline did not return control within input budget");
        return mask_;
    }
};
}
