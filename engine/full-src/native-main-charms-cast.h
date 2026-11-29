#pragma once
#include "native-main-library-check.h"
#include "native-actor-contact-halves.h"
#include <fstream>
namespace hp1native {
// Ordinary input only. Harry19 selects a spell from the real G59 target;
// skull9 consumes Cross for height, pad direction for XZ and Triangle to drop.
class NativeMainCharmsCast {
    NativeMainLibraryCheck navigation_;
    std::ofstream trace_,events_,post_trace_,destination_trace_;
    std::optional<std::uint64_t> start_,last_,casting_,hover_,released_,completed_;
    std::uint64_t history_after_=0;
    unsigned phase_=0,attempts_=0;
    std::uint32_t door_slot_=0,door_record_=UINT32_MAX;
    std::int32_t baseline_y_=0,max_y_=0;
    bool bound_=false,follow_=false;
    std::optional<std::uint64_t> control_returned_;
public:
    explicit NativeMainCharmsCast(const std::filesystem::path& output,bool follow=false):trace_(output/"charms-cast.csv"),events_(output/"charms-cast-events.csv"),follow_(follow){
        if(follow_){destination_trace_.open(output/"charms-destination.csv");
            destination_trace_<<"update,scene_frames,record,x,y,z,g4,g12,script_frames,player_l63,text_active\n";
            post_trace_.open(output/"charms-post-cast.csv");if(!post_trace_||!destination_trace_)throw std::runtime_error("Charms post-cast trace open failed");
            post_trace_<<"update,x,y,z,g4,g12,script_frames,player_l63,text_active,text_owner,choice,close,room_live,room_cursor,room_l23,room_l24,room_l25\n";}
        if(!trace_||!events_)throw std::runtime_error("Charms cast trace open failed");
        events_<<"update,sequence,word,opcode,trigger_calls,trigger_increments\n";
        trace_<<"update,phase,x,y,z,player_yaw,g59,g59_slot,skull_x,skull_y,skull_z,skull_cursor,skull_l5,skull_signal,controller_live,controller_cursor,controller_l5,door_record,door_signal,desired\n";
    }
    bool follows()const noexcept{return follow_;}
    bool placed()const noexcept{return completed_.has_value();}
    unsigned destination_input(const NativePcSession& session,const std::filesystem::path& gam){
        const auto update=session.completed_frames();last_=update;const auto* world=session.world();std::string error;
        if(!follow_||!completed_||!world||!world->entry()||world->entry()->filename!="T1L1M001.WAD"||session.scene_activations()!=1)throw std::runtime_error("Post-Charms destination lacks original placed-skull M001 transition");
        NativeActorUpdateOrder order;if(!world->snapshot_actor_update_order(order,error))throw std::runtime_error(error);
        const auto primary=world->actor_pools()->shared_words[9][1];const auto member=std::find_if(order.normal.begin(),order.normal.end(),[&](const auto& a){return a.slot==primary;});NativeActorVmSnapshot player;
        if(!primary||member==order.normal.end()||!world->snapshot_actor_vm(gam,member->record_index,player,error))throw std::runtime_error("Actual post-Charms M001 player unavailable: "+error);
        const auto* g=world->actor_globals();const auto* text=world->dialogue_window();const auto& p=player.state.position_q12;
        destination_trace_<<update<<','<<session.scene_completed_frames()<<','<<member->record_index<<','<<p[0]<<','<<p[1]<<','<<p[2]<<','<<g->values[4]<<','<<g->values[12]<<','<<g->script_frame_counter<<','<<player.state.locals[63]<<','<<text->active<<'\n';
        if(!destination_trace_)throw std::runtime_error("Post-Charms destination trace write failed");
        const bool locked=g->values[4]||g->values[12]||g->script_frame_counter||player.state.locals[63]||text->active;
        if(!control_returned_&&!locked&&session.scene_completed_frames()>=30&&world->source_visibility()->camera_present){bool placed=false;
            if(!world->gameplay_progress()||!hp1_native::gameplay::progress_bit(*world->gameplay_progress(),546,placed)||!placed)throw std::runtime_error("Post-Charms destination lost actual546 progress");
            control_returned_=update;std::cout<<"PC_MAIN_CHARMS_HUB_RETURN update="<<update<<" scene_frames="<<session.scene_completed_frames()<<" source546=1 player="<<member->record_index<<" source_fields_forced=0\n";
        }
        if(update>*completed_+2500&&!control_returned_)throw std::runtime_error("Original post-Charms M001 has not returned control within source wait budget");
        return 0;
    }
    bool done()const noexcept{return follow_?control_returned_&&last_&&*last_>=*control_returned_+90:completed_&&last_&&*last_>=*completed_+90;}
    unsigned input(const NativePcSession& session,const std::filesystem::path& gam,const NativeActorVmSnapshot& player){
        const auto update=session.completed_frames();last_=update;if(done())return 0;
        const auto* world=session.world();const auto* g=world->actor_globals();const auto* pad=world->primary_input();std::string error;
        if(completed_&&follow_){
            const auto* text=world->dialogue_window();NativeActorVmSnapshot room;const bool room_live=world->snapshot_actor_vm(gam,27,room,error)&&room.entry.script_index==10&&room.state.local_count>25;
            const auto& p=player.state.position_q12;
            post_trace_<<update<<','<<p[0]<<','<<p[1]<<','<<p[2]<<','<<g->values[4]<<','<<g->values[12]<<','<<g->script_frame_counter<<','<<player.state.locals[63]<<','<<text->active<<','<<text->owner_ctx<<','<<text->choice<<','<<text->close_flag<<','<<room_live<<','<<(room_live?room.state.cursor:0);
            for(unsigned i:{23u,24u,25u})post_trace_<<','<<(room_live?room.state.locals[i]:0);
            post_trace_<<'\n';if(!post_trace_)throw std::runtime_error("Charms post-cast trace write failed");
            const bool locked=g->values[4]||g->values[12]||g->script_frame_counter||player.state.locals[63]||text->active;
            if(!control_returned_&&!locked&&update>*completed_+30){bool placed=false;
                if(!world->gameplay_progress()||!hp1_native::gameplay::progress_bit(*world->gameplay_progress(),546,placed)||!placed)throw std::runtime_error("Post-placement source flag546 unavailable");
                control_returned_=update;std::cout<<"PC_MAIN_CHARMS_POST_CAST_CONTROL update="<<update<<" source546=1 pos="<<p[0]<<','<<p[1]<<','<<p[2]<<" source_fields_forced=0\n";
            }
            if(update>*completed_+2500&&!control_returned_)throw std::runtime_error("Original post-placement response has not returned control within its source wait budget");
            return 0;
        }
        NativeActorVmSnapshot skull,controller;
        if(!world->snapshot_actor_vm(gam,29,skull,error)||skull.entry.script_index!=9||skull.state.local_count<45)
            throw std::runtime_error("Actual CharmingSkull29 unavailable: "+error);
        const bool controller_live=world->snapshot_actor_vm(gam,26,controller,error)&&controller.entry.script_index==9;
        const auto& p=player.state.position_q12;const auto& s=skull.state.position_q12;
        if(!start_){start_=update;baseline_y_=max_y_=s[1];}
        if(!bound_){
            if(!controller_live||controller.state.local_kind[1]!=hp1_native::gameplay::ValueKind::ActorReference||
               controller.state.local_kind[3]!=hp1_native::gameplay::ValueKind::ActorReference)
                throw std::runtime_error("Skull controller actual door/skull references unavailable");
            std::uint32_t skull_slot=0;
            if(!world->snapshot_actor_reference(controller.state.locals[1],controller.state.local_script[1],door_slot_,error)||
               !world->snapshot_actor_reference(controller.state.locals[3],controller.state.local_script[3],skull_slot,error)||skull_slot!=skull.slot)
                throw std::runtime_error("Skull controller target identity differs: "+error);
            NativeActorUpdateOrder order;if(!world->snapshot_actor_update_order(order,error))throw std::runtime_error(error);
            const auto door=std::find_if(order.normal.begin(),order.normal.end(),[&](const auto& a){return a.slot==door_slot_;});
            if(door==order.normal.end())throw std::runtime_error("Skull controller target door lacks live membership");
            door_record_=door->record_index;bound_=true;const auto* initial_history=world->actor_quanta();history_after_=initial_history->empty()?0:initial_history->back().sequence;
            std::cout<<"PC_MAIN_CHARMS_CAST_BOUND update="<<update<<" skull=29 controller=26 door_record="<<door_record_<<" door_slot="<<door_slot_<<" source_fields_forced=0\n";
        }
        const auto* history=world->actor_quanta();
        for(auto item=std::upper_bound(history->begin(),history->end(),history_after_,[](std::uint64_t sequence,const auto& q){return sequence<q.sequence;});item!=history->end();++item){const auto& q=*item;history_after_=q.sequence;
            if(q.record_index==26){events_<<update<<','<<q.sequence<<','<<q.result.instruction_word<<','<<q.result.opcode<<','<<q.trigger_event_calls<<','<<q.trigger_event_increments<<'\n';
                if(!events_)throw std::runtime_error("Charms controller event history write failed");
                if(q.trigger_event_calls)std::cout<<"PC_MAIN_CHARMS_CONTROLLER_NOTIFY update="<<update<<" word="<<q.result.instruction_word<<" calls="<<q.trigger_event_calls<<" increments="<<q.trigger_event_increments<<'\n';}
            if(q.record_index==26&&q.trigger_event_calls>=2&&q.result.instruction_word>=1243&&q.result.instruction_word<=1256){
                std::cout<<"PC_MAIN_CHARMS_CONTROLLER_OPEN_EVENT update="<<update<<" sequence="<<q.sequence<<" word="<<q.result.instruction_word<<" calls="<<q.trigger_event_calls<<" increments="<<q.trigger_event_increments<<'\n';
                if(hover_&&released_&&q.trigger_event_increments>=2&&!completed_){completed_=update;
                    std::cout<<"PC_MAIN_CHARMS_PLAYER_CAST_DONE update="<<update<<" max_skull_y="<<max_y_<<" door_record="<<door_record_<<" source_fields_forced=0\n";}
            }
        }
        max_y_=std::max(max_y_,s[1]);
        std::uint32_t target=0;if(g->value_kind[59]==hp1_native::gameplay::ValueKind::ActorReference)
            world->snapshot_actor_reference(g->values[59],g->value_origin[59],target,error);
        std::int32_t skull_signal=0,door_signal=0;
        if(!read_native_actor_signal_word(*world->actor_pools(),skull.slot,skull_signal,0x160)||
           !read_native_actor_signal_word(*world->actor_pools(),door_slot_,door_signal,0x160))throw std::runtime_error("Skull/door actual signal160 unavailable");
        unsigned desired=0;
        const bool locked=g->values[4]||g->values[12]||g->script_frame_counter||player.state.locals[63]||world->dialogue_window()->active;
        if(!completed_&&pad&&pad->pad_known){
            if(!casting_&&skull.state.locals[5]>0){casting_=update;phase_=2;
                std::cout<<"PC_MAIN_CHARMS_PLAYER_CAST_STARTED update="<<update<<" actual_target_slot="<<target<<" skull_l5="<<skull.state.locals[5]<<" source_fields_forced=0\n";}
            if(casting_){
                if(!controller_live&&!completed_)throw std::runtime_error("Skull controller left before qualified open-event receipt");
                if(!released_){
                    const auto& goal=controller.state.position_q12;const auto distance=std::hypot(double(s[0])-goal[0],double(s[2])-goal[2]);
                    if(distance<600&&s[1]>goal[1]+200&&skull.state.locals[19]==4096){hover_=released_=update;desired=1u<<7;phase_=3;
                        std::cout<<"PC_MAIN_CHARMS_SKULL_DROP update="<<update<<" pos="<<s[0]<<','<<s[1]<<','<<s[2]<<" holder="<<goal[0]<<','<<goal[1]<<','<<goal[2]<<" ordinary_triangle=1\n";
                    }else{
                        if(distance>250){constexpr std::array<unsigned,8> directions{{1,3,2,6,4,12,8,9}};
                            const auto angle=std::atan2(double(goal[0])-s[0],double(goal[2])-s[2])*4096/6.283185307179586;
                            const auto direction=std::int32_t(std::lround((angle-pad->pad.camera_yaw)/512.0));desired=directions[unsigned(direction)&7u];}
                        if(s[1]<goal[1]+600)desired|=1u<<5;
                    }
                }else if(update>*released_+30&&skull.state.locals[5]>0&&(update-*released_)%32<2)desired=1u<<7;
                if(released_&&update>*released_+300&&!completed_)throw std::runtime_error("Original skull release did not produce the qualified controller open event");
            }else if(!locked){
                const std::array<std::int32_t,2> approach{{29900,25500}};
                const auto distance=std::hypot(double(p[0])-approach[0],double(p[2])-approach[1]);
                if(phase_==0&&distance<400){phase_=1;navigation_.reset_route_steering();}
                if(phase_==0)desired=navigation_.steer_route_input(p,approach,pad->pad.camera_yaw,update);
                else if(target==skull.slot)desired=1u<<5;
                else desired=navigation_.steer_route_input(p,{s[0],s[2]},pad->pad.camera_yaw,update);
            }
        }
        trace_<<update<<','<<phase_<<','<<p[0]<<','<<p[1]<<','<<p[2]<<','<<((player.state.rotation_words[1]>>12)&4095)<<','<<g->values[59]<<','<<target<<','<<s[0]<<','<<s[1]<<','<<s[2]<<','<<skull.state.cursor<<','<<skull.state.locals[5]<<','<<skull_signal<<','<<controller_live<<','<<(controller_live?controller.state.cursor:0)<<','<<(controller_live?controller.state.locals[5]:0)<<','<<door_record_<<','<<door_signal<<','<<desired<<'\n';
        if(!trace_)throw std::runtime_error("Charms cast trace write failed");
        if(update>*start_+2000&&!completed_)throw std::runtime_error("Original player skull puzzle did not finish within ordinary input budget");
        return desired;
    }
};
}
