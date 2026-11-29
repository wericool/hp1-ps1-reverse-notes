#pragma once
#include "native-main-library-check.h"
#include "native-actor-contact-halves.h"
#include "native-main-dada-second-room.h"
#include "native-main-dada-practice.h"
#include "native-main-dada-input-probe.h"
#include "native-main-dada-onward.h"
#include "native-main-dada-hall.h"
#include "native-main-dada-curses.h"
#include "native-main-dada-exit.h"
#include "native-main-upper-castle.h"
#include "native-main-source-door-route.h"
#include "native-main-transfig-course.h"
#include "native-main-transfig-lesson.h"
#include "native-main-cloak.h"
#include <fstream>
namespace hp1native {
// Ordinary input through the actual M131 entrance, then original classroom scripts.
// Script17 names itself DADATeacher and writes progress102 at words512..515.
class NativeMainDadaLesson {
    NativeMainLibraryCheck navigation_;std::ofstream trace_,book_trace_,learning_trace_;
    NativeMainDadaSecondRoom second_;
    NativeMainDadaPractice practice_;
    NativeMainDadaInputProbe input_probe_;
    NativeMainDadaOnward onward_;
    NativeMainDadaHall hall_;
    NativeMainDadaCurses curses_;
    NativeMainDadaExit exit_;
    NativeMainUpperCastle upper_;
    NativeMainSourceDoorRoute source_door_;
    NativeMainTransfigCourse transfig_;
    NativeMainTransfigLesson transfig_lesson_;
    NativeMainCloak cloak_;
    std::optional<std::uint64_t> last_,learned_,control_,choice_,warp_,learning_started_;
    std::optional<std::array<std::int32_t,3>> previous_;
    unsigned mask_=0,hall_step_=0;bool seen_=false,pressed_=false,upper_start_=false,entry_only_=false;
    std::optional<std::uint64_t> class_door_press_,class_arrived_,entry_control_;
    unsigned book_step_=0,course_probe_frames_=0,learning_probe_frames_=0;bool first_course_only_=false;
    std::optional<std::uint64_t> first_course_control_;
    bool book_launch_=false;
public:
    NativeMainDadaLesson(const std::filesystem::path& out,bool enabled):second_(out,enabled),practice_(out,enabled&&std::getenv("HP1_DADA_PRACTICE_CHECK")),input_probe_(out,enabled&&std::getenv("HP1_DADA_INPUT_PROBE")),onward_(out,enabled&&std::getenv("HP1_DADA_ONWARD_CHECK")),hall_(out,enabled&&std::getenv("HP1_DADA_HALL_CHECK")),curses_(out,enabled&&std::getenv("HP1_DADA_CURSES_CHECK")),exit_(out,enabled&&std::getenv("HP1_DADA_EXIT_CHECK")),upper_(out,enabled&&std::getenv("HP1_UPPER_CASTLE_CHECK")),source_door_(out,enabled&&std::getenv("HP1_SOURCE_DOOR_ROUTE_CHECK")),transfig_(out,enabled&&std::getenv("HP1_TRANSFIG_COURSE_CHECK")),transfig_lesson_(out,enabled&&std::getenv("HP1_TRANSFIG_LESSON_CHECK")),cloak_(out,enabled&&std::getenv("HP1_CLOAK_CHECK")){if(enabled){if(const char* limit=std::getenv("HP1_DADA_LEARNING_PROBE_FRAMES")){learning_probe_frames_=unsigned(std::stoul(limit));if(learning_probe_frames_<120||learning_probe_frames_>2000)throw std::runtime_error("DADA learning observation outside120..2000");}if(const char* frames=std::getenv("HP1_DADA_COURSE_PROBE_FRAMES")){course_probe_frames_=unsigned(std::stoul(frames));if(course_probe_frames_<200||course_probe_frames_>2000)throw std::runtime_error("DADA course observation budget outside200..2000");}entry_only_=std::getenv("HP1_DADA_ENTRY_ONLY")!=nullptr;learning_trace_.open(out/"dada-learning.csv");if(!learning_trace_)throw std::runtime_error("DADA learning trace unavailable");learning_trace_<<"update,learner,cursor,parent,parent_phase,parent_step,parent_sequence,input,source_held,source_pressed,source_batch,source_ordinal";for(unsigned i=0;i<47;++i)learning_trace_<<",local"<<i;learning_trace_<<"\n";trace_.open(out/"dada-lesson.csv");if(!trace_)throw std::runtime_error("DADA trace unavailable");trace_<<"update,x,y,z,locked,input,warp,teacher_cursor,g82,learner,learner_cursor,symbol,window,progress102,progress93,health\n";}}
    bool done()const noexcept{return cloak_.enabled()?cloak_.done():transfig_lesson_.enabled()?transfig_lesson_.done():transfig_.enabled()?transfig_.done():source_door_.enabled()?source_door_.done():upper_.enabled()?upper_.done():exit_.enabled()?exit_.done():curses_.enabled()?curses_.done():hall_.enabled()?hall_.done():onward_.enabled()?onward_.done():input_probe_.enabled()?input_probe_.done():practice_.enabled()?practice_.done():second_.done()||(learning_probe_frames_&&last_&&learning_started_&&*last_>=*learning_started_+learning_probe_frames_)|| (course_probe_frames_?last_&&class_arrived_&&*last_>=*class_arrived_+course_probe_frames_:first_course_only_?last_&&first_course_control_&&*last_>=*first_course_control_+90:entry_only_?last_&&entry_control_&&*last_>=*entry_control_+90:last_&&control_&&*last_>=*control_+90);}
    bool destination_matches(const NativePcSession& session)const noexcept{return cloak_.enabled()?cloak_.destination_matches(session):transfig_lesson_.enabled()?transfig_lesson_.destination_matches(session):transfig_.enabled()?transfig_.destination_matches(session):source_door_.enabled()?source_door_.destination_matches(session):upper_.enabled()?upper_.destination_matches(session):exit_.enabled()?exit_.destination_matches(session):curses_.enabled()?curses_.destination_matches(session):hall_.enabled()?hall_.destination_matches(session):session.world()&&session.world()->entry()&&session.world()->entry()->filename=="T1L3M001.WAD"&&session.scene_activations()==0&&session.scene_completed_frames()>=120;}
    unsigned input(const NativePcSession& session,const std::filesystem::path& gam){
        if(cloak_.enabled())return cloak_.input(session,gam);
        if(transfig_lesson_.enabled())return transfig_lesson_.input(session,gam);
        if(transfig_.enabled())return transfig_.input(session,gam);
        if(source_door_.enabled())return source_door_.input(session,gam);
        if(upper_.enabled())return upper_.input(session,gam);
        if(exit_.enabled())return exit_.input(session,gam);
        if(curses_.enabled())return curses_.input(session,gam);
        if(hall_.enabled())return hall_.input(session,gam);
        if(onward_.enabled())return onward_.input(session,gam);
        if(input_probe_.enabled())return input_probe_.input(session,gam);
        const auto u=session.completed_frames();if(last_==u)return mask_;
        last_=u;mask_=0;if(!u||done())return 0;
        first_course_only_=std::getenv("HP1_DADA_COURSE_FIRST_ONLY")!=nullptr;
        const auto* w=session.world();NativeActorUpdateOrder order;std::string error;
        if(!w||!w->entry()||w->entry()->filename!="T1L3M001.WAD"||session.scene_activations()!=0||!w->actor_pools()||!w->snapshot_actor_update_order(order,error))throw std::runtime_error("DADA actual M131 unavailable: "+error);
        bool learned=false,p93=false;
        if(!w->gameplay_progress()||!hp1_native::gameplay::progress_bit(*w->gameplay_progress(),102,learned)||!hp1_native::gameplay::progress_bit(*w->gameplay_progress(),93,p93))throw std::runtime_error("DADA original progress unavailable");
        NativeActorVmSnapshot player,teacher,learner;
        const auto primary=w->actor_pools()->shared_words[9][1];const auto m=std::find_if(order.normal.begin(),order.normal.end(),[&](const auto& a){return a.slot==primary;});
        const bool walking=m!=order.normal.end()&&w->snapshot_actor_vm(gam,m->record_index,player,error)&&player.state.local_count>63;
        const bool teacher_live=w->snapshot_actor_vm(gam,31,teacher,error)&&teacher.entry.script_index==17;
        if(!teacher_live&&!learned)throw std::runtime_error("Original DADATeacher unavailable: "+error);
        bool found=false;unsigned record=0;
        for(const auto& a:order.normal){NativeActorVmSnapshot v;
            if(w->snapshot_actor_vm(gam,a.record_index,v,error)&&v.entry.script_index==19&&v.state.local_count==47&&v.script_words.size()==4201&&v.script_words[2975]==0xe5&&v.script_words[4200]==0xb3){
                if(found)throw std::runtime_error("DADA original learning actor ambiguous");
                learner=std::move(v);record=a.record_index;found=true;}}
        const auto* g=w->actor_globals();const auto* text=w->dialogue_window();const auto* pad=w->primary_input();if(!g||!text)throw std::runtime_error("DADA original locks unavailable");
        const auto& p=player.state.position_q12;const bool locked=g->values[4]||g->values[12]||g->script_frame_counter||text->active||(walking&&player.state.locals[63]);
        const double speed=previous_?std::hypot(double(p[0])-(*previous_)[0],double(p[2])-(*previous_)[2]):0;previous_=p;
        std::uint32_t health=0;const auto* save=w->progress();if(!save)throw std::runtime_error("DADA health unavailable");
        for(unsigned i=0;i<4;++i){if(!save->primary_known[0x560+i])throw std::runtime_error("DADA health unknown");health|=std::uint32_t(save->primary[0x560+i])<<(8*i);}
        if(u>=60&&walking&&!upper_start_&&p[1]>8000&&p[0]<50000&&p[2]>25000&&p[2]<28500){upper_start_=true;navigation_.reset_route_steering();std::cout<<"PC_MAIN_DADA_UPPER_HALL_START update="<<u<<" pos="<<p[0]<<','<<p[1]<<','<<p[2]<<" source_fields_forced=0\n";}
        if(class_door_press_&&!class_arrived_&&p[0]>100000&&p[2]>100000){class_arrived_=u;navigation_.reset_route_steering();std::cout<<"PC_MAIN_DADA_CLASSROOM_ENTERED update="<<u<<" actual_door149=1 pos="<<p[0]<<','<<p[1]<<','<<p[2]<<" source_fields_forced=0\n";}
        if(entry_only_&&class_arrived_){
            if(locked)entry_control_.reset();else if(walking&&!entry_control_)entry_control_=u;
            if(done())std::cout<<"PC_MAIN_DADA_CLASSROOM_ENTRY_READY update="<<u<<" lesson_learned="<<learned<<" source_fields_forced=0\n";
            trace_<<u<<','<<p[0]<<','<<p[1]<<','<<p[2]<<','<<locked<<",0,"<<bool(warp_)<<','<<teacher.state.cursor<<','<<g->values[82]<<','<<found<<','<<learner.state.cursor<<",0,0,"<<learned<<','<<p93<<','<<health<<'\n';trace_.flush();
            return 0;
        }
        if(u>=120&&walking&&!warp_&&p[0]>70000&&p[2]<20000){warp_=u;navigation_.reset_route_steering();std::cout<<"PC_MAIN_DADA_ORIGINAL_WARP update="<<u<<" source_door=38 source_fields_forced=0\n";}
        const auto symbol=found?learner.state.locals[13]>>12:0;
        const bool window=found&&std::int64_t(learner.state.locals[8])>std::int64_t(learner.state.locals[7])-learner.state.locals[15]-0x4000;
        if(found&&!seen_){seen_=true;learning_started_=u;std::cout<<"PC_MAIN_DADA_LEARNING_STARTED update="<<u<<" record="<<record<<" source_fields_forced=0\n";}
        if(learned&&!learned_){if(!seen_)throw std::runtime_error("DADA spell already learned without this source lesson");learned_=u;std::cout<<"PC_MAIN_DADA_LEARNED update="<<u<<" progress102=1 source_fields_forced=0\n";}
        if(learned_){if(locked)control_.reset();else if(walking&&!found&&!control_)control_=u;
            if(practice_.enabled()&&(practice_.active()||(control_&&u>=*control_+90)))mask_=practice_.input(session,gam,player,order,locked);
        }
        else if(found){
            // One key edge per incoming symbol. Repeated edges in the same
            // source window are separately judged by the original script.
            if(!window)pressed_=false;
            else if(!pressed_&&symbol>=1&&symbol<=4){static constexpr unsigned masks[]={1u<<6,1u<<7,1u<<4,1u<<5};mask_=masks[symbol-1];pressed_=true;}
        }
        else if(text->active&&text->choice&&text->delay_5c9==0){if(!choice_||u>*choice_+30){choice_=u;mask_=1u<<4;}}
        else if(first_course_control_&&!first_course_only_&&walking){mask_=second_.input(session,gam,player,order,locked);}
        else if(class_arrived_&&walking&&!locked&&pad&&pad->pad_known){
            if(p[0]<85000&&p[2]>120000){
                if(!first_course_control_){first_course_control_=u;std::cout<<"PC_MAIN_DADA_FIRST_BOOK_ROOM_EXIT update="<<u<<" books_landed="<<book_step_<<" pos="<<p[0]<<','<<p[1]<<','<<p[2]<<" source_fields_forced=0\n";}
            }else{
                std::array<std::int32_t,2> goal{{108544,108544}};bool book_wait=false;
                if(book_step_==0&&p[2]<108900){book_step_=1;navigation_.reset_route_steering();}
                if(book_step_>=1&&book_step_<=3){
                    const unsigned record=52-book_step_;NativeActorVmSnapshot book;
                    if(!w->snapshot_actor_vm(gam,record,book,error)||book.entry.script_index!=23)throw std::runtime_error("DADA original moving book absent: "+error);
                    const auto& q=book.state.position_q12;goal={q[0],q[2]};
                    const auto& target_pool=w->actor_pools()->normal;
                    bool target_ready=false;const auto link_at=std::size_t(book.slot-target_pool.base)+0xdc;
                    if(callback_bytes_known(target_pool.bytes,target_pool.byte_known,link_at,4)){
                        const auto child_slot=callback_read(target_pool.bytes,link_at,4);
                        const auto child_member=std::find_if(order.normal.begin(),order.normal.end(),[&](const auto& a){return a.slot==child_slot;});
                        NativeActorVmSnapshot child;
                        if(child_member!=order.normal.end()&&w->snapshot_actor_vm(gam,child_member->record_index,child,error)&&
                           child.entry.script_index==23&&child.state.local_count==0&&child.script_words.size()==207&&child.script_words[204]==0xe9&&
                           callback_bytes_known(target_pool.bytes,target_pool.byte_known,std::size_t(child.slot-target_pool.base)+0xd8,4)&&
                           callback_read(target_pool.bytes,std::size_t(child.slot-target_pool.base)+0xd8,4)==book.slot)target_ready=true;
                    }
                    if(!book_trace_.is_open()){
                        const auto file=std::getenv("HP1_DADA_BOOK_TRACE");
                        if(file){book_trace_.open(file);if(!book_trace_)throw std::runtime_error("DADA book trace unavailable");book_trace_<<"update,step,x,y,z,book,bx,by,bz,launch,floor_type,support,vertical,input_before_steering\n";}
                    }
                    if(book_step_==1){
                        if(!book_launch_){
                            goal={108544,105300};
                            if(std::hypot(double(p[0])-goal[0],double(p[2])-goal[1])<220&&
                               target_ready&&std::abs(q[0]-108544)<700&&std::abs(q[2]-100352)<700&&q[1]<=p[1]+256){
                                book_launch_=true;std::cout<<"PC_MAIN_DADA_BOOK51_LAUNCH update="<<u<<" pos="<<p[0]<<','<<p[1]<<','<<p[2]<<" book="<<q[0]<<','<<q[1]<<','<<q[2]<<" source_fields_forced=0\n";
                            }
                            if(!book_launch_&&std::hypot(double(p[0])-goal[0],double(p[2])-goal[1])<220)book_wait=true;
                        }
                        if(book_launch_)goal={108544,100352};
                    }else{
                        const std::array<std::int32_t,2> from=book_step_==2?std::array<std::int32_t,2>{{108544,100352}}:std::array<std::int32_t,2>{{106496,96256}};
                        const std::array<std::int32_t,2> to=book_step_==2?std::array<std::int32_t,2>{{106496,96256}}:std::array<std::int32_t,2>{{104448,92160}};
                        goal=from;
                        const bool aligned=std::hypot(double(p[0])-from[0],double(p[2])-from[1])<220;
                        if(!book_launch_&&aligned&&target_ready&&std::abs(q[0]-to[0])<700&&std::abs(q[2]-to[1])<700&&q[1]<=p[1]+(book_step_==2?256:2048)){
                            book_launch_=true;std::cout<<"PC_MAIN_DADA_NEXT_BOOK_LAUNCH update="<<u<<" record="<<record<<" pos="<<p[0]<<','<<p[1]<<','<<p[2]<<" book="<<q[0]<<','<<q[1]<<','<<q[2]<<" source_fields_forced=0\n";
                        }
                        if(book_launch_)goal=to;else if(aligned)book_wait=true;
                    }
                    const auto& pool=w->actor_pools()->normal;const auto at=std::size_t(player.slot-pool.base);
                    if(!callback_bytes_known(pool.bytes,pool.byte_known,at+0xee,2))throw std::runtime_error("DADA actual floor contact unavailable");
                    const auto floorType=callback_read(pool.bytes,at+0xee,2);
                    unsigned support=65535;
                    if((floorType&3)==2){if(!callback_bytes_known(pool.bytes,pool.byte_known,at+0xf0,2))throw std::runtime_error("DADA dynamic support unknown");support=callback_read(pool.bytes,at+0xf0,2);}
                    bool book_support=false;unsigned support_record=0;
                    if((floorType&3)==2){
                        const auto slot=pool.base+support*pool.stride;
                        const auto member=std::find_if(order.normal.begin(),order.normal.end(),[&](const auto& a){return a.slot==slot;});
                        NativeActorVmSnapshot child;
                        if(member!=order.normal.end()&&w->snapshot_actor_vm(gam,member->record_index,child,error)&&
                           child.entry.script_index==23&&child.state.local_count==0&&child.script_words.size()==207&&child.script_words[204]==0xe9&&
                           callback_bytes_known(pool.bytes,pool.byte_known,std::size_t(child.slot-pool.base)+0xd8,4)&&
                           callback_read(pool.bytes,std::size_t(child.slot-pool.base)+0xd8,4)==book.slot){book_support=true;support_record=member->record_index;}
                    }
                    if(!callback_bytes_known(pool.bytes,pool.byte_known,at+0xe8,4))throw std::runtime_error("DADA current floor unavailable");
                    const auto floor=std::int32_t(callback_read(pool.bytes,at+0xe8,4));
                    // Release direction above the destination surface. Ballistic motion
                    // retains its takeoff velocity; the lower-book approach
                    // additionally uses the ordinary Shift walk modifier.
                    if(book_support)book_wait=true;
                    if(book_support&&std::abs(p[1]-floor)<200&&g->values[16]<=0){
                        std::cout<<"PC_MAIN_DADA_BOOK_LANDED update="<<u<<" record="<<record<<" collision_child="<<support_record<<" support="<<support<<" floor="<<floor<<" source_fields_forced=0\n";++book_step_;book_launch_=false;mask_=0;
                    }
                    if(book_trace_)book_trace_<<u<<','<<book_step_<<','<<p[0]<<','<<p[1]<<','<<p[2]<<','<<record<<','<<q[0]<<','<<q[1]<<','<<q[2]<<','<<book_launch_<<','<<floorType<<','<<support<<','<<g->values[16]<<','<<mask_<<'\n';
                }else if(book_step_>=4){
                    NativeActorVmSnapshot door;if(!w->snapshot_actor_vm(gam,162,door,error)||door.entry.script_index!=55||door.state.locals[4]!=24*4096)throw std::runtime_error("DADA north original door162 absent: "+error);
                    goal={door.state.locals[15],door.state.locals[16]};
                    if(p[0]>=door.state.locals[17]&&p[0]<=door.state.locals[19]&&p[2]>=door.state.locals[18]&&p[2]<=door.state.locals[20]){
                        std::int32_t signal=0;if(!read_native_actor_signal_word(*w->actor_pools(),door.slot,signal,0x160))throw std::runtime_error("DADA north actual door lock unknown");
                        if(signal&0x1000)throw std::runtime_error("DADA north door remains source locked");
                        const auto angle=std::uint32_t(player.state.rotation_words[1]-door.state.rotation_words[1])&0xffffffu;
                        if(std::min(angle,0x1000000u-angle)<=0x400000u)goal={door.state.position_q12[0],door.state.position_q12[2]};
                        else{mask_=u%45<2?1u<<4:0;trace_<<u<<','<<p[0]<<','<<p[1]<<','<<p[2]<<",0,"<<mask_<<",0,"<<teacher.state.cursor<<','<<g->values[82]<<",0,0,0,0,"<<learned<<','<<p93<<','<<health<<'\n';trace_.flush();return mask_;}
                    }
                }
                navigation_.reset_route_steering();mask_=navigation_.steer_route_input(p,goal,pad->pad.camera_yaw,u);
                if(book_wait)mask_=0;
                if(book_step_==2&&(mask_&15u))mask_|=1u<<8;
            }
        }
        else if(u>=120&&walking&&!locked&&pad&&pad->pad_known&&upper_start_&&!class_arrived_){
            NativeActorVmSnapshot door;if(!w->snapshot_actor_vm(gam,149,door,error)||door.entry.script_index!=55||door.state.locals[4]!=16*4096)throw std::runtime_error("Original DADALessonDoor149 absent: "+error);
            static constexpr std::array<std::int32_t,2> hall[]={{{45056,27443}},{{40192,27392}},{{31488,27392}},{{31488,25344}},{{26624,25344}},{{22528,27392}},{{18432,27392}},{{12288,27392}}};
            if(hall_step_<std::size(hall)&&std::hypot(double(p[0])-hall[hall_step_][0],double(p[2])-hall[hall_step_][1])<300){++hall_step_;navigation_.reset_route_steering();}
            const auto goal=hall_step_<std::size(hall)?hall[hall_step_]:std::array<std::int32_t,2>{{door.state.locals[15],door.state.locals[16]}};
            if(std::hypot(double(p[0])-goal[0],double(p[2])-goal[1])<1200)navigation_.reset_route_steering();
            mask_=navigation_.steer_route_input(p,goal,pad->pad.camera_yaw,u);
            if(hall_step_>=std::size(hall)&&p[0]>=door.state.locals[17]&&p[0]<=door.state.locals[19]&&p[2]>=door.state.locals[18]&&p[2]<=door.state.locals[20]){
                std::int32_t signal=0;if(!read_native_actor_signal_word(*w->actor_pools(),door.slot,signal,0x160))throw std::runtime_error("DADA entry actual door lock unknown");
                if(signal&0x1000)throw std::runtime_error("DADA entry remains source locked");
                const auto angle=std::uint32_t(player.state.rotation_words[1]-door.state.rotation_words[1])&0xFFFFFFu;
                if(std::min(angle,0x1000000u-angle)<=0x400000u){navigation_.reset_route_steering();mask_=navigation_.steer_route_input(p,{door.state.position_q12[0],door.state.position_q12[2]},pad->pad.camera_yaw,u);}
                else{mask_=u%45<2?1u<<4:0;if(mask_&&!class_door_press_){class_door_press_=u;std::cout<<"PC_MAIN_DADA_CLASSROOM_DOOR_USE update="<<u<<" actual_door149=1 source_fields_forced=0\n";}}
            }
        }
        else if(u>=120&&walking&&!locked&&pad&&pad->pad_known){
            const std::array<std::int32_t,2> goal=warp_?std::array<std::int32_t,2>{83968,30000}:std::array<std::int32_t,2>{6144,67584};
            const double distance=std::hypot(double(p[0])-goal[0],double(p[2])-goal[1]);if(distance<1200)navigation_.reset_route_steering();
            mask_=navigation_.steer_route_input(p,goal,pad->pad.camera_yaw,u);if(distance<900&&speed>50)mask_=0;
            if(!warp_&&p[0]>=4916&&p[0]<=6963&&p[2]>=66356&&p[2]<=68812)mask_=u%45<2?1u<<4:0;
            if(warp_&&distance<1000)mask_=u%45<2?1u<<4:0;
        }
        if(found){
            unsigned parent_record=0;NativeActorVmSnapshot parent;
            const auto& pool=w->actor_pools()->normal;const auto link=std::size_t(learner.slot-pool.base)+0xd8;
            if(!callback_bytes_known(pool.bytes,pool.byte_known,link,4))throw std::runtime_error("DADA learner original parent unknown");
            const auto parent_slot=callback_read(pool.bytes,link,4);const auto member=std::find_if(order.normal.begin(),order.normal.end(),[&](const auto& a){return a.slot==parent_slot;});
            if(member==order.normal.end()||!w->snapshot_actor_vm(gam,member->record_index,parent,error)||parent.state.local_count<26)throw std::runtime_error("DADA learner current parent unavailable: "+error);
            parent_record=member->record_index;
            learning_trace_<<u<<','<<record<<','<<learner.state.cursor<<','<<parent_record<<','<<parent.state.locals[4]<<','<<parent.state.locals[15]<<','<<parent.state.locals[25]<<','<<mask_;
            if(!pad||!pad->known)throw std::runtime_error("DADA learning actual input snapshot unavailable");
            learning_trace_<<','<<pad->held<<','<<pad->pressed<<','<<pad->batch_index<<','<<pad->ordinal;
            for(unsigned i=0;i<47;++i){learning_trace_<<','<<learner.state.locals[i];}
            learning_trace_<<'\n';learning_trace_.flush();
        }
        if(u%60==0)std::cout<<"PC_MAIN_DADA_PROGRESS update="<<u<<" pos="<<p[0]<<','<<p[1]<<','<<p[2]<<" locked="<<locked<<" teacher="<<teacher.state.cursor<<" learner="<<found<<" source102="<<learned<<" source_fields_forced=0\n";
        trace_<<u<<','<<p[0]<<','<<p[1]<<','<<p[2]<<','<<locked<<','<<mask_<<','<<bool(warp_)<<','<<teacher.state.cursor<<','<<g->values[82]<<','<<found<<','<<learner.state.cursor<<','<<symbol<<','<<window<<','<<learned<<','<<p93<<','<<health<<'\n';trace_.flush();
        if(std::int32_t(health)<=4096)throw std::runtime_error("DADA actual health low; retain source state");
        if(u>10000)throw std::runtime_error("Original DADA input budget reached; retain source state");
        return mask_;
    }
};
}
