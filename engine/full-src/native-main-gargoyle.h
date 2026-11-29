#pragma once
#include "native-main-library-check.h"
#include <fstream>
namespace hp1native {
// Input observer only. Original script1 owns damage/death/levitation/gate48.
class NativeMainGargoyle {
    NativeMainLibraryCheck navigation_;
    std::ofstream trace_;
    std::optional<std::uint64_t> last_,cast_,defeated_,control_,gate_seen_,entry_control_,lift_,drop_;
    bool gate_=false;
    unsigned mask_=0,casts_=0,hold_=18;
    std::optional<std::array<int,2>> dodge_goal_;
    std::int32_t health_=-1;
public:
    NativeMainGargoyle(const std::filesystem::path& output,bool enabled,bool gate=false):gate_(gate){if(enabled){trace_.open(output/"gargoyle.csv");if(!trace_)throw std::runtime_error("Gargoyle trace unavailable");trace_<<"update,x,y,z,locked,enemy_x,enemy_y,enemy_z,cursor,health,levitating,target,player_health,charge,spell,raw_held,input\n";}}
    bool done()const noexcept{const auto& end=gate_?entry_control_:control_;return last_&&end&&*last_>=*end+90;}
    unsigned input(const NativePcSession& session,const std::filesystem::path& gam){
        const auto update=session.completed_frames();if(last_==update)return mask_;last_=update;mask_=0;if(!update||done())return 0;
        const auto* world=session.world();
        if(gate_&&world&&world->entry()&&world->entry()->filename=="T1L2M006.WAD"&&session.scene_activations()==1){
            NativeActorUpdateOrder target_order;NativeActorVmSnapshot target_player;std::string why;
            if(!world->actor_pools()||!world->snapshot_actor_update_order(target_order,why))throw std::runtime_error("Fire Seeds actual target order unavailable: "+why);
            const auto slot=world->actor_pools()->shared_words[9][1];const auto a=std::find_if(target_order.normal.begin(),target_order.normal.end(),[&](const auto& v){return v.slot==slot;});
            if(a!=target_order.normal.end()&&world->snapshot_actor_vm(gam,a->record_index,target_player,why)&&target_player.state.local_count>63){const auto* g=world->actor_globals();
                if(!g->values[4]&&!g->values[12]&&!g->script_frame_counter&&!target_player.state.locals[63]&&!world->dialogue_window()->active&&session.scene_completed_frames()>=120&&!entry_control_){entry_control_=update;std::cout<<"PC_MAIN_FIRESEEDS_CONTROL update="<<update<<" record="<<a->record_index<<" pos="<<target_player.state.position_q12[0]<<','<<target_player.state.position_q12[1]<<','<<target_player.state.position_q12[2]<<" original_target=126 source_fields_forced=0\n";}}
            if(update>5000)throw std::runtime_error("Original Fire Seeds entry budget exhausted");
            return 0;
        }
        NativeActorUpdateOrder order;NativeActorVmSnapshot player,enemy;std::string error;
        if(!world||!world->entry()||world->entry()->filename!="T1L2M003.WAD"||session.scene_activations()!=0||!world->actor_pools()||!world->snapshot_actor_update_order(order,error))throw std::runtime_error("Gargoyle actual M123 world/order unavailable: "+error);
        const auto primary=world->actor_pools()->shared_words[9][1];const auto member=std::find_if(order.normal.begin(),order.normal.end(),[&](const auto& a){return a.slot==primary;});
        if(member==order.normal.end()||!world->snapshot_actor_vm(gam,member->record_index,player,error)||player.state.local_count<=63)throw std::runtime_error("Gargoyle actual primary unavailable: "+error);
        if(!world->snapshot_actor_vm(gam,1,enemy,error)||enemy.entry.script_index!=1||enemy.state.local_count<=66)throw std::runtime_error("Original live Gargoyle binding unavailable: "+error);
        const auto* g=world->actor_globals();const auto* pad=world->primary_input();const auto& p=player.state.position_q12;const auto& e=enemy.state.position_q12;
        const bool locked=g->values[4]||g->values[12]||g->script_frame_counter||player.state.locals[63]||world->dialogue_window()->active;
        const auto* save=world->progress();std::uint32_t player_health=0;
        if(!save)throw std::runtime_error("Gargoyle canonical health unavailable");
        for(unsigned b=0;b<4;++b){if(!save->primary_known[0x560+b])throw std::runtime_error("Gargoyle canonical health unknown");player_health|=std::uint32_t(save->primary[0x560+b])<<(8*b);}
        if(!defeated_&&enemy.state.locals[13]!=health_){health_=enemy.state.locals[13];std::cout<<"PC_MAIN_GARGOYLE_HEALTH update="<<update<<" remaining="<<health_<<" cursor="<<enemy.state.cursor<<" player_health="<<std::int32_t(player_health)<<" source_fields_forced=0\n";}
        if(!defeated_&&(health_<=0||(enemy.state.cursor>=1647&&enemy.state.cursor<2000))&&update>=120){defeated_=update;cast_.reset();std::cout<<"PC_MAIN_GARGOYLE_DEFEATED update="<<update<<" cursor="<<enemy.state.cursor<<" health="<<health_<<" source_fields_forced=0\n";}
        if(defeated_&&!locked&&enemy.state.cursor>=1781&&enemy.state.cursor<1953&&!control_){control_=update;std::cout<<"PC_MAIN_GARGOYLE_POST_FIGHT_CONTROL update="<<update<<" pos="<<p[0]<<','<<p[1]<<','<<p[2]<<" source_fields_forced=0\n";}
        std::uint32_t target=0;
        if(g->value_kind[59]==hp1_native::gameplay::ValueKind::ActorReference&&!world->snapshot_actor_reference(g->values[59],g->value_origin[59],target,error))throw std::runtime_error("Gargoyle actual spell target unavailable: "+error);
        if(update>=120&&!locked&&!defeated_&&pad&&pad->pad_known){
            const auto desired=int(std::lround(std::atan2(double(e[0])-p[0],double(e[2])-p[2])*4096/6.283185307179586))&4095;
            const auto yaw=int((player.state.rotation_words[1]>>12)&4095);const auto difference=std::abs(((desired-yaw+2048)&4095)-2048);
            if(cast_&&update<*cast_+hold_){mask_=1u<<5;if(difference>96){navigation_.reset_route_steering();mask_|=navigation_.steer_route_input(p,{e[0],e[2]},pad->pad.camera_yaw,update);}}
            else if(cast_&&update<*cast_+hold_+16){
                if(!dodge_goal_){const double dx=double(e[0])-p[0],dz=double(e[2])-p[2],length=std::max(1.0,std::hypot(dx,dz));
                    const auto option=[&](int side){return std::array<int,2>{{int(std::lround(p[0]+side*4000*dz/length)),int(std::lround(p[2]-side*4000*dx/length))}};};
                    auto a=option(1),b=option(-1);const auto score=[](const auto& q){return std::hypot(double(q[0])-26000,double(q[1])-20600);};dodge_goal_=score(a)<score(b)?a:b;
                    (*dodge_goal_)[0]=std::clamp((*dodge_goal_)[0],19500,32500);(*dodge_goal_)[1]=std::clamp((*dodge_goal_)[1],16500,24800);navigation_.reset_route_steering();}
                mask_=navigation_.steer_route_input(p,*dodge_goal_,pad->pad.camera_yaw,update);
            }
            else if(cast_&&update<*cast_+hold_+24)mask_=0;
            else if(difference>128||target!=enemy.slot){navigation_.reset_route_steering();mask_=navigation_.steer_route_input(p,{e[0],e[2]},pad->pad.camera_yaw,update);}
            else{cast_=update;hold_=casts_?18:8;dodge_goal_.reset();++casts_;mask_=1u<<5;std::cout<<"PC_MAIN_GARGOYLE_CAST update="<<update<<" target="<<target<<" attempt="<<casts_<<" source_fields_forced=0\n";}
        }
        if(gate_&&defeated_&&control_&&pad&&pad->pad_known){
            bool open=false;if(!world->gameplay_progress()||!hp1_native::gameplay::progress_bit(*world->gameplay_progress(),48,open))throw std::runtime_error("Original Gargoyle gate48 unknown");
            if(open&&!gate_seen_){gate_seen_=update;std::cout<<"PC_MAIN_GARGOYLE_GATE_OPEN update="<<update<<" source48=1 source_fields_forced=0\n";navigation_.reset_route_steering();}
            if(!open){
                NativeActorVmSnapshot home;bool found=false;
                for(const auto& a:order.normal){NativeActorVmSnapshot v;if(world->snapshot_actor_vm(gam,a.record_index,v,error)&&v.entry.script_index==1&&v.state.local_count==3&&v.state.cursor>=2182&&v.state.cursor<=2253){if(found)throw std::runtime_error("Original Gargoyle home ambiguous");found=true;home=std::move(v);}}
                if(!found)throw std::runtime_error("Original Gargoyle home unavailable after fight");
                const auto& goal=home.state.position_q12;const double distance=std::hypot(double(e[0])-goal[0],double(e[2])-goal[2]);
                if(enemy.state.locals[27]>0){
                    if(!lift_){lift_=update;std::cout<<"PC_MAIN_GARGOYLE_LIFT update="<<update<<" home="<<home.slot<<" pos="<<e[0]<<','<<e[1]<<','<<e[2]<<" source_fields_forced=0\n";}
                    if(!drop_){
                        if(distance<180&&e[1]>goal[1]+250&&enemy.state.locals[41]==4096){drop_=update;mask_=1u<<7;std::cout<<"PC_MAIN_GARGOYLE_DROP update="<<update<<" home_pos="<<goal[0]<<','<<goal[1]<<','<<goal[2]<<" pos="<<e[0]<<','<<e[1]<<','<<e[2]<<" ordinary_triangle=1\n";}
                        else{if(distance>120){constexpr std::array<unsigned,8> directions{{1,3,2,6,4,12,8,9}};const auto angle=std::atan2(double(goal[0])-e[0],double(goal[2])-e[2])*4096/6.283185307179586;mask_=directions[unsigned(std::int32_t(std::lround((angle-pad->pad.camera_yaw)/512.0)))&7u];}if(e[1]<goal[1]+900)mask_|=1u<<5;}
                    }else if(update>*drop_+30&&(update-*drop_)%32<2)mask_=1u<<7;
                }else if(!locked){
                    if(drop_){drop_.reset();lift_.reset();}
                    if(target==enemy.slot)mask_=1u<<5;
                    else{navigation_.reset_route_steering();mask_=navigation_.steer_route_input(p,{e[0],e[2]},pad->pad.camera_yaw,update);}
                }
            }else if(!locked){
                NativeActorVmSnapshot door;bool found=false;
                for(const auto& a:order.normal){NativeActorVmSnapshot v;if(world->snapshot_actor_vm(gam,a.record_index,v,error)&&v.entry.script_index==36&&v.state.local_count>24&&v.state.locals[3]==126*4096){if(found)throw std::runtime_error("Fire Seeds door ambiguous");found=true;door=std::move(v);}}
                if(!found)throw std::runtime_error("Original Fire Seeds door unavailable");
                const auto& d=door.state.position_q12;
                if(std::hypot(double(p[0])-d[0],double(p[2])-d[2])>1500){navigation_.reset_route_steering();mask_=navigation_.steer_route_input(p,{d[0]+700,d[2]},pad->pad.camera_yaw,update);}
                else if(update%45<2)mask_=1u<<4;
            }
        }
        if(update%60==0)std::cout<<"PC_MAIN_GARGOYLE_PROGRESS update="<<update<<" player="<<p[0]<<','<<p[1]<<','<<p[2]<<" enemy="<<e[0]<<','<<e[1]<<','<<e[2]<<" cursor="<<enemy.state.cursor<<" health="<<enemy.state.locals[13]<<" levitating="<<enemy.state.locals[27]<<" target="<<target<<" locked="<<locked<<" casts="<<casts_<<'\n';
        trace_<<update<<','<<p[0]<<','<<p[1]<<','<<p[2]<<','<<locked<<','<<e[0]<<','<<e[1]<<','<<e[2]<<','<<enemy.state.cursor<<','<<enemy.state.locals[13]<<','<<enemy.state.locals[27]<<','<<target<<','<<std::int32_t(player_health)<<','<<player.state.locals[39]<<','<<player.state.locals[27]<<','<<(pad&&pad->pad_known?pad->pad.held:0)<<','<<mask_<<'\n';trace_.flush();
        if(update>650&&health_==40960)throw std::runtime_error("Gargoyle charged casts produced no source damage; preserve live projectile/actor evidence");
        if(std::int32_t(player_health)<=4096)throw std::runtime_error("Gargoyle input trial reached low source health; preserve current actor evidence");
        if(update>(gate_?5000u:2200u))throw std::runtime_error("Original Gargoyle fight input budget exhausted; source state retained");
        return mask_;
    }
};
}
