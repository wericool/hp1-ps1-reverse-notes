#pragma once
#include "native-main-library-check.h"
#include <fstream>
namespace hp1native {
// Input-only flight assistant: observe real rings/snitch and original score.
class NativeMainQuidditchCourse {
    std::ofstream trace_;
    std::uint32_t target_=0;
    std::array<double,3> goal_{};
    bool release_=false;
public:
    NativeMainQuidditchCourse(const std::filesystem::path& out,bool enabled){if(enabled){trace_.open(out/"quidditch-course.csv");if(!trace_)throw std::runtime_error("Quidditch course trace open failed");
        trace_<<"update,script,x,y,z,yaw,pitch,yaw_rate,pitch_rate,input,target,tx,ty,tz,distance,hoop_hits,teacher_cursor,round,lesson,timer,mode,catch_window,progress53\n";}}
    unsigned input(const NativePcSession& session,const std::filesystem::path& gam,const NativeActorVmSnapshot& player,const NativeActorUpdateOrder& order){
        const auto* world=session.world();const auto update=session.completed_frames();const auto& p=player.state.position_q12;std::string error;
        NativeActorVmSnapshot snitch,teacher,chosen;bool have_snitch=false,have_teacher=false,have_ring=false;double best=1e100;std::int32_t hits=0;
        for(const auto& member:order.normal){NativeActorVmSnapshot a;if(!world->snapshot_actor_vm(gam,member.record_index,a,error))continue;
            if(a.entry.script_index==3&&a.state.local_count==27&&a.state.locals[1]==495616){teacher=a;have_teacher=true;}
            if(a.entry.script_index==6&&a.state.local_count>=34){snitch=a;have_snitch=true;}
            if(a.entry.script_index!=21||a.state.local_count<28)continue;
            if(a.script_words.size()>7)hits=std::int32_t(a.script_words[7]);
            if(a.state.locals[0]<10*4096||a.state.locals[9]||a.state.locals[10])continue;
            const auto& q=a.state.position_q12;const auto distance=std::sqrt(std::pow(double(q[0])-p[0],2)+std::pow(double(q[1])-p[1],2)+std::pow(double(q[2])-p[2],2));
            if(a.slot==target_){chosen=a;have_ring=true;best=-1;}
            else if(best>=0&&distance<best){best=distance;chosen=a;have_ring=true;}
        }
        const auto* g=world->actor_globals();const auto* text=world->dialogue_window();bool passed=false;
        if(!world->gameplay_progress()||!hp1_native::gameplay::progress_bit(*world->gameplay_progress(),53,passed))throw std::runtime_error("Original Quidditch completion flag unavailable");
        unsigned mask=0;std::int32_t yaw=0,pitch=0;double distance=0;
        if(!hp1_native::gameplay::read_rotation_field(player.state,5,yaw)||!hp1_native::gameplay::read_rotation_field(player.state,4,pitch))throw std::runtime_error("Original Quidditch primary angles unavailable");
        if(player.entry.script_index==6&&player.state.local_count>30&&player.state.locals[23]){
            if(release_)release_=false;
            else if(g->values[92]<=200&&player.state.locals[30]<=0){mask=1u<<5;release_=true;std::cout<<"PC_MAIN_QUIDDITCH_SNITCH_PRESS update="<<update<<" window="<<g->values[92]<<" ordinary_cross=1 source_fields_forced=0\n";}
        }else if(player.entry.script_index==20&&player.state.local_count>66&&!g->values[4]&&!g->values[12]&&!g->script_frame_counter&&!text->active){
            if(have_ring){
                if(target_!=chosen.slot){target_=chosen.slot;const auto& q=chosen.state.position_q12;const auto horizontal=std::max(1.0,std::hypot(double(q[0])-p[0],double(q[2])-p[2]));
                    goal_={{q[0]+600.0*(q[0]-p[0])/horizontal,double(q[1]),q[2]+600.0*(q[2]-p[2])/horizontal}};
                    std::cout<<"PC_MAIN_QUIDDITCH_RING_TARGET update="<<update<<" slot="<<target_<<" hits="<<hits<<" source_fields_forced=0\n";
                }
            }else if(have_snitch){target_=0;const auto& q=snitch.state.position_q12;goal_={{double(q[0]),double(q[1]),double(q[2])}};}
            else{target_=0;return 0;}
            const double dx=goal_[0]-p[0],dy=goal_[1]-p[1],dz=goal_[2]-p[2],horizontal=std::hypot(dx,dz);distance=std::hypot(horizontal,dy);
            const auto angle=[](double radians){return std::int32_t(std::llround(radians*4096.0/6.283185307179586))*4096;};
            const auto ye=hp1_native::gameplay::angle_difference_q12(angle(std::atan2(dx,dz)),yaw);
            const auto pe=hp1_native::gameplay::angle_difference_q12(angle(-std::atan2(dy,horizontal)),pitch);
            const auto yaw_predict=std::int64_t(ye)+3ll*player.state.locals[30];
            const auto pitch_predict=std::int64_t(pe)-2ll*player.state.locals[31];
            if(yaw_predict>0x10000)mask|=1u<<3;else if(yaw_predict<-0x10000)mask|=1u<<1;
            const auto* progress=world->progress();if(!progress||!progress->primary_known[0x570])throw std::runtime_error("Original Quidditch inverted-flight option unknown");
            const bool inverted=progress->primary[0x570]!=0;
            if(pitch_predict>0x20000)mask|=inverted?1u<<2:1u;
            else if(pitch_predict<-0x20000)mask|=inverted?1u:1u<<2;
            if(std::abs(std::int64_t(ye))<0x280000)mask|=1u<<5;
        }
        if(update%60==0)std::cout<<"PC_MAIN_QUIDDITCH_COURSE_PROGRESS update="<<update<<" script="<<player.entry.script_index<<" hits="<<hits<<" round="<<(have_teacher?teacher.state.locals[12]:-1)<<" lesson="<<(have_teacher?teacher.state.locals[13]:-1)<<" timer="<<(have_teacher?teacher.state.locals[15]:-1)<<" source_fields_forced=0\n";
        trace_<<update<<','<<player.entry.script_index<<','<<p[0]<<','<<p[1]<<','<<p[2]<<','<<yaw<<','<<pitch<<','<<(player.state.local_count>30?player.state.locals[30]:0)<<','<<(player.state.local_count>31?player.state.locals[31]:0)<<','<<mask<<','<<target_<<','<<goal_[0]<<','<<goal_[1]<<','<<goal_[2]<<','<<distance<<','<<hits<<','<<(have_teacher?teacher.state.cursor:0)<<','<<(have_teacher?teacher.state.locals[12]:0)<<','<<(have_teacher?teacher.state.locals[13]:0)<<','<<(have_teacher?teacher.state.locals[15]:0)<<','<<(have_teacher?teacher.state.locals[22]:0)<<','<<g->values[92]<<','<<passed<<'\n';trace_.flush();return mask;
    }
};
}
