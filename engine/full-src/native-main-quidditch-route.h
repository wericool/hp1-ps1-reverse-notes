#pragma once
#include "native-main-library-check.h"
#include "native-main-quidditch-course.h"
#include <fstream>
namespace hp1native {
// Ordinary walking/Square only. Original doors select121 then135; source
// training owns its introduction, broom creation and the actual player owner.
class NativeMainQuidditchRoute {
    NativeMainLibraryCheck navigation_;
    std::ofstream trace_;
    std::optional<std::uint64_t> last_,control_;
    unsigned mask_=0,step_=0;
    bool saw_training_lock_=false,course_=false;
    NativeMainQuidditchCourse flight_;
    std::optional<std::uint64_t> finish_;
public:
    NativeMainQuidditchRoute(const std::filesystem::path& output,bool enabled,bool course=false):course_(course),flight_(output,enabled&&course){if(enabled){
        trace_.open(output/"quidditch-route.csv");if(!trace_)throw std::runtime_error("Quidditch route trace unavailable");
        trace_<<"update,scene,scene_frames,primary,script,cursor,x,y,z,g4,g12,script_frames,text,input,yaw,held\n";
    }}
    bool done()const noexcept{const auto& end=course_?finish_:control_;return last_&&end&&*last_>=*end+90;}
    unsigned input(const NativePcSession& session,const std::filesystem::path& gam){
        const auto update=session.completed_frames();if(last_==update)return mask_;last_=update;mask_=0;if(!update||done())return 0;
        const auto* world=session.world();std::string error;NativeActorUpdateOrder order;
        if(!world||!world->entry()||!world->actor_pools()||!world->snapshot_actor_update_order(order,error))throw std::runtime_error("Quidditch route actual world/order unavailable: "+error);
        const auto& scene=world->entry()->filename;const unsigned stage=scene=="T1L1M001.WAD"?0:scene=="T1L2M001.WAD"?(session.scene_activations()==3?3u:1u):scene=="T1L3M005.WAD"?2:99;
        if(stage!=session.scene_activations())throw std::runtime_error("Quidditch route unexpected original destination/activation");
        NativeActorVmSnapshot player;bool have_player=false;
        const auto primary=world->actor_pools()->shared_words[9][1];
        const auto member=std::find_if(order.normal.begin(),order.normal.end(),[&](const auto& a){return a.slot==primary;});
        if(primary&&member!=order.normal.end())have_player=world->snapshot_actor_vm(gam,member->record_index,player,error);
        const auto* g=world->actor_globals();const auto* text=world->dialogue_window();const auto* pad=world->primary_input();
        if(!g||!text||!pad)throw std::runtime_error("Quidditch route source controls unavailable");
        const bool locked=g->values[4]||g->values[12]||g->script_frame_counter||text->active;
        const std::array<std::int32_t,3> p=have_player?player.state.position_q12:std::array<std::int32_t,3>{};
        if(stage==3){
            bool passed=false;if(!course_||!hp1_native::gameplay::progress_bit(*world->gameplay_progress(),53,passed)||!passed)throw std::runtime_error("Original Quidditch return lacks completion53");
            if(!locked&&have_player&&session.scene_completed_frames()>=120&&!finish_){finish_=update;std::cout<<"PC_MAIN_QUIDDITCH_COURSE_RETURN update="<<update<<" progress53=1 source_fields_forced=0\n";}
        }else if(stage==2){
            saw_training_lock_=saw_training_lock_||locked;
            if(locked)control_.reset();
            if(saw_training_lock_&&!locked&&have_player&&player.entry.script_index==20&&session.scene_completed_frames()>=240&&!control_){
                control_=update;std::cout<<"PC_MAIN_QUIDDITCH_TRAINING_CONTROL update="<<update<<" primary="<<primary<<" script="<<player.entry.script_index<<" cursor="<<player.state.cursor<<" source_fields_forced=0\n";
            }
            if(course_&&have_player)mask_=flight_.input(session,gam,player,order);
            else if(control_){
                const auto elapsed=update-*control_;
                if(elapsed>=5&&elapsed<25)mask_=1u<<1;
                else if(elapsed>=35&&elapsed<55)mask_=1u<<3;
                if(elapsed==5||elapsed==25||elapsed==35||elapsed==55)
                    std::cout<<"PC_MAIN_QUIDDITCH_FLIGHT_INPUT update="<<update<<" elapsed="<<elapsed<<" ordinary_mask="<<mask_<<" source_fields_forced=0\n";
            }
        }else{
            if(!have_player||player.state.local_count<=63)throw std::runtime_error("Quidditch route walking primary unavailable: "+error);
            if(update>=120&&!locked&&!player.state.locals[63]&&pad->pad_known){
                static constexpr std::array<std::array<std::int32_t,2>,3> courtyard{{{{30720,17000}},{{24576,17000}},{{18432,18782}}}};
                if(stage==1&&step_<courtyard.size()){
                    if(std::hypot(double(p[0])-courtyard[step_][0],double(p[2])-courtyard[step_][1])<300){++step_;navigation_.reset_route_steering();}
                    else mask_=navigation_.steer_route_input(p,courtyard[step_],pad->pad.camera_yaw,update);
                }else{
                    NativeActorVmSnapshot door;bool found=false;
                    const auto target=stage==0?121*4096:135*4096;const auto x=stage==0?100352:18432,z=stage==0?6144:18432;
                    for(const auto& a:order.normal){NativeActorVmSnapshot d;
                        if(!world->snapshot_actor_vm(gam,a.record_index,d,error))continue;
                        if(d.entry.script_index==(stage==0?49u:58u)&&d.state.local_count>20&&d.state.locals[3]==target&&std::hypot(double(d.state.position_q12[0])-x,double(d.state.position_q12[2])-z)<100){
                            if(found){throw std::runtime_error("Quidditch route original entrance ambiguous");}
                            door=std::move(d);found=true;
                        }
                    }
                    if(!found)throw std::runtime_error("Quidditch route original entrance unavailable");
                    const auto& dl=door.state.locals;const bool inside=p[0]>=dl[17]&&p[0]<=dl[19]&&p[2]>=dl[18]&&p[2]<=dl[20];
                    std::int32_t dyaw=0,pyaw=0;if(!hp1_native::gameplay::read_rotation_field(door.state,5,dyaw)||!hp1_native::gameplay::read_rotation_field(player.state,5,pyaw))throw std::runtime_error("Quidditch route door yaw unknown");
                    if(inside&&std::abs(std::int64_t(hp1_native::gameplay::angle_difference_q12(dyaw,pyaw)))>0x400000){
                        if(update%45<2){mask_=1u<<4;std::cout<<"PC_MAIN_QUIDDITCH_ROUTE_DOOR update="<<update<<" stage="<<stage<<" target="<<(target>>12)<<" ordinary_square=1 source_fields_forced=0\n";}
                    }else{navigation_.reset_route_steering();mask_=navigation_.steer_route_input(p,{x,z},pad->pad.camera_yaw,update);}
                }
            }
        }
        if(update%60==0)std::cout<<"PC_MAIN_QUIDDITCH_ROUTE_PROGRESS update="<<update<<" scene="<<scene<<" step="<<step_<<" pos="<<p[0]<<','<<p[1]<<','<<p[2]<<" primary_script="<<(have_player?player.entry.script_index:999)<<" locked="<<locked<<" source_fields_forced=0\n";
        trace_<<update<<','<<scene<<','<<session.scene_completed_frames()<<','<<primary<<','<<(have_player?player.entry.script_index:999)<<','<<(have_player?player.state.cursor:0)<<','<<p[0]<<','<<p[1]<<','<<p[2]<<','<<g->values[4]<<','<<g->values[12]<<','<<g->script_frame_counter<<','<<unsigned(text->active)<<','<<mask_;std::int32_t yaw=0;if(have_player&&!hp1_native::gameplay::read_rotation_field(player.state,5,yaw))throw std::runtime_error("Quidditch primary yaw unavailable");trace_<<','<<yaw<<','<<pad->held<<'\n';trace_.flush();
        if(update>(course_?12000u:4500u))throw std::runtime_error("Original Quidditch training input budget exhausted; source state retained");
        return mask_;
    }
};
}
