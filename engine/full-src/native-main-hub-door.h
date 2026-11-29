#pragma once
#include "native-main-library-check.h"
namespace hp1native {
// Keyboard-only continuation along the original NPC12 waypoint chain44..52.
// Original actor67 creates ActualDoor134; its script owns the transition113.
class NativeMainHubDoorCheck {
    NativeMainLibraryCheck navigation_;
    std::optional<std::uint64_t> last_,arrival_,pressed_;
    unsigned mask_=0,step_=0,attempts_=0;bool started_=false,after_charms_=false;
    std::uint64_t next_report_=0;
    inline static constexpr std::array<std::array<std::int32_t,2>,11> path_{{
        {{19849,42720}},{{19904,45504}},{{20924,48641}},{{21692,53698}},
        {{22781,55042}},{{27327,55618}},{{30339,55299}},{{32065,54599}},
        {{33283,52866}},{{34816,52900}},{{34816,51200}}}};
    inline static constexpr std::array<std::array<std::int32_t,2>,12> upper_path_{{
        {{49760,33000}},{{49760,38000}},{{49376,48864}},{{49184,56896}},
        {{45953,56925}},{{42080,56896}},{{39520,56800}},{{36480,56832}},
        {{32065,54599}},{{33283,52866}},{{34816,52900}},{{34816,51200}}}};
public:
    explicit NativeMainHubDoorCheck(bool after_charms=false):after_charms_(after_charms){}
    bool done()const noexcept{return arrival_&&last_&&*last_>=*arrival_+30;}
    unsigned input(const NativePcSession& session,const std::filesystem::path& gam){
        const auto update=session.completed_frames();if(last_==update)return mask_;last_=update;mask_=0;
        if(!update||done())return 0;
        const auto* world=session.world();std::string error;NativeActorUpdateOrder order;
        if(!world||!world->entry())throw std::runtime_error("Hub door current world unavailable");
        if(world->entry()->filename!="T1L1M001.WAD"){
            if(world->entry()->filename!="T1L1M003.WAD"||session.scene_activations()!=1)
                throw std::runtime_error("Hub broom door destination differs from original113");
            if(session.scene_completed_frames()&&world->source_visibility()->camera_present&&!arrival_){
                arrival_=update;std::cout<<"PC_MAIN_HUB_DOOR_ARRIVAL update="<<update<<" scene="<<world->entry()->filename<<" source_target=113 source_fields_forced=0\n";}
            return 0;
        }
        if(session.scene_activations()!=0||!world->snapshot_actor_update_order(order,error))throw std::runtime_error("Hub door original update order unavailable: "+error);
        const auto primary=world->actor_pools()->shared_words[9][1];
        const auto member=std::find_if(order.normal.begin(),order.normal.end(),[&](const auto& m){return m.slot==primary;});
        NativeActorVmSnapshot player;
        if(!primary||member==order.normal.end()||!world->snapshot_actor_vm(gam,member->record_index,player,error))throw std::runtime_error("Hub door actual player unavailable: "+error);
        bool owned=false,gate=false;const auto* progress=world->gameplay_progress();
        if(!progress||!hp1_native::gameplay::progress_bit(*progress,2,owned)||!hp1_native::gameplay::progress_bit(*progress,255,gate)||!owned)
            throw std::runtime_error("Hub door requires genuine source broom ownership");
        if(after_charms_){bool learned=false,flying=false,later=false;
            if(!hp1_native::gameplay::progress_bit(*progress,100,learned)||!learned||!hp1_native::gameplay::progress_bit(*progress,50,flying)||!flying||!hp1_native::gameplay::progress_bit(*progress,52,later)||later)
                throw std::runtime_error("Post-Charms door requires genuine learned100/flying50 and incomplete52");}
        if(!started_){started_=true;std::cout<<"PC_MAIN_HUB_DOOR_START update="<<update<<" ownership_bit2=1 source_fields_forced=0\n";}
        if(update>4000)throw std::runtime_error("Original hub broom door did not complete within ordinary input budget");
        const auto* g=world->actor_globals();const auto* text=world->dialogue_window();const auto* pad=world->primary_input();
        const bool locked=g->values[4]||g->values[12]||g->script_frame_counter||player.state.locals[63]||text->active;
        const auto& p=player.state.position_q12;
        if(update>=next_report_){next_report_=update+30;std::cout<<"PC_MAIN_HUB_DOOR_PROGRESS update="<<update<<" step="<<step_<<" pos="<<p[0]<<','<<p[1]<<','<<p[2]<<" locked="<<locked<<" episode_bit255="<<gate<<'\n';}
        if(update<120||locked||!pad||!pad->pad_known)return 0;
        const auto count=after_charms_?upper_path_.size():path_.size();
        if(step_<count){
            const auto& target=after_charms_?upper_path_[step_]:path_[step_];
            if(std::hypot(double(p[0])-target[0],double(p[2])-target[1])<450){++step_;navigation_.reset_route_steering();return 0;}
            return mask_=navigation_.steer_route_input(p,target,pad->pad.camera_yaw,update);
        }
        if(attempts_<3&&(!pressed_||update>*pressed_+120)){pressed_=update;++attempts_;
            std::cout<<"PC_MAIN_HUB_DOOR_CROSS update="<<update<<" attempt="<<attempts_<<" ordinary_keyboard=1\n";return mask_=1u<<4;}
        return 0;
    }
};
// Observe original flying-lesson introduction without issuing movement.
class NativeMainBroomIntroCheck {
    std::optional<std::uint64_t> last_,ready_;
    std::optional<std::uint64_t> first_hoop_;
    std::optional<std::uint64_t> course_done_;
    std::optional<std::uint64_t> lesson_done_;
    std::optional<std::uint64_t> return_arrival_;
    bool fly_=false,course_=false,lesson_=false;unsigned mask_=0,previous_course_=0;std::int32_t previous_count_=-1;
public:
    explicit NativeMainBroomIntroCheck(bool fly=false,bool course=false,bool lesson=false):fly_(fly),course_(course),lesson_(lesson){}
    bool done()const noexcept{return lesson_?return_arrival_&&last_&&*last_>=*return_arrival_+30:course_?course_done_&&last_&&*last_>=*course_done_+30:fly_?first_hoop_&&last_&&*last_>=*first_hoop_+30:ready_&&last_&&*last_>=*ready_+30;}
    unsigned input(const NativePcSession& session,const std::filesystem::path& gam){
        const auto update=session.completed_frames();if(last_==update)return mask_;last_=update;mask_=0;
        if(!update||done())return 0;
        const auto* world=session.world();std::string error;NativeActorUpdateOrder order;
        if(lesson_&&world&&world->entry()&&world->entry()->filename=="T1L1M001.WAD"){
            bool complete=false;
            if(!lesson_done_||session.scene_activations()!=1||!world->gameplay_progress()||!hp1_native::gameplay::progress_bit(*world->gameplay_progress(),50,complete)||!complete)
                throw std::runtime_error("Original lesson return lacks its actual completed progression chain");
            if(session.scene_completed_frames()&&world->source_visibility()->camera_present&&!return_arrival_){return_arrival_=update;
                std::cout<<"PC_MAIN_BROOM_LESSON_RETURN update="<<update<<" actual_progress_bit50=1 source_fields_forced=0\n";}
            return 0;
        }
        if(!world||!world->entry()||world->entry()->filename!="T1L1M003.WAD"||session.scene_activations()!=0||!world->snapshot_actor_update_order(order,error))
            throw std::runtime_error("Broom introduction requires actual loaded M003: "+error);
        if(lesson_){bool complete=false;
            if(!world->gameplay_progress()||!hp1_native::gameplay::progress_bit(*world->gameplay_progress(),50,complete))throw std::runtime_error("Original flying lesson progress bit unavailable");
            if(complete&&!lesson_done_){lesson_done_=update;std::cout<<"PC_MAIN_BROOM_LESSON_COMPLETE update="<<update<<" actual_progress_bit50=1 source_fields_forced=0\n";}
            if(lesson_done_)return 0;
        }
        const auto primary=world->actor_pools()->shared_words[9][1];
        const auto member=std::find_if(order.normal.begin(),order.normal.end(),[&](const auto& m){return m.slot==primary;});
        NativeActorVmSnapshot player,teacher;
        if(!primary||member==order.normal.end()||!world->snapshot_actor_vm(gam,member->record_index,player,error)||!world->snapshot_actor_vm(gam,2,teacher,error)||teacher.entry.script_index!=2)
            throw std::runtime_error("Original broom introduction owners unavailable: "+error);
        const auto* g=world->actor_globals();const auto* text=world->dialogue_window();
        const bool locked=g->values[4]||g->values[12]||g->script_frame_counter||text->active;
        const auto& p=player.state.position_q12;
        if(update==1||update%60==0)std::cout<<"PC_MAIN_BROOM_INTRO_PROGRESS update="<<update<<" player="<<player.record_index<<" script="<<player.entry.script_index<<" cursor="<<player.state.cursor
            <<" pos="<<p[0]<<','<<p[1]<<','<<p[2]<<" locked="<<locked<<" teacher_cursor="<<teacher.state.cursor<<" lesson_local19="<<teacher.state.locals[19]<<'\n';
        if(update>=180&&!locked&&player.entry.script_index==11&&!ready_){ready_=update;
            std::cout<<"PC_MAIN_BROOM_INTRO_CONTROL update="<<update<<" source_broom_actor="<<player.record_index<<" source_fields_forced=0\n";}
        if(update>(lesson_?8000u:2400u))throw std::runtime_error(lesson_?"Original flying lesson not completed within ordinary input budget":course_?"First flying course not completed within ordinary input budget":fly_?"First flying-lesson hoop was not reached within ordinary input budget":"Original flying introduction did not release control within observation budget");
        if(course_&&teacher.state.locals[20]&&!course_done_){course_done_=update;
            std::cout<<"PC_MAIN_BROOM_FIRST_COURSE update="<<update<<" teacher_local20="<<teacher.state.locals[20]<<" collected="<<teacher.state.locals[19]<<" source_fields_forced=0\n";}
        if(course_done_&&!lesson_)return 0;
        if(fly_&&ready_&&!locked){
            const unsigned course=lesson_?(teacher.state.locals[20]?(teacher.state.locals[22]?2u:1u):0u):0u;
            const auto count=teacher.state.locals[19+2*course];
            if(lesson_&&teacher.state.locals[24])return 0;
            // Global65 is the required total, not the collected count. The
            // teacher's source event handler759 increments local19 per hoop.
            if(teacher.state.locals[19]>=4096&&!first_hoop_){first_hoop_=update;
                std::cout<<"PC_MAIN_BROOM_FIRST_HOOP update="<<update<<" teacher_local19="<<teacher.state.locals[19]<<" required_total="<<g->values[65]<<" source_fields_forced=0\n";}
            if(first_hoop_&&!course_)return 0;
            if(previous_count_!=count||previous_course_!=course){previous_count_=count;previous_course_=course;
                std::cout<<"PC_MAIN_BROOM_COURSE_COUNT update="<<update<<" course="<<course+1<<" collected="<<previous_count_<<" source_fields_forced=0\n";}
            NativeActorVmSnapshot hoop;bool found=false;
            // Original first-lesson embryo local0 is hoop ordinal0. Its
            // physical ring position is published by the source spawner.
            for(const auto& m:order.normal){NativeActorVmSnapshot a;
                if(!world->snapshot_actor_vm(gam,m.record_index,a,error))continue;
                const bool embryo=!lesson_&&a.state.local_count==8&&a.state.locals[0]==(course_?teacher.state.locals[19]:0)&&a.state.locals[1]==8192;
                const bool root=lesson_&&a.state.local_count==23&&a.state.locals[3]==count&&a.state.locals[4]==std::int32_t(course*4096);
                if(a.entry.script_index==4&&(embryo||root)){
                    if(found)throw std::runtime_error("First lesson hoop ordinal0 is ambiguous");
                    hoop=a;found=true;
                }
            }
            if(!found){
                // Source dialogue/next-wave creation may span several actual
                // updates. Never manufacture a target while the wave is absent.
                if(lesson_)return 0;
                throw std::runtime_error("First lesson actual hoop ordinal0 unavailable");
            }
            const auto& target=hoop.state.position_q12;
            const int yaw=int((player.state.rotation_words[1]>>12)&4095);
            const int desired=int(std::lround(std::atan2(double(target[0])-p[0],double(target[2])-p[2])*4096/6.283185307179586))&4095;
            const int delta=((desired-yaw+2048)&4095)-2048;
            // Source words975..977 subtract local30 from yaw. Neutral input
            // brakes that angular velocity by0x8000 per source update.
            const int yaw_rate=-player.state.locals[30]/4096;
            const int predicted=delta-4*yaw_rate;
            if(predicted>24)mask_|=8;else if(predicted<-24)mask_|=2;
            const auto horizontal=std::hypot(double(target[0])-p[0],double(target[2])-p[2]);
            const int desired_pitch=int(std::lround(-std::atan2(double(target[1])-p[1],horizontal)*4096/6.283185307179586));
            const int pitch=((int(player.state.rotation_words[0]>>12)+2048)&4095)-2048;
            // The source default is aircraft-style pitch: Down raises the nose.
            if(pitch>desired_pitch+20)mask_|=4;else if(pitch<desired_pitch-20)mask_|=1;
            // postLibraryInput bit5 is VK_SPACE/Cross; bit4 is X/Square.
            if(std::abs(delta)<128&&std::abs(pitch-desired_pitch)<128)mask_|=1u<<5;
            if(update%30==0)std::cout<<"PC_MAIN_BROOM_FLIGHT update="<<update<<" course="<<course+1<<" yaw="<<yaw<<" desired="<<desired<<" delta="<<delta<<" target="<<target[0]<<','<<target[1]<<','<<target[2]<<" mask="<<mask_<<" collected="<<count<<'\n';
            return mask_;
        }
        return 0;
    }
};
}
