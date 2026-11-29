#pragma once
#include "native-main-library-check.h"
#include <fstream>
namespace hp1native {
// Aircraft input only. Original Malfoy damage, outro, awards and return own the result.
class NativeMainRemembrallRace {
    std::ofstream trace_;
    std::optional<std::uint64_t> last_,control_,flight_,bash_;
    unsigned mask_=0;std::uint64_t report_=0;bool awarded_=false;
public:
    NativeMainRemembrallRace(const std::filesystem::path& out,bool enabled){if(enabled){trace_.open(out/"remembrall-race.csv");if(!trace_)throw std::runtime_error("Remembrall race trace unavailable");trace_<<"update,scene,x,y,z,yaw,pitch,speed,locked,enemy_x,enemy_y,enemy_z,enemy_cursor,enemy28,distance,input,passed10,passed51\n";}}
    bool done()const noexcept{return last_&&control_&&*last_>=*control_+90;}
    unsigned input(const NativePcSession& session,const std::filesystem::path& gam){
        const auto update=session.completed_frames();if(last_==update)return mask_;last_=update;mask_=0;if(!update||done())return 0;
        const auto* world=session.world();NativeActorUpdateOrder order;NativeActorVmSnapshot player,enemy;std::string error;
        if(!world||!world->entry()||!world->actor_pools()||!world->snapshot_actor_update_order(order,error))throw std::runtime_error("Remembrall race world unavailable: "+error);
        const auto primary=world->actor_pools()->shared_words[9][1];const auto member=std::find_if(order.normal.begin(),order.normal.end(),[&](const auto& a){return a.slot==primary;});
        if(member==order.normal.end())return 0;
        if(!world->snapshot_actor_vm(gam,member->record_index,player,error))throw std::runtime_error("Original race primary unavailable: "+error);
        const auto scene=world->entry()->filename;const auto* g=world->actor_globals();const auto* text=world->dialogue_window();const auto& p=player.state.position_q12;
        bool passed10=false,passed51=false;if(!world->gameplay_progress()||!hp1_native::gameplay::progress_bit(*world->gameplay_progress(),10,passed10)||!hp1_native::gameplay::progress_bit(*world->gameplay_progress(),51,passed51))throw std::runtime_error("Original race awards unavailable");
        const bool locked=g->values[4]||g->values[12]||g->script_frame_counter||text->active;
        if(scene=="T1L2M005.WAD"&&passed10&&passed51&&!awarded_){awarded_=true;std::cout<<"PC_MAIN_REMEMBRALL_RACE_AWARDED update="<<update<<" original10=1 original51=1 source_fields_forced=0\n";}
        if(scene=="T1L2M002.WAD"&&(session.scene_activations()==1||session.scene_activations()==2)){
            if(!flight_||!awarded_||!passed51)throw std::runtime_error("Original race return lacks flight and observed source awards");
            bool delivered=false;if(!hp1_native::gameplay::progress_bit(*world->gameplay_progress(),92,delivered))throw std::runtime_error("Original Neville handover progress unavailable");
            if(session.scene_activations()==2&&!locked&&player.state.local_count>63&&!player.state.locals[63]&&session.scene_completed_frames()>=120&&!control_){if(passed10||!delivered)throw std::runtime_error("Original Neville handover remains unfinished");control_=update;std::cout<<"PC_MAIN_REMEMBRALL_RACE_RETURN update="<<update<<" original10=0 original92=1 original51=1 source_fields_forced=0\n";}
            if(update>12000)throw std::runtime_error("Original race return did not settle");
            return 0;
        }
        if(scene!="T1L2M005.WAD"||session.scene_activations()!=0)throw std::runtime_error("Original race requires loaded M125");
        const bool live=world->snapshot_actor_vm(gam,2,enemy,error)&&enemy.entry.script_index==2&&enemy.state.local_count>47;
        const auto& q=enemy.state.position_q12;const auto distance=live?std::hypot(std::hypot(double(q[0])-p[0],double(q[2])-p[2]),double(q[1])-p[1]):0;
        const int yaw=int((player.state.rotation_words[1]>>12)&4095),pitch=((int(player.state.rotation_words[0]>>12)+2048)&4095)-2048;
        if(update>=120&&!locked&&player.entry.script_index==8&&player.state.local_count>75&&live&&!passed51){
            if(!flight_){flight_=update;std::cout<<"PC_MAIN_REMEMBRALL_RACE_FLIGHT update="<<update<<" source_fields_forced=0\n";}
            const int desired=int(std::lround(std::atan2(double(q[0])-p[0],double(q[2])-p[2])*4096/6.283185307179586))&4095;
            const int delta=((desired-yaw+2048)&4095)-2048,predicted=delta+4*player.state.locals[30]/4096;
            if(predicted>24)mask_|=8;else if(predicted<-24)mask_|=2;
            const auto horizontal=std::hypot(double(q[0])-p[0],double(q[2])-p[2]);
            const int desired_pitch=int(std::lround(-std::atan2(double(q[1])-p[1],horizontal)*4096/6.283185307179586));
            if(pitch>desired_pitch+20)mask_|=4;else if(pitch<desired_pitch-20)mask_|=1;
            if(std::abs(delta)<384)mask_|=1u<<5;
            if(distance<12000&&std::abs(delta)<300&&(!bash_||update>*bash_+45)){bash_=update;mask_|=1u<<4;if(!(mask_&5u))mask_|=1u;std::cout<<"PC_MAIN_REMEMBRALL_RACE_BASH update="<<update<<" source_enemy28="<<enemy.state.locals[28]<<" distance="<<distance<<" source_fields_forced=0\n";}
        }
        if(text->active&&text->choice&&text->delay_5c9==0&&text->close_flag==0&&update%45<2)mask_=1u<<4;
        if(update>=report_){report_=update+60;std::cout<<"PC_MAIN_REMEMBRALL_RACE_PROGRESS update="<<update<<" pos="<<p[0]<<','<<p[1]<<','<<p[2]<<" enemy28="<<(live?enemy.state.locals[28]:-1)<<" distance="<<distance<<" locked="<<locked<<" input="<<mask_<<" source_fields_forced=0\n";}
        trace_<<update<<','<<scene<<','<<p[0]<<','<<p[1]<<','<<p[2]<<','<<yaw<<','<<pitch<<','<<(player.state.local_count>21?player.state.locals[21]:-1)<<','<<locked<<','<<q[0]<<','<<q[1]<<','<<q[2]<<','<<enemy.state.cursor<<','<<(live?enemy.state.locals[28]:-1)<<','<<distance<<','<<mask_<<','<<passed10<<','<<passed51<<'\n';trace_.flush();
        if(update>12000)throw std::runtime_error("Original Remembrall chase remains unfinished");
        return mask_;
    }
};
}
