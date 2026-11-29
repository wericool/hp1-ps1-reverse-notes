#pragma once
#include "native-main-library-check.h"
#include <fstream>
namespace hp1native {
// Ordinary aircraft controls; original rings, Snitch and QuidditchControl own all results.
class NativeMainFirstMatch {
    std::ofstream trace_;std::optional<std::uint64_t> last_,control_;
    std::uint32_t target_=0;std::array<double,3> goal_{};
    bool release_=false,saw_flight_=false,saw_catch_=false,saw_success_=false;unsigned mask_=0;std::uint64_t report_=0;
public:
    NativeMainFirstMatch(const std::filesystem::path& out,bool enabled){if(enabled){trace_.open(out/"first-match.csv");if(!trace_)throw std::runtime_error("First match trace unavailable");trace_<<"update,scene,script,x,y,z,locked,input,target,distance,progress,required,window,snitch30,snitch32,snitch39,passed55\n";}}
    bool done()const noexcept{return last_&&control_&&*last_>=*control_+90;}
    unsigned input(const NativePcSession& session,const std::filesystem::path& gam){
        const auto update=session.completed_frames();if(last_==update)return mask_;last_=update;mask_=0;if(!update||done())return 0;
        const auto* world=session.world();NativeActorUpdateOrder order;NativeActorVmSnapshot player,snitch,chosen;std::string error;
        if(!world||!world->entry()||!world->actor_pools()||!world->snapshot_actor_update_order(order,error))throw std::runtime_error("First match world unavailable: "+error);
        const auto scene=world->entry()->filename;const auto primary=world->actor_pools()->shared_words[9][1];const auto member=std::find_if(order.normal.begin(),order.normal.end(),[&](const auto& a){return a.slot==primary;});
        if(member==order.normal.end())return 0;
        if(!world->snapshot_actor_vm(gam,member->record_index,player,error))throw std::runtime_error("First match primary unavailable: "+error);
        const auto* g=world->actor_globals();const auto* text=world->dialogue_window();const auto& p=player.state.position_q12;
        const bool locked=g->values[4]||g->values[12]||g->script_frame_counter||text->active;
        bool passed=false;if(!world->gameplay_progress()||!hp1_native::gameplay::progress_bit(*world->gameplay_progress(),55,passed))throw std::runtime_error("First match source55 unavailable");
        if((scene=="T1L2M002.WAD"&&session.scene_activations()>=1)||(scene=="T1L2M003.WAD"&&session.scene_activations()>=2)){
            if(!passed||!saw_flight_||!saw_catch_||!saw_success_)throw std::runtime_error("First match return lacks original flown/caught/success chain");
            if(!locked&&player.state.local_count>63&&!player.state.locals[63]&&session.scene_completed_frames()>=120&&!control_){control_=update;std::cout<<"PC_MAIN_FIRST_MATCH_RETURN update="<<update<<" original55=1 source_fields_forced=0\n";}
            if(update>16000)throw std::runtime_error("First match return did not settle");
            return 0;
        }
        if(scene!="T1L2M007.WAD"||session.scene_activations()!=0)throw std::runtime_error("First match requires loaded M127");
        bool have_snitch=false,have_ring=false;double best=1e100,distance=0;
        for(const auto& a:order.normal){NativeActorVmSnapshot v;if(!world->snapshot_actor_vm(gam,a.record_index,v,error))continue;
            if(v.entry.script_index==10&&v.state.local_count>44){snitch=v;have_snitch=true;}
            if(v.entry.script_index!=23||v.state.local_count<28||v.state.locals[0]<10*4096||v.state.locals[9]||v.state.locals[10])continue;
            const auto& q=v.state.position_q12;const auto d=std::hypot(std::hypot(double(q[0])-p[0],double(q[2])-p[2]),double(q[1])-p[1]);
            if(v.slot==target_){chosen=v;have_ring=true;best=-1;}else if(best>=0&&d<best){chosen=v;have_ring=true;best=d;}
        }
        if(have_snitch&&snitch.state.locals[35]>0&&!saw_success_){saw_success_=true;std::cout<<"PC_MAIN_FIRST_MATCH_CAUGHT update="<<update<<" source_win_countdown="<<snitch.state.locals[35]<<" source_fields_forced=0\n";}
        if(player.entry.script_index==10&&player.state.local_count>39&&player.state.locals[32]){
            saw_catch_=true;
            if(release_)release_=false;
            else if(g->values[92]<=200&&player.state.locals[39]<=0){mask_=1u<<5;release_=true;std::cout<<"PC_MAIN_FIRST_MATCH_SNITCH_PRESS update="<<update<<" window="<<g->values[92]<<" source_fields_forced=0\n";}
        }else if(player.entry.script_index==19&&player.state.local_count>66&&!locked){
            if(!saw_flight_){saw_flight_=true;std::cout<<"PC_MAIN_FIRST_MATCH_FLIGHT update="<<update<<" source_fields_forced=0\n";}
            if(have_ring){if(target_!=chosen.slot){target_=chosen.slot;const auto& q=chosen.state.position_q12;const auto h=std::max(1.0,std::hypot(double(q[0])-p[0],double(q[2])-p[2]));goal_={{q[0]+600*(q[0]-p[0])/h,double(q[1]),q[2]+600*(q[2]-p[2])/h}};}}
            else if(have_snitch){target_=0;const auto& q=snitch.state.position_q12;goal_={{double(q[0]),double(q[1]),double(q[2])}};}
            if(have_ring||have_snitch){
                const double dx=goal_[0]-p[0],dy=goal_[1]-p[1],dz=goal_[2]-p[2],horizontal=std::hypot(dx,dz);distance=std::hypot(horizontal,dy);
                const auto angle=[](double r){return std::int32_t(std::llround(r*4096/6.283185307179586))*4096;};std::int32_t yaw=0,pitch=0;
                if(!hp1_native::gameplay::read_rotation_field(player.state,5,yaw)||!hp1_native::gameplay::read_rotation_field(player.state,4,pitch))throw std::runtime_error("First match flight angles unavailable");
                const auto ye=hp1_native::gameplay::angle_difference_q12(angle(std::atan2(dx,dz)),yaw),pe=hp1_native::gameplay::angle_difference_q12(angle(-std::atan2(dy,horizontal)),pitch);
                const auto yp=std::int64_t(ye)+3ll*player.state.locals[30],pp=std::int64_t(pe)-2ll*player.state.locals[31];
                if(yp>0x10000)mask_|=8;else if(yp<-0x10000)mask_|=2;
                const auto* save=world->progress();if(!save||!save->primary_known[0x570])throw std::runtime_error("First match inverted control option unknown");const bool inverted=save->primary[0x570]!=0;
                if(pp>0x20000)mask_|=inverted?4:1;else if(pp<-0x20000)mask_|=inverted?1:4;
                if(std::abs(std::int64_t(ye))<0x280000)mask_|=1u<<5;
            }
        }
        if(text->active&&text->choice&&!text->delay_5c9&&!text->close_flag&&update%45<2)mask_=1u<<4;
        if(update>=report_){report_=update+60;std::cout<<"PC_MAIN_FIRST_MATCH_PROGRESS update="<<update<<" script="<<player.entry.script_index<<" progress="<<g->values[90]<<" required="<<g->values[91]<<" window="<<g->values[92]<<" locked="<<locked<<" source_fields_forced=0\n";}
        trace_<<update<<','<<scene<<','<<player.entry.script_index<<','<<p[0]<<','<<p[1]<<','<<p[2]<<','<<locked<<','<<mask_<<','<<target_<<','<<distance<<','<<g->values[90]<<','<<g->values[91]<<','<<g->values[92]<<','<<(have_snitch?snitch.state.locals[30]:-1)<<','<<(have_snitch?snitch.state.locals[32]:-1)<<','<<(have_snitch?snitch.state.locals[39]:-1)<<','<<passed<<'\n';trace_.flush();
        if(update>16000)throw std::runtime_error("Original first match remains unfinished");
        return mask_;
    }
};
}
