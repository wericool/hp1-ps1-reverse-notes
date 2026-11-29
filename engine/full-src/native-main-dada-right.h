#pragma once
#include "native-main-library-check.h"
#include "native-main-source-door.h"
#include "native-main-dada-skull.h"
#include <fstream>
namespace hp1native {
// Optional ordinary input after original Door45/44. Does not write engine state.
class NativeMainDadaRight {
    NativeMainLibraryCheck navigation_;std::ofstream trace_;NativeMainDadaSkull skull_;
    std::vector<std::array<std::int32_t,3>> path_;
    std::optional<std::uint64_t> last_,start_,warp_,control_;
    std::optional<std::size_t> door_record_;
    unsigned mask_=0,step_=0;bool enabled_=false;
public:
    NativeMainDadaRight(const std::filesystem::path& out,bool enabled):skull_(out,enabled&&std::getenv("HP1_DADA_CURSES_RIGHT_SKULL_CHECK")),enabled_(enabled){
        if(!enabled_){return;}
        const auto file=std::getenv("HP1_CURSES_RIGHT_FILE");if(!file)throw std::runtime_error("Curses right route file required");
        std::ifstream in(file);std::string line;if(!in||!std::getline(in,line)||line!="x,y,z")throw std::runtime_error("Curses right header unavailable");
        while(std::getline(in,line)){std::replace(line.begin(),line.end(),',',' ');std::istringstream row(line);std::array<std::int32_t,3> p;if(!(row>>p[0]>>p[1]>>p[2]))throw std::runtime_error("Curses right point malformed");path_.push_back(p);}
        if(path_.empty()||path_.size()>256)throw std::runtime_error("Curses right path size invalid");
        trace_.open(out/"dada-right.csv");if(!trace_)throw std::runtime_error("Curses right trace unavailable");
        trace_<<"update,x,y,z,locked,input,step,door_cursor,mask45,health,warp\n";
    }
    bool enabled()const noexcept{return enabled_;}
    bool active()const noexcept{return bool(start_);}
    bool done()const noexcept{return skull_.enabled()?skull_.done():last_&&control_&&*last_>=*control_+90;}
    unsigned input(const NativePcSession& s,const std::filesystem::path& gam,const NativeActorVmSnapshot& player,bool locked){
        const auto u=s.completed_frames();if(last_==u){return mask_;}last_=u;mask_=0;
        if(skull_.enabled()&&(skull_.active()||(control_&&u>=*control_+90)))return mask_=skull_.input(s,gam,player,locked);
        const auto* w=s.world();const auto* pad=w->primary_input();const auto* save=w->progress();const auto* progress=w->gameplay_progress();std::string error;
        if(!pad||!pad->pad_known||!save||!progress||!progress->ready||std::uint8_t(progress->scalars[45])!=2)throw std::runtime_error("Right route requires preserved first curse mask2");
        if(!start_){start_=u;std::cout<<"PC_MAIN_CURSES_RIGHT_START update="<<u<<" source_fields_forced=0\n";}
        NativeActorVmSnapshot door;if(!native_main_source_door(*w,gam,21,door_record_,door,error))throw std::runtime_error("Original Door29 identity unavailable: "+error);
        const auto& p=player.state.position_q12;
        if(!warp_&&p[0]>170000&&p[0]<182000&&p[2]>24000&&p[2]<30000){warp_=u;std::cout<<"PC_MAIN_CURSES_DOOR29_WARP update="<<u<<" pos="<<p[0]<<','<<p[1]<<','<<p[2]<<" source_fields_forced=0\n";}
        if(warp_){if(locked)control_.reset();else if(!control_){control_=u;std::cout<<"PC_MAIN_CURSES_RIGHT_CONTROL update="<<u<<" source_fields_forced=0\n";}}
        else if(!locked){
            while(step_<path_.size()&&std::hypot(double(p[0])-path_[step_][0],double(p[2])-path_[step_][2])<600&&std::abs(p[1]-path_[step_][1])<600)++step_;
            const auto target=step_<path_.size()?std::array<std::int32_t,2>{path_[step_][0],path_[step_][2]}:std::array<std::int32_t,2>{door.state.position_q12[0],door.state.position_q12[2]};
            navigation_.reset_route_steering();mask_=navigation_.steer_route_input(p,target,pad->pad.camera_yaw,u);
            if(p[0]>180000&&std::hypot(double(p[0])-target[0],double(p[2])-target[1])<2000)mask_|=1u<<8;
            if(step_>=path_.size()&&u%45<2)mask_|=1u<<4;
        }
        std::uint32_t health=0;for(unsigned i=0;i<4;++i){if(!save->primary_known[0x560+i])throw std::runtime_error("Right route health unknown");health|=std::uint32_t(save->primary[0x560+i])<<(8*i);}
        trace_<<u<<','<<p[0]<<','<<p[1]<<','<<p[2]<<','<<locked<<','<<mask_<<','<<step_<<','<<door.state.cursor<<",2,"<<health<<','<<bool(warp_)<<'\n';trace_.flush();
        if(!health)throw std::runtime_error("Right route reached actual death");
        if(u>*start_+1800)throw std::runtime_error("Right input route budget reached; preserve actual evidence");
        return mask_;
    }
};
}
