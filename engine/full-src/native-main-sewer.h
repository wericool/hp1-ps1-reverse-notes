#pragma once
#include "native-main-library-check.h"
#include <fstream>
namespace hp1native {
// Optional keyboard caller only. All collision, pickups and story are source owned.
class NativeMainSewer {
    NativeMainLibraryCheck navigation_;
    std::ofstream trace_;
    std::optional<std::uint64_t> last_,collected_,settled_;
    std::uint64_t moved_=0;
    std::array<std::int32_t,3> anchor_{};
    std::optional<std::array<std::int32_t,3>> previous_;
    unsigned mask_=0,step_=0;
    bool lever_goal_=false;
public:
    NativeMainSewer(const std::filesystem::path& out,bool enabled,bool lever_goal=false):lever_goal_(lever_goal){if(enabled){trace_.open(out/"sewer.csv");if(!trace_)throw std::runtime_error("Sewer trace unavailable");trace_<<"update,x,y,z,locked,health,input,brain21,brain35,target,brain_cursor,step,l12,l27,lever1056,flag201,threshold1055,door_lock_word\n";}}
    bool done()const noexcept{return last_&&(lever_goal_?settled_:collected_)&&*last_>=*(lever_goal_?settled_:collected_)+90;}
    unsigned input(const NativePcSession& session,const std::filesystem::path& gam){
        const auto u=session.completed_frames();if(last_==u)return mask_;last_=u;mask_=0;if(!u||done())return 0;
        const auto* w=session.world();NativeActorUpdateOrder order;NativeActorVmSnapshot player,brain;std::string error;
        if(!w||!w->entry()||w->entry()->filename!="T1L2M003.WAD"||session.scene_activations()!=0||!w->actor_pools()||!w->snapshot_actor_update_order(order,error))throw std::runtime_error("Sewer source world unavailable: "+error);
        const auto primary=w->actor_pools()->shared_words[9][1];const auto member=std::find_if(order.normal.begin(),order.normal.end(),[&](const auto& a){return a.slot==primary;});
        if(member==order.normal.end()||!w->snapshot_actor_vm(gam,member->record_index,player,error)||player.state.local_count<=63)throw std::runtime_error("Sewer walking primary unavailable: "+error);
        bool b21=false,b35=false;if(!w->gameplay_progress()||!hp1_native::gameplay::progress_bit(*w->gameplay_progress(),21,b21)||!hp1_native::gameplay::progress_bit(*w->gameplay_progress(),35,b35))throw std::runtime_error("Sewer original brain flags unknown");
        bool lever=false,gate=false;if(!hp1_native::gameplay::progress_bit(*w->gameplay_progress(),1056,lever)||!hp1_native::gameplay::progress_bit(*w->gameplay_progress(),201,gate))throw std::runtime_error("Original lever/gate progress unknown");
        if((lever_goal_?lever:(b21&&b35))&&!collected_){collected_=u;std::cout<<"PC_MAIN_FORGOTTEN_MILESTONE update="<<u<<" lever_goal="<<lever_goal_<<" source21="<<b21<<" source35="<<b35<<" source1056="<<lever<<" source201="<<gate<<" source_fields_forced=0\n";}
        const bool live=w->snapshot_actor_vm(gam,24,brain,error)&&brain.entry.script_index==15;
        if(!live&&!collected_)throw std::runtime_error("Original SlothBrain unavailable: "+error);
        const auto* g=w->actor_globals();const auto* pad=w->primary_input();const auto& p=player.state.position_q12;
        const double speed=previous_?std::hypot(double(p[0])-(*previous_)[0],double(p[2])-(*previous_)[2]):0;previous_=p;
        const bool locked=g->values[4]||g->values[12]||g->script_frame_counter||player.state.locals[63]||w->dialogue_window()->active;
        bool threshold=false;if(!hp1_native::gameplay::progress_bit(*w->gameplay_progress(),1055,threshold))throw std::runtime_error("Original threshold progress unknown");
        std::uint32_t door_lock=0xffffffffu;unsigned door_count=0;
        for(const auto& m:order.normal){NativeActorVmSnapshot d;if(!w->snapshot_actor_vm(gam,m.record_index,d,error)||d.entry.script_index!=36||d.state.local_count<24||d.state.position_q12[0]!=10240||d.state.position_q12[2]!=120832)continue;
            const auto& pool=w->actor_pools()->normal;const auto at=std::size_t(d.slot-pool.base)+0x160;if(!callback_bytes_known(pool.bytes,pool.byte_known,at,4))throw std::runtime_error("Original Horklump door lock unknown");door_lock=callback_read(pool.bytes,at,4);++door_count;}
        if(lever_goal_&&door_count!=1)throw std::runtime_error("Original Horklump door binding ambiguous");
        if(lever_goal_&&collected_&&threshold&&!(door_lock&0x1000u)&&!locked&&!settled_){settled_=u;std::cout<<"PC_MAIN_FORGOTTEN_GATE_CONTROL update="<<u<<" source1055=1 source1056=1 actual_door160_locked=0 locks_clear=1 source_fields_forced=0\n";}
        const auto* save=w->progress();std::uint32_t health=0;if(!save)throw std::runtime_error("Sewer health unavailable");for(unsigned b=0;b<4;++b){if(!save->primary_known[0x560+b])throw std::runtime_error("Sewer health unknown");health|=std::uint32_t(save->primary[0x560+b])<<(8*b);}
        if(u<120||locked){moved_=u;anchor_=p;}
        else if(!collected_&&pad&&pad->pad_known){
            static constexpr std::array<std::int32_t,2> path[]={{32512,85760},{32512,85248},{51456,85248},{51456,84736},{51968,84736},{51968,77056},{51456,77056},{51456,74496},{49408,74496},{49408,73472},{48384,73472},{48384,71424},{47872,71424},{47872,70912},{47360,70912},{47360,70400},{43776,70400},{43520,70144},{40064,70144},{39680,70272},{39424,70144},{37120,70144},{33792,70016},{32768,69888},{32640,68992},{31616,68992},{31488,68736},{31488,67840},{30976,67328}};
            static constexpr std::array<std::int32_t,2> lever_path[]={{32512,85760},{32512,85248},{51456,85248},{51456,84736},{51968,84736},{51968,77056},{51456,77056},{51456,74496},{49408,74496},{49408,73472},{48384,73472},{48384,71424},{47872,71424},{47872,70912},{47360,70912},{47360,70400},{45938,69000},{45938,68300},{45938,67647}};
            const auto* route=lever_goal_?lever_path:path;const auto count=lever_goal_?std::size(lever_path):std::size(path);
            if((step_||p[2]<90000)&&step_<count&&std::hypot(double(p[0])-route[step_][0],double(p[2])-route[step_][1])<(step_<2?260:140)){++step_;navigation_.reset_route_steering();}

            const std::array<std::int32_t,2> goal=(!step_&&p[2]>=90000)?std::array<std::int32_t,2>{brain.state.position_q12[0],brain.state.position_q12[2]}:step_<count?route[step_]:lever_goal_?lever_path[std::size(lever_path)-1]:std::array<std::int32_t,2>{brain.state.position_q12[0],brain.state.position_q12[2]};
            if(step_||p[2]<90000)navigation_.reset_route_steering();
            mask_=navigation_.steer_route_input(p,goal,pad->pad.camera_yaw,u);
            if(step_<count&&std::hypot(double(p[0])-goal[0],double(p[2])-goal[1])<900&&speed>45)mask_=0;
            if(lever_goal_&&step_>=count)mask_=u%45<2?1u<<4:0;
            if(std::hypot(double(p[0])-anchor_[0],double(p[2])-anchor_[2])>250){moved_=u;anchor_=p;}
        }
        const auto target=std::uint32_t(player.state.locals[39]);
        if(u%60==0)std::cout<<"PC_MAIN_SEWER_PROGRESS update="<<u<<" pos="<<p[0]<<','<<p[1]<<','<<p[2]<<" locked="<<locked<<" health="<<health<<" target="<<target<<" brain="<<b21<<','<<b35<<" source_fields_forced=0\n";
        trace_<<u<<','<<p[0]<<','<<p[1]<<','<<p[2]<<','<<locked<<','<<health<<','<<mask_<<','<<b21<<','<<b35<<','<<target<<','<<brain.state.cursor<<','<<step_<<','<<player.state.locals[12]<<','<<player.state.locals[27]<<','<<lever<<','<<gate<<','<<threshold<<','<<door_lock<<'\n';trace_.flush();
        if(std::int32_t(health)<=4096)throw std::runtime_error("Sewer input trial reached low source health; retain evidence");
        if(!locked&&!collected_&&u>moved_+150)throw std::runtime_error("Sewer navigation stopped at source geometry; retain live evidence");
        if(u>6000)throw std::runtime_error("Sewer original input budget reached; retain evidence");
        return mask_;
    }
};
}
