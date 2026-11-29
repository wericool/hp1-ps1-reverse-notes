#pragma once
#include "native-main-library-check.h"
#include <fstream>
#include <cstdlib>
namespace hp1native {
// Ordinary approach to original Castle Door28 (runtime adapter49), target114/entry12.
class NativeMainDungeonsEntry {
    NativeMainLibraryCheck navigation_;std::ofstream trace_;
    std::optional<std::uint64_t> last_,control_;std::optional<std::array<std::int32_t,3>> previous_;
    unsigned mask_=0,step_=0;bool requested_=false;
    bool input_diagnostic_=std::getenv("HP1_DUNGEONS_SOURCE_INPUT_TRACE")!=nullptr,script_saved_=false;
    std::filesystem::path diagnostic_output_;std::ofstream input_trace_;
public:
    NativeMainDungeonsEntry(const std::filesystem::path& out,bool enabled){if(enabled){trace_.open(out/"dungeons-entry.csv");if(!trace_)throw std::runtime_error("Dungeons entry trace unavailable");trace_<<"update,scene,activation,x,y,z,locked,walking,checkpoint,step,input,door160\n";
        if(input_diagnostic_){diagnostic_output_=out;input_trace_.open(out/"dungeons-source-input.csv");if(!input_trace_)throw std::runtime_error("Dungeons input diagnostic unavailable");
            input_trace_<<"update,mask,held,pressed,released,batch,ordinal,player_cursor,player58,door_record,door_cursor,door_wait,door160,label8,min_x,max_x,min_z,max_z,player_yaw_raw,door_yaw_raw,camera_yaw,global2,global12,global54,door_locals\n";}}}
    bool done()const noexcept{return last_&&control_&&*last_>=*control_+90;}
    unsigned input(const NativePcSession& session,const std::filesystem::path& gam){
        const auto u=session.completed_frames();const auto* w=session.world();if(!w||!w->entry())return 0;
        const auto scene=w->entry()->filename;const auto* request=w->scene_transition_request();
        if(scene=="T1L1M001.WAD"&&request&&request->handler_effects_complete&&request->target==114&&!requested_){requested_=true;std::cout<<"PC_MAIN_DUNGEONS_SOURCE_REQUEST update="<<u<<" target114=1 source_fields_forced=0\n";}
        if(last_==u)return mask_;
        last_=u;mask_=0;if(!u||done())return 0;
        const bool origin=scene=="T1L1M001.WAD"&&session.scene_activations()==0,target=scene=="T1L1M004.WAD"&&session.scene_activations()==1;
        if(!origin&&!target)throw std::runtime_error("Unexpected original Dungeons destination");
        bool brain=false;if(!w->gameplay_progress()||!hp1_native::gameplay::progress_bit(*w->gameplay_progress(),35,brain)||!brain)throw std::runtime_error("Dungeons continuation lacks original SlothBrain completion");
        NativeActorUpdateOrder order;NativeActorVmSnapshot player;std::string error;
        if(!w->actor_pools()||!w->snapshot_actor_update_order(order,error))throw std::runtime_error("Dungeons source actor order unavailable: "+error);
        const auto primary=w->actor_pools()->shared_words[9][1];const auto m=std::find_if(order.normal.begin(),order.normal.end(),[&](const auto& a){return a.slot==primary;});
        const bool walking=m!=order.normal.end()&&w->snapshot_actor_vm(gam,m->record_index,player,error)&&player.state.local_count>63;
        const auto* g=w->actor_globals();const auto* text=w->dialogue_window();const auto* pad=w->primary_input();if(!g||!text)throw std::runtime_error("Dungeons source locks unavailable");
        const bool locked=g->values[4]||g->values[12]||g->script_frame_counter||text->active||(walking&&player.state.locals[63]);const auto& p=player.state.position_q12;
        const double speed=previous_?std::hypot(double(p[0])-(*previous_)[0],double(p[2])-(*previous_)[2]):0;previous_=p;
        std::uint32_t door_lock=0xffffffffu;
        if(target){
            if(!requested_)throw std::runtime_error("Dungeons activation lacks observed original source request");
            if(locked)control_.reset();
            else if(walking&&session.scene_completed_frames()>=120&&p[0]<20000&&p[2]>105000&&!control_){control_=u;std::cout<<"PC_MAIN_DUNGEONS_CONTROL update="<<u<<" pos="<<p[0]<<','<<p[1]<<','<<p[2]<<" checkpoint="<<unsigned(w->gameplay_progress()->scalars[0])<<" source_fields_forced=0\n";}
        }else if(u>=120&&walking&&!locked&&pad&&pad->pad_known){
            NativeActorVmSnapshot door;unsigned count=0;
            for(const auto& a:order.normal){NativeActorVmSnapshot d;if(w->snapshot_actor_vm(gam,a.record_index,d,error)&&d.entry.script_index==49&&d.state.local_count>24&&d.state.locals[3]==114*4096&&d.state.locals[4]==12*4096){door=std::move(d);++count;}}
            if(count!=1)throw std::runtime_error("Original Dungeons entrance binding ambiguous");
            const auto& pool=w->actor_pools()->normal;const auto at=std::size_t(door.slot-pool.base)+0x160;if(!callback_bytes_known(pool.bytes,pool.byte_known,at,4))throw std::runtime_error("Dungeons entrance lock unknown");door_lock=callback_read(pool.bytes,at,4);
            static constexpr std::array<std::int32_t,2> path[]={{106000,10000},{107500,15000},{108544,18300}};
            if(step_<std::size(path)&&std::hypot(double(p[0])-path[step_][0],double(p[2])-path[step_][1])<350){++step_;navigation_.reset_route_steering();}
            const auto goal=step_<std::size(path)?path[step_]:path[std::size(path)-1];const double distance=std::hypot(double(p[0])-goal[0],double(p[2])-goal[1]);
            if(distance<1200)navigation_.reset_route_steering();
            mask_=navigation_.steer_route_input(p,goal,pad->pad.camera_yaw,u);if(distance<1000&&speed>60)mask_=0;
            bool label=false;if(const auto* view=session.source_view_snapshot())for(const auto& word:view->labels.visible)label|=word.runtime==door.record_index&&word.string_id==8;
            if(step_>=std::size(path)&&p[0]>=door.state.locals[17]&&p[0]<=door.state.locals[19]&&p[2]>=door.state.locals[18]&&p[2]<=door.state.locals[20]){
                if(door_lock&0x1000u)throw std::runtime_error("Original Dungeons entrance still source-locked");
                if(label)mask_=u%45<2?1u<<4:0;
                else{
                    // Original Door49 also checks root/camera facing before
                    // admitting interaction. Walk into its actual rectangle
                    // centre until its own label8 says the approach is ready.
                    const std::array<std::int32_t,2> centre{
                        std::int32_t((std::int64_t(door.state.locals[17])+door.state.locals[19])/2),
                        std::int32_t((std::int64_t(door.state.locals[18])+door.state.locals[20])/2)};
                    navigation_.reset_route_steering();mask_=navigation_.steer_route_input(p,centre,pad->pad.camera_yaw,u);
                }
            }
            if(input_diagnostic_&&u<=350){
                if(!script_saved_){std::ofstream script(diagnostic_output_/"dungeons-door-original.u32",std::ios::binary);
                    script.write(reinterpret_cast<const char*>(door.script_words.data()),std::streamsize(door.script_words.size()*4));
                    if(!script){throw std::runtime_error("Dungeons original script capture failed");}
                    script_saved_=true;}
                input_trace_<<u<<','<<mask_<<','<<pad->held<<','<<pad->pressed<<','<<pad->released<<','<<pad->batch_index<<','<<pad->ordinal<<','<<player.state.cursor<<','<<player.state.locals[58]<<','
                    <<door.record_index<<','<<door.state.cursor<<','<<door.state.wait<<','<<door_lock<<','<<label<<','<<door.state.locals[17]<<','<<door.state.locals[19]<<','<<door.state.locals[18]<<','<<door.state.locals[20]<<','
                    <<player.state.rotation_words[1]<<','<<door.state.rotation_words[1]<<','<<pad->pad.camera_yaw<<','<<g->values[2]<<','<<g->values[12]<<','<<g->values[54]<<',';
                for(std::size_t i=0;i<door.state.local_count;++i)input_trace_<<i<<':'<<door.state.locals[i]<<':'<<unsigned(door.state.local_kind[i])<<';';
                input_trace_<<'\n';input_trace_.flush();
            }
        }
        if(u%60==0)std::cout<<"PC_MAIN_DUNGEONS_PROGRESS update="<<u<<" scene="<<scene<<" pos="<<p[0]<<','<<p[1]<<','<<p[2]<<" step="<<step_<<" locked="<<locked<<" door160="<<door_lock<<" source_fields_forced=0\n";
        trace_<<u<<','<<scene<<','<<session.scene_activations()<<','<<p[0]<<','<<p[1]<<','<<p[2]<<','<<locked<<','<<walking<<','<<unsigned(w->gameplay_progress()->scalars[0])<<','<<step_<<','<<mask_<<','<<door_lock<<'\n';trace_.flush();
        if(input_diagnostic_&&origin&&u>600)throw std::runtime_error("Bounded Dungeons source input diagnostic ended without request; retain evidence");
        if(u>5000)throw std::runtime_error("Original Dungeons input budget reached; retain evidence");
        return mask_;
    }
};
}
