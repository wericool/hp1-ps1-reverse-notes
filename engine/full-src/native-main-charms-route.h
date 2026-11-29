#pragma once
#include "native-main-library-check.h"
#include <fstream>
#include "native-main-charms-cast.h"
#include <memory>
namespace hp1native {
// Input-only route through original Door4/script44. Its local3==0 keeps the
// transition inside M004; original waypoint5/F6 owns the destination pose.
class NativeMainCharmsRoute {
    NativeMainLibraryCheck navigation_;
    std::optional<std::uint64_t> last_,arrival_,pressed_,hop_,choice_press_;
    unsigned mask_=0,step_=0,attempts_=0;
    unsigned goal_=0,phase_=0;
    std::uint64_t settle_until_=0,next_report_=0;
    unsigned falls_=0;
    bool learn_=false,learning_seen_=false,learning_pressed_=false;
    bool practice_=false,demo_=false;
    std::unique_ptr<NativeMainCharmsCast> cast_;
    std::optional<std::uint64_t> learned_,practice_arrival_,demo_done_;
    std::ofstream learning_trace_,practice_trace_;
    inline static constexpr std::array<std::array<std::int32_t,2>,3> path_{{
        {{77824,75776}},{{80896,75776}},{{83968,75776}}}};
    // Original AppearingPlatforms actor2 and its waypoint1..3 chain. Walking
    // along the floor cannot reach the raised end of this hall.
    inline static constexpr std::array<std::array<std::int32_t,2>,8> hall_path_{{
        {{97000,18432}},{{100352,18432}},{{104448,18432}},{{108544,18432}},
        {{112640,18432}},{{116736,18432}},{{122880,18432}},{{124928,18432}}}};
    inline static constexpr std::array<std::int32_t,8> hall_height_{{0,6300,7300,8300,9300,9000,9000,9000}};
    // Second AppearingPlatforms actor6 has a zigzag waypoint7..13 chain.
    inline static constexpr std::array<std::array<std::int32_t,2>,13> class_path_{{
        {{91000,53248}},{{94208,53248}},{{98304,53248}},{{98304,57344}},
        {{102400,57344}},{{102400,53248}},{{106496,53248}},{{106496,57344}},
        {{110592,57344}},{{114688,57344}},{{116736,55296}},{{122000,55296}},{{124797,55294}}}};
    inline static constexpr std::array<std::int32_t,13> class_height_{{0,6300,7300,7800,8300,8800,9300,9800,10300,9000,9000,9000,9000}};
    unsigned practice_input(const NativePcSession& session,const std::filesystem::path& gam,const NativeActorVmSnapshot& player){
        const auto update=session.completed_frames();const auto* world=session.world();std::string error;
        if(cast_&&demo_done_)return cast_->input(session,gam,player);
        NativeActorVmSnapshot teacher,room;
        if(!world->snapshot_actor_vm(gam,35,teacher,error)||teacher.entry.script_index!=16||
           !world->snapshot_actor_vm(gam,27,room,error)||room.entry.script_index!=10)
            throw std::runtime_error("Original Charms practical actors unavailable: "+error);
        const auto& p=player.state.position_q12;const auto& t=teacher.state.position_q12;const auto* g=world->actor_globals();
        practice_trace_<<update<<','<<teacher.state.cursor<<','<<t[0]<<','<<t[1]<<','<<t[2]<<','<<p[0]<<','<<p[1]<<','<<p[2]<<','<<g->values[4]<<','<<g->values[12]<<','<<g->script_frame_counter<<','<<room.state.cursor;
        for(unsigned i=0;i<room.state.local_count;++i)practice_trace_<<','<<room.state.locals[i];
        practice_trace_<<'\n';if(!practice_trace_)throw std::runtime_error("Charms practice trace write failed");
        if(!practice_arrival_&&std::hypot(double(p[0])-30852,double(p[2])-32252)<2500&&std::abs(std::int64_t(p[1])-13312)<3000&&world->source_visibility()->camera_present){
            practice_arrival_=update;std::cout<<"PC_MAIN_CHARMS_PRACTICE_ARRIVAL update="<<update<<" original_waypoint=83 source_fields_forced=0\n";
        }
        if(demo_&&practice_arrival_&&!demo_done_&&room.state.locals[23]==4096&&room.script_words.size()>9&&room.script_words[9]>=18432){
            demo_done_=update;std::cout<<"PC_MAIN_CHARMS_DEMO_DONE update="<<update<<" room=27 room_local23="<<room.state.locals[23]<<" shared_stage="<<room.script_words[9]<<" source_fields_forced=0\n";}
        if(update>*learned_+(demo_?8000u:4000u))throw std::runtime_error("Original Charms post-learning sequence did not finish within source wait budget");
        return 0;
    }
    unsigned learning_input(const NativePcSession& session,const std::filesystem::path& gam,
        const NativeActorUpdateOrder& order,const NativeActorVmSnapshot& player,bool locked){
        const auto update=session.completed_frames();const auto* world=session.world();std::string error;
        bool learned=false;if(!world->gameplay_progress()||!hp1_native::gameplay::progress_bit(*world->gameplay_progress(),100,learned))
            throw std::runtime_error("Charms learning actual source bit100 unavailable");
        if(learned&&!learned_){
            if(!learning_seen_)throw std::runtime_error("Charms bit100 changed without observing the actual learning actor");
            learned_=update;std::cout<<"PC_MAIN_CHARMS_LEARNED update="<<update<<" source_bit100=1 source_fields_forced=0\n";
        }
        if(learned_)return practice_?practice_input(session,gam,player):0;
        NativeActorVmSnapshot teacher,learner;bool found=false;unsigned record=0;
        if(!world->snapshot_actor_vm(gam,35,teacher,error)||teacher.entry.script_index!=16)
            throw std::runtime_error("Charms source teacher unavailable: "+error);
        for(const auto& member:order.normal){
            NativeActorVmSnapshot candidate;if(!world->snapshot_actor_vm(gam,member.record_index,candidate,error))continue;
            if(candidate.entry.script_index==31&&candidate.state.local_count==47&&candidate.script_words.size()==4201&&candidate.script_words[2975]==0xe5&&candidate.script_words[4200]==0xb3){
                if(found)throw std::runtime_error("Charms learning actor ambiguous");
                learner=std::move(candidate);record=member.record_index;found=true;
            }
        }
        const auto g82=world->actor_globals()->values[82];const auto& p=player.state.position_q12;
        const auto symbol=found?learner.state.locals[13]>>12:0;
        const bool window=found&&std::int64_t(learner.state.locals[8])>std::int64_t(learner.state.locals[7])-learner.state.locals[15]-0x4000;
        learning_trace_<<update<<','<<teacher.state.cursor<<','<<g82<<','<<p[0]<<','<<p[1]<<','<<p[2]<<','<<found<<','<<record<<','<<(found?learner.state.cursor:0)<<','<<symbol<<','<<window;
        for(unsigned i:{7u,8u,15u,24u,26u,29u,30u,31u})learning_trace_<<','<<(found?learner.state.locals[i]:0);
        learning_trace_<<'\n';if(!learning_trace_)throw std::runtime_error("Charms learning trace write failed");
        if(found){
            if(!learning_seen_){learning_seen_=true;std::cout<<"PC_MAIN_CHARMS_LEARNING_STARTED update="<<update<<" record="<<record<<" cursor="<<learner.state.cursor<<" ordinary_input_only=1\n";}
            if(learning_pressed_){learning_pressed_=false;return 0;}
            if(symbol>=1&&symbol<=4&&window){constexpr std::array<unsigned,4> masks{{1u<<6,1u<<7,1u<<4,1u<<5}};
                learning_pressed_=true;return masks[std::size_t(symbol-1)];}
            return 0;
        }
        if(update>*arrival_+7000)throw std::runtime_error("Original Charms learning did not complete within input budget");
        if(!locked&&g82==-4096&&world->primary_input()&&world->primary_input()->pad_known&&
           (std::abs(std::int64_t(p[0])-16448)>=24576||std::abs(std::int64_t(p[2])-57408)>=24576))
            return navigation_.steer_route_input(p,{15000,60000},world->primary_input()->pad.camera_yaw,update);
        return 0;
    }
public:
    explicit NativeMainCharmsRoute(unsigned goal=0,bool learn=false,const std::filesystem::path& output={},bool practice=false,bool demo=false,bool cast=false,bool post_cast=false):goal_(goal),learn_(learn),practice_(practice),demo_(demo){
        if(cast)cast_=std::make_unique<NativeMainCharmsCast>(output,post_cast);
        if(learn_){learning_trace_.open(output/"charms-learning.csv");if(!learning_trace_)throw std::runtime_error("Charms learning trace open failed");
            learning_trace_<<"update,teacher_cursor,g82,x,y,z,found,record,cursor,symbol,window,l7,l8,l15,l24,l26,l29,l30,l31\n";}
        if(practice_){practice_trace_.open(output/"charms-practice.csv");if(!practice_trace_)throw std::runtime_error("Charms practice trace open failed");
            practice_trace_<<"update,teacher_cursor,teacher_x,teacher_y,teacher_z,x,y,z,g4,g12,script_frames,room_cursor,room_locals...\n";}
    }
    bool done()const noexcept{return cast_?cast_->done():demo_?demo_done_&&last_&&*last_>=*demo_done_+90:practice_?practice_arrival_&&last_&&*last_>=*practice_arrival_+90:learn_?learned_&&last_&&*last_>=*learned_+90:arrival_&&last_&&*last_>=*arrival_+90;}
    unsigned input(const NativePcSession& session,const std::filesystem::path& gam){
        const auto update=session.completed_frames();if(last_==update)return mask_;last_=update;mask_=0;
        if(!update||done())return 0;
        const auto* world=session.world();std::string error;NativeActorUpdateOrder order;
        if(world&&world->entry()&&world->entry()->filename=="T1L1M001.WAD"&&cast_&&cast_->follows()&&cast_->placed())return mask_=cast_->destination_input(session,gam);
        if(!world||!world->entry()||world->entry()->filename!="T1L1M004.WAD"||session.scene_activations()!=0||
           !world->snapshot_actor_update_order(order,error))throw std::runtime_error("Charms route requires actual loaded M004: "+error);
        const auto primary=world->actor_pools()->shared_words[9][1];
        const auto member=std::find_if(order.normal.begin(),order.normal.end(),[&](const auto& m){return m.slot==primary;});NativeActorVmSnapshot player;
        if(!primary||member==order.normal.end()||!world->snapshot_actor_vm(gam,member->record_index,player,error))throw std::runtime_error("Charms route actual player unavailable: "+error);
        const auto* g=world->actor_globals();const auto* text=world->dialogue_window();const auto* pad=world->primary_input();const auto& p=player.state.position_q12;
        const bool locked=g->values[4]||g->values[12]||g->script_frame_counter||player.state.locals[63]||text->active;
        if(update>=next_report_){next_report_=update+30;std::cout<<"PC_MAIN_CHARMS_ROUTE_PROGRESS update="<<update<<" phase="<<phase_<<" step="<<step_<<" pos="<<p[0]<<','<<p[1]<<','<<p[2]<<" locked="<<locked<<" text_owner="<<text->owner_ctx<<" movement="<<player.state.locals[12]<<" choice="<<text->choice<<" selected="<<unsigned(text->choice_index)<<" close="<<text->close_flag<<" text_timer="<<text->timer<<'\n';}
        if(text->active&&text->choice&&text->delay_5c9==0){
            if(!choice_press_||update>*choice_press_+30){choice_press_=update;
                std::cout<<"PC_MAIN_CHARMS_CHOICE_CONFIRM update="<<update<<" selected="<<unsigned(text->choice_index)<<" ordinary_square=1\n";return mask_=1u<<4;}
            return 0;
        }
        // The raw player spawn is near waypoint5 before the incoming-door
        // script restores selector8. Do not mistake that startup for a portal.
        const std::array<std::int32_t,2> destination=phase_==2?std::array<std::int32_t,2>{{13058,65019}}:phase_==1?std::array<std::int32_t,2>{{88064,55296}}:std::array<std::int32_t,2>{{92160,18432}};
        const auto height=phase_==2?13312:5120;
        if(update>=120&&step_>0&&!arrival_&&std::hypot(double(p[0])-destination[0],double(p[2])-destination[1])<2500&&std::abs(std::int64_t(p[1])-height)<2000){
            std::cout<<"PC_MAIN_CHARMS_PORTAL_ARRIVAL update="<<update<<" original_waypoint="<<(phase_==2?128:phase_==1?20:5)<<" same_scene=1 source_fields_forced=0\n";
            if(phase_==goal_)arrival_=update;
            else{++phase_;step_=attempts_=0;pressed_.reset();hop_.reset();settle_until_=update+90;navigation_.reset_route_steering();return 0;}
        }
        if(arrival_)return learn_?mask_=learning_input(session,gam,order,player,locked):0;
        if(update>4500)throw std::runtime_error("Original M004 internal door not reached within ordinary input budget");
        if(update<120||update<settle_until_||locked||!pad||!pad->pad_known)return 0;
        if(phase_&&step_>1&&p[1]<5800){
            if(++falls_>4)throw std::runtime_error("M004 ordinary platform input fell repeatedly; source world left intact");
            std::cout<<"PC_MAIN_CHARMS_PLATFORM_RETRY update="<<update<<" phase="<<phase_<<" old_step="<<step_<<" ordinary_input_only=1\n";
            step_=0;hop_.reset();navigation_.reset_route_steering();return 0;
        }
        const auto count=phase_==2?class_path_.size():phase_==1?hall_path_.size():path_.size();
        if(step_<count){
            const auto& target=phase_==2?class_path_[step_]:phase_==1?hall_path_[step_]:path_[step_];
            const bool jump=(phase_==1&&step_>=1&&step_<=5)||(phase_==2&&step_>=1&&step_<=9);
            const bool landing=jump&&!((phase_==1&&step_==5)||(phase_==2&&step_==9));
            const auto height=phase_==2?class_height_[step_]:phase_==1?hall_height_[step_]:0;
            const auto distance=std::hypot(double(p[0])-target[0],double(p[2])-target[1]);
            const bool standing=player.state.locals[12]==4096||player.state.locals[12]==8192;
            if(distance<300&&p[1]>=height){
                if(landing&&!standing)return 0;
                ++step_;hop_.reset();navigation_.reset_route_steering();if(landing)settle_until_=update+18;return 0;}
            if(jump&&!hop_){if(!standing)return 0;hop_=update;}
            if(phase_){
                constexpr std::array<unsigned,8> directions{{1,3,2,6,4,12,8,9}};
                const auto desired=std::atan2(double(target[0])-p[0],double(target[1])-p[2])*4096/6.283185307179586;
                const auto direction=std::int32_t(std::lround((desired-pad->pad.camera_yaw)/512.0));
                mask_=directions[unsigned(direction)&7u];
            }else mask_=navigation_.steer_route_input(p,target,pad->pad.camera_yaw,update);
            if(jump&&hop_&&(update-*hop_)%40<4)mask_|=1u<<5;
            return mask_;
        }
        if(attempts_<3&&(!pressed_||update>*pressed_+150)){pressed_=update;++attempts_;
            std::cout<<"PC_MAIN_CHARMS_ROUTE_INTERACT update="<<update<<" ordinary_square=1\n";return mask_=1u<<4;}
        return 0;
    }
};
}
