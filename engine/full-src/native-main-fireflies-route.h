#pragma once
#include "native-main-library-check.h"
#include <fstream>
namespace hp1native {
// Ordinary input only. M134 script12 owns the vision and request133.
class NativeMainFirefliesRoute {
    NativeMainLibraryCheck navigation_;std::ofstream trace_;
    std::optional<std::uint64_t> last_,press_,arrival_,control_;
    unsigned mask_=0,step_=0;bool requested_=false;
public:
    NativeMainFirefliesRoute(const std::filesystem::path& out,bool enabled){if(enabled){trace_.open(out/"fireflies-route.csv");if(!trace_)throw std::runtime_error("Fireflies route trace unavailable");trace_<<"update,scene,x,y,z,locked,input,step,vision_cursor,g4,g12,script_frames,requested133\n";}}
    bool done()const noexcept{return control_&&last_&&*last_>=*control_+90;}
    unsigned input(const NativePcSession& session,const std::filesystem::path& gam){
        const auto u=session.completed_frames();if(last_==u)return mask_;last_=u;mask_=0;if(!u||done())return 0;
        const auto* w=session.world();if(!w||!w->entry()||!w->actor_pools())throw std::runtime_error("Fireflies source world absent");
        const auto& scene=w->entry()->filename;if(scene!="T1L3M004.WAD"&&scene!="T1L3M003.WAD")throw std::runtime_error("Unexpected Fireflies destination: "+scene);
        if(const auto* r=w->scene_transition_request();scene=="T1L3M004.WAD"&&r&&r->handler_effects_complete&&!requested_){
            // 172 keeps target==0: unlike201 it carries the destination in
            // canonical save keys. Prove the actual returning script12 call,
            // not a door-style target field or a manufactured request.
            NativeActorVmSnapshot origin;std::string why;
            const bool direct=r->source_return_site==0x376acu&&w->snapshot_actor_vm(gam,13,origin,why)&&origin.entry.script_index==12&&origin.state.cursor==490&&origin.state.locals[1]==133*4096&&origin.script_words[489]==0x172u;
            if(r->target==133||direct){requested_=true;std::cout<<"PC_MAIN_FIREFLIES_SOURCE_REQUEST update="<<u<<" target133=1 direct172="<<direct<<" return_site="<<r->source_return_site<<" source_fields_forced=0\n";}
        }
        NativeActorUpdateOrder order;NativeActorVmSnapshot player,vision;std::string error;if(!w->snapshot_actor_update_order(order,error))throw std::runtime_error(error);
        const auto primary=w->actor_pools()->shared_words[9][1];const auto m=std::find_if(order.normal.begin(),order.normal.end(),[&](const auto& a){return a.slot==primary;});
        const bool walking=m!=order.normal.end()&&w->snapshot_actor_vm(gam,m->record_index,player,error)&&player.state.local_count>63;
        const auto* g=w->actor_globals();const auto* text=w->dialogue_window();const auto* pad=w->primary_input();if(!g||!text)throw std::runtime_error("Fireflies current locks absent");
        const bool locked=g->values[4]||g->values[12]||g->script_frame_counter||text->active||(walking&&player.state.locals[63]);const auto& p=player.state.position_q12;
        if(scene=="T1L3M003.WAD"){
            if(!requested_)throw std::runtime_error("Fireflies destination lacks observed original request");
            if(!arrival_){arrival_=u;std::cout<<"PC_MAIN_FIREFLIES_ROOM_ENTERED update="<<u<<" scene="<<scene<<" source_fields_forced=0\n";}
            if(walking&&!locked&&session.scene_completed_frames()>=120&&!control_){control_=u;std::cout<<"PC_MAIN_FIREFLIES_ROOM_CONTROL update="<<u<<" pos="<<p[0]<<','<<p[1]<<','<<p[2]<<" source_fields_forced=0\n";}
        }else{
            if(!w->snapshot_actor_vm(gam,13,vision,error)||vision.entry.script_index!=12||vision.state.locals[1]!=133*4096)throw std::runtime_error("Original VoldemortPotions source absent: "+error);
            if(u>=120&&walking&&!locked&&pad&&pad->pad_known){
                static constexpr std::array<std::int32_t,2> path[]={{32768,79872},{45056,79872},{54477,79872}};
                if(step_<std::size(path)&&std::hypot(double(p[0])-path[step_][0],double(p[2])-path[step_][1])<350){++step_;navigation_.reset_route_steering();}
                const auto goal=step_<std::size(path)?path[step_]:press_&&u>*press_+60?std::array<std::int32_t,2>{56370,74292}:path[2];
                mask_=navigation_.steer_route_input(p,goal,pad->pad.camera_yaw,u);
                if(step_>=std::size(path)&&(!press_||u<*press_+60)&&p[0]>=54068&&p[0]<=56524&&p[2]>=79053&&p[2]<=81100){
                    NativeActorVmSnapshot door;if(!w->snapshot_actor_vm(gam,78,door,error)||door.entry.script_index!=37)throw std::runtime_error("Actual adjoining-room door absent");
                    const auto angle=std::uint32_t(player.state.rotation_words[1]-door.state.rotation_words[1])&0xFFFFFFu;
                    if(std::min(angle,0x1000000u-angle)<=0x400000u){navigation_.reset_route_steering();mask_=navigation_.steer_route_input(p,{door.state.position_q12[0],door.state.position_q12[2]},pad->pad.camera_yaw,u);}
                    else if(!press_){press_=u;mask_=1u<<4;std::cout<<"PC_MAIN_FIREFLIES_DOOR_USE update="<<u<<" actual_door78=1 source_fields_forced=0\n";}else mask_=0;
                }
            }
        }
        trace_<<u<<','<<scene<<','<<p[0]<<','<<p[1]<<','<<p[2]<<','<<locked<<','<<mask_<<','<<step_<<','<<vision.state.cursor<<','<<g->values[4]<<','<<g->values[12]<<','<<g->script_frame_counter<<','<<requested_<<'\n';trace_.flush();
        if(u>6000)throw std::runtime_error("Fireflies ordinary route budget reached; retain original state");
        return mask_;
    }
};
}
