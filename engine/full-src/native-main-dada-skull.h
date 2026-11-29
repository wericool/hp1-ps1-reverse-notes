#pragma once
#include "native-main-library-check.h"
#include "native-main-sound-watch.h"
#include <fstream>
namespace hp1native {
class NativeMainDadaSkull {
    NativeMainLibraryCheck navigation_;std::ofstream trace_;NativeMainSoundWatch sound_watch_;
    std::vector<std::array<std::int32_t,3>> path_;
    std::optional<std::uint64_t> last_,start_,cast_,collected_,control_,quest_cleared_;
    unsigned step_=0,mask_=0,casts_=0,cast_step_=8;bool enabled_=false,require_quest_clear_=false;
    unsigned skull_record_=46,skull_mask_=2,initial_mask_=0;
public:
    NativeMainDadaSkull(const std::filesystem::path& out,bool enabled):sound_watch_(out,enabled&&std::getenv("HP1_CURSES_SKULL_AUDIO_WATCH")),enabled_(enabled){
        if(!enabled_){return;}
        if(const auto value=std::getenv("HP1_CURSES_SKULL_RECORD"))skull_record_=unsigned(std::stoul(value));
        if(skull_record_==30)skull_mask_=8;else if(skull_record_==42)skull_mask_=1;else if(skull_record_==46)skull_mask_=2;else if(skull_record_==54)skull_mask_=4;else throw std::runtime_error("Curses input requires an original SkullCollectable record");
        if(const auto value=std::getenv("HP1_CURSES_SKULL_INITIAL_MASK"))initial_mask_=unsigned(std::stoul(value));
        if(initial_mask_>15||(initial_mask_&skull_mask_))throw std::runtime_error("Curses skull initial mask already contains target or is invalid");
        require_quest_clear_=std::getenv("HP1_CURSES_SKULL_REQUIRE_QUEST_CLEAR")!=nullptr;
        if(require_quest_clear_&&(skull_record_!=54||initial_mask_!=11))throw std::runtime_error("Quest-clear observer requires original last curse54 after mask11");
        const auto name=std::getenv("HP1_CURSES_SKULL_FILE");if(!name)throw std::runtime_error("Curses skull input file required");std::ifstream in(name);std::string line;
        if(!in||!std::getline(in,line)||line!="x,y,z")throw std::runtime_error("Curses skull input header unavailable");
        while(std::getline(in,line)){std::replace(line.begin(),line.end(),',',' ');std::istringstream row(line);std::array<std::int32_t,3> p;if(!(row>>p[0]>>p[1]>>p[2]))throw std::runtime_error("Curses skull malformed point");path_.push_back(p);}
        if(path_.empty()||path_.size()>256)throw std::runtime_error("Curses skull path size invalid");
        if(const auto value=std::getenv("HP1_CURSES_SKULL_CAST_STEP"))cast_step_=unsigned(std::stoul(value));
        if(cast_step_>=path_.size())throw std::runtime_error("Curses skull cast approach index invalid");
        trace_.open(out/"dada-skull.csv");if(!trace_)throw std::runtime_error("Curses skull trace unavailable");
        trace_<<"update,x,y,z,locked,input,step,target,skull_live,skull_cursor,skull_x,skull_y,skull_z,mask45,cast,charge,spell_mask,health,quest83_known,quest83\n";
    }
    bool enabled()const noexcept{return enabled_;}
    bool active()const noexcept{return bool(start_);}
    bool done()const noexcept{return (!require_quest_clear_||quest_cleared_)&&last_&&control_&&*last_>=*control_+sound_watch_.settle_updates();}
    unsigned input(const NativePcSession& s,const std::filesystem::path& gam,const NativeActorVmSnapshot& player,bool locked){
        const auto u=s.completed_frames();if(last_==u){return mask_;}
        last_=u;mask_=0;if(done()){return 0;}
        const auto* w=s.world();const auto* g=w->actor_globals();const auto* pad=w->primary_input();const auto* progress=w->gameplay_progress();std::string error;
        if(!g||!pad||!pad->pad_known||!progress||!progress->ready)throw std::runtime_error("Curses skull source state unavailable");
        const unsigned bits=std::uint8_t(progress->scalars[45]);
        if(!start_){if(bits!=initial_mask_)throw std::runtime_error("Curse input initial saved mask differs");start_=u;std::cout<<"PC_MAIN_CURSES_FIRST_SKULL_START update="<<u<<" record="<<skull_record_<<" source_fields_forced=0\n";}
        if(bits!=initial_mask_&&bits!=(initial_mask_|skull_mask_))throw std::runtime_error("Curse input unexpectedly changed another original curse bit");
        NativeActorUpdateOrder order;if(!w->snapshot_actor_update_order(order,error))throw std::runtime_error("Curses skull current actor order unavailable");
        const bool live=std::any_of(order.normal.begin(),order.normal.end(),[&](const auto& a){return a.record_index==skull_record_;});NativeActorVmSnapshot skull;
        if(live&&(!w->snapshot_actor_vm(gam,skull_record_,skull,error)||skull.entry.script_index!=11||skull.state.local_count<2||skull.state.locals[1]!=std::int32_t(skull_mask_*4096)))throw std::runtime_error("Original curse record/mask differs: "+error);
        if(!live&&!collected_&&!(bits&skull_mask_))throw std::runtime_error("Curse absent before original collection");
        std::uint32_t target=0;if(g->value_kind[59]==hp1_native::gameplay::ValueKind::ActorReference&&!w->snapshot_actor_reference(g->values[59],g->value_origin[59],target,error))throw std::runtime_error("Curses skull selected target unavailable: "+error);
        const auto& p=player.state.position_q12;
        if((bits&skull_mask_)&&!collected_){if(!cast_)throw std::runtime_error("Curse collection lacks observed ordinary targeted cast");collected_=u;std::cout<<"PC_MAIN_CURSES_FIRST_SKULL_COLLECTED update="<<u<<" record="<<skull_record_<<" mask45="<<bits<<" source_fields_forced=0\n";}
        bool quest_clear=false;const bool quest_known=hp1_native::gameplay::progress_bit(*progress,83,quest_clear);
        if(require_quest_clear_){
            if(!quest_known)throw std::runtime_error("Final curse original quest bit83 unavailable");
            if(quest_clear&&!collected_)throw std::runtime_error("Quest cleared without observed final ordinary cast/collection");
            if(quest_clear&&!quest_cleared_){quest_cleared_=u;std::cout<<"PC_MAIN_CURSES_ORIGINAL_QUEST_CLEARED update="<<u<<" bit83=1 mask45="<<bits<<" source_fields_forced=0\n";}
        }
        sound_watch_.capture(*w,u,live,live?skull.slot:0);
        if(collected_){if(locked||(require_quest_clear_&&!quest_cleared_))control_.reset();else if(!control_)control_=u;}
        else if(!locked){
            while(step_<path_.size()&&std::hypot(double(p[0])-path_[step_][0],double(p[2])-path_[step_][2])<250&&std::abs(p[1]-path_[step_][1])<500){++step_;}
            if(cast_&&u<*cast_+45)mask_=1u<<5;
            else if(cast_&&u<*cast_+140)mask_=0;
            else if(live&&step_>=cast_step_&&target==skull.slot){if(casts_>=3)throw std::runtime_error("Three ordinary casts did not dispel first curse");cast_=u;++casts_;mask_=1u<<5;std::cout<<"PC_MAIN_CURSES_FIRST_SKULL_CAST update="<<u<<" target="<<target<<" mask45="<<bits<<" source_fields_forced=0\n";}
            else if(step_<path_.size()){navigation_.reset_route_steering();mask_=navigation_.steer_route_input(p,{path_[step_][0],path_[step_][2]},pad->pad.camera_yaw,u);}
            else{navigation_.reset_route_steering();mask_=navigation_.steer_route_input(p,{skull.state.position_q12[0],skull.state.position_q12[2]},pad->pad.camera_yaw,u);}
        }
        const auto* save=w->progress();std::uint32_t health=0;if(!save)throw std::runtime_error("Curses skull health unavailable");for(unsigned i=0;i<4;++i){if(!save->primary_known[0x560+i])throw std::runtime_error("Curses skull health unknown");health|=std::uint32_t(save->primary[0x560+i])<<(8*i);}
        trace_<<u<<','<<p[0]<<','<<p[1]<<','<<p[2]<<','<<locked<<','<<mask_<<','<<step_<<','<<target<<','<<live<<','<<(live?skull.state.cursor:0)<<','<<(live?skull.state.position_q12[0]:0)<<','<<(live?skull.state.position_q12[1]:0)<<','<<(live?skull.state.position_q12[2]:0)<<','<<bits<<','<<bool(cast_)<<','<<player.state.locals[39]<<','<<g->values[61]<<','<<health<<','<<quest_known<<','<<quest_clear<<'\n';trace_.flush();
        if(!health)throw std::runtime_error("First curse input reached actual death; preserve observed state");
        if(u>*start_+1600)throw std::runtime_error("First curse input budget reached; preserve source state");
        return mask_;
    }
};
}
