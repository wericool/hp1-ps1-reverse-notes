#pragma once
#include "native-main-library-check.h"
#include <fstream>
namespace hp1native {
// Ordinary input only: original GroundsLessonDoor owns its prerequisite test,
// cutscene and internal waypoint transfer. Observe the genuine destination.
class NativeMainHerbologyRoute {
    NativeMainLibraryCheck navigation_;
    std::ofstream trace_,course_trace_,learning_trace_,practice_trace_;
    std::optional<std::uint64_t> last_,pressed_,arrival_;
    unsigned mask_=0,step_=0,attempts_=0;
    std::uint64_t next_report_=0,settle_until_=0;
    bool course_=false;
    bool learn_=false,learning_seen_=false,learning_pressed_=false,baseline_ready_=false;
    bool practice_=false;
    std::optional<std::uint64_t> practice_arrival_,practice_control_;
    std::array<bool,15> initial_spell_bits_{};
    std::optional<std::uint64_t> learned_;
    bool course_aiming_=false;
    bool course_transit_=true;
    unsigned block_=0,casts_=0;
    unsigned exit_step_=0;
    std::optional<std::uint64_t> exit_step_started_;
    std::optional<std::uint64_t> cast_start_,cast_end_,course_arrival_,block_start_;
    inline static constexpr std::array<unsigned,4> blocks_{{15,16,65,17}};
    inline static constexpr std::array<std::array<std::int32_t,2>,3> path_{{
        {{30720,17000}},{{30720,26624}},{{22900,26624}}}};
    unsigned learning_input(const NativePcSession& session,const std::filesystem::path& gam){
        const auto update=session.completed_frames();const auto* world=session.world();std::string error;
        if(learning_seen_&&!learned_)for(unsigned i=0;i<initial_spell_bits_.size();++i){bool value=false;
            if(!hp1_native::gameplay::progress_bit(*world->gameplay_progress(),96+i,value))throw std::runtime_error("Herbology source spell progress unavailable");
            if(value&&!initial_spell_bits_[i]){learned_=update;std::cout<<"PC_MAIN_HERBOLOGY_LEARNED update="<<update<<" source_bit="<<96+i<<" source_fields_forced=0\n";break;}}
        if(learned_)return 0;
        NativeActorUpdateOrder order;NativeActorVmSnapshot learner;bool found=false;unsigned record=0;
        if(!world->snapshot_actor_update_order(order,error))throw std::runtime_error("Herbology learning actual actor order unavailable: "+error);
        for(const auto& member:order.normal){NativeActorVmSnapshot candidate;
            if(!world->snapshot_actor_vm(gam,member.record_index,candidate,error))continue;
            if(candidate.entry.script_index==33&&candidate.state.local_count==47&&candidate.script_words.size()==4201&&
               candidate.script_words[2975]==0xe5&&candidate.script_words[4200]==0xb3){
                if(found)throw std::runtime_error("Original Herbology learning actor ambiguous");
                learner=std::move(candidate);record=member.record_index;found=true;}}
        const auto symbol=found?learner.state.locals[13]>>12:0;
        const bool window=found&&std::int64_t(learner.state.locals[8])>std::int64_t(learner.state.locals[7])-learner.state.locals[15]-0x4000;
        learning_trace_<<update<<','<<found<<','<<record<<','<<(found?learner.state.cursor:0)<<','<<symbol<<','<<window;
        for(unsigned i:{7u,8u,15u,24u,26u,29u,30u,31u})learning_trace_<<','<<(found?learner.state.locals[i]:0);
        learning_trace_<<'\n';learning_trace_.flush();
        if(found){
            if(!learning_seen_){learning_seen_=true;std::cout<<"PC_MAIN_HERBOLOGY_LEARNING_STARTED update="<<update<<" record="<<record<<" original_template_words=4201 source_fields_forced=0\n";}
            if(learning_pressed_){learning_pressed_=false;return 0;}
            if(symbol>=1&&symbol<=4&&window){static constexpr std::array<unsigned,4> masks{{1u<<6,1u<<7,1u<<4,1u<<5}};
                learning_pressed_=true;return masks[std::size_t(symbol-1)];}
        }
        return 0;
    }
    unsigned practice_input(const NativePcSession& session,const std::filesystem::path& gam,const NativeActorVmSnapshot& player,bool locked){
        const auto update=session.completed_frames();const auto* world=session.world();const auto& p=player.state.position_q12;
        NativeActorVmSnapshot teacher;std::string error;
        if(!world->snapshot_actor_vm(gam,34,teacher,error)||teacher.entry.script_index!=25)
            throw std::runtime_error("Original Herbology post-learning teacher unavailable: "+error);
        const auto& t=teacher.state.position_q12;const auto* g=world->actor_globals();const auto* text=world->dialogue_window();
        practice_trace_<<update<<','<<p[0]<<','<<p[1]<<','<<p[2]<<','<<teacher.state.cursor<<','<<t[0]<<','<<t[1]<<','<<t[2]
            <<','<<g->values[4]<<','<<g->values[12]<<','<<g->script_frame_counter<<','<<player.state.locals[63]<<','<<text->active<<','<<text->close_flag<<','<<text->speech_group<<','<<text->speech_id;
        for(unsigned i:{19u,20u,21u,22u,23u,24u,25u,26u})practice_trace_<<','<<teacher.state.locals[i];
        practice_trace_<<'\n';practice_trace_.flush();
        if(!practice_arrival_&&std::hypot(double(p[0])-129157,double(p[2])-33678)<1500&&std::abs(std::int64_t(p[1])-1024)<2000){
            practice_arrival_=update;std::cout<<"PC_MAIN_HERBOLOGY_PRACTICE_ARRIVAL update="<<update<<" original_waypoint=97 source_fields_forced=0\n";}
        if(practice_arrival_&&!locked&&!practice_control_){practice_control_=update;
            std::cout<<"PC_MAIN_HERBOLOGY_PRACTICE_CONTROL update="<<update<<" original_locks_clear=1 source_fields_forced=0\n";}
        if(update%60==0)std::cout<<"PC_MAIN_HERBOLOGY_POST_LEARNING update="<<update<<" teacher_cursor="<<teacher.state.cursor<<" teacher="<<t[0]<<','<<t[1]<<','<<t[2]<<" player="<<p[0]<<','<<p[1]<<','<<p[2]<<" locked="<<locked<<" dialogue="<<text->active<<" close="<<text->close_flag<<'\n';
        if(update>*learned_+4000)throw std::runtime_error("Original Herbology post-learning continuation exceeded its observed input budget; source state retained");
        return 0;
    }
    unsigned course_input(const NativePcSession& session,const std::filesystem::path& gam,const NativeActorVmSnapshot& player,bool locked){
        const auto update=session.completed_frames();const auto* world=session.world();const auto& p=player.state.position_q12;
        if(practice_&&learned_)return practice_input(session,gam,player,locked);
        if(p[0]>120000&&p[2]>55000){
            bool passed=false;if(!world->gameplay_progress()||!hp1_native::gameplay::progress_bit(*world->gameplay_progress(),875,passed)||!passed)
                throw std::runtime_error("Original course destination lacks genuine timer completion875");
            if(!course_arrival_){course_arrival_=update;std::cout<<"PC_MAIN_HERBOLOGY_COURSE_EXIT_ARRIVAL update="<<update<<" source_fields_forced=0\n";}
            return learn_?learning_input(session,gam):0;
        }
        if(locked||update<*arrival_+90)return 0;
        const auto* pad=world->primary_input();
        if(block_<blocks_.size()){
            if(!block_start_)block_start_=update;
            if(update>*block_start_+600)throw std::runtime_error("Original course block targeting/input budget exhausted; source state retained");
            NativeActorVmSnapshot block;std::string error;
            if(!world->snapshot_actor_vm(gam,blocks_[block_],block,error))throw std::runtime_error("Original course block unavailable: "+error);
            const auto& b=block.state.position_q12;
            const auto* globals=world->actor_globals();
            course_trace_<<update<<','<<blocks_[block_]<<','<<b[0]<<','<<b[1]<<','<<b[2]<<','<<block.state.cursor
                <<','<<block.state.locals[2]<<','<<block.state.locals[3]<<','<<block.state.locals[4]<<','<<block.state.locals[5]<<','<<block.state.locals[6]
                <<','<<block.state.locals[10]<<','<<block.state.locals[16]<<','<<globals->values[162]<<','<<player.state.locals[39]<<'\n';course_trace_.flush();
            if(std::abs(b[0]-88064)<100){
                std::cout<<"PC_MAIN_HERBOLOGY_BLOCK_ALIGNED update="<<update<<" record="<<blocks_[block_]<<" x="<<b[0]<<" z="<<b[2]<<" source_fields_forced=0\n";
                ++block_;casts_=0;cast_start_.reset();cast_end_.reset();block_start_.reset();course_aiming_=false;course_transit_=false;navigation_.reset_route_steering();return 0;
            }
            if(cast_start_){if(update<*cast_start_+45)return 1u<<5;
                cast_end_=update;cast_start_.reset();std::cout<<"PC_MAIN_HERBOLOGY_BLOCK_CAST_RELEASE update="<<update<<" record="<<blocks_[block_]<<" x="<<b[0]<<" player_charge="<<player.state.locals[39]<<'\n';return 0;}
            if(cast_end_&&update<*cast_end_+100)return 0;
            if(!course_transit_){
                const std::array<std::int32_t,2> crossing{{88064,b[2]-2300}};
                if(std::hypot(double(p[0])-crossing[0],double(p[2])-crossing[1])>500)return navigation_.steer_route_input(p,crossing,pad->pad.camera_yaw,update);
                course_transit_=true;navigation_.reset_route_steering();
            }
            const auto side=b[0]>88064?1:-1;
            const std::array<std::int32_t,2> stand{{b[0]+side*3072,b[2]-1500}};
            if(course_aiming_&&side*(p[0]-b[0])<512)course_aiming_=false;
            if(!course_aiming_){
                if(std::hypot(double(p[0])-stand[0],double(p[2])-stand[1])>450)return navigation_.steer_route_input(p,stand,pad->pad.camera_yaw,update);
                course_aiming_=true;navigation_.reset_route_steering();
            }
            const auto* g=world->actor_globals();std::uint32_t target=0;
            if(g->value_kind[59]==hp1_native::gameplay::ValueKind::ActorReference)
                world->snapshot_actor_reference(g->values[59],g->value_origin[59],target,error);
            if(update%30==0)std::cout<<"PC_MAIN_HERBOLOGY_BLOCK_TARGET update="<<update<<" record="<<blocks_[block_]<<" wanted="<<block.slot<<" actual="<<target
                <<" player="<<p[0]<<','<<p[1]<<','<<p[2]<<" yaw="<<((player.state.rotation_words[1]>>12)&4095)<<" camera="<<pad->pad.camera_yaw<<'\n';
            if(target!=block.slot)return navigation_.steer_route_input(p,{b[0],b[2]},pad->pad.camera_yaw,update);
            if(casts_>=3)throw std::runtime_error("Ordinary original course casts did not align block; actual source state retained");
            cast_start_=update;++casts_;
            std::cout<<"PC_MAIN_HERBOLOGY_BLOCK_CAST update="<<update<<" record="<<blocks_[block_]<<" block="<<b[0]<<','<<b[1]<<','<<b[2]
                <<" player="<<p[0]<<','<<p[1]<<','<<p[2]<<" ordinary_cross=1 source_fields_forced=0\n";return 1u<<5;
        }
        static constexpr std::array<std::array<std::int32_t,2>,10> stairs{{
            {{88064,18000}},{{88064,20500}},{{88064,22528}},{{88064,26624}},{{88064,30720}},
            {{88064,34816}},{{88064,38000}},{{88064,41000}},{{88064,46500}},{{88064,49900}}}};
        if(exit_step_<stairs.size()){
            if(!exit_step_started_)exit_step_started_=update;
            if(update>*exit_step_started_+450)throw std::runtime_error("Ordinary original course staircase approach stalled; actual source state retained");
            const auto& point=stairs[exit_step_];
            if(std::hypot(double(p[0])-point[0],double(p[2])-point[1])<400){
                std::cout<<"PC_MAIN_HERBOLOGY_COURSE_STAIR update="<<update<<" step="<<exit_step_<<" pos="<<p[0]<<','<<p[1]<<','<<p[2]<<" source_fields_forced=0\n";
                ++exit_step_;exit_step_started_.reset();return 0;
            }
            static constexpr std::array<unsigned,8> directions{{1,3,2,6,4,12,8,9}};
            const auto angle=std::atan2(double(point[0])-p[0],double(point[1])-p[2])*4096/6.283185307179586;
            const auto direction=std::int32_t(std::lround((angle-pad->pad.camera_yaw)/512.0));return directions[unsigned(direction)&7u];
        }
        return update%60<2?1u<<4:0;
    }
public:
    NativeMainHerbologyRoute(const std::filesystem::path& output,bool enabled,bool course=false,bool learn=false,bool practice=false):course_(course),learn_(learn),practice_(practice){
        if(enabled&&practice){practice_trace_.open(output/"herbology-practice.csv");if(!practice_trace_)throw std::runtime_error("Herbology practical trace open failed");
            practice_trace_<<"update,x,y,z,teacher_cursor,teacher_x,teacher_y,teacher_z,g4,g12,script_frames,player_l63,text_active,text_close,speech_group,speech_id,l19,l20,l21,l22,l23,l24,l25,l26\n";}
        if(enabled&&learn){learning_trace_.open(output/"herbology-learning.csv");if(!learning_trace_)throw std::runtime_error("Herbology learning trace open failed");
            learning_trace_<<"update,found,record,cursor,symbol,window,l7,l8,l15,l24,l26,l29,l30,l31\n";}
        if(enabled&&course){course_trace_.open(output/"herbology-blocks.csv");if(!course_trace_)throw std::runtime_error("Herbology block trace open failed");
            course_trace_<<"update,record,x,y,z,cursor,speed,cooldown,target_x,target_z,moving,settled_x,rest_x,reset162,player_charge\n";}
        if(enabled){trace_.open(output/"herbology-route.csv");if(!trace_)throw std::runtime_error("Herbology route trace open failed");
            trace_<<"update,step,x,y,z,g4,g12,script_frames,player_l63,text_active,text_timer,flag103,input,yaw\n";}
    }
    bool done()const noexcept{return practice_?practice_control_&&last_&&*last_>=*practice_control_+90:learn_?learned_&&last_&&*last_>=*learned_+90:course_?course_arrival_&&last_&&*last_>=*course_arrival_+90:arrival_&&last_&&*last_>=*arrival_+90;}
    unsigned input(const NativePcSession& session,const std::filesystem::path& gam){
        const auto update=session.completed_frames();if(last_==update)return mask_;last_=update;mask_=0;if(!update||done())return 0;
        const auto* world=session.world();std::string error;NativeActorUpdateOrder order;NativeActorVmSnapshot player;
        if(!world||!world->entry()||world->entry()->filename!="T1L2M001.WAD"||session.scene_activations()!=0||
           !world->actor_pools()||!world->snapshot_actor_update_order(order,error))
            throw std::runtime_error("Herbology route current original scene/order unavailable: "+error);
        const auto primary=world->actor_pools()->shared_words[9][1];
        const auto actor=std::find_if(order.normal.begin(),order.normal.end(),[&](const auto& item){return item.slot==primary;});
        if(!primary||actor==order.normal.end()||!world->snapshot_actor_vm(gam,actor->record_index,player,error)||player.state.local_count<=63)
            throw std::runtime_error("Herbology route actual primary player unavailable: "+error);
        const auto& p=player.state.position_q12;const auto* g=world->actor_globals();const auto* text=world->dialogue_window();const auto* pad=world->primary_input();
        if(!g||!text||!pad||!pad->pad_known)throw std::runtime_error("Herbology route actual locks/input unavailable");
        bool learned=false;if(!world->gameplay_progress()||!hp1_native::gameplay::progress_bit(*world->gameplay_progress(),103,learned))
            throw std::runtime_error("Herbology original progress103 unavailable");
        if(!baseline_ready_){for(unsigned i=0;i<initial_spell_bits_.size();++i){
            if(!hp1_native::gameplay::progress_bit(*world->gameplay_progress(),96+i,initial_spell_bits_[i]))throw std::runtime_error("Original spell progress baseline unknown");}
            baseline_ready_=true;}
        const bool locked=g->values[4]||g->values[12]||g->script_frame_counter||player.state.locals[63]||text->active;
        if(!arrival_&&pressed_&&std::hypot(double(p[0])-88064,double(p[2])-10240)<2500&&std::abs(std::int64_t(p[1])-1024)<2500){
            arrival_=update;std::cout<<"PC_MAIN_HERBOLOGY_LESSON_DOOR_ARRIVAL update="<<update<<" original_waypoint=35 source_fields_forced=0\n";}
        if(update>(learn_?9000u:4000u))throw std::runtime_error("Original Herbology route did not finish within ordinary input budget");
        if(!arrival_&&attempts_>=4&&pressed_&&update>*pressed_+150)
            throw std::runtime_error("Ordinary Herbology door attempts did not trigger original transfer; source state preserved");
        if(update>=next_report_){next_report_=update+30;std::cout<<"PC_MAIN_HERBOLOGY_ROUTE_PROGRESS update="<<update<<" step="<<step_<<" pos="<<p[0]<<','<<p[1]<<','<<p[2]<<" locked="<<locked<<" flag103="<<learned<<'\n';}
        if(arrival_&&course_)mask_=course_input(session,gam,player,locked);
        if(!arrival_&&update>=120&&!locked){
            if(step_<path_.size()){
                const auto& target=path_[step_];const bool final=step_+1==path_.size();
                if(std::hypot(double(p[0])-target[0],double(p[2])-target[1])<(final?120:400)){
                    ++step_;navigation_.reset_route_steering();if(step_==path_.size())settle_until_=update+12;
                }else if(final){
                    static constexpr std::array<unsigned,8> directions{{1,3,2,6,4,12,8,9}};
                    double best=-1e100;unsigned direction=0;
                    for(unsigned i=0;i<8;++i){const auto angle=(double(pad->pad.camera_yaw)+512*i)*6.283185307179586/4096.0;
                        const auto score=std::sin(angle)*(double(target[0])-p[0])+std::cos(angle)*(double(target[1])-p[2]);
                        if(score>best){best=score;direction=i;}}
                    mask_=directions[direction];
                }else mask_=navigation_.steer_route_input(p,target,pad->pad.camera_yaw,update);
            }else if(update>=settle_until_&&attempts_<4&&(!pressed_||update>*pressed_+150)){
                bool found=false;NativeActorVmSnapshot selected;
                for(const auto& member:order.normal){NativeActorVmSnapshot door;if(!world->snapshot_actor_vm(gam,member.record_index,door,error))continue;
                    if(door.entry.script_index==58&&door.state.local_count>10&&door.state.locals[10]==421888&&
                       std::hypot(double(door.state.position_q12[0])-22528,double(door.state.position_q12[2])-26624)<100){
                        if(found)throw std::runtime_error("Actual GroundsLessonDoor ambiguous");
                        found=true;selected=std::move(door);}}
                if(!found)throw std::runtime_error("Actual GroundsLessonDoor original103 prerequisite unavailable");
                std::int32_t door_yaw=0,player_yaw=0;
                if(!hp1_native::gameplay::read_rotation_field(selected.state,5,door_yaw)||!hp1_native::gameplay::read_rotation_field(player.state,5,player_yaw))
                    throw std::runtime_error("Original GroundsLessonDoor/player yaw unknown");
                const auto angle=std::abs(std::int64_t(hp1_native::gameplay::angle_difference_q12(door_yaw,player_yaw)));
                const auto& local=selected.state.locals;
                const bool inside=p[0]>=local[17]&&p[0]<=local[19]&&p[2]>=local[18]&&p[2]<=local[20];
                if(!inside||angle<=0x400000){
                    mask_=navigation_.steer_route_input(p,{selected.state.position_q12[0]-1024,selected.state.position_q12[2]},pad->pad.camera_yaw,update);
                    settle_until_=update+2;
                }else{
                pressed_=update;++attempts_;mask_=1u<<4;
                std::cout<<"PC_MAIN_HERBOLOGY_LESSON_DOOR_PRESS update="<<update<<" ordinary_square=1 source_fields_forced=0\n";
                }
            }
        }
        trace_<<update<<','<<step_<<','<<p[0]<<','<<p[1]<<','<<p[2]<<','<<g->values[4]<<','<<g->values[12]<<','<<g->script_frame_counter
            <<','<<player.state.locals[63]<<','<<unsigned(text->active)<<','<<text->timer<<','<<learned<<','<<mask_<<','<<player.state.rotation_words[1]<<'\n';trace_.flush();return mask_;
    }
};
}
