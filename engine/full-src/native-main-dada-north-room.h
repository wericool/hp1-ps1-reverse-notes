#pragma once
#include "native-main-library-check.h"
#include "native-main-dada-north-exit.h"
#include "native-main-dada-door86.h"
#include <fstream>
namespace hp1native {
// Optional real keyboard input. Navigation hints never establish contact:
// source EE/F0/E8 and the current table slot authenticate each landing.
class NativeMainDadaNorthRoom {
    NativeMainLibraryCheck navigation_;std::ofstream trace_;NativeMainDadaNorthExit exit_;NativeMainDadaDoor86 door86_;
    std::vector<std::array<std::int32_t,3>> approach_;
    std::optional<std::uint64_t> last_,start_,launch_,complete_;
    unsigned mask_=0,step_=0,table_=0,expected_mask_=10;bool enabled_=false,centering_=false,far_=false;
public:
    NativeMainDadaNorthRoom(const std::filesystem::path& out,bool enabled):exit_(out,enabled&&std::getenv("HP1_DADA_CURSES_NORTH_EXIT_CHECK")),door86_(out,enabled&&std::getenv("HP1_DADA_CURSES_NORTH_DOOR86_CHECK")),enabled_(enabled){
        if(!enabled_)return;
        if(const auto initial=std::getenv("HP1_CURSES_NORTH_INITIAL_MASK"))expected_mask_=unsigned(std::stoul(initial));
        if(expected_mask_!=10&&expected_mask_!=11)throw std::runtime_error("Northern room input mask unsupported");
        if(exit_.enabled()&&door86_.enabled())throw std::runtime_error("Northern room input exits are mutually exclusive");
        far_=std::getenv("HP1_DADA_CURSES_NORTH_ROOM_FAR_CHECK")!=nullptr;
        const auto name=std::getenv("HP1_CURSES_NORTH_ROOM_FILE");if(!name)throw std::runtime_error("Northern room approach file required");
        std::ifstream f(name);std::string row;if(!f||!std::getline(f,row)||row!="x,y,z")throw std::runtime_error("Northern room approach header unavailable");
        while(std::getline(f,row)){std::replace(row.begin(),row.end(),',',' ');std::istringstream in(row);std::array<std::int32_t,3> point;if(!(in>>point[0]>>point[1]>>point[2]))throw std::runtime_error("Northern room approach point malformed");approach_.push_back(point);}
        if(approach_.empty()||approach_.size()>256)throw std::runtime_error("Northern room approach size invalid");
        trace_.open(out/"dada-north-room.csv");if(!trace_)throw std::runtime_error("Northern room trace unavailable");trace_<<"update,x,y,z,locked,input,step,table,target_x,target_y,target_z,floor,type,support,contact,vertical,health,mask45\n";
    }
    bool enabled()const noexcept{return enabled_;}
    bool active()const noexcept{return bool(start_);}
    bool done()const noexcept{return door86_.enabled()?door86_.done():exit_.enabled()?exit_.done():last_&&complete_&&*last_>=*complete_+90;}
    unsigned input(const NativePcSession& s,const std::filesystem::path& gam,const NativeActorVmSnapshot& player,bool locked){
        const auto u=s.completed_frames();if(last_==u)return mask_;last_=u;mask_=0;
        if(door86_.enabled()&&(door86_.active()||(complete_&&u>=*complete_+90)))return mask_=door86_.input(s,gam,player,locked);
        if(exit_.enabled()&&(exit_.active()||(complete_&&u>=*complete_+90)))return mask_=exit_.input(s,gam,player,locked);
        const auto* w=s.world();const auto* pad=w->primary_input();const auto* g=w->actor_globals();const auto* progress=w->gameplay_progress();const auto* pools=w->actor_pools();const auto* save=w->progress();std::string error;
        if(!pad||!pad->pad_known||!g||!progress||!progress->ready||!pools||!save||player.slot<pools->normal.base||std::uint8_t(progress->scalars[45])!=expected_mask_)throw std::runtime_error("Northern room source owners/expected mask unavailable");
        const auto& p=player.state.position_q12;if(!start_){start_=u;std::cout<<"PC_MAIN_CURSES_NORTH_ROOM_START update="<<u<<" source_fields_forced=0\n";}
        const auto& pool=pools->normal;const auto at=std::size_t(player.slot-pool.base);
        if(!callback_bytes_known(pool.bytes,pool.byte_known,at+0xe8,4)||!callback_bytes_known(pool.bytes,pool.byte_known,at+0xee,2))throw std::runtime_error("Northern room real floor unknown");
        const auto floor=std::int32_t(callback_read(pool.bytes,at+0xe8,4));const auto type=callback_read(pool.bytes,at+0xee,2);unsigned support=65535;
        if((type&3)==2){if(!callback_bytes_known(pool.bytes,pool.byte_known,at+0xf0,2))throw std::runtime_error("Northern room real support unknown");support=callback_read(pool.bytes,at+0xf0,2);}
        NativeActorVmSnapshot platform;const unsigned record=table_?59:43;
        if(!w->snapshot_actor_vm(gam,record,platform,error)||platform.entry.script_index!=14)throw std::runtime_error("Original FloatingTable unavailable: "+error);
        const auto& q=platform.state.position_q12;const bool contact=(type&3)==2&&pool.base+support*pool.stride==platform.slot&&std::abs(p[1]-floor)<200&&g->values[16]<=0;
        if(!complete_&&!locked){
            while(step_<approach_.size()&&std::hypot(double(p[0])-approach_[step_][0],double(p[2])-approach_[step_][2])<250&&std::abs(p[1]-approach_[step_][1])<500)++step_;
            std::array<std::int32_t,2> goal;
            if(step_<approach_.size())goal={approach_[step_][0],approach_[step_][2]};
            else{
                goal={q[0],q[2]};
                if(table_==2){
                    NativeActorVmSnapshot marker;if(!w->snapshot_actor_vm(gam,173,marker,error)||marker.entry.script_index!=24||marker.state.position_q12[0]!=95489||marker.state.position_q12[2]!=45310)throw std::runtime_error("Original far RespawnPoint173 unavailable");
                    goal={marker.state.position_q12[0],marker.state.position_q12[2]};
                    if((type&3)==1&&p[0]>93500&&p[0]<99000&&p[2]>43000&&p[2]<48000&&std::abs(p[1]-marker.state.position_q12[1])<300&&std::abs(p[1]-floor)<200&&g->values[16]<=0){complete_=u;std::cout<<"PC_MAIN_CURSES_NORTH_TABLES_FAR_LANDED update="<<u<<" floor="<<floor<<" source_fields_forced=0\n";}
                    else{if(!launch_)launch_=u;navigation_.reset_route_steering();mask_=navigation_.steer_route_input(p,goal,pad->pad.camera_yaw,u);if(u>*launch_+180)throw std::runtime_error("Northern tables did not reach actual far landing");}
                }else{
                if(!centering_&&contact){centering_=true;launch_.reset();std::cout<<"PC_MAIN_CURSES_NORTH_TABLE_LANDED update="<<u<<" record="<<record<<" floor="<<floor<<" support="<<support<<" source_fields_forced=0\n";}
                if(centering_&&std::hypot(double(p[0])-q[0],double(p[2])-q[2])<220){
                    if(!table_){table_=1;centering_=false;launch_.reset();}
                    else if(far_){table_=2;centering_=false;launch_.reset();}
                    else{complete_=u;std::cout<<"PC_MAIN_CURSES_NORTH_TABLES_CENTRED update="<<u<<" source_fields_forced=0\n";}
                }else{
                    if(!launch_&&!centering_)launch_=u;
                    navigation_.reset_route_steering();mask_=navigation_.steer_route_input(p,goal,pad->pad.camera_yaw,u);
                    if(launch_&&u>*launch_+180)throw std::runtime_error("Northern table run did not establish actual support");
                }
                }
            }
            if(step_<approach_.size()){navigation_.reset_route_steering();mask_=navigation_.steer_route_input(p,goal,pad->pad.camera_yaw,u);}
        }
        std::uint32_t health=0;for(unsigned i=0;i<4;++i){if(!save->primary_known[0x560+i])throw std::runtime_error("Northern room health unknown");health|=std::uint32_t(save->primary[0x560+i])<<(8*i);}
        trace_<<u<<','<<p[0]<<','<<p[1]<<','<<p[2]<<','<<locked<<','<<mask_<<','<<step_<<','<<record<<','<<q[0]<<','<<q[1]<<','<<q[2]<<','<<floor<<','<<type<<','<<support<<','<<contact<<','<<g->values[16]<<','<<health<<','<<expected_mask_<<'\n';trace_.flush();
        if(!health)throw std::runtime_error("Northern room input reached actual death");
        if(u>*start_+1600)throw std::runtime_error("Northern room input budget reached; preserve actual state");
        return mask_;
    }
};
}
