#pragma once
#include "native-main-library-check.h"
namespace hp1native {
class NativeMainPostLessonCheck {
    NativeMainLibraryCheck navigation_;
    std::optional<std::uint64_t> last_,settled_,pressed_;
    unsigned mask_=0,attempts_=0;
public:
    bool done()const noexcept{return settled_&&last_&&*last_>=*settled_+30;}
    unsigned input(const NativePcSession& session,const std::filesystem::path& gam){
        const auto update=session.completed_frames();if(last_==update)return mask_;last_=update;mask_=0;
        if(!update||done())return 0;
        const auto* world=session.world();std::string error;NativeActorUpdateOrder order;
        if(!world||!world->entry()||world->entry()->filename!="T1L1M001.WAD"||session.scene_activations()!=0||!world->snapshot_actor_update_order(order,error))
            throw std::runtime_error("Post-lesson continuation needs genuine loaded M001: "+error);
        bool lesson=false,next=false;
        if(!world->gameplay_progress()||!hp1_native::gameplay::progress_bit(*world->gameplay_progress(),50,lesson)||!lesson||!hp1_native::gameplay::progress_bit(*world->gameplay_progress(),71,next))
            throw std::runtime_error("Post-lesson original progression unavailable");
        const auto primary=world->actor_pools()->shared_words[9][1];
        const auto member=std::find_if(order.normal.begin(),order.normal.end(),[&](const auto& m){return m.slot==primary;});
        NativeActorVmSnapshot player;
        if(!primary||member==order.normal.end()||!world->snapshot_actor_vm(gam,member->record_index,player,error))throw std::runtime_error("Actual post-lesson player unavailable: "+error);
        const auto* g=world->actor_globals();const auto* text=world->dialogue_window();const auto* pad=world->primary_input();
        const bool locked=g->values[4]||g->values[12]||g->script_frame_counter||player.state.locals[63]||text->active;
        if(update%60==0)std::cout<<"PC_MAIN_POST_LESSON_PROGRESS update="<<update<<" lesson50="<<lesson<<" next71="<<next<<" locked="<<locked<<" text_owner="<<text->owner_ctx<<'\n';
        if(next&&!locked&&!settled_){settled_=update;std::cout<<"PC_MAIN_POST_LESSON_READY update="<<update<<" actual_progress_bit71=1 source_fields_forced=0\n";}
        if(update>1800)throw std::runtime_error("Original post-lesson conversation did not finish within ordinary input budget");
        if(update<120||locked||settled_||!pad||!pad->pad_known)return 0;
        const auto& labels=session.source_view_snapshot()->labels.visible;
        const auto prompt=std::find_if(labels.begin(),labels.end(),[](const auto& x){return (x.runtime==72||x.runtime==73)&&x.string_id==1;});
        if(prompt!=labels.end()&&attempts_<3&&(!pressed_||update>*pressed_+120)){pressed_=update;++attempts_;
            std::cout<<"PC_MAIN_POST_LESSON_TALK update="<<update<<" actual_prompt_actor="<<prompt->runtime<<" ordinary_square=1\n";return mask_=1u<<4;}
        NativeActorVmSnapshot hermione;
        if(world->snapshot_actor_vm(gam,73,hermione,error)&&hermione.entry.script_index==27){
            const auto& p=player.state.position_q12;const auto& target=hermione.state.position_q12;
            if(std::hypot(double(p[0])-target[0],double(p[2])-target[2])>1000)return mask_=navigation_.steer_route_input(p,{target[0],target[2]},pad->pad.camera_yaw,update);
        }
        return 0;
    }
};
}
