#pragma once
#include "native-main-library-check.h"
#include <fstream>
namespace hp1native {
// Opt-in ordinary input only. Observe actual quest exit and new scene ownership.
class NativeMainDadaExit {
    NativeMainLibraryCheck navigation_;std::ofstream trace_;
    std::vector<std::array<std::int32_t,3>> path_;
    std::optional<std::uint64_t> last_,approach_,arrival_,control_;
    unsigned mask_=0,step_=0;bool enabled_=false,castle_=false,main_=false;
public:
    NativeMainDadaExit(const std::filesystem::path& out,bool enabled):enabled_(enabled){
        if(!enabled_)return;
        castle_=std::getenv("HP1_DADA_CASTLE_EXIT_CHECK")!=nullptr;
        main_=std::getenv("HP1_DADA_MAIN_CASTLE_CHECK")!=nullptr;
        const auto file=std::getenv("HP1_DADA_EXIT_ROUTE_FILE");if(!file)throw std::runtime_error("DADA exit input path required");
        std::ifstream in(file);std::string line;if(!std::getline(in,line)||line!="x,y,z")throw std::runtime_error("DADA exit path header invalid");
        while(std::getline(in,line)){std::replace(line.begin(),line.end(),',',' ');std::istringstream row(line);std::array<std::int32_t,3> p;if(!(row>>p[0]>>p[1]>>p[2]))throw std::runtime_error("DADA exit path point invalid");path_.push_back(p);}
        if(path_.empty()||path_.size()>256)throw std::runtime_error("DADA exit path extent invalid");
        trace_.open(out/"dada-exit.csv");if(!trace_)throw std::runtime_error("DADA exit trace unavailable");
        trace_<<"update,scene,activations,scene_updates,x,y,z,locked,input,step,door_cursor,mask45,quest83,arrival,control\n";
    }
    bool enabled()const noexcept{return enabled_;}
    bool done()const noexcept{return last_&&arrival_&&control_&&*last_>=*arrival_+120&&*last_>=*control_+90;}
    bool destination_matches(const NativePcSession& s)const noexcept{return s.world()&&s.world()->entry()&&s.world()->entry()->filename==(main_?"T1L1M001.WAD":castle_?"T1L1M004.WAD":"T1L3M001.WAD")&&s.scene_activations()==1&&s.scene_completed_frames()>=120;}
    unsigned input(const NativePcSession& s,const std::filesystem::path& gam){
        const auto u=s.completed_frames();if(last_==u)return mask_;last_=u;mask_=0;if(!u||done())return 0;
        const auto* w=s.world();if(!w||!w->entry())throw std::runtime_error("DADA exit source world unavailable");
        const auto scene=w->entry()->filename;const auto activations=s.scene_activations();
        if((!activations&&scene!=(main_?"T1L1M004.WAD":castle_?"T1L3M001.WAD":"T1L3M002.WAD"))||(activations&&(activations!=1||scene!=(main_?"T1L1M001.WAD":castle_?"T1L1M004.WAD":"T1L3M001.WAD"))))throw std::runtime_error("DADA exit unexpected source scene/activation");
        if(const auto* request=w->scene_transition_request();request&&request->handler_effects_complete&&request->target==(main_?111u:castle_?114u:131u))std::cout<<"PC_MAIN_DADA_EXIT_SOURCE_REQUEST update="<<u<<" target="<<request->target<<" source_fields_forced=0\n";
        bool quest=false,learned=false;const auto* progress=w->gameplay_progress();
        if(!progress||!progress->ready||!hp1_native::gameplay::progress_bit(*progress,83,quest)||!quest||!hp1_native::gameplay::progress_bit(*progress,102,learned)||!learned||std::uint8_t(progress->scalars[45])!=15)throw std::runtime_error("DADA exit requires genuine saved four curses and original quest83");
        NativeActorUpdateOrder order;std::string error;const auto* pools=w->actor_pools();
        if(!pools||!w->snapshot_actor_update_order(order,error))throw std::runtime_error("DADA exit actor owners unavailable: "+error);
        const auto primary=pools->shared_words[9][1];const auto member=std::find_if(order.normal.begin(),order.normal.end(),[&](const auto& a){return a.slot==primary;});
        NativeActorVmSnapshot player;if(member==order.normal.end()||!w->snapshot_actor_vm(gam,member->record_index,player,error)||player.state.local_count<=63)throw std::runtime_error("DADA exit original walking primary unavailable: "+error);
        const auto* g=w->actor_globals();const auto* text=w->dialogue_window();const auto* pad=w->primary_input();if(!g||!text||!pad||!pad->pad_known)throw std::runtime_error("DADA exit source controls unavailable");
        const auto& p=player.state.position_q12;const bool locked=g->values[4]||g->values[12]||g->script_frame_counter||text->active||player.state.locals[63];
        unsigned cursor=0;
        if(activations){
            if(!approach_)throw std::runtime_error("DADA exit activation without observed door approach");
            if(!arrival_){arrival_=u;std::cout<<"PC_MAIN_DADA_EXIT_ACTIVATED update="<<u<<" scene="<<scene<<" pos="<<p[0]<<','<<p[1]<<','<<p[2]<<" source_fields_forced=0\n";}
            if(locked)control_.reset();else if(!control_){control_=u;std::cout<<"PC_MAIN_DADA_EXIT_CONTROL update="<<u<<" source_fields_forced=0\n";}
        }else{
            NativeActorVmSnapshot door;
            if(castle_){
                unsigned count=0;
                for(const auto& actor:order.normal){NativeActorVmSnapshot d;
                    if(w->snapshot_actor_vm(gam,actor.record_index,d,error)&&d.entry.script_index==(main_?44u:55u)&&d.state.local_count>24&&d.state.locals[3]==(main_?111:114)*4096&&d.state.locals[4]==(main_?12:13)*4096&&d.state.position_q12==(main_?std::array<std::int32_t,3>{6144,25097,120832}:std::array<std::int32_t,3>{22528,1033,67584})){door=std::move(d);++count;}}
                if(count!=1)throw std::runtime_error("DADA castle exit own13/map114 identity ambiguous");
            }else if(!w->snapshot_actor_vm(gam,13,door,error)||door.entry.script_index!=8||door.state.local_count<25||door.state.locals[0]!=131*4096||door.state.locals[1]!=18*4096||door.state.position_q12!=std::array<std::int32_t,3>{30720,5129,59392})throw std::runtime_error("DADA exit original Door13 identity unavailable: "+error);
            cursor=door.state.cursor;
            if(u>=120&&!locked){
                while(step_<path_.size()&&std::hypot(double(p[0])-path_[step_][0],double(p[2])-path_[step_][2])<250&&std::abs(p[1]-path_[step_][1])<500)++step_;
                const auto goal=step_<path_.size()?std::array<std::int32_t,2>{path_[step_][0],path_[step_][2]}:std::array<std::int32_t,2>{door.state.locals[castle_?15:19],door.state.locals[castle_?16:20]};
                navigation_.reset_route_steering();mask_=navigation_.steer_route_input(p,goal,pad->pad.camera_yaw,u);
                if(!approach_&&std::hypot(double(p[0])-door.state.position_q12[0],double(p[2])-door.state.position_q12[2])<3500){approach_=u;std::cout<<"PC_MAIN_DADA_EXIT_APPROACH update="<<u<<" source_door13=1 source_fields_forced=0\n";}
                if(approach_&&u%45<2)mask_|=1u<<4;
            }
        }
        trace_<<u<<','<<scene<<','<<activations<<','<<s.scene_completed_frames()<<','<<p[0]<<','<<p[1]<<','<<p[2]<<','<<locked<<','<<mask_<<','<<step_<<','<<cursor<<','<<unsigned(std::uint8_t(progress->scalars[45]))<<','<<quest<<','<<bool(arrival_)<<','<<bool(control_)<<'\n';trace_.flush();
        if(u>1800)throw std::runtime_error("DADA exit input budget reached; preserve observed source state");
        return mask_;
    }
};
}
