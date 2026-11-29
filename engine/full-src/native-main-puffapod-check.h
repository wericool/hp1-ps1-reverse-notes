#pragma once
#include "native-main-library-check.h"
#include "native-actor-contact-halves.h"
#include <fstream>
namespace hp1native {
// Diagnostic keyboard input; all pickup, target and throw state is read-only.
class NativeMainPuffapodCheck {
    NativeMainLibraryCheck navigation_;std::ofstream trace_;
    std::optional<std::uint64_t> last_,picked_,thrown_,opened_;unsigned mask_=0;
public:
    NativeMainPuffapodCheck(const std::filesystem::path& out,bool enabled){if(enabled){trace_.open(out/"puffapod.csv");trace_<<"update,x,y,z,input,held_slot,target_slot,pod_cursor,pod_x,pod_y,pod_z,pod_l10,pod_l12,troll72_cursor,troll72_phase,troll73_cursor,troll73_phase,door_signal,locked,bit1554,bit1555,jar_bit4\n";if(!trace_)throw std::runtime_error("Puffapod trace unavailable");}}
    bool done()const noexcept{return opened_&&last_&&*last_>=*opened_+90;}
    unsigned input(const NativePcSession& session,const std::filesystem::path& gam){
        const auto u=session.completed_frames();if(last_==u)return mask_;last_=u;mask_=0;if(!u||done())return 0;
        const auto* w=session.world();std::string error;
        if(!w||!w->entry()||w->entry()->filename!="T1L3M003.WAD")throw std::runtime_error("Puffapod check requires M133");
        NativeActorUpdateOrder order;if(!w->snapshot_actor_update_order(order,error))throw std::runtime_error(error);
        const auto primary=w->actor_pools()->shared_words[9][1];const auto m=std::find_if(order.normal.begin(),order.normal.end(),[&](const auto& a){return a.slot==primary;});
        NativeActorVmSnapshot player,pod,t72,t73,door;
        if(m==order.normal.end()||!w->snapshot_actor_vm(gam,m->record_index,player,error)||!w->snapshot_actor_vm(gam,179,pod,error)||pod.entry.script_index!=20||!w->snapshot_actor_vm(gam,186,door,error))throw std::runtime_error("Actual Puffapod/player/door unavailable: "+error);
        const bool live72=w->snapshot_actor_vm(gam,72,t72,error),live73=w->snapshot_actor_vm(gam,73,t73,error);
        const auto* g=w->actor_globals();const auto* pad=w->primary_input();const auto& p=player.state.position_q12;
        auto resolve=[&](unsigned i){std::uint32_t slot=0;if(g->value_kind[i]==hp1_native::gameplay::ValueKind::ActorReference&&!w->snapshot_actor_reference(g->values[i],g->value_origin[i],slot,error))throw std::runtime_error(error);return slot;};
        const auto held=resolve(89),target=resolve(59);std::int32_t signal=0;if(!read_native_actor_signal_word(*w->actor_pools(),door.slot,signal,0x160))throw std::runtime_error("Door signal absent");
        bool bit72=false,bit73=false,jar=false;
        if(!w->gameplay_progress()||!hp1_native::gameplay::progress_bit(*w->gameplay_progress(),1554,bit72)||!hp1_native::gameplay::progress_bit(*w->gameplay_progress(),1555,bit73)||!hp1_native::gameplay::progress_bit(*w->gameplay_progress(),4,jar))throw std::runtime_error("Original puzzle progress unavailable");
        if(!live72&&!live73&&bit72&&bit73&&signal==0&&door.state.locals[8]==0&&!opened_){opened_=u;std::cout<<"PC_MAIN_PUFFAPOD_ROOM_UNLOCKED update="<<u<<" source1554=1 source1555=1 door_signal="<<signal<<" source_fields_forced=0\n";}
        if(thrown_&&u>=*thrown_+180&&!opened_){picked_.reset();thrown_.reset();navigation_.reset_route_steering();}
        const bool locked=g->values[4]||g->values[12]||g->script_frame_counter||player.state.locals[63]||w->dialogue_window()->active;
        if(held==pod.slot&&!picked_){picked_=u;navigation_.reset_route_steering();std::cout<<"PC_MAIN_PUFFAPOD_PICKED update="<<u<<" actual_actor=179 source_fields_forced=0\n";}
        if(picked_&&!held&&!thrown_&&pod.state.locals[10]&&pod.state.cursor>=293){thrown_=u;std::cout<<"PC_MAIN_PUFFAPOD_THROWN update="<<u<<" source_cursor="<<pod.state.cursor<<" source_fields_forced=0\n";}
        if(u>150&&!locked&&pad&&pad->pad_known&&!thrown_){
            if(!picked_){
                const auto& q=pod.state.position_q12;const double distance=std::hypot(double(p[0])-q[0],double(p[2])-q[2]);
                if(distance>650)mask_=navigation_.steer_route_input(p,{q[0],q[2]},pad->pad.camera_yaw,u);
                else if(u%60<4)mask_=1u<<4;
            }else if(live73||live72){
                const auto& troll=live73?t73:t72;const auto& q=troll.state.position_q12;
                if(target==troll.slot){if(u>300&&(troll.state.locals[4]==4096||troll.state.locals[4]==12288))mask_=1u<<5;}
                else mask_=navigation_.steer_route_input(p,{q[0],q[2]},pad->pad.camera_yaw,u);
            }
        }
        trace_<<u<<','<<p[0]<<','<<p[1]<<','<<p[2]<<','<<mask_<<','<<held<<','<<target<<','<<pod.state.cursor<<','<<pod.state.position_q12[0]<<','<<pod.state.position_q12[1]<<','<<pod.state.position_q12[2]<<','<<pod.state.locals[10]<<','<<pod.state.locals[12]<<','<<(live72?t72.state.cursor:0)<<','<<(live72?t72.state.locals[4]:0)<<','<<(live73?t73.state.cursor:0)<<','<<(live73?t73.state.locals[4]:0)<<','<<signal<<','<<locked<<','<<bit72<<','<<bit73<<','<<jar<<'\n';trace_.flush();
        if(u>2500)throw std::runtime_error("Puffapod keyboard budget reached; retain original state");
        return mask_;
    }
};
}
