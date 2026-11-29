#pragma once
#include "native-main-library-check.h"
#include <fstream>
namespace hp1native {
// Optional keyboard continuation. Original Doorway/Ron/Neville scripts own progression.
class NativeMainRemembrallEntry {
    NativeMainLibraryCheck navigation_;
    std::ofstream trace_;
    std::optional<std::uint64_t> last_,started_,control_,ron_talk_;
    unsigned phase_=0,step_=0,mask_=0;
    std::uint64_t moved_=0,report_=0;
    std::array<std::int32_t,3> anchor_{};
public:
    NativeMainRemembrallEntry(const std::filesystem::path& out,bool enabled){if(enabled){trace_.open(out/"remembrall-entry.csv");if(!trace_)throw std::runtime_error("Remembrall entry trace unavailable");trace_<<"update,scene,phase,step,x,y,z,locked,health,ron_cursor,ron13,ron31,neville_cursor,neville13,neville31,input\n";}}
    bool done()const noexcept{return last_&&control_&&*last_>=*control_+90;}
    unsigned input(const NativePcSession& session,const std::filesystem::path& gam){
        const auto update=session.completed_frames();if(last_==update)return mask_;last_=update;mask_=0;if(!update||done())return 0;
        const auto* world=session.world();NativeActorUpdateOrder order;NativeActorVmSnapshot player,ron,neville;std::string error;
        if(!world||!world->entry()||!world->actor_pools()||!world->snapshot_actor_update_order(order,error))throw std::runtime_error("Remembrall entry world/order unavailable: "+error);
        const auto primary=world->actor_pools()->shared_words[9][1];const auto member=std::find_if(order.normal.begin(),order.normal.end(),[&](const auto& a){return a.slot==primary;});
        if(member==order.normal.end())return 0;
        if(!world->snapshot_actor_vm(gam,member->record_index,player,error))throw std::runtime_error("Remembrall primary unavailable: "+error);
        const auto scene=world->entry()->filename;const bool target=scene=="T1L2M005.WAD"&&session.scene_activations()==1;
        if(!target&&(scene!="T1L2M002.WAD"||session.scene_activations()!=0))throw std::runtime_error("Unexpected original Remembrall destination");
        const auto* g=world->actor_globals();const auto* pad=world->primary_input();const auto& p=player.state.position_q12;
        const bool locked=g->values[4]||g->values[12]||g->script_frame_counter||(!target&&player.state.local_count>63&&player.state.locals[63])||world->dialogue_window()->active;
        if(target){
            if(!locked&&session.scene_completed_frames()>=120&&!control_){control_=update;std::cout<<"PC_MAIN_REMEMBRALL_ENTRY_CONTROL update="<<update<<" record="<<member->record_index<<" locals="<<player.state.local_count<<" pos="<<p[0]<<','<<p[1]<<','<<p[2]<<" original_target=125 source_fields_forced=0\n";}
            if(update>8000)throw std::runtime_error("Original Remembrall introduction unfinished");
            return 0;
        }
        if(player.state.local_count<=63)throw std::runtime_error("Original walking Harry required before Remembrall entry");
        bool delivered=false;if(!world->gameplay_progress()||!hp1_native::gameplay::progress_bit(*world->gameplay_progress(),91,delivered)||!delivered)throw std::runtime_error("Remembrall continuation requires original Hagrid delivery");
        const auto* save=world->progress();if(!save)throw std::runtime_error("Remembrall canonical health unavailable");std::uint32_t health=0;for(unsigned b=0;b<4;++b){if(!save->primary_known[0x560+b])throw std::runtime_error("Remembrall health unknown");health|=std::uint32_t(save->primary[0x560+b])<<(8*b);}
        const bool ron_live=world->snapshot_actor_vm(gam,11,ron,error)&&ron.entry.script_index==7&&ron.state.local_count>31;
        const bool neville_live=world->snapshot_actor_vm(gam,52,neville,error)&&neville.entry.script_index==19&&neville.state.local_count>31;
        if(!started_){if(update<120||locked)return 0;if(world->gameplay_progress()->scalars[0]!=10)throw std::runtime_error("Remembrall continuation requires source checkpoint10");started_=update;moved_=update;anchor_=p;std::cout<<"PC_MAIN_REMEMBRALL_STARTED update="<<update<<" source_fields_forced=0\n";}
        if(phase_==2&&ron_live&&world->dialogue_window()->active&&ron.state.locals[31]&&!ron_talk_){ron_talk_=update;std::cout<<"PC_MAIN_REMEMBRALL_RON_DIALOGUE update="<<update<<" source_text="<<ron.state.locals[31]/4096<<" source_fields_forced=0\n";}
        if(!locked&&pad&&pad->pad_known){
            auto steer=[&](std::array<std::int32_t,2> goal){navigation_.reset_route_steering();mask_=navigation_.steer_route_input(p,goal,pad->pad.camera_yaw,update);};
            auto follow=[&](const auto& path){if(step_<std::size(path)){const auto& q=path[step_];if(std::hypot(double(p[0])-q[0],double(p[2])-q[1])<380){++step_;navigation_.reset_route_steering();}else steer(q);}};
            if(phase_==0&&p[2]>115000){phase_=1;step_=0;std::cout<<"PC_MAIN_REMEMBRALL_INTERNAL16 update="<<update<<" pos="<<p[0]<<','<<p[1]<<','<<p[2]<<" source_fields_forced=0\n";}
            if(phase_==1&&p[0]>120000){phase_=2;step_=0;std::cout<<"PC_MAIN_REMEMBRALL_INTERNAL10 update="<<update<<" pos="<<p[0]<<','<<p[1]<<','<<p[2]<<" source_fields_forced=0\n";}
            if(phase_==0){
                static constexpr std::array<std::int32_t,2> path[]={{50432,86272},{50432,90880},{51456,90880},{51456,91392},{51968,91392},{51968,91904},{52480,91904},{52480,93952},{57600,93952},{57600,95488},{58624,95488},{58624,96512},{60160,96512},{60160,98048},{61184,98048},{61184,99584},{63232,99584},{63232,100096},{63744,100096},{63744,101120},{64256,101120},{64256,101632},{64768,101632},{64768,104192},{74496,104192}};
                if(step_<std::size(path))follow(path);else steer({77000,104448});
            }else if(phase_==1){
                static constexpr std::array<std::int32_t,2> path[]={{73984,120576},{62720,120576},{62720,131840},{63232,131840},{63232,135424},{66304,135424},{66304,136960}};
                if(step_<std::size(path))follow(path);else steer({68600,137216});
            }else{
                const auto& actor=ron_talk_?neville:ron;const bool live=ron_talk_?neville_live:ron_live;
                if(!live)throw std::runtime_error("Original Ron/Neville interaction unavailable");
                if(std::hypot(double(p[0])-actor.state.position_q12[0],double(p[2])-actor.state.position_q12[2])>1300)steer({actor.state.position_q12[0]-900,actor.state.position_q12[2]});
                else if(update%45<2)mask_=1u<<4;
            }
        }
        if(locked||std::hypot(double(p[0])-anchor_[0],double(p[2])-anchor_[2])>120||std::abs(p[1]-anchor_[1])>70){moved_=update;anchor_=p;}
        if(update>=report_){report_=update+60;std::cout<<"PC_MAIN_REMEMBRALL_PROGRESS update="<<update<<" phase="<<phase_<<" step="<<step_<<" pos="<<p[0]<<','<<p[1]<<','<<p[2]<<" locked="<<locked<<" health="<<health<<" source_fields_forced=0\n";}
        trace_<<update<<','<<scene<<','<<phase_<<','<<step_<<','<<p[0]<<','<<p[1]<<','<<p[2]<<','<<locked<<','<<health<<','<<ron.state.cursor<<','<<(ron_live?ron.state.locals[13]:-1)<<','<<(ron_live?ron.state.locals[31]:-1)<<','<<neville.state.cursor<<','<<(neville_live?neville.state.locals[13]:-1)<<','<<(neville_live?neville.state.locals[31]:-1)<<','<<mask_<<'\n';trace_.flush();
        if(!health||health>32768)throw std::runtime_error("Remembrall route primary died or health unavailable");
        if(!locked&&update>moved_+400)throw std::runtime_error("Remembrall route needs next source movement/interaction");
        if(update>8000)throw std::runtime_error("Original Remembrall route unfinished");
        return mask_;
    }
};
}
