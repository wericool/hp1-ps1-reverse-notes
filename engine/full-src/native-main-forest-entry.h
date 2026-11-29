#pragma once
#include "native-main-library-check.h"
#include <fstream>
namespace hp1native {
// Input only. Doorway10 owns automatic arch/WP32 and the original target122.
class NativeMainForestEntry {
    NativeMainLibraryCheck navigation_;
    std::ofstream trace_;
    std::optional<std::uint64_t> last_,control_;
    unsigned mask_=0,phase_=0,step_=0;
public:
    NativeMainForestEntry(const std::filesystem::path& out,bool enabled){if(enabled){trace_.open(out/"forest-entry.csv");if(!trace_)throw std::runtime_error("Forest entry trace unavailable");trace_<<"update,scene,phase,step,x,y,z,g4,g12,script_frames,player63,text,input\n";}}
    bool done()const noexcept{return last_&&control_&&*last_>=*control_+90;}
    unsigned input(const NativePcSession& session,const std::filesystem::path& gam){
        const auto update=session.completed_frames();if(last_==update)return mask_;last_=update;mask_=0;if(!update||done())return 0;
        const auto* world=session.world();NativeActorUpdateOrder order;NativeActorVmSnapshot player;std::string error;
        if(!world||!world->entry()||!world->actor_pools()||!world->snapshot_actor_update_order(order,error))throw std::runtime_error("Forest entry actual world/order unavailable: "+error);
        const auto& scene=world->entry()->filename;
        if((scene!="T1L2M001.WAD"||session.scene_activations()!=0)&&(scene!="T1L2M002.WAD"||session.scene_activations()!=1))throw std::runtime_error("Original grounds arch destination differs");
        const auto primary=world->actor_pools()->shared_words[9][1];const auto member=std::find_if(order.normal.begin(),order.normal.end(),[&](const auto& a){return a.slot==primary;});
        if(member==order.normal.end()||!world->snapshot_actor_vm(gam,member->record_index,player,error)||player.state.local_count<=63)throw std::runtime_error("Forest entry primary unavailable: "+error);
        const auto& p=player.state.position_q12;const auto* g=world->actor_globals();const auto* text=world->dialogue_window();const auto* pad=world->primary_input();
        const bool locked=g->values[4]||g->values[12]||g->script_frame_counter||player.state.locals[63]||text->active;
        if(scene=="T1L2M002.WAD"){
            if(!locked&&session.scene_completed_frames()>=120&&!control_){control_=update;std::cout<<"PC_MAIN_FOREST_ENTRY_CONTROL update="<<update<<" pos="<<p[0]<<','<<p[1]<<','<<p[2]<<" original_target=122 source_fields_forced=0\n";}
        }else{
            bool training=false,learned=false;
            if(!world->gameplay_progress()||!hp1_native::gameplay::progress_bit(*world->gameplay_progress(),53,training)||!training||!hp1_native::gameplay::progress_bit(*world->gameplay_progress(),103,learned)||!learned)throw std::runtime_error("Forest route requires original completed training/Incendio save");
            if(!phase_&&p[2]>70000){phase_=1;step_=1;navigation_.reset_route_steering();std::cout<<"PC_MAIN_FOREST_ARCH_TRANSFER update="<<update<<" original_waypoint=32 source_fields_forced=0\n";}
            if(phase_&&p[2]<60000)throw std::runtime_error("Ordinary input re-entered the original arch; source state retained");
            static constexpr std::array<std::array<std::int32_t,2>,16> courtyard{{{{20224,18176}},{{21760,19712}},{{22272,19712}},{{22784,20224}},{{26368,20224}},{{26880,20736}},{{33024,20736}},{{39168,26880}},{{50432,26880}},{{51456,25856}},{{51456,13056}},{{51968,12544}},{{51968,12032}},{{52480,11520}},{{52480,10496}},{{52992,9984}}}};
            static constexpr std::array<std::array<std::int32_t,2>,13> edge{{{{30464,83712}},{{38656,83712}},{{39168,84224}},{{50944,84224}},{{55040,80128}},{{55552,80128}},{{55552,78592}},{{56064,78080}},{{56064,77568}},{{56576,77056}},{{56576,76544}},{{57088,76032}},{{57088,75520}}}};
            if(update>=120&&!locked&&pad&&pad->pad_known){
                const auto count=phase_?edge.size():courtyard.size();const auto* path=phase_?edge.data():courtyard.data();
                if(step_<count){const auto& goal=path[step_];if(std::hypot(double(p[0])-goal[0],double(p[2])-goal[1])<350){++step_;navigation_.reset_route_steering();}
                    else{if(std::hypot(double(p[0])-goal[0],double(p[2])-goal[1])<1200)navigation_.reset_route_steering();mask_=navigation_.steer_route_input(p,goal,pad->pad.camera_yaw,update);}
                }else{
                    NativeActorVmSnapshot door;const auto record=phase_?39u:10u;
                    if(!world->snapshot_actor_vm(gam,record,door,error)||door.entry.script_index!=10||door.state.local_count<24||door.state.locals[0]!=(phase_?122*4096:0))throw std::runtime_error("Original automatic arch Doorway binding unavailable: "+error);
                    navigation_.reset_route_steering();mask_=navigation_.steer_route_input(p,{door.state.position_q12[0],door.state.position_q12[2]-500},pad->pad.camera_yaw,update);
                }
            }
        }
        if(update%60==0)std::cout<<"PC_MAIN_FOREST_ENTRY_PROGRESS update="<<update<<" scene="<<scene<<" phase="<<phase_<<" step="<<step_<<" pos="<<p[0]<<','<<p[1]<<','<<p[2]<<" locked="<<locked<<" source_fields_forced=0\n";
        trace_<<update<<','<<scene<<','<<phase_<<','<<step_<<','<<p[0]<<','<<p[1]<<','<<p[2]<<','<<g->values[4]<<','<<g->values[12]<<','<<g->script_frame_counter<<','<<player.state.locals[63]<<','<<unsigned(text->active)<<','<<mask_<<'\n';trace_.flush();
        if(update>6500)throw std::runtime_error("Original forest entry input budget exhausted; source state retained");
        return mask_;
    }
};
}
