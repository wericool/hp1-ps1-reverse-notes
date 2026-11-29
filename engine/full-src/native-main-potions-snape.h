#pragma once
#include "native-main-library-check.h"
#include <fstream>
namespace hp1native {
// Keyboard-only route to the actual post-brain Snape74/script26 conversation.
class NativeMainPotionsSnape {
    NativeMainLibraryCheck navigation_;std::ofstream trace_;
    std::optional<std::uint64_t> last_,said_,control_;std::optional<std::array<std::int32_t,3>> previous_;
    std::array<std::int32_t,3> anchor_{};std::uint64_t moved_=0;unsigned mask_=0,step_=0;
public:
    NativeMainPotionsSnape(const std::filesystem::path& out,bool enabled){if(enabled){trace_.open(out/"potions-snape.csv");if(!trace_)throw std::runtime_error("Snape trace unavailable");trace_<<"update,x,y,z,locked,health,step,input,snape_live,cursor,snape13,snape31,progress30,progress210\n";}}
    bool done()const noexcept{return last_&&control_&&*last_>=*control_+90;}
    unsigned input(const NativePcSession& session,const std::filesystem::path& gam){
        const auto u=session.completed_frames();if(last_==u)return mask_;last_=u;mask_=0;if(!u||done())return 0;
        const auto* w=session.world();NativeActorUpdateOrder order;NativeActorVmSnapshot player,snape;std::string error;
        if(!w||!w->entry()||w->entry()->filename!="T1L1M004.WAD"||session.scene_activations()!=0||!w->actor_pools()||!w->snapshot_actor_update_order(order,error))throw std::runtime_error("Potions Snape actual world/order unavailable: "+error);
        const auto primary=w->actor_pools()->shared_words[9][1];const auto m=std::find_if(order.normal.begin(),order.normal.end(),[&](const auto& a){return a.slot==primary;});
        const bool walking=m!=order.normal.end()&&w->snapshot_actor_vm(gam,m->record_index,player,error)&&player.state.local_count>63;
        bool completed=false,p30=false,brain=false;if(!w->gameplay_progress()||!hp1_native::gameplay::progress_bit(*w->gameplay_progress(),210,completed)||!hp1_native::gameplay::progress_bit(*w->gameplay_progress(),30,p30)||!hp1_native::gameplay::progress_bit(*w->gameplay_progress(),35,brain)||!brain)throw std::runtime_error("Snape original progress unknown or no brain found");
        const bool live=w->snapshot_actor_vm(gam,74,snape,error)&&snape.entry.script_index==26&&snape.state.local_count>31;
        if(!live&&!completed)throw std::runtime_error("Original post-brain Snape unavailable: "+error);
        const auto* g=w->actor_globals();const auto* pad=w->primary_input();const auto* text=w->dialogue_window();if(!g||!text)throw std::runtime_error("Snape source locks unavailable");
        const auto& p=player.state.position_q12;const bool locked=g->values[4]||g->values[12]||g->script_frame_counter||text->active||(walking&&player.state.locals[63]);
        const double speed=previous_?std::hypot(double(p[0])-(*previous_)[0],double(p[2])-(*previous_)[2]):0;previous_=p;
        const auto* save=w->progress();if(!save)throw std::runtime_error("Snape actual health unavailable");std::uint32_t health=0;for(unsigned b=0;b<4;++b){if(!save->primary_known[0x560+b])throw std::runtime_error("Snape health unknown");health|=std::uint32_t(save->primary[0x560+b])<<(8*b);}
        if(completed&&!said_){said_=u;std::cout<<"PC_MAIN_SNAPE_CONVERSATION_COMPLETE update="<<u<<" source210=1 source30="<<p30<<" source_fields_forced=0\n";}
        if(locked)control_.reset();else if(said_&&walking&&!control_)control_=u;
        if(u<120||locked||!walking){moved_=u;anchor_=p;}
        else if(!said_&&pad&&pad->pad_known){
            static constexpr std::array<std::int32_t,2> path[]={{9984,119040},{9984,116992},{10496,116992},{10496,116480},{16128,116480},{16128,115968},{39680,115968},{39680,116480},{42752,116480},{42752,116992},{43264,116992},{43264,118528},{43776,118528},{43776,119040},{45312,119040},{45312,120064},{45824,120064},{45824,121088},{46848,121088},{46848,124672},{47360,124672},{47360,125184},{48896,125184},{48896,125696},{49408,125696},{49408,126208},{49920,126208},{49920,126720},{50432,126720}};
            if(step_<std::size(path)&&std::hypot(double(p[0])-path[step_][0],double(p[2])-path[step_][1])<300){++step_;navigation_.reset_route_steering();}
            const auto goal=step_<std::size(path)?path[step_]:std::array<std::int32_t,2>{snape.state.position_q12[0],snape.state.position_q12[2]};const double distance=std::hypot(double(p[0])-goal[0],double(p[2])-goal[1]);
            if(distance<1200)navigation_.reset_route_steering();
            mask_=navigation_.steer_route_input(p,goal,pad->pad.camera_yaw,u);if(distance<900&&speed>50)mask_=0;
            const double talk_distance=std::hypot(double(p[0])-snape.state.position_q12[0],double(p[2])-snape.state.position_q12[2]);
            if(talk_distance<1400&&std::abs(p[1]-snape.state.position_q12[1])<1638)mask_=u%45<2?1u<<4:0;
            if(std::hypot(double(p[0])-anchor_[0],double(p[2])-anchor_[2])>250){moved_=u;anchor_=p;}
            if(u>moved_+180)throw std::runtime_error("Snape ordinary approach stopped at source geometry; retain evidence");
        }
        if(u%60==0)std::cout<<"PC_MAIN_SNAPE_PROGRESS update="<<u<<" pos="<<p[0]<<','<<p[1]<<','<<p[2]<<" step="<<step_<<" health="<<health<<" locked="<<locked<<" snape_cursor="<<snape.state.cursor<<" source210="<<completed<<" source_fields_forced=0\n";
        trace_<<u<<','<<p[0]<<','<<p[1]<<','<<p[2]<<','<<locked<<','<<health<<','<<step_<<','<<mask_<<','<<live<<','<<snape.state.cursor<<','<<snape.state.locals[13]<<','<<snape.state.locals[31]<<','<<p30<<','<<completed<<'\n';trace_.flush();
        if(std::int32_t(health)<=4096)throw std::runtime_error("Snape route reached low source health; retain evidence");
        if(u>8000)throw std::runtime_error("Snape approach input budget reached; retain evidence");
        return mask_;
    }
};
}
