#pragma once
#include "native-main-library-check.h"
#include "native-main-source-door.h"
#include "native-main-dada-skull.h"
#include <fstream>
namespace hp1native {
class NativeMainDadaDoor56 {
    NativeMainLibraryCheck navigation_;std::ofstream trace_;NativeMainDadaSkull skull_;
    std::vector<std::array<std::int32_t,3>> path_;
    std::optional<std::uint64_t> last_,start_,warp_,control_,jump_;
    std::optional<std::size_t> source_,destination_;
    unsigned step_=0,mask_=0;bool enabled_=false;
public:
    NativeMainDadaDoor56(const std::filesystem::path& out,bool enabled):skull_(out,enabled&&std::getenv("HP1_DADA_CURSES_FINAL_SKULL_CHECK")),enabled_(enabled){
        if(!enabled_)return;
        const auto initial=std::getenv("HP1_CURSES_NORTH_INITIAL_MASK");if(!initial||std::stoul(initial)!=11)throw std::runtime_error("Door56 input requires the original three-curse save");
        const auto file=std::getenv("HP1_CURSES_DOOR56_FILE");if(!file)throw std::runtime_error("Door56 input route required");
        std::ifstream in(file);std::string line;if(!in||!std::getline(in,line)||line!="x,y,z")throw std::runtime_error("Door56 route header unavailable");
        while(std::getline(in,line)){std::replace(line.begin(),line.end(),',',' ');std::istringstream row(line);std::array<std::int32_t,3> p;if(!(row>>p[0]>>p[1]>>p[2]))throw std::runtime_error("Door56 route point malformed");path_.push_back(p);}
        if(path_.empty()||path_.size()>256)throw std::runtime_error("Door56 route size invalid");
        trace_.open(out/"dada-door56.csv");if(!trace_)throw std::runtime_error("Door56 trace unavailable");trace_<<"update,x,y,z,locked,input,step,door_cursor,floor,type,vertical,player_cursor,local12,health,mask45,warp\n";
    }
    bool enabled()const noexcept{return enabled_;}
    bool active()const noexcept{return bool(start_);}
    bool done()const noexcept{return skull_.enabled()?skull_.done():last_&&control_&&*last_>=*control_+90;}
    unsigned input(const NativePcSession& s,const std::filesystem::path& gam,const NativeActorVmSnapshot& player,bool locked){
        const auto u=s.completed_frames();if(last_==u)return mask_;last_=u;mask_=0;
        if(skull_.enabled()&&(skull_.active()||(control_&&u>=*control_+90)))return mask_=skull_.input(s,gam,player,locked);
        const auto* w=s.world();const auto* pad=w->primary_input();const auto* g=w->actor_globals();const auto* pools=w->actor_pools();const auto* save=w->progress();const auto* progress=w->gameplay_progress();std::string error;
        if(!pad||!pad->pad_known||!g||!pools||!save||!progress||!progress->ready||std::uint8_t(progress->scalars[45])!=11||player.slot<pools->normal.base)throw std::runtime_error("Door56 source owners/mask11 unavailable");
        NativeActorVmSnapshot door,dest;
        if(!native_main_source_door(*w,gam,27,source_,door,error)||door.state.position_q12[0]!=96256||door.state.position_q12[2]!=18432||!native_main_source_door(*w,gam,26,destination_,dest,error)||dest.state.position_q12[0]!=133120||dest.state.position_q12[2]!=67584)throw std::runtime_error("Original Door56/55 identity unavailable: "+error);
        const auto& p=player.state.position_q12;const auto& pool=pools->normal;const auto at=std::size_t(player.slot-pool.base);
        if(!callback_bytes_known(pool.bytes,pool.byte_known,at+0xe8,4)||!callback_bytes_known(pool.bytes,pool.byte_known,at+0xee,2))throw std::runtime_error("Door56 actual floor unknown");
        const auto floor=std::int32_t(callback_read(pool.bytes,at+0xe8,4));const auto type=callback_read(pool.bytes,at+0xee,2);
        if(!start_){start_=u;std::cout<<"PC_MAIN_CURSES_DOOR56_START update="<<u<<" source_fields_forced=0\n";}
        if(!warp_&&std::hypot(double(p[0])-dest.state.position_q12[0],double(p[2])-dest.state.position_q12[2])<2500&&std::abs(p[1]-dest.state.position_q12[1])<2000){warp_=u;std::cout<<"PC_MAIN_CURSES_DOOR56_WARP update="<<u<<" pos="<<p[0]<<','<<p[1]<<','<<p[2]<<" source_fields_forced=0\n";}
        if(warp_){if(locked)control_.reset();else if(!control_){control_=u;std::cout<<"PC_MAIN_CURSES_DOOR55_CONTROL update="<<u<<" source_fields_forced=0\n";}}
        else if(!locked){
            while(step_<path_.size()&&std::hypot(double(p[0])-path_[step_][0],double(p[2])-path_[step_][2])<250&&std::abs(p[1]-path_[step_][1])<500)++step_;
            const auto goal=step_<path_.size()?std::array<std::int32_t,2>{path_[step_][0],path_[step_][2]}:std::array<std::int32_t,2>{door.state.position_q12[0],door.state.position_q12[2]};
            navigation_.reset_route_steering();mask_=navigation_.steer_route_input(p,goal,pad->pad.camera_yaw,u);
            if(step_<path_.size()&&path_[step_][1]-p[1]>500&&(type&3)==1&&std::abs(p[1]-floor)<200&&g->values[16]<=0&&(!jump_||u>*jump_+45)){mask_|=1u<<4;jump_=u;}
            if(step_>=path_.size()&&u%45<2)mask_|=1u<<4;
        }
        std::uint32_t health=0;for(unsigned i=0;i<4;++i){if(!save->primary_known[0x560+i])throw std::runtime_error("Door56 health unknown");health|=std::uint32_t(save->primary[0x560+i])<<(8*i);}
        trace_<<u<<','<<p[0]<<','<<p[1]<<','<<p[2]<<','<<locked<<','<<mask_<<','<<step_<<','<<door.state.cursor<<','<<floor<<','<<type<<','<<g->values[16]<<','<<player.state.cursor<<','<<player.state.locals[12]<<','<<health<<",11,"<<bool(warp_)<<'\n';trace_.flush();
        if(!health)throw std::runtime_error("Door56 input reached actual death");
        if(u>*start_+1200)throw std::runtime_error("Door56 input budget reached; preserve actual state");
        return mask_;
    }
};
}
