#pragma once
#include "native-main-library-check.h"
#include <fstream>
namespace hp1native {
// Keyboard-only approach to original M114 Door154/script44, target131/entry13.
class NativeMainPotionsOnward {
    NativeMainLibraryCheck navigation_;std::ofstream trace_;
    std::optional<std::uint64_t> last_,control_;std::optional<std::array<std::int32_t,3>> previous_;
    unsigned mask_=0,step_=0;bool requested_=false;
public:
    NativeMainPotionsOnward(const std::filesystem::path& out,bool enabled){if(enabled){trace_.open(out/"potions-onward.csv");if(!trace_)throw std::runtime_error("Potions onward entry trace unavailable");trace_<<"update,scene,activation,x,y,z,locked,walking,checkpoint,step,input,door160\n";}}
    bool done()const noexcept{return last_&&control_&&*last_>=*control_+90;}
    unsigned input(const NativePcSession& session,const std::filesystem::path& gam){
        const auto u=session.completed_frames();const auto* w=session.world();if(!w||!w->entry())return 0;
        const auto scene=w->entry()->filename;const auto* request=w->scene_transition_request();
        if(scene=="T1L1M004.WAD"&&request&&request->handler_effects_complete&&request->target==131&&!requested_){requested_=true;std::cout<<"PC_MAIN_POTIONS_ONWARD_SOURCE_REQUEST update="<<u<<" target131=1 source_fields_forced=0\n";}
        if(last_==u)return mask_;
        last_=u;mask_=0;if(!u||done())return 0;
        const bool origin=scene=="T1L1M004.WAD"&&session.scene_activations()==0,target=scene=="T1L3M001.WAD"&&session.scene_activations()==1;
        if(!origin&&!target)throw std::runtime_error("Unexpected original Potions onward destination");
        // Original transition rebinds the selected episode bank before destination activation.
        bool brain=false;if(!requested_&&(!w->gameplay_progress()||!hp1_native::gameplay::progress_bit(*w->gameplay_progress(),210,brain)||!brain))throw std::runtime_error("Potions onward continuation lacks original Snape conversation completion");
        NativeActorUpdateOrder order;NativeActorVmSnapshot player;std::string error;
        if(!w->actor_pools()||!w->snapshot_actor_update_order(order,error))throw std::runtime_error("Potions onward source actor order unavailable: "+error);
        const auto primary=w->actor_pools()->shared_words[9][1];const auto m=std::find_if(order.normal.begin(),order.normal.end(),[&](const auto& a){return a.slot==primary;});
        const bool walking=m!=order.normal.end()&&w->snapshot_actor_vm(gam,m->record_index,player,error)&&player.state.local_count>63;
        const auto* g=w->actor_globals();const auto* text=w->dialogue_window();const auto* pad=w->primary_input();if(!g||!text)throw std::runtime_error("Potions onward source locks unavailable");
        const bool locked=g->values[4]||g->values[12]||g->script_frame_counter||text->active||(walking&&player.state.locals[63]);const auto& p=player.state.position_q12;
        const double speed=previous_?std::hypot(double(p[0])-(*previous_)[0],double(p[2])-(*previous_)[2]):0;previous_=p;
        std::uint32_t door_lock=0xffffffffu;
        if(target){
            if(!requested_)throw std::runtime_error("Potions onward activation lacks observed original source request");
            if(locked)control_.reset();
            else if(walking&&session.scene_completed_frames()>=120&&!control_){control_=u;std::cout<<"PC_MAIN_POTIONS_ONWARD_CONTROL update="<<u<<" pos="<<p[0]<<','<<p[1]<<','<<p[2]<<" checkpoint="<<unsigned(w->gameplay_progress()->scalars[0])<<" source_fields_forced=0\n";}
        }else if(u>=120&&walking&&!locked&&pad&&pad->pad_known){
            NativeActorVmSnapshot door;unsigned count=0;
            for(const auto& a:order.normal){NativeActorVmSnapshot d;if(w->snapshot_actor_vm(gam,a.record_index,d,error)&&d.entry.script_index==44&&d.state.local_count>24&&d.state.locals[3]==131*4096&&d.state.locals[4]==13*4096){door=std::move(d);++count;}}
            if(count!=1)throw std::runtime_error("Original Potions onward entrance binding ambiguous");
            const auto& pool=w->actor_pools()->normal;const auto at=std::size_t(door.slot-pool.base)+0x160;if(!callback_bytes_known(pool.bytes,pool.byte_known,at,4))throw std::runtime_error("Potions onward entrance lock unknown");door_lock=callback_read(pool.bytes,at,4);
            static constexpr std::array<std::int32_t,2> path[]={{9984,119040},{9984,116992},{10496,116992},{10496,116480},{16128,116480},{16128,115968},{39680,115968},{39680,116480},{42752,116480},{42752,116992},{43264,116992},{43264,118528},{43776,118528},{43776,119040},{45312,119040},{45312,120064},{45824,120064},{45824,121088},{46848,121088},{46848,124672},{47360,124672},{47360,125184},{48896,125184},{48896,125696},{49408,125696},{49408,126208},{49920,126208},{49920,126720},{50432,126720},{54500,127332},{58989,127332},{61822,126077},{63363,123008},{63488,121532}};
            if(step_<std::size(path)&&std::hypot(double(p[0])-path[step_][0],double(p[2])-path[step_][1])<300){++step_;navigation_.reset_route_steering();}
            const auto goal=step_<std::size(path)?path[step_]:path[std::size(path)-1];const double distance=std::hypot(double(p[0])-goal[0],double(p[2])-goal[1]);
            if(distance<1200)navigation_.reset_route_steering();
            mask_=navigation_.steer_route_input(p,goal,pad->pad.camera_yaw,u);if(distance<900&&speed>50)mask_=0;
            if(step_>=std::size(path)&&p[0]>=door.state.locals[17]&&p[0]<=door.state.locals[19]&&p[2]>=door.state.locals[18]&&p[2]<=door.state.locals[20]){
                if(door_lock&0x1000u)throw std::runtime_error("Original Potions onward entrance still source-locked");
                mask_=u%45<2?1u<<4:0;
            }
        }
        if(u%60==0)std::cout<<"PC_MAIN_POTIONS_ONWARD_PROGRESS update="<<u<<" scene="<<scene<<" pos="<<p[0]<<','<<p[1]<<','<<p[2]<<" step="<<step_<<" locked="<<locked<<" door160="<<door_lock<<" source_fields_forced=0\n";
        trace_<<u<<','<<scene<<','<<session.scene_activations()<<','<<p[0]<<','<<p[1]<<','<<p[2]<<','<<locked<<','<<walking<<','<<unsigned(w->gameplay_progress()->scalars[0])<<','<<step_<<','<<mask_<<','<<door_lock<<'\n';trace_.flush();
        if(u>8000)throw std::runtime_error("Original Potions onward input budget reached; retain evidence");
        return mask_;
    }
};
}
