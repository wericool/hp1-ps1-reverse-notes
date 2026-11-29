#pragma once
#include "native-main-library-check.h"
#include "native-actor-contact-halves.h"
#include "native-main-route-save.h"
#include <fstream>
namespace hp1native {
// Input only; the original pod, troll and room-controller scripts own results.
class NativeMainFirefliesFinalTrolls {
    NativeMainLibraryCheck navigation_;std::ofstream trace_;std::filesystem::path output_;
    std::array<bool,3> baseline_{},saved_{};bool baseline_known_=false;
    std::optional<std::uint64_t> start_,last_,picked_,thrown_,opened_;
    unsigned mask_=0,side_=0,waypoint_=0,heal_waypoint_=0;bool healed_=false;
public:
    NativeMainFirefliesFinalTrolls(const std::filesystem::path& out,bool enabled):output_(out){if(enabled){trace_.open(out/"final-trolls.csv");trace_<<"update,x,y,z,input,side,pod_record,held,target,pod_cursor,pod_x,pod_y,pod_z,pod_l10,pod_l12,troll76_live,troll76_phase,troll77_live,troll77_phase,bit1556,bit1557,door_signal,door_local8,locked,waypoint,health\n";if(!trace_)throw std::runtime_error("Final troll trace unavailable");}}
    bool done()const noexcept{return opened_&&last_&&*last_>=*opened_+90;}
    unsigned input(const NativePcSession& session,const std::filesystem::path& gam){
        const auto u=session.completed_frames();if(last_==u)return mask_;last_=u;mask_=0;if(done())return 0;if(!start_)start_=u;
        const auto* w=session.world();std::string error;NativeActorUpdateOrder order;
        if(!w||!w->entry()||w->entry()->filename!="T1L3M003.WAD"||!w->snapshot_actor_update_order(order,error))throw std::runtime_error("Final troll source world unavailable: "+error);
        const auto primary=w->actor_pools()->shared_words[9][1];const auto m=std::find_if(order.normal.begin(),order.normal.end(),[&](const auto& a){return a.slot==primary;});
        NativeActorVmSnapshot player,t76,t77,pod,door;
        if(m==order.normal.end()||!w->snapshot_actor_vm(gam,m->record_index,player,error)||!w->snapshot_actor_vm(gam,189,door,error)||door.entry.script_index!=54)throw std::runtime_error("Final troll actual player/door absent: "+error);
        const bool live76=w->snapshot_actor_vm(gam,76,t76,error),live77=w->snapshot_actor_vm(gam,77,t77,error);
        bool b76=false,b77=false;if(!w->gameplay_progress()||!hp1_native::gameplay::progress_bit(*w->gameplay_progress(),1556,b76)||!hp1_native::gameplay::progress_bit(*w->gameplay_progress(),1557,b77))throw std::runtime_error("Final troll source progress unknown");
        const unsigned next=b77?1:0;if(side_!=next){side_=next;waypoint_=0;picked_.reset();thrown_.reset();navigation_.reset_route_steering();}
        const unsigned podRecord=side_?78:79;
        if(!w->snapshot_actor_vm(gam,podRecord,pod,error)||pod.entry.script_index!=20)throw std::runtime_error("Final original Puffapod absent: "+error);
        const auto* g=w->actor_globals();const auto* pad=w->primary_input();const auto& p=player.state.position_q12;
        auto resolve=[&](unsigned i){std::uint32_t slot=0;if(g->value_kind[i]==hp1_native::gameplay::ValueKind::ActorReference&&!w->snapshot_actor_reference(g->values[i],g->value_origin[i],slot,error))throw std::runtime_error(error);return slot;};
        const auto held=resolve(89),target=resolve(59);std::int32_t signal=0;if(!read_native_actor_signal_word(*w->actor_pools(),door.slot,signal,0x160))throw std::runtime_error("Final door lock unknown");
        const bool locked=g->values[4]||g->values[12]||g->script_frame_counter||player.state.locals[63]||w->dialogue_window()->active;
        bool frogCollected=false;if(!hp1_native::gameplay::progress_bit(*w->gameplay_progress(),1551,frogCollected))throw std::runtime_error("Frog source progress unavailable");
        const auto* progress=w->progress();std::uint32_t health=0;if(!progress)throw std::runtime_error("Source health unavailable");
        for(unsigned b=0;b<4;++b){if(!progress->primary_known[0x560+b])throw std::runtime_error("Source health unknown");health|=std::uint32_t(progress->primary[0x560+b])<<(8*b);}
        const std::array<bool,3> current{{frogCollected,b76,b77}};
        if(!baseline_known_){baseline_=current;baseline_known_=true;}
        if(!locked)for(unsigned i=0;i<current.size();++i)if(current[i]&&!baseline_[i]&&!saved_[i]){
            static constexpr const char* names[]={"final-frog-save","final-troll76-save","final-troll77-save"};
            if(!export_native_route_save(session,output_/names[i],error))throw std::runtime_error("Actual final-room progress checkpoint: "+error);
            saved_[i]=true;std::cout<<"PC_MAIN_FIREFLIES_FINAL_CHECKPOINT update="<<u<<" event="<<names[i]<<" health="<<health<<" source_fields_forced=0\n";
        }
        if((frogCollected||health>=8192)&&!healed_){healed_=true;navigation_.reset_route_steering();std::cout<<"PC_MAIN_FIREFLIES_FINAL_HEALTH_READY update="<<u<<" health="<<health<<" frog1551="<<frogCollected<<" source_fields_forced=0\n";}
        if(b76&&b77&&!live76&&!live77&&!(signal&0x1000)&&door.state.locals[8]==0&&!opened_){opened_=u;std::cout<<"PC_MAIN_FIREFLIES_FINAL_TROLLS_UNLOCKED update="<<u<<" source1556=1 source1557=1 door189_unlocked=1 source_fields_forced=0\n";}
        if(thrown_&&u>=*thrown_+180&&!opened_){picked_.reset();thrown_.reset();navigation_.reset_route_steering();}
        if(held==pod.slot&&!picked_){picked_=u;navigation_.reset_route_steering();std::cout<<"PC_MAIN_FIREFLIES_FINAL_POD_PICKED update="<<u<<" pod="<<podRecord<<" source_fields_forced=0\n";}
        if(picked_&&!held&&!thrown_&&pod.state.locals[10]&&pod.state.cursor>=293){thrown_=u;std::cout<<"PC_MAIN_FIREFLIES_FINAL_POD_THROWN update="<<u<<" pod="<<podRecord<<" source_cursor="<<pod.state.cursor<<" source_fields_forced=0\n";}
        if(!locked&&pad&&pad->pad_known&&!thrown_&&!opened_&&!healed_){
            NativeActorVmSnapshot frog;if(!w->snapshot_actor_vm(gam,49,frog,error)||frog.entry.script_index!=16)throw std::runtime_error("Original healing frog absent: "+error);
            static constexpr std::array<std::int32_t,2> healing[]={{{83000,22528}},{{83000,36500}}};
            if(heal_waypoint_<std::size(healing)&&std::hypot(double(p[0])-healing[heal_waypoint_][0],double(p[2])-healing[heal_waypoint_][1])<350){++heal_waypoint_;navigation_.reset_route_steering();}
            const auto goal=heal_waypoint_<std::size(healing)?healing[heal_waypoint_]:std::array<std::int32_t,2>{{frog.state.position_q12[0],frog.state.position_q12[2]}};
            mask_=navigation_.steer_route_input(p,goal,pad->pad.camera_yaw,u);
        }
        if(!locked&&pad&&pad->pad_known&&!thrown_&&!opened_&&healed_){
            if(!picked_){
                static constexpr std::array<std::int32_t,2> north[]={{{90000,22528}}};
                static constexpr std::array<std::int32_t,2> south[]={{{98000,36000}}};
                const auto* path=side_?south:north;const auto count=side_?std::size(south):std::size(north);
                if(waypoint_<count&&std::hypot(double(p[0])-path[waypoint_][0],double(p[2])-path[waypoint_][1])<350){++waypoint_;navigation_.reset_route_steering();}
                const auto& q=pod.state.position_q12;
                const auto goal=waypoint_<count?path[waypoint_]:std::array<std::int32_t,2>{{q[0],q[2]}};
                if(waypoint_<count||std::hypot(double(p[0])-q[0],double(p[2])-q[2])>650)mask_=navigation_.steer_route_input(p,goal,pad->pad.camera_yaw,u);
                else if(u%60<4)mask_=1u<<4;
            }else{
                const bool live=side_?live76:live77;const auto& troll=side_?t76:t77;
                if(live){const auto& q=troll.state.position_q12;const auto range=std::hypot(double(p[0])-q[0],double(p[2])-q[2]);
                    if(troll.state.locals[4]==4096||troll.state.locals[4]==12288){
                        if(target==troll.slot&&range<=5500)mask_=1u<<5;
                        else{navigation_.reset_route_steering();mask_=navigation_.steer_route_input(p,{q[0],q[2]},pad->pad.camera_yaw,u);}
                    }
                }
            }
        }
        trace_<<u<<','<<p[0]<<','<<p[1]<<','<<p[2]<<','<<mask_<<','<<side_<<','<<podRecord<<','<<held<<','<<target<<','<<pod.state.cursor<<','<<pod.state.position_q12[0]<<','<<pod.state.position_q12[1]<<','<<pod.state.position_q12[2]<<','<<pod.state.locals[10]<<','<<pod.state.locals[12]<<','<<live76<<','<<(live76?t76.state.locals[4]:0)<<','<<live77<<','<<(live77?t77.state.locals[4]:0)<<','<<b76<<','<<b77<<','<<signal<<','<<door.state.locals[8]<<','<<locked<<','<<waypoint_<<','<<health<<'\n';trace_.flush();
        if(u>*start_+2600)throw std::runtime_error("Final troll ordinary-input budget reached; source state retained");
        return mask_;
    }
};
}
