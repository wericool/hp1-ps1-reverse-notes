#pragma once
#include "native-main-library-check.h"
#include <fstream>
namespace hp1native {
// Ordinary input through original internal Door16, then actual Upper Castle6.
class NativeMainUpperCastle {
    NativeMainLibraryCheck navigation_;std::ofstream trace_;
    std::array<std::vector<std::array<std::int32_t,3>>,2> paths_;
    std::optional<std::uint64_t> last_,portal_approach_,portal_,portal_control_,exit_approach_,arrival_,control_;
    unsigned step_=0,mask_=0;bool enabled_=false;
public:
    NativeMainUpperCastle(const std::filesystem::path& out,bool enabled):enabled_(enabled){
        if(!enabled_)return;
        for(unsigned i=0;i<2;++i){const auto f=std::getenv(i?"HP1_UPPER_CASTLE_FOYER_ROUTE":"HP1_UPPER_CASTLE_HALL_ROUTE");if(!f)throw std::runtime_error("Upper castle ordinary input path required");
            std::ifstream in(f);std::string line;if(!std::getline(in,line)||line!="x,y,z")throw std::runtime_error("Upper castle path header differs");
            while(std::getline(in,line)){std::replace(line.begin(),line.end(),',',' ');std::istringstream row(line);std::array<std::int32_t,3> point;if(!(row>>point[0]>>point[1]>>point[2]))throw std::runtime_error("Upper castle path row differs");paths_[i].push_back(point);}
            if(paths_[i].empty()||paths_[i].size()>256)throw std::runtime_error("Upper castle path extent differs");
        }
        trace_.open(out/"upper-castle.csv");if(!trace_)throw std::runtime_error("Upper castle trace unavailable");
        trace_<<"update,scene,activations,scene_updates,x,y,z,locked,input,phase,step,door_cursor,quest83,learned102,checkpoint,portal,arrival,control\n";
    }
    bool enabled()const noexcept{return enabled_;}
    bool done()const noexcept{return last_&&arrival_&&control_&&*last_>=*arrival_+120&&*last_>=*control_+90;}
    bool destination_matches(const NativePcSession& s)const noexcept{return s.world()&&s.world()->entry()&&s.world()->entry()->filename=="T1L4M001.WAD"&&s.scene_activations()==1&&s.scene_completed_frames()>=120;}
    unsigned input(const NativePcSession& s,const std::filesystem::path& gam){
        const auto u=s.completed_frames();if(last_==u)return mask_;last_=u;mask_=0;if(!u||done())return 0;
        const auto* w=s.world();if(!w||!w->entry())throw std::runtime_error("Upper castle source world unavailable");
        const auto scene=w->entry()->filename;const auto activations=s.scene_activations();
        if((!activations&&scene!="T1L1M001.WAD")||(activations&&(activations!=1||scene!="T1L4M001.WAD")))throw std::runtime_error("Upper castle source destination differs");
        if(const auto* req=w->scene_transition_request();req&&req->handler_effects_complete&&req->target==141)std::cout<<"PC_MAIN_UPPER_CASTLE_SOURCE_REQUEST update="<<u<<" target141=1 source_fields_forced=0\n";
        bool quest=false,learned=false;const auto* progress=w->gameplay_progress();
        if(!progress||!progress->ready||!hp1_native::gameplay::progress_bit(*progress,83,quest)||!quest||!hp1_native::gameplay::progress_bit(*progress,102,learned)||!learned)throw std::runtime_error("Upper castle source learned/quest progression unavailable");
        NativeActorUpdateOrder order;std::string error;const auto* pools=w->actor_pools();
        if(!pools||!w->snapshot_actor_update_order(order,error))throw std::runtime_error("Upper castle actor order unavailable: "+error);
        const auto root=pools->shared_words[9][1];const auto primary=std::find_if(order.normal.begin(),order.normal.end(),[&](const auto& a){return a.slot==root;});
        NativeActorVmSnapshot player;if(primary==order.normal.end()||!w->snapshot_actor_vm(gam,primary->record_index,player,error)||player.state.local_count<=63)throw std::runtime_error("Upper castle source walking primary unavailable: "+error);
        const auto* g=w->actor_globals();const auto* text=w->dialogue_window();const auto* pad=w->primary_input();if(!g||!text||!pad||!pad->pad_known)throw std::runtime_error("Upper castle source input owners unavailable");
        const auto& p=player.state.position_q12;const bool locked=g->values[4]||g->values[12]||g->script_frame_counter||text->active||player.state.locals[63];unsigned cursor=0;
        if(activations){
            if(!portal_||!exit_approach_)throw std::runtime_error("Upper castle activation without observed original portal/exit approach");
            if(!arrival_){arrival_=u;std::cout<<"PC_MAIN_UPPER_CASTLE_ACTIVATED update="<<u<<" pos="<<p[0]<<','<<p[1]<<','<<p[2]<<" source_fields_forced=0\n";}
            if(locked)control_.reset();else if(!control_){control_=u;std::cout<<"PC_MAIN_UPPER_CASTLE_CONTROL update="<<u<<" source_fields_forced=0\n";}
        }else{
            if(portal_approach_&&!portal_&&std::hypot(double(p[0])-100352,double(p[2])-75776)<2500&&std::abs(p[1]-9225)<1000){portal_=u;step_=0;navigation_.reset_route_steering();std::cout<<"PC_MAIN_UPPER_CASTLE_INTERNAL_WARP update="<<u<<" destination_wp94=1 pos="<<p[0]<<','<<p[1]<<','<<p[2]<<" source_fields_forced=0\n";}
            if(portal_&&!locked&&!portal_control_){portal_control_=u;std::cout<<"PC_MAIN_UPPER_CASTLE_FOYER_CONTROL update="<<u<<" pos="<<p[0]<<','<<p[1]<<','<<p[2]<<" source_fields_forced=0\n";}
            const unsigned identity=portal_?6:16,target=portal_?141:0;const auto expected=portal_?std::array<std::int32_t,3>{100352,13321,55296}:std::array<std::int32_t,3>{116736,5129,28672};
            NativeActorVmSnapshot door;unsigned count=0;
            for(const auto& actor:order.normal){NativeActorVmSnapshot d;if(w->snapshot_actor_vm(gam,actor.record_index,d,error)&&d.entry.script_index==49&&d.state.local_count>24&&d.state.locals[3]==std::int32_t(target*4096)&&d.state.locals[4]==std::int32_t(identity*4096)&&d.state.position_q12==expected){door=std::move(d);++count;}}
            if(count!=1)throw std::runtime_error("Upper castle original door binding ambiguous");
            cursor=door.state.cursor;
            if(u>=120&&!locked){const auto& path=paths_[portal_?1:0];
                while(step_<path.size()&&std::hypot(double(p[0])-path[step_][0],double(p[2])-path[step_][2])<250&&std::abs(p[1]-path[step_][1])<500)++step_;
                const auto goal=step_<path.size()?std::array<std::int32_t,2>{path[step_][0],path[step_][2]}:std::array<std::int32_t,2>{door.state.locals[15],door.state.locals[16]};
                navigation_.reset_route_steering();mask_=navigation_.steer_route_input(p,goal,pad->pad.camera_yaw,u);
                const bool near=std::hypot(double(p[0])-expected[0],double(p[2])-expected[2])<3000&&std::abs(p[1]-expected[1])<1000;
                if(near){auto& approach=portal_?exit_approach_:portal_approach_;if(!approach){approach=u;std::cout<<"PC_MAIN_UPPER_CASTLE_DOOR_APPROACH update="<<u<<" own="<<identity<<" source_fields_forced=0\n";}if(u%45<2)mask_|=1u<<4;}
            }
        }
        trace_<<u<<','<<scene<<','<<activations<<','<<s.scene_completed_frames()<<','<<p[0]<<','<<p[1]<<','<<p[2]<<','<<locked<<','<<mask_<<','<<(activations?2:portal_?1:0)<<','<<step_<<','<<cursor<<','<<quest<<','<<learned<<','<<unsigned(progress->scalars[0])<<','<<bool(portal_)<<','<<bool(arrival_)<<','<<bool(control_)<<'\n';trace_.flush();
        if(u>2400)throw std::runtime_error("Upper castle ordinary input budget reached; retain source state");
        return mask_;
    }
};
}
