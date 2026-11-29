#pragma once
#include "native-main-library-check.h"
#include "native-main-dada-skull.h"
#include <fstream>
namespace hp1native {
// Optional ordinary input only; the original portal must perform the warp.
class NativeMainDadaUpperExit {
    NativeMainLibraryCheck navigation_;std::ofstream trace_;NativeMainDadaSkull skull_;
    std::vector<std::array<std::int32_t,3>> path_;
    std::optional<std::uint64_t> last_,start_,warp_,control_;
    unsigned step_=0,mask_=0;bool enabled_=false;
public:
    NativeMainDadaUpperExit(const std::filesystem::path& out,bool enabled):skull_(out,enabled&&std::getenv("HP1_DADA_CURSES_UPPER_SKULL_CHECK")),enabled_(enabled){
        if(!enabled_)return;
        const auto file=std::getenv("HP1_CURSES_UPPER_EXIT_FILE");if(!file)throw std::runtime_error("Upper exit route required");
        std::ifstream in(file);std::string line;if(!in||!std::getline(in,line)||line!="x,y,z")throw std::runtime_error("Upper exit route header unavailable");
        while(std::getline(in,line)){std::replace(line.begin(),line.end(),',',' ');std::istringstream row(line);std::array<std::int32_t,3> p;if(!(row>>p[0]>>p[1]>>p[2]))throw std::runtime_error("Upper exit point malformed");path_.push_back(p);}
        if(path_.empty()||path_.size()>256)throw std::runtime_error("Upper exit route size invalid");
        trace_.open(out/"dada-upper-exit.csv");if(!trace_)throw std::runtime_error("Upper exit trace unavailable");trace_<<"update,x,y,z,locked,input,step,warp,health,mask45\n";
    }
    bool enabled()const noexcept{return enabled_;}
    bool active()const noexcept{return bool(start_);}
    bool done()const noexcept{return skull_.enabled()?skull_.done():last_&&control_&&*last_>=*control_+90;}
    unsigned input(const NativePcSession& s,const std::filesystem::path& gam,const NativeActorVmSnapshot& player,bool locked){
        const auto u=s.completed_frames();if(last_==u)return mask_;last_=u;mask_=0;
        if(skull_.enabled()&&(skull_.active()||(control_&&u>=*control_+90)))return mask_=skull_.input(s,gam,player,locked);
        const auto* w=s.world();const auto* pad=w->primary_input();const auto* save=w->progress();const auto* progress=w->gameplay_progress();std::string error;
        if(!pad||!pad->pad_known||!save||!progress||!progress->ready||std::uint8_t(progress->scalars[45])!=10)throw std::runtime_error("Upper exit source owners/mask10 unavailable");
        NativeActorVmSnapshot door,dest;
        if(!w->snapshot_actor_vm(gam,181,door,error)||door.entry.script_index!=30||door.state.position_q12[0]!=131072||door.state.position_q12[2]!=43008||!w->snapshot_actor_vm(gam,180,dest,error)||dest.entry.script_index!=30||dest.state.position_q12[0]!=163840||dest.state.position_q12[2]!=10240)throw std::runtime_error("Original portal181/180 unavailable: "+error);
        const auto& p=player.state.position_q12;
        if(!start_){start_=u;std::cout<<"PC_MAIN_CURSES_UPPER_EXIT_START update="<<u<<" source_fields_forced=0\n";}
        if(!warp_&&std::hypot(double(p[0])-dest.state.position_q12[0],double(p[2])-dest.state.position_q12[2])<2500&&std::abs(p[1]-dest.state.position_q12[1])<2000){warp_=u;std::cout<<"PC_MAIN_CURSES_PORTAL181_WARP update="<<u<<" pos="<<p[0]<<','<<p[1]<<','<<p[2]<<" source_fields_forced=0\n";}
        if(warp_){if(locked)control_.reset();else if(!control_){control_=u;std::cout<<"PC_MAIN_CURSES_UPPER_EXIT_CONTROL update="<<u<<" source_fields_forced=0\n";}}
        else if(!locked){
            while(step_<path_.size()&&std::hypot(double(p[0])-path_[step_][0],double(p[2])-path_[step_][2])<250&&std::abs(p[1]-path_[step_][1])<500)++step_;
            const auto goal=step_<path_.size()?std::array<std::int32_t,2>{path_[step_][0],path_[step_][2]}:std::array<std::int32_t,2>{door.state.position_q12[0],door.state.position_q12[2]};
            navigation_.reset_route_steering();mask_=navigation_.steer_route_input(p,goal,pad->pad.camera_yaw,u);
            if(step_>=path_.size()&&u%45<2)mask_|=1u<<4;
        }
        std::uint32_t health=0;for(unsigned i=0;i<4;++i){if(!save->primary_known[0x560+i])throw std::runtime_error("Upper exit health unknown");health|=std::uint32_t(save->primary[0x560+i])<<(8*i);}
        trace_<<u<<','<<p[0]<<','<<p[1]<<','<<p[2]<<','<<locked<<','<<mask_<<','<<step_<<','<<bool(warp_)<<','<<health<<",10\n";trace_.flush();
        if(!health)throw std::runtime_error("Upper exit reached actual death");
        if(u>*start_+900)throw std::runtime_error("Upper exit input budget reached; preserve actual state");
        return mask_;
    }
};
}
