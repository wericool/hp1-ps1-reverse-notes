#pragma once
#include "native-main-library-check.h"
#include <iostream>
namespace hp1native {
// Ordinary input caller for the real post-books M002 save. Observes original
// NPC42/script12; it never writes actor/progress/camera or dialogue state.
class NativeMainLibraryReturnCheck {
    NativeMainLibraryCheck navigation_;
    std::optional<std::uint64_t> last_,pressed_,dialogue_start_,completed_;
    unsigned mask_=0,step_=0,attempts_=0;
    bool initialized_=false;
    bool continue_gate_=false;
    bool continue_exit_=false;
    std::optional<std::uint64_t> gate_start_,cast_start_,gate_opened_,portal_arrival_;
    std::uint64_t cast_wait_=0;
    unsigned gate_step_=0,casts_=0;std::uint16_t gate_slot_=0;
    std::optional<std::uint64_t> exit_arrival_;
    inline static constexpr std::array<std::array<std::int32_t,2>,3> gate_path_{{
        {{223040,89280}},{{220864,87936}},{{218000,87936}}}};
    inline static constexpr std::array<std::array<std::int32_t,2>,3> path_{{
        {{227328,80000}},{{227328,84000}},{{226919,89250}}}};
public:
    explicit NativeMainLibraryReturnCheck(bool continueGate=false,bool continueExit=false):continue_gate_(continueGate),continue_exit_(continueExit){}
    bool done()const noexcept{return continue_exit_?exit_arrival_&&last_&&*last_>=*exit_arrival_+30:
        continue_gate_?portal_arrival_&&last_&&*last_>=*portal_arrival_+30:completed_.has_value();}
    unsigned gate_input(const NativePcSession& session,const std::filesystem::path& gam,const NativeActorVmSnapshot& player,bool locked){
        const auto update=session.completed_frames();const auto* world=session.world();const auto* pad=world->primary_input();const auto& p=player.state.position_q12;
        std::string error;NativeActorVmSnapshot target;
        if(!gate_start_){gate_start_=update;navigation_.reset_route_steering();std::cout<<"PC_MAIN_LIBRARY_GATE_START update="<<update<<" original_record=39 script=19 source_fields_forced=0\n";}
        if(update-*gate_start_>2000)throw std::runtime_error("Library gate route exceeded its ordinary-input budget");
        const bool live=world->snapshot_actor_vm(gam,39,target,error);
        if(live){
            if(target.entry.script_index!=19||!target.state.progress_slot_c2)throw std::runtime_error("Original library gate auto bit unavailable");
            if(gate_slot_&&gate_slot_!=target.state.progress_slot_c2)throw std::runtime_error("Original library gate auto-bit identity changed");
            gate_slot_=target.state.progress_slot_c2;
        }else if(!gate_slot_)throw std::runtime_error("Original library gate has no live initial witness: "+error);
        bool opened=false;
        if(!world->gameplay_progress()||!hp1_native::gameplay::progress_bit(*world->gameplay_progress(),gate_slot_,opened))
            throw std::runtime_error("Original library gate actual progress unreadable");
        if(opened&&!gate_opened_){gate_opened_=update;cast_start_.reset();navigation_.reset_route_steering();
            std::cout<<"PC_MAIN_LIBRARY_GATE_OPENED update="<<update<<" progress_slot="<<gate_slot_<<" actual_bit=1 casts="<<casts_<<" source_fields_forced=0\n";}
        if(update%30==0)std::cout<<"PC_MAIN_LIBRARY_GATE_PROGRESS update="<<update<<" step="<<gate_step_<<" pos="<<p[0]<<','<<p[1]<<','<<p[2]
            <<" locked="<<locked<<" gate_bit="<<opened<<" gate_cursor="<<(live?target.state.cursor:0)<<" charge="<<player.state.locals[39]<<'\n';
        if(gate_opened_){
            // The original cutscene owns the walk and later scene request.
            // Never require a manual-control window before that source exit.
            if(portal_arrival_)return 0;
            // Original actor38/script8 has WP105 at34816,8704,51200. Its
            // local0==0 skips201; actualF6 moves the player within this scene.
            if(std::hypot(double(p[0])-34816,double(p[2])-51200)<3000&&std::abs(std::int64_t(p[1])-8704)<3000){
                if(!portal_arrival_){portal_arrival_=update;std::cout<<"PC_MAIN_LIBRARY_GATE_PORTAL update="<<update<<" pos="<<p[0]<<','<<p[1]<<','<<p[2]
                    <<" source_waypoint=105 same_scene=1 source_fields_forced=0\n";}return 0;
            }
            if(locked||!pad||!pad->pad_known)return 0;
            return mask_=navigation_.steer_route_input(p,{215040,88064},pad->pad.camera_yaw,update);
        }
        if(cast_start_){
            if(update-*cast_start_>=45){cast_start_.reset();cast_wait_=update+180;
                std::cout<<"PC_MAIN_LIBRARY_GATE_CAST_RELEASE update="<<update<<" attempt="<<casts_<<" actual_charge="<<player.state.locals[39]<<'\n';return 0;}
            unsigned aim=0;
            if(live&&pad&&pad->pad_known){
                const auto& to=target.state.position_q12;const auto desired=int(std::lround(std::atan2(double(to[0])-p[0],double(to[2])-p[2])*4096/6.283185307179586))&4095;
                const auto yaw=int((player.state.rotation_words[1]>>12)&4095);
                if(std::abs(((desired-yaw+2048)&4095)-2048)>96){navigation_.reset_route_steering();aim=navigation_.steer_route_input(p,{to[0],to[2]},pad->pad.camera_yaw,update);}
            }
            return mask_=(1u<<5)|aim;
        }
        if(locked||!pad||!pad->pad_known||update<cast_wait_)return 0;
        if(gate_step_<gate_path_.size()){
            const auto& to=gate_path_[gate_step_];if(std::hypot(double(p[0])-to[0],double(p[2])-to[1])<500){++gate_step_;navigation_.reset_route_steering();return 0;}
            return mask_=navigation_.steer_route_input(p,to,pad->pad.camera_yaw,update);
        }
        if(casts_>=3)throw std::runtime_error("Original library gate remains closed after three ordinary charged casts");
        if(!live)throw std::runtime_error("Original library gate disappeared before its progress changed");
        const auto& to=target.state.position_q12;const auto desired=int(std::lround(std::atan2(double(to[0])-p[0],double(to[2])-p[2])*4096/6.283185307179586))&4095;
        const auto yaw=int((player.state.rotation_words[1]>>12)&4095);
        if(std::abs(((desired-yaw+2048)&4095)-2048)>128){navigation_.reset_route_steering();return mask_=navigation_.steer_route_input(p,{to[0],to[2]},pad->pad.camera_yaw,update);}
        cast_start_=update;++casts_;return mask_=1u<<5;
    }
    unsigned input(const NativePcSession& session,const std::filesystem::path& gam){
        const auto update=session.completed_frames();if(last_==update)return mask_;last_=update;mask_=0;
        if(update<120||done())return 0;
        const auto* world=session.world();std::string error;NativeActorUpdateOrder order;
        if(!world||!world->entry())throw std::runtime_error("Library return current scene unavailable");
        if(continue_exit_&&world->entry()->filename!="T1L1M002.WAD"){
            if(!portal_arrival_||world->entry()->filename!="T1L1M001.WAD"||session.scene_activations()!=1)
                throw std::runtime_error("Original library exit destination differs from target111");
            if(session.scene_completed_frames()&&session.world()->source_visibility()->camera_present&&!exit_arrival_){
                exit_arrival_=update;std::cout<<"PC_MAIN_LIBRARY_EXIT_ARRIVAL update="<<update<<" scene="<<world->entry()->filename<<" source_fields_forced=0\n";}
            return 0;
        }
        if(world->entry()->filename!="T1L1M002.WAD"||session.scene_activations()!=0||!world->snapshot_actor_update_order(order,error))
            throw std::runtime_error("Library return requires the genuine loaded M002 world: "+error);
        const auto slot=world->actor_pools()->shared_words[9][1];
        const auto player=std::find_if(order.normal.begin(),order.normal.end(),[&](const auto& m){return m.slot==slot;});
        NativeActorVmSnapshot p,npc;
        if(!slot||player==order.normal.end()||!world->snapshot_actor_vm(gam,player->record_index,p,error))
            throw std::runtime_error("Library return original player/NPC snapshot unavailable: "+error);
        const auto* g=world->actor_globals();const auto* text=world->dialogue_window();const auto* pad=world->primary_input();
        const bool locked=g->values[4]||g->values[12]||g->script_frame_counter||p.state.locals[63]||text->active;
        if(completed_&&continue_gate_)return gate_input(session,gam,p,locked);
        if(!world->snapshot_actor_vm(gam,42,npc,error)||npc.entry.script_index!=12)
            throw std::runtime_error("Library return original NPC unavailable: "+error);
        if(!initialized_){
            if(p.state.position_q12[0]<200000||text->active)throw std::runtime_error("Library return did not restore the actual post-books wing before interaction");
            initialized_=true;
            std::cout<<"PC_MAIN_LIBRARY_RETURN_START update="<<update<<" npc=42 script=12 cursor="<<npc.state.cursor<<" pos="
                     <<p.state.position_q12[0]<<','<<p.state.position_q12[1]<<','<<p.state.position_q12[2]<<" actual_save_load=1 source_fields_forced=0\n";
        }
        const auto distance=std::hypot(double(p.state.position_q12[0])-npc.state.position_q12[0],double(p.state.position_q12[2])-npc.state.position_q12[2]);
        if(update%30==0)std::cout<<"PC_MAIN_LIBRARY_RETURN_PROGRESS update="<<update<<" step="<<step_<<" pos="
            <<p.state.position_q12[0]<<','<<p.state.position_q12[1]<<','<<p.state.position_q12[2]<<" locked="<<locked
            <<" npc_cursor="<<npc.state.cursor<<" distance="<<distance<<" text="<<int(text->active)<<'\n';
        if(text->active&&text->owner_ctx==npc.slot&&!dialogue_start_){
            dialogue_start_=update;std::cout<<"PC_MAIN_LIBRARY_RETURN_DIALOGUE update="<<update<<" npc_cursor="<<npc.state.cursor<<" text_owner="<<text->owner_ctx<<" source_fields_forced=0\n";
        }
        if(dialogue_start_&&update>*dialogue_start_+30&&!locked){
            completed_=update;std::cout<<"PC_MAIN_LIBRARY_RETURN_DIALOGUE_DONE update="<<update<<" npc_cursor="<<npc.state.cursor
                <<" npc_mode="<<npc.state.locals[3]<<" source_fields_forced=0\n";return 0;
        }
        if(update>2000)throw std::runtime_error("Library return exceeded its bounded ordinary-input route");
        if(locked||!pad||!pad->pad_known)return 0;
        if(step_<path_.size()){
            const auto& point=path_[step_];
            if(std::hypot(point[0]-p.state.position_q12[0],point[1]-p.state.position_q12[2])<500){++step_;navigation_.reset_route_steering();return 0;}
            return mask_=navigation_.steer_route_input(p.state.position_q12,point,pad->pad.camera_yaw,update);
        }
        if(distance>1250){
            return mask_=navigation_.steer_route_input(p.state.position_q12,{npc.state.position_q12[0],npc.state.position_q12[2]},pad->pad.camera_yaw,update);
        }
        if(!pressed_||(!dialogue_start_&&update>*pressed_+90&&attempts_<3)){
            pressed_=update;++attempts_;std::cout<<"PC_MAIN_LIBRARY_RETURN_INTERACT update="<<update<<" attempt="<<attempts_<<" npc_cursor="<<npc.state.cursor<<" distance="<<distance<<'\n';
            return mask_=1u<<4;
        }
        if(!dialogue_start_&&update>*pressed_+180)throw std::runtime_error("Library return NPC did not begin original dialogue after ordinary interaction");
        return 0;
    }
};
}
