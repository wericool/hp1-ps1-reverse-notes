#pragma once
#include "native-main-library-check.h"
#include <fstream>
namespace hp1native {
// Input-only continuation through actual DungeonDoor38 to Fred's portrait room.
class NativeMainPotionsPortrait {
    NativeMainLibraryCheck navigation_;std::ofstream trace_;
    std::optional<std::uint64_t> last_,warp_,arrival_,moved_;std::array<std::int32_t,3> anchor_{};
    std::optional<std::array<std::int32_t,3>> previous_;unsigned mask_=0,step_=0,class_step_=0;bool classroom_=false,requested_=false;std::optional<std::uint64_t> class_seen_,door_attempt_;
public:
    NativeMainPotionsPortrait(const std::filesystem::path& out,bool enabled,bool classroom=false):classroom_(classroom){if(enabled){trace_.open(out/"potions-portrait.csv");if(!trace_)throw std::runtime_error("Portrait trace unavailable");trace_<<"update,x,y,z,locked,input,warp,step,dialogue,choice\n";}}
    bool done()const noexcept{return classroom_?last_&&class_seen_&&*last_>=*class_seen_+90:last_&&arrival_&&*last_>=*arrival_+90;}
    unsigned input(const NativePcSession& session,const std::filesystem::path& gam){
        const auto u=session.completed_frames();const auto* world=session.world();if(classroom_&&world&&world->entry()&&world->entry()->filename=="T1L3M001.WAD"){const auto* r=world->scene_transition_request();if(r&&r->handler_effects_complete&&r->target==134&&!requested_){requested_=true;std::cout<<"PC_MAIN_POTIONS_CLASS_SOURCE_REQUEST update="<<u<<" target134=1 source_fields_forced=0\n";}}
        if(last_==u)return mask_;
        last_=u;mask_=0;if(!u||done())return 0;
        const auto* w=session.world();NativeActorUpdateOrder order;NativeActorVmSnapshot player;std::string error;
        if(!w||!w->entry()||!((w->entry()->filename=="T1L3M001.WAD"&&session.scene_activations()==0)||(classroom_&&w->entry()->filename=="T1L3M004.WAD"&&session.scene_activations()==1))||!w->actor_pools()||!w->snapshot_actor_update_order(order,error))throw std::runtime_error("Portrait actual M131 unavailable: "+error);
        const auto primary=w->actor_pools()->shared_words[9][1];const auto m=std::find_if(order.normal.begin(),order.normal.end(),[&](const auto& a){return a.slot==primary;});
        const bool walking=m!=order.normal.end()&&w->snapshot_actor_vm(gam,m->record_index,player,error)&&player.state.local_count>63;
        const auto* g=w->actor_globals();const auto* text=w->dialogue_window();const auto* pad=w->primary_input();if(!g||!text)throw std::runtime_error("Portrait source locks unavailable");
        const auto& p=player.state.position_q12;const bool locked=g->values[4]||g->values[12]||g->script_frame_counter||text->active||(walking&&player.state.locals[63]);
        const double speed=previous_?std::hypot(double(p[0])-(*previous_)[0],double(p[2])-(*previous_)[2]):0;previous_=p;
        const bool target=w->entry()->filename=="T1L3M004.WAD";
        if(target){if(!requested_)throw std::runtime_error("Potions class activation lacks observed source request");if(session.scene_completed_frames()>=120&&!class_seen_){class_seen_=u;std::cout<<"PC_MAIN_POTIONS_CLASS_ENTRY update="<<u<<" locked="<<locked<<" checkpoint="<<unsigned(w->gameplay_progress()->scalars[0])<<" source_fields_forced=0\n";}return 0;}
        if(u>=120&&walking&&!warp_&&p[0]>70000&&p[2]<20000){warp_=u;navigation_.reset_route_steering();std::cout<<"PC_MAIN_POTIONS_PORTRAIT_WARP update="<<u<<" source_door38=1 source_fields_forced=0\n";}
        if(warp_&&walking&&!locked&&p[0]<50000&&p[2]<40000&&!arrival_){arrival_=u;std::cout<<"PC_MAIN_POTIONS_FOUR_STAIRS update="<<u<<" pos="<<p[0]<<','<<p[1]<<','<<p[2]<<" source_fields_forced=0\n";}
        if(classroom_&&arrival_&&!locked&&walking&&pad&&pad->pad_known){
            static constexpr std::array<std::int32_t,2> stairs[]={{26624,25344},{31488,25344},{31488,27392},{40192,27392},{45056,27443},{47104,27443}};
            if(p[0]>44000&&p[2]>25000&&p[2]<28500&&class_step_<5){class_step_=5;navigation_.reset_route_steering();}
            if(class_step_<std::size(stairs)&&std::hypot(double(p[0])-stairs[class_step_][0],double(p[2])-stairs[class_step_][1])<300){++class_step_;navigation_.reset_route_steering();}
            const auto goal=class_step_<std::size(stairs)?stairs[class_step_]:stairs[std::size(stairs)-1];const auto distance=std::hypot(double(p[0])-goal[0],double(p[2])-goal[1]);if(distance<1200)navigation_.reset_route_steering();
            mask_=navigation_.steer_route_input(p,goal,pad->pad.camera_yaw,u);if(distance<900&&speed>50)mask_=0;
            if(class_step_>=std::size(stairs)&&p[0]>=46285&&p[0]<=48332&&p[2]>=25396&&p[2]<=27852){
                NativeActorVmSnapshot door;if(!w->snapshot_actor_vm(gam,173,door,error)||door.entry.script_index!=55||door.state.local_count<25||door.state.locals[3]!=134*4096)throw std::runtime_error("Actual Potions class door unavailable");
                const auto& pool=w->actor_pools()->normal;const auto at=std::size_t(door.slot-pool.base)+0x160;if(!callback_bytes_known(pool.bytes,pool.byte_known,at,4))throw std::runtime_error("Potions class lock unknown");
                if(callback_read(pool.bytes,at,4)&0x1000u)throw std::runtime_error("Actual Potions class door source-locked; retain original state");
                if(!door_attempt_)door_attempt_=u;
                // Original ActualDoor55 words1222..1229 require opposite
                // facing (abs wrapped door/root angle > quarter-turn). A
                // waypoint at the frontpoint alone can leave Harry side-on.
                const auto heroYaw=player.state.rotation_words[1]&0xFFFFFFu;
                const auto doorYaw=door.state.rotation_words[1]&0xFFFFFFu;
                const auto angle=std::uint32_t(heroYaw-doorYaw)&0xFFFFFFu;
                const auto difference=std::min(angle,0x1000000u-angle);
                if(difference<=0x400000u){
                    navigation_.reset_route_steering();
                    mask_=navigation_.steer_route_input(p,{door.state.position_q12[0],door.state.position_q12[2]},pad->pad.camera_yaw,u);
                }else mask_=u%45<2?1u<<4:0;
                if(u%30==0)std::cout<<"PC_MAIN_POTIONS_DOOR_FACING update="<<u<<" hero_yaw="<<(heroYaw>>12)<<" door_yaw="<<(doorYaw>>12)<<" angle_difference="<<(difference>>12)<<" facing_admitted="<<(difference>0x400000u)<<" source_fields_forced=0\n";
                if(u>*door_attempt_+360)throw std::runtime_error("Ordinary Potions door interaction did not enter class; retain source state");
            }
        }
        if(u<120||locked||!walking){moved_=u;anchor_=p;}
        else if(!arrival_&&pad&&pad->pad_known){
            static constexpr std::array<std::int32_t,2> path[]={{76000,11000},{68000,11000},{60000,11000},{58000,15000},{58000,20000}};
            if(warp_&&step_<std::size(path)&&std::hypot(double(p[0])-path[step_][0],double(p[2])-path[step_][1])<350){++step_;navigation_.reset_route_steering();}
            const auto goal=!warp_?std::array<std::int32_t,2>{6144,67584}:step_<std::size(path)?path[step_]:path[std::size(path)-1];
            const double distance=std::hypot(double(p[0])-goal[0],double(p[2])-goal[1]);if(distance<1200)navigation_.reset_route_steering();
            mask_=navigation_.steer_route_input(p,goal,pad->pad.camera_yaw,u);if(distance<900&&speed>50)mask_=0;
            if(!warp_&&p[0]>=4916&&p[0]<=6963&&p[2]>=66356&&p[2]<=68812)mask_=u%45<2?1u<<4:0;
            if(std::hypot(double(p[0])-anchor_[0],double(p[2])-anchor_[2])>250){moved_=u;anchor_=p;}
            if(moved_&&u>*moved_+180)throw std::runtime_error("Portrait ordinary approach stopped at source geometry; retain evidence");
        }
        if(u%60==0)std::cout<<"PC_MAIN_POTIONS_PORTRAIT_PROGRESS update="<<u<<" pos="<<p[0]<<','<<p[1]<<','<<p[2]<<" locked="<<locked<<" step="<<step_<<" source_fields_forced=0\n";
        trace_<<u<<','<<p[0]<<','<<p[1]<<','<<p[2]<<','<<locked<<','<<mask_<<','<<bool(warp_)<<','<<step_<<','<<unsigned(text->active)<<','<<unsigned(text->choice)<<'\n';trace_.flush();
        if(u>8000)throw std::runtime_error("Portrait source input budget reached; retain evidence");
        return mask_;
    }
};
}
