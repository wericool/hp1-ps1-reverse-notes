#pragma once
#include "native-main-library-check.h"
namespace hp1native {
// Ordinary player input along original NPC72 waypoints172..178, then toward
// ForcePlayerMovement79. Original door/controller own the actual target114.
class NativeMainNextLessonCheck {
    NativeMainLibraryCheck navigation_;
    std::optional<std::uint64_t> last_,arrival_,pressed_;
    unsigned mask_=0,step_=0,attempts_=0;
    inline static constexpr std::array<std::array<std::int32_t,2>,10> path_{{
        {{36480,56832}},{{39520,56800}},{{42080,56896}},{{45953,56925}},
        {{49184,56896}},{{49376,48864}},{{49760,38000}},{{49760,33000}},
        {{49024,30976}},{{47104,30720}}}};
public:
    bool done()const noexcept{return arrival_&&last_&&*last_>=*arrival_+30;}
    unsigned input(const NativePcSession& session,const std::filesystem::path& gam){
        const auto update=session.completed_frames();if(last_==update)return mask_;last_=update;mask_=0;
        if(!update||done())return 0;
        const auto* world=session.world();std::string error;NativeActorUpdateOrder order;
        if(!world||!world->entry())throw std::runtime_error("Next lesson current world unavailable");
        if(world->entry()->filename!="T1L1M001.WAD"){
            if(world->entry()->filename!="T1L1M004.WAD"||session.scene_activations()!=1)throw std::runtime_error("Next lesson destination differs from original114");
            if(session.scene_completed_frames()&&world->source_visibility()->camera_present&&!arrival_){arrival_=update;
                std::cout<<"PC_MAIN_NEXT_LESSON_ARRIVAL update="<<update<<" scene=T1L1M004.WAD source_target=114 source_fields_forced=0\n";}
            return 0;
        }
        if(session.scene_activations()!=0||!world->snapshot_actor_update_order(order,error))throw std::runtime_error("Next lesson actual actor order unavailable: "+error);
        bool flying=false,introduction=false;
        if(!world->gameplay_progress()||!hp1_native::gameplay::progress_bit(*world->gameplay_progress(),50,flying)||!hp1_native::gameplay::progress_bit(*world->gameplay_progress(),71,introduction)||!flying||!introduction)
            throw std::runtime_error("Next lesson requires the genuine completed flying lesson and introduction");
        const auto primary=world->actor_pools()->shared_words[9][1];
        const auto member=std::find_if(order.normal.begin(),order.normal.end(),[&](const auto& m){return m.slot==primary;});NativeActorVmSnapshot player;
        if(!primary||member==order.normal.end()||!world->snapshot_actor_vm(gam,member->record_index,player,error))throw std::runtime_error("Next lesson actual player unavailable: "+error);
        const auto* g=world->actor_globals();const auto* text=world->dialogue_window();const auto* pad=world->primary_input();const auto& p=player.state.position_q12;
        const bool locked=g->values[4]||g->values[12]||g->script_frame_counter||player.state.locals[63]||text->active;
        if(update%60==0)std::cout<<"PC_MAIN_NEXT_LESSON_PROGRESS update="<<update<<" step="<<step_<<" pos="<<p[0]<<','<<p[1]<<','<<p[2]<<" locked="<<locked<<'\n';
        if(update>3000)throw std::runtime_error("Original next lesson door not reached within ordinary input budget");
        if(update<120||locked||!pad||!pad->pad_known)return 0;
        if(step_<path_.size()){
            const auto& target=path_[step_];
            if(std::hypot(double(p[0])-target[0],double(p[2])-target[1])<450){++step_;navigation_.reset_route_steering();return 0;}
            return mask_=navigation_.steer_route_input(p,target,pad->pad.camera_yaw,update);
        }
        if(attempts_<3&&(!pressed_||update>*pressed_+150)){pressed_=update;++attempts_;
            std::cout<<"PC_MAIN_NEXT_LESSON_INTERACT update="<<update<<" ordinary_square=1\n";return mask_=1u<<4;}
        return 0;
    }
};
}
