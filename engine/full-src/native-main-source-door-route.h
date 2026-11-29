#pragma once
#include "native-main-library-check.h"
#include <fstream>
namespace hp1native {
// Configured opt-in input observer. Configuration describes expected source
// ownership and input waypoints; it never writes a transition or source state.
class NativeMainSourceDoorRoute {
    NativeMainLibraryCheck navigation_;std::ofstream trace_;
    std::string origin_,destination_;unsigned script_=0,target_=0,identity_=0,step_=0,mask_=0;
    std::array<std::int32_t,3> door_position_{};std::vector<std::array<std::int32_t,3>> path_;
    std::optional<std::uint64_t> last_,approach_,requested_,arrival_,control_;bool enabled_=false;
public:
    NativeMainSourceDoorRoute(const std::filesystem::path& out,bool enabled):enabled_(enabled){
        if(!enabled_)return;
        const auto config=std::getenv("HP1_SOURCE_DOOR_ROUTE_CONFIG"),route=std::getenv("HP1_SOURCE_DOOR_ROUTE_CSV");
        if(!config||!route)throw std::runtime_error("Source door input configuration required");
        std::ifstream cfg(config);if(!(cfg>>origin_>>destination_>>script_>>target_>>identity_>>door_position_[0]>>door_position_[1]>>door_position_[2]))throw std::runtime_error("Source door configuration malformed");
        std::string extra;if(cfg>>extra||origin_.empty()||destination_.empty()||!target_||!identity_)throw std::runtime_error("Source door configuration extent differs");
        std::ifstream in(route);std::string line;if(!std::getline(in,line)||line!="x,y,z")throw std::runtime_error("Source door input CSV header differs");
        while(std::getline(in,line)){std::replace(line.begin(),line.end(),',',' ');std::istringstream row(line);std::array<std::int32_t,3> v;if(!(row>>v[0]>>v[1]>>v[2]))throw std::runtime_error("Source door input CSV row differs");path_.push_back(v);}
        if(path_.empty()||path_.size()>1024)throw std::runtime_error("Source door input path extent differs");
        trace_.open(out/"source-door-route.csv");if(!trace_)throw std::runtime_error("Source door input trace unavailable");
        trace_<<"update,scene,activations,scene_updates,x,y,z,locked,input,step,door_cursor,door_signal,checkpoint,health,request,arrival,control\n";
    }
    bool enabled()const noexcept{return enabled_;}
    bool done()const noexcept{return last_&&arrival_&&control_&&*last_>=*arrival_+120&&*last_>=*control_+90;}
    bool destination_matches(const NativePcSession& s)const noexcept{return s.world()&&s.world()->entry()&&s.world()->entry()->filename==destination_&&s.scene_activations()==1&&s.scene_completed_frames()>=120;}
    unsigned input(const NativePcSession& s,const std::filesystem::path& gam){
        const auto u=s.completed_frames();if(last_==u)return mask_;last_=u;mask_=0;if(!u||done())return 0;
        const auto* w=s.world();if(!w||!w->entry())throw std::runtime_error("Source door world unavailable");
        const auto scene=w->entry()->filename;const auto activations=s.scene_activations();
        if((!activations&&scene!=origin_)||(activations&&(activations!=1||scene!=destination_)))throw std::runtime_error("Source door actual destination differs");
        if(const auto* r=w->scene_transition_request();r&&r->handler_effects_complete&&r->target==target_&&!requested_){requested_=u;std::cout<<"PC_MAIN_SOURCE_DOOR_REQUEST update="<<u<<" target="<<target_<<" own="<<identity_<<" source_fields_forced=0\n";}
        NativeActorUpdateOrder order;std::string error;const auto* pools=w->actor_pools();
        if(!pools||!w->snapshot_actor_update_order(order,error))throw std::runtime_error("Source door actor owners unavailable: "+error);
        const auto root=pools->shared_words[9][1];const auto primary=std::find_if(order.normal.begin(),order.normal.end(),[&](const auto& a){return a.slot==root;});
        NativeActorVmSnapshot player;if(primary==order.normal.end()||!w->snapshot_actor_vm(gam,primary->record_index,player,error)||player.state.local_count<=63)throw std::runtime_error("Source door walking primary unavailable: "+error);
        const auto* progress=w->gameplay_progress();const auto* save=w->progress();const auto* g=w->actor_globals();const auto* text=w->dialogue_window();const auto* pad=w->primary_input();
        if(!progress||!progress->ready||!save||!g||!text||!pad||!pad->pad_known)throw std::runtime_error("Source door process controls unavailable");
        std::uint32_t health=0;for(unsigned b=0;b<4;++b){if(!save->primary_known[0x560+b])throw std::runtime_error("Source door health unknown");health|=std::uint32_t(save->primary[0x560+b])<<(8*b);}
        const auto& p=player.state.position_q12;const bool locked=g->values[4]||g->values[12]||g->script_frame_counter||text->active||player.state.locals[63];unsigned cursor=0,signal=0;
        if(activations){
            if(!approach_||!requested_)throw std::runtime_error("Source door activation lacks observed approach/request");
            if(!arrival_){arrival_=u;std::cout<<"PC_MAIN_SOURCE_DOOR_ACTIVATED update="<<u<<" scene="<<scene<<" pos="<<p[0]<<','<<p[1]<<','<<p[2]<<" source_fields_forced=0\n";}
            if(locked)control_.reset();else if(!control_){control_=u;std::cout<<"PC_MAIN_SOURCE_DOOR_CONTROL update="<<u<<" source_fields_forced=0\n";}
        }else{
            NativeActorVmSnapshot door;unsigned count=0;for(const auto& a:order.normal){NativeActorVmSnapshot d;
                if(w->snapshot_actor_vm(gam,a.record_index,d,error)&&d.entry.script_index==script_&&d.state.local_count>24&&d.state.locals[3]==std::int32_t(target_*4096)&&d.state.locals[4]==std::int32_t(identity_*4096)&&d.state.position_q12==door_position_){door=std::move(d);++count;}}
            if(count!=1)throw std::runtime_error("Source door script/map/identity/position ambiguous");
            cursor=door.state.cursor;const auto at=std::size_t(door.slot-pools->normal.base)+0x160;
            if(!callback_bytes_known(pools->normal.bytes,pools->normal.byte_known,at,4))throw std::runtime_error("Source door signal unknown");
            signal=callback_read(pools->normal.bytes,at,4);
            if(u>=120&&!locked){
                while(step_<path_.size()&&std::hypot(double(p[0])-path_[step_][0],double(p[2])-path_[step_][2])<250&&std::abs(p[1]-path_[step_][1])<500)++step_;
                const auto goal=step_<path_.size()?std::array<std::int32_t,2>{path_[step_][0],path_[step_][2]}:std::array<std::int32_t,2>{door.state.locals[15],door.state.locals[16]};
                navigation_.reset_route_steering();mask_=navigation_.steer_route_input(p,goal,pad->pad.camera_yaw,u);
                const bool near=std::hypot(double(p[0])-door_position_[0],double(p[2])-door_position_[2])<3000&&std::abs(p[1]-door_position_[1])<1000;
                if(near&&!approach_){approach_=u;std::cout<<"PC_MAIN_SOURCE_DOOR_APPROACH update="<<u<<" own="<<identity_<<" target="<<target_<<" signal="<<signal<<" source_fields_forced=0\n";}
                if(near&&u%45<2)mask_|=1u<<4;
            }
        }
        trace_<<u<<','<<scene<<','<<activations<<','<<s.scene_completed_frames()<<','<<p[0]<<','<<p[1]<<','<<p[2]<<','<<locked<<','<<mask_<<','<<step_<<','<<cursor<<','<<signal<<','<<unsigned(progress->scalars[0])<<','<<health<<','<<bool(requested_)<<','<<bool(arrival_)<<','<<bool(control_)<<'\n';trace_.flush();
        if(!health||u>3000)throw std::runtime_error("Source door input death/budget boundary; preserve source state");
        return mask_;
    }
};
}
