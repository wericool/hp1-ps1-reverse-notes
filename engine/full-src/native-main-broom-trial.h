#pragma once
#include "native-main-library-check.h"
#include <fstream>
namespace hp1native {
// Ordinary aircraft controls for Hooch's post-bit50 Moth trial. Source owns
// spawning, movement, collection, timer, result52 and return transition.
class NativeMainBroomTrialCheck {
    std::optional<std::uint64_t> last_,arrival_,choice_;
    unsigned mask_=0;std::uint64_t next_report_=0;
    std::optional<std::uint32_t> target_;
    bool saw_flight_=false,saw_required_=false,reported_missing_=false;
    std::ofstream trace_;
public:
    explicit NativeMainBroomTrialCheck(const std::filesystem::path& output,bool enabled){
        if(enabled){trace_.open(output/"broom-trial.csv");if(!trace_)throw std::runtime_error("Broom trial trace open failed");
            trace_<<"update,scene,player,script,x,y,z,locked,teacher_cursor,count,required,timer,passed,moth,moth_x,moth_y,moth_z,input,yaw,pitch,speed,l31,l39,min_y,max_y\n";}
    }
    bool done()const noexcept{return arrival_&&last_&&*last_>=*arrival_+90;}
    unsigned input(const NativePcSession& session,const std::filesystem::path& gam){
        const auto update=session.completed_frames();if(last_==update)return mask_;last_=update;mask_=0;
        const auto* world=session.world();std::string error;NativeActorUpdateOrder order;
        if(!world||!world->entry()||!world->snapshot_actor_update_order(order,error))throw std::runtime_error("Broom trial actual world unavailable: "+error);
        const auto primary=world->actor_pools()->shared_words[9][1];const auto member=std::find_if(order.normal.begin(),order.normal.end(),[&](const auto& a){return a.slot==primary;});NativeActorVmSnapshot player;
        if(!primary||member==order.normal.end()||!world->snapshot_actor_vm(gam,member->record_index,player,error))throw std::runtime_error("Broom trial actual player unavailable: "+error);
        const auto* g=world->actor_globals();const auto* text=world->dialogue_window();const auto& p=player.state.position_q12;
        const bool locked=g->values[4]||g->values[12]||g->script_frame_counter||text->active;
        bool complete=false;if(!world->gameplay_progress()||!hp1_native::gameplay::progress_bit(*world->gameplay_progress(),52,complete))throw std::runtime_error("Broom trial actual52 bank unavailable");
        if(world->entry()->filename=="T1L1M001.WAD"){
            if(session.scene_activations()!=1||!saw_flight_||!saw_required_||!complete)throw std::runtime_error("Broom trial return lacks actual flown course/count/52 chain");
            if(!arrival_&&!locked&&player.state.locals[63]==0&&session.scene_completed_frames()>=30&&world->source_visibility()->camera_present){arrival_=update;
                std::cout<<"PC_MAIN_BROOM_TRIAL_RETURN update="<<update<<" scene_frames="<<session.scene_completed_frames()<<" source52=1 source_fields_forced=0\n";}
            if(update>10000&&!arrival_)throw std::runtime_error("Broom trial M001 return did not settle");
            return 0;
        }
        if(world->entry()->filename!="T1L1M003.WAD"||session.scene_activations()!=0)throw std::runtime_error("Broom trial requires actual loaded M003");
        bool learned=false,flying=false;if(!hp1_native::gameplay::progress_bit(*world->gameplay_progress(),100,learned)||!learned||!hp1_native::gameplay::progress_bit(*world->gameplay_progress(),50,flying)||!flying)
            throw std::runtime_error("Broom trial requires original100/50 progress");
        NativeActorVmSnapshot teacher;if(!world->snapshot_actor_vm(gam,2,teacher,error)||teacher.entry.script_index!=2||teacher.state.local_count<40)throw std::runtime_error("Broom trial original Hooch2 unavailable: "+error);
        const auto count=teacher.state.locals[25],required=g->values[66];
        if(count>0&&required>0&&count>=required&&!saw_required_){saw_required_=true;std::cout<<"PC_MAIN_BROOM_TRIAL_ALL_MOTHS update="<<update<<" count="<<count<<" required="<<required<<" source_fields_forced=0\n";}
        if(text->active&&text->choice&&text->delay_5c9==0&&text->close_flag==0){
            if(!choice_||update>*choice_+30){choice_=update;mask_=1u<<4;std::cout<<"PC_MAIN_BROOM_TRIAL_CHOICE update="<<update<<" selected="<<unsigned(text->choice_index)<<" ordinary_square=1\n";}
        }else if(update>=180&&!locked&&player.entry.script_index==11&&!complete){
            if(!saw_flight_){saw_flight_=true;std::cout<<"PC_MAIN_BROOM_TRIAL_CONTROL update="<<update<<" player="<<member->record_index<<" source_fields_forced=0\n";}
        }
        NativeActorVmSnapshot hoop;bool found=false,selected_current=false;double best=0;
        if(saw_flight_&&!locked&&!complete){
            for(const auto& a:order.normal){NativeActorVmSnapshot candidate;if(!world->snapshot_actor_vm(gam,a.record_index,candidate,error))continue;
                if(candidate.entry.script_index!=5||candidate.state.local_count!=24||(candidate.state.flags&4u))continue;
                const auto& t=candidate.state.position_q12;const auto distance=std::hypot(std::hypot(double(t[0])-p[0],double(t[2])-p[2]),double(t[1])-p[1]);
                const bool current=target_&&*target_==a.record_index;
                if(!found||current||(!selected_current&&distance<best)){hoop=std::move(candidate);found=true;best=distance;selected_current=current;}
            }
            if(found)target_=hoop.record_index;
            if(found){reported_missing_=false;const auto& target=hoop.state.position_q12;
                const int yaw=int((player.state.rotation_words[1]>>12)&4095);
                const int desired=int(std::lround(std::atan2(double(target[0])-p[0],double(target[2])-p[2])*4096/6.283185307179586))&4095;
                const int delta=((desired-yaw+2048)&4095)-2048,yaw_rate=-player.state.locals[30]/4096,predicted=delta-4*yaw_rate;
                if(predicted>24)mask_|=8;else if(predicted<-24)mask_|=2;
                const auto horizontal=std::hypot(double(target[0])-p[0],double(target[2])-p[2]);
                const int desired_pitch=int(std::lround(-std::atan2(double(target[1])-p[1],horizontal)*4096/6.283185307179586));
                const int pitch=((int(player.state.rotation_words[0]>>12)+2048)&4095)-2048;
                if(pitch>desired_pitch+20)mask_|=4;else if(pitch<desired_pitch-20)mask_|=1;
                if(std::abs(delta)<384)mask_|=1u<<5;
            }else if(!reported_missing_){reported_missing_=true;std::cout<<"PC_MAIN_BROOM_TRIAL_WAIT_MOTH update="<<update<<" count="<<count<<" required="<<required<<" source_fields_forced=0\n";
                for(const auto& a:order.normal){NativeActorVmSnapshot candidate;if(world->snapshot_actor_vm(gam,a.record_index,candidate,error)&&candidate.entry.script_index==5){std::cout<<"PC_MAIN_BROOM_TRIAL_MOTH_CANDIDATE record="<<a.record_index<<" locals="<<candidate.state.local_count;for(unsigned i=0;i<std::min<unsigned>(8u,candidate.state.local_count);++i)std::cout<<' '<<candidate.state.locals[i];std::cout<<'\n';}}
            }
        }
        if(update>=next_report_){next_report_=update+60;std::cout<<"PC_MAIN_BROOM_TRIAL_PROGRESS update="<<update<<" cursor="<<teacher.state.cursor<<" count="<<count<<" required="<<required<<" timer="<<teacher.state.locals[28]<<" passed="<<teacher.state.locals[26]<<" locked="<<locked<<" input="<<mask_<<'\n';}
        trace_<<update<<",M003,"<<member->record_index<<','<<player.entry.script_index<<','<<p[0]<<','<<p[1]<<','<<p[2]<<','<<locked<<','<<teacher.state.cursor<<','<<count<<','<<required<<','<<teacher.state.locals[28]<<','<<teacher.state.locals[26]<<','<<found;
        for(unsigned i=0;i<3;++i)trace_<<','<<(found?hoop.state.position_q12[i]:0);
        trace_<<','<<mask_<<','<<((player.state.rotation_words[1]>>12)&4095)<<','<<((int(player.state.rotation_words[0]>>12)+2048)&4095)-2048<<','<<player.state.locals[21]<<','<<player.state.locals[31]<<','<<player.state.locals[39]<<','<<player.state.locals[50]<<','<<player.state.locals[49]<<'\n';if(!trace_)throw std::runtime_error("Broom trial trace write failed");
        if(update>1000&&found&&count==0)throw std::runtime_error("First moving Moth not collected within ordinary steering inspection budget");
        if(update>9000)throw std::runtime_error("Original post-bit50 course did not finish within ordinary input budget");
        return mask_;
    }
};
}
