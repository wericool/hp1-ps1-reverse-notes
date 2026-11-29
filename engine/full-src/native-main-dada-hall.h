#pragma once
#include "native-main-library-check.h"
#include "native-actor-contact-halves.h"
#include "native-main-dada-hall-platforms.h"
#include <fstream>
namespace hp1native {
// Ordinary movement through original same-map Door96/WP192, after Hermione.
class NativeMainDadaHall {
    NativeMainLibraryCheck navigation_;std::ofstream trace_;NativeMainDadaHallPlatforms platforms_;
    std::optional<std::uint64_t> last_,used_,arrival_,control_;unsigned step_=0,mask_=0;bool enabled_=false;
public:
    NativeMainDadaHall(const std::filesystem::path& out,bool enabled):platforms_(out,enabled&&std::getenv("HP1_DADA_HALL_PLATFORM_CHECK")),enabled_(enabled){if(enabled_){trace_.open(out/"dada-hall.csv");if(!trace_)throw std::runtime_error("DADA hall trace unavailable");trace_<<"update,x,y,z,locked,input,step,door_cursor,door_lock,used,arrival\n";}}
    bool enabled()const noexcept{return enabled_;}
    bool done()const noexcept{return platforms_.enabled()?platforms_.done():last_&&control_&&*last_>=*control_+90;}
    bool destination_matches(const NativePcSession& session)const noexcept{return platforms_.enabled()?platforms_.destination_matches(session):session.world()&&session.world()->entry()&&session.world()->entry()->filename=="T1L3M001.WAD"&&session.scene_activations()==0&&session.scene_completed_frames()>=120;}
    unsigned input(const NativePcSession& session,const std::filesystem::path& gam){
        if(platforms_.enabled()&&platforms_.active())return platforms_.input(session,gam);
        const auto u=session.completed_frames();if(last_==u)return mask_;last_=u;mask_=0;if(!u||done())return 0;
        const auto* w=session.world();NativeActorUpdateOrder order;std::string error;bool learned=false,talked=false;
        if(!w||!w->entry()||w->entry()->filename!="T1L3M001.WAD"||session.scene_activations()||!w->gameplay_progress()||!hp1_native::gameplay::progress_bit(*w->gameplay_progress(),102,learned)||!learned||!hp1_native::gameplay::progress_bit(*w->gameplay_progress(),1313,talked)||!talked||!w->snapshot_actor_update_order(order,error))throw std::runtime_error("DADA hall requires actual M131 and completed Hermione: "+error);
        NativeActorVmSnapshot player,door;const auto slot=w->actor_pools()->shared_words[9][1];const auto m=std::find_if(order.normal.begin(),order.normal.end(),[&](const auto& a){return a.slot==slot;});
        if(m==order.normal.end()||!w->snapshot_actor_vm(gam,m->record_index,player,error)||player.state.local_count<=63||!w->snapshot_actor_vm(gam,96,door,error)||door.entry.script_index!=36||door.state.local_count<24||door.state.locals[1]!=29*4096)throw std::runtime_error("DADA hall original player/Door96 unavailable: "+error);
        const auto* g=w->actor_globals();const auto* text=w->dialogue_window();const auto* pad=w->primary_input();if(!g||!text||!pad||!pad->pad_known)throw std::runtime_error("DADA hall source controls unavailable");
        const auto& p=player.state.position_q12;const bool locked=g->values[4]||g->values[12]||g->script_frame_counter||text->active||player.state.locals[63];
        std::int32_t signal=0;if(!read_native_actor_signal_word(*w->actor_pools(),door.slot,signal,0x160))throw std::runtime_error("Door96 current lock unavailable");
        if(used_&&!arrival_&&p[0]>40000&&p[0]<46000&&p[2]>55000&&p[2]<60000){arrival_=u;std::cout<<"PC_MAIN_DADA_HALL_ORIGINAL_WARP update="<<u<<" source_door96=1 waypoint192=1 pos="<<p[0]<<','<<p[1]<<','<<p[2]<<" source_fields_forced=0\n";}
        if(arrival_){if(locked)control_.reset();else if(!control_){control_=u;std::cout<<"PC_MAIN_DADA_HALL_CONTROL update="<<u<<" source_fields_forced=0\n";}}
        else if(u>=120&&!locked){
            static constexpr std::array<std::int32_t,2> path[]={{{45056,27443}},{{40192,27392}},{{31488,27392}},{{31488,25344}},{{26624,25344}}};
            if(step_<std::size(path)&&std::hypot(double(p[0])-path[step_][0],double(p[2])-path[step_][1])<300){++step_;navigation_.reset_route_steering();}
            auto goal=step_<std::size(path)?path[step_]:std::array<std::int32_t,2>{{door.state.locals[12],door.state.locals[13]}};
            // The source automatic door can start between the two rendered
            // observations. Record approach intent before entering its trigger;
            // arrival is accepted only from the actual source destination.
            if(step_>=std::size(path)&&!used_&&std::hypot(double(p[0])-goal[0],double(p[2])-goal[1])<3500){used_=u;std::cout<<"PC_MAIN_DADA_HALL_DOOR_APPROACH update="<<u<<" original_automatic_door96=1 source_fields_forced=0\n";}
            if(step_>=std::size(path)&&p[0]>=door.state.locals[14]&&p[0]<=door.state.locals[16]&&p[2]>=door.state.locals[15]&&p[2]<=door.state.locals[17]){
                if(signal&0x1000)throw std::runtime_error("Original Door96 is source locked");
                const auto delta=std::uint32_t(player.state.rotation_words[1]-door.state.rotation_words[1])&0xffffffu;
                if(std::min(delta,0x1000000u-delta)>0x400000u){goal={door.state.position_q12[0],door.state.position_q12[2]};if(!used_){used_=u;std::cout<<"PC_MAIN_DADA_HALL_DOOR_APPROACH update="<<u<<" original_automatic_door96=1 source_fields_forced=0\n";}}
            }
            navigation_.reset_route_steering();mask_=navigation_.steer_route_input(p,goal,pad->pad.camera_yaw,u);
        }
        if(platforms_.enabled()&&control_&&u>=*control_+90)return platforms_.input(session,gam);
        trace_<<u<<','<<p[0]<<','<<p[1]<<','<<p[2]<<','<<locked<<','<<mask_<<','<<step_<<','<<door.state.cursor<<','<<signal<<','<<bool(used_)<<','<<bool(arrival_)<<'\n';trace_.flush();
        if(u>1800){throw std::runtime_error("Original Door96 input budget reached; retain evidence");}return mask_;
    }
};
}
