#pragma once
#include "native-main-library-check.h"
#include <fstream>
namespace hp1native {
// Keyboard-only approach using original Ron waypoints and the source Door36 rectangle.
class NativeMainHorklumpEntry {
    NativeMainLibraryCheck navigation_;std::ofstream trace_;
    std::optional<std::uint64_t> last_,pending_,entered_,control_,brain_side_,brain_won_,brain_control_;
    std::optional<std::array<std::int32_t,3>> previous_;
    std::array<std::int32_t,3> anchor_{};
    std::uint64_t moved_=0;unsigned mask_=0,step_=0,garden_step_=0;bool brain_goal_=false;
public:
    NativeMainHorklumpEntry(const std::filesystem::path& out,bool enabled,bool brain_goal=false):brain_goal_(brain_goal){if(enabled){trace_.open(out/"horklump-entry.csv");if(!trace_)throw std::runtime_error("Horklump entry trace unavailable");trace_<<"update,x,y,z,locked,health,checkpoint,step,input,held,door_lock,entered,brain_side,brain21,brain35,garden_step\n";}}
    bool done()const noexcept{return last_&&(brain_goal_?brain_control_:control_)&&*last_>=*(brain_goal_?brain_control_:control_)+90;}
    unsigned input(const NativePcSession& session,const std::filesystem::path& gam){
        const auto u=session.completed_frames();if(last_==u)return mask_;last_=u;mask_=0;if(!u||done())return 0;
        const auto* w=session.world();NativeActorUpdateOrder order;NativeActorVmSnapshot player;std::string error;
        if(!w||!w->entry()||w->entry()->filename!="T1L2M003.WAD"||session.scene_activations()!=0||!w->actor_pools()||!w->snapshot_actor_update_order(order,error))throw std::runtime_error("Horklump actual world/order unavailable: "+error);
        const auto primary=w->actor_pools()->shared_words[9][1];const auto member=std::find_if(order.normal.begin(),order.normal.end(),[&](const auto& m){return m.slot==primary;});
        if(member==order.normal.end()||!w->snapshot_actor_vm(gam,member->record_index,player,error)||player.state.local_count<=63)throw std::runtime_error("Horklump actual walking primary unavailable: "+error);
        bool lever=false,threshold=false;if(!w->gameplay_progress()||!hp1_native::gameplay::progress_bit(*w->gameplay_progress(),1056,lever)||!hp1_native::gameplay::progress_bit(*w->gameplay_progress(),1055,threshold)||!lever||!threshold)throw std::runtime_error("Horklump continuation requires actual original lever/threshold");
        bool brain21=false,brain35=false;if(!hp1_native::gameplay::progress_bit(*w->gameplay_progress(),21,brain21)||!hp1_native::gameplay::progress_bit(*w->gameplay_progress(),35,brain35))throw std::runtime_error("Original brain progress unknown");
        const unsigned checkpoint=w->gameplay_progress()->scalars[0];const auto& p=player.state.position_q12;const auto* g=w->actor_globals();const auto* pad=w->primary_input();
        const bool locked=g->values[4]||g->values[12]||g->script_frame_counter||player.state.locals[63]||w->dialogue_window()->active;
        const double speed=previous_?std::hypot(double(p[0])-(*previous_)[0],double(p[2])-(*previous_)[2]):0;previous_=p;
        const auto* save=w->progress();if(!save)throw std::runtime_error("Horklump actual health unavailable");std::uint32_t health=0;for(unsigned b=0;b<4;++b){if(!save->primary_known[0x560+b])throw std::runtime_error("Horklump health unknown");health|=std::uint32_t(save->primary[0x560+b])<<(8*b);}
        std::uint32_t door_lock=0xffffffffu;unsigned count=0;
        for(const auto& m:order.normal){NativeActorVmSnapshot d;if(!w->snapshot_actor_vm(gam,m.record_index,d,error)||d.entry.script_index!=36||d.state.position_q12[0]!=10240||d.state.position_q12[2]!=120832)continue;
            const auto& pool=w->actor_pools()->normal;const auto at=std::size_t(d.slot-pool.base)+0x160;if(!callback_bytes_known(pool.bytes,pool.byte_known,at,4))throw std::runtime_error("Horklump door signal unknown");door_lock=callback_read(pool.bytes,at,4);++count;}
        if(count!=1)throw std::runtime_error("Original Horklump door binding ambiguous");
        if(!pending_&&p[0]<20000&&p[2]<70000){pending_=u;std::cout<<"PC_MAIN_HORKLUMP_ORIGINAL_WARP update="<<u<<" checkpoint_before_exit="<<checkpoint<<" source_fields_forced=0\n";}
        if(pending_&&!entered_&&std::abs(p[0]-10240)<2500&&std::abs(p[2]-59392)<2500){entered_=u;std::cout<<"PC_MAIN_HORKLUMP_ENTRY update="<<u<<" pos="<<p[0]<<','<<p[1]<<','<<p[2]<<" checkpoint="<<checkpoint<<" source_fields_forced=0\n";}
        if(entered_&&!locked&&!control_){control_=u;std::cout<<"PC_MAIN_HORKLUMP_CONTROL update="<<u<<" checkpoint="<<checkpoint<<" source_fields_forced=0\n";}
        if(u<120||locked){moved_=u;anchor_=p;}
        else if(!pending_&&pad&&pad->pad_known){
            // Original Ron16 waypoints29..34 guide the route between the two source areas.
            static constexpr std::array<std::int32_t,2> route[]={{30720,122000},{24448,118400},{25344,106240},{20096,104576},{15360,104960},{11525,111225},{10240,116500},{10240,121100}};
            if(step_<std::size(route)&&std::hypot(double(p[0])-route[step_][0],double(p[2])-route[step_][1])<350){++step_;navigation_.reset_route_steering();}
            const auto goal=step_<std::size(route)?route[step_]:std::array<std::int32_t,2>{10240,121100};const double distance=std::hypot(double(p[0])-goal[0],double(p[2])-goal[1]);
            if(distance<1200)navigation_.reset_route_steering();
            mask_=navigation_.steer_route_input(p,goal,pad->pad.camera_yaw,u);if(distance<1000&&speed>60)mask_=0;
            if(step_>=std::size(route)&&p[0]>=9012&&p[0]<=11468&&p[2]>=120013&&p[2]<=122060){
                if(door_lock&0x1000u)throw std::runtime_error("Original Horklump Patch door still locked after lever save");
                mask_=u%45<2?1u<<4:0;
            }
            if(std::hypot(double(p[0])-anchor_[0],double(p[2])-anchor_[2])>250){moved_=u;anchor_=p;}
        }
        if(brain_goal_&&control_){
            if(!brain_side_&&std::abs(p[0]-22528)<3000&&std::abs(p[2]-71680)<3000){brain_side_=u;navigation_.reset_route_steering();std::cout<<"PC_MAIN_BRAIN_SIDE_DOOR update="<<u<<" pos="<<p[0]<<','<<p[1]<<','<<p[2]<<" source_fields_forced=0\n";}
            if(brain21&&brain35&&!brain_won_){brain_won_=u;std::cout<<"PC_MAIN_SLOTH_BRAIN_COLLECTED update="<<u<<" source21=1 source35=1 source_fields_forced=0\n";}
            if(brain_won_&&!locked&&!brain_control_)brain_control_=u;
            if(!locked&&!brain_won_&&pad&&pad->pad_known){
                std::array<std::int32_t,2> goal;
                if(!brain_side_){
                    static constexpr std::array<std::int32_t,2> garden[]={{20864,50176},{40704,45312},{43008,43400}};
                    if(garden_step_<std::size(garden)&&std::hypot(double(p[0])-garden[garden_step_][0],double(p[2])-garden[garden_step_][1])<350){++garden_step_;navigation_.reset_route_steering();}
                    goal=garden_step_<std::size(garden)?garden[garden_step_]:garden[std::size(garden)-1];
                }else{
                    NativeActorVmSnapshot brain;if(!w->snapshot_actor_vm(gam,24,brain,error)||brain.entry.script_index!=15)throw std::runtime_error("Original live SlothBrain unavailable: "+error);
                    goal={brain.state.position_q12[0],brain.state.position_q12[2]};
                }
                const double distance=std::hypot(double(p[0])-goal[0],double(p[2])-goal[1]);
                if(distance<1200)navigation_.reset_route_steering();
                mask_=navigation_.steer_route_input(p,goal,pad->pad.camera_yaw,u);
                if(distance<1000&&speed>60)mask_=0;
                if(!brain_side_&&garden_step_>=3&&p[0]>=42394&&p[0]<=44236&&p[2]>=42189&&p[2]<=43827)mask_=u%45<2?1u<<4:0;
                if(std::hypot(double(p[0])-anchor_[0],double(p[2])-anchor_[2])>250){moved_=u;anchor_=p;}
                if(u>moved_+180)throw std::runtime_error("Original Horklump/brain route stopped at geometry; retain evidence");
            }
        }
        if(u%60==0)std::cout<<"PC_MAIN_HORKLUMP_PROGRESS update="<<u<<" pos="<<p[0]<<','<<p[1]<<','<<p[2]<<" step="<<step_<<" locked="<<locked<<" checkpoint="<<checkpoint<<" health="<<health<<" door_lock="<<door_lock<<" source_fields_forced=0\n";
        trace_<<u<<','<<p[0]<<','<<p[1]<<','<<p[2]<<','<<locked<<','<<health<<','<<checkpoint<<','<<step_<<','<<mask_<<','<<(pad&&pad->pad_known?pad->pad.held:0)<<','<<door_lock<<','<<bool(entered_)<<','<<bool(brain_side_)<<','<<brain21<<','<<brain35<<','<<garden_step_<<'\n';trace_.flush();
        if(std::int32_t(health)<=4096)throw std::runtime_error("Horklump entry reached low source health; preserve evidence");
        if(!locked&&!pending_&&u>moved_+180)throw std::runtime_error("Horklump entry stopped at original geometry; preserve evidence");
        if(u>6000)throw std::runtime_error("Horklump ordinary entry input budget reached; preserve evidence");
        return mask_;
    }
};
}
