#pragma once
#include "native-main-library-check.h"
#include <fstream>
namespace hp1native {
// Follow the original house-points interlude. This observer supplies no input
// and never writes source actors, progress, timers, or transition requests.
class NativeMainHousePoints {
    std::ofstream trace_;
    std::optional<std::uint64_t> last_,arrival_,control_;
    bool entered_=false,requested_=false,saw_destination_lock_=false;
public:
    NativeMainHousePoints(const std::filesystem::path& output,bool enabled){
        if(enabled){trace_.open(output/"house-points.csv");
            if(!trace_)throw std::runtime_error("House points trace open failed");
            trace_<<"update,scene_frames,scene,g4,g12,script_frames,text_active,controller_cursor,controller_l22,controller_l31,request\n";}
    }
    bool done()const noexcept{return control_&&last_&&*last_>=*control_+90;}
    unsigned input(const NativePcSession& session,const std::filesystem::path& gam){
        const auto* world=session.world();
        if(!world||!world->entry())return 0;
        const auto& scene=world->entry()->filename;
        const auto* request=world->scene_transition_request();
        if(entered_&&scene=="T1L3M008.WAD"&&request&&request->handler_effects_complete&&!requested_){
            requested_=true;std::cout<<"PC_MAIN_HOUSE_POINTS_SOURCE_REQUEST update="<<session.completed_frames()
                <<" target="<<request->target<<" source_fields_forced=0\n";}
        const auto update=session.completed_frames();if(last_==update)return 0;last_=update;if(!update)return 0;
        if(scene=="T1L3M008.WAD"){
            if(session.scene_activations()!=0)throw std::runtime_error("House points entry unexpectedly reactivated");
            if(!entered_){entered_=true;std::cout<<"PC_MAIN_HOUSE_POINTS_ENTER update="<<update<<" source_fields_forced=0\n";}
        }else{
            if(!entered_||!requested_||session.scene_activations()!=1)
                throw std::runtime_error("House points destination lacks original source transition");
            if(!arrival_&&session.scene_completed_frames()>=30&&world->source_visibility()&&world->source_visibility()->camera_present){
                arrival_=update;std::cout<<"PC_MAIN_HOUSE_POINTS_ARRIVAL update="<<update<<" scene="<<scene<<" source_fields_forced=0\n";}
            NativeActorUpdateOrder order;NativeActorVmSnapshot player;std::string error;
            if(!world->actor_pools()||!world->snapshot_actor_update_order(order,error))
                throw std::runtime_error("House points destination primary order unavailable: "+error);
            const auto primary=world->actor_pools()->shared_words[9][1];
            const auto found=std::find_if(order.normal.begin(),order.normal.end(),[&](const auto& member){return member.slot==primary;});
            if(!primary||found==order.normal.end()||!world->snapshot_actor_vm(gam,found->record_index,player,error)||player.state.local_count<=63)
                throw std::runtime_error("House points destination primary actor unavailable: "+error);
            const auto* g=world->actor_globals();const auto* text=world->dialogue_window();
            if(!g||!text)throw std::runtime_error("House points destination source locks unavailable");
            const bool locked=g->values[4]||g->values[12]||g->script_frame_counter||player.state.locals[63]||text->active;
            saw_destination_lock_=saw_destination_lock_||locked;
            if(locked)control_.reset();
            else if(arrival_&&saw_destination_lock_&&session.scene_completed_frames()>=120&&!control_){
                control_=update;std::cout<<"PC_MAIN_HOUSE_POINTS_DESTINATION_CONTROL update="<<update<<" scene="<<scene
                    <<" player_record="<<found->record_index<<" source_fields_forced=0\n";}
        }
        if(update%30==0||update==1){
            NativeActorVmSnapshot controller;std::string error;
            const bool found=scene=="T1L3M008.WAD"&&world->snapshot_actor_vm(gam,2,controller,error)&&controller.state.local_count>31;
            const auto* g=world->actor_globals();const auto* text=world->dialogue_window();
            trace_<<update<<','<<session.scene_completed_frames()<<','<<scene<<','<<(g?g->values[4]:-1)<<','<<(g?g->values[12]:-1)
                <<','<<(g?g->script_frame_counter:0)<<','<<(text&&text->active)<<','<<(found?controller.state.cursor:0)
                <<','<<(found?controller.state.locals[22]:0)<<','<<(found?controller.state.locals[31]:0)<<','<<(request?request->target:0)<<'\n';trace_.flush();
        }
        return 0;
    }
};
}
