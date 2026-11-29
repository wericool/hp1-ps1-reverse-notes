#pragma once
#include "native-main-library-check.h"
#include "native-main-dada-north-room.h"
#include <fstream>
namespace hp1native {
// Optional ordinary input along the northern M132 Door122/121 branch.
class NativeMainDadaNorth {
    NativeMainLibraryCheck navigation_;std::ofstream trace_;NativeMainDadaNorthRoom room_;
    std::vector<std::array<std::int32_t,3>> path_;
    std::optional<std::uint64_t> last_,start_,warp_,control_;
    unsigned step_=0,mask_=0,expected_mask_=10;bool enabled_=false;
    unsigned walk_begin_=256,walk_end_=256;
    bool climb_=false;std::optional<std::uint64_t> jump_;
    bool cauldrons_=false,centering_=false;unsigned cauldron_=0;std::optional<std::uint64_t> launch_;
public:
    NativeMainDadaNorth(const std::filesystem::path& out,bool enabled):room_(out,enabled&&std::getenv("HP1_DADA_CURSES_NORTH_ROOM_CHECK")),enabled_(enabled){
        if(!enabled_){return;}
        if(const auto initial=std::getenv("HP1_CURSES_NORTH_INITIAL_MASK"))expected_mask_=unsigned(std::stoul(initial));
        if(expected_mask_!=10&&expected_mask_!=11)throw std::runtime_error("North input initial mask unsupported");
        const auto file=std::getenv("HP1_CURSES_NORTH_FILE");if(!file)throw std::runtime_error("North input route required");
        std::ifstream in(file);std::string line;if(!in||!std::getline(in,line)||line!="x,y,z")throw std::runtime_error("North input header unavailable");
        while(std::getline(in,line)){std::replace(line.begin(),line.end(),',',' ');std::istringstream row(line);std::array<std::int32_t,3> p;if(!(row>>p[0]>>p[1]>>p[2]))throw std::runtime_error("North input point malformed");path_.push_back(p);}
        if(path_.empty()||path_.size()>256)throw std::runtime_error("North input path size invalid");
        climb_=std::getenv("HP1_CURSES_NORTH_CLIMB_CHECK")!=nullptr;
        cauldrons_=std::getenv("HP1_CURSES_NORTH_CAULDRONS_CHECK")!=nullptr;
        if(cauldrons_&&(path_.size()!=105||path_[19]!=std::array<std::int32_t,3>{51456,77751,35840}||path_[62]!=std::array<std::int32_t,3>{61180,78856,19925}))throw std::runtime_error("North cauldron approach/suffix differs");
        if(const auto value=std::getenv("HP1_CURSES_NORTH_WALK_BEGIN")){walk_begin_=unsigned(std::stoul(value));const auto end=std::getenv("HP1_CURSES_NORTH_WALK_END");if(!end)throw std::runtime_error("North walk end required");walk_end_=unsigned(std::stoul(end));if(walk_begin_>=walk_end_||walk_end_>path_.size())throw std::runtime_error("North walk interval invalid");}
        trace_.open(out/"dada-north.csv");if(!trace_)throw std::runtime_error("North input trace unavailable");trace_<<"update,x,y,z,locked,input,step,door_cursor,health,mask45,warp,floor,floor_type,vertical\n";
    }
    bool enabled()const noexcept{return enabled_;}
    bool active()const noexcept{return bool(start_);}
    bool done()const noexcept{return room_.enabled()?room_.done():last_&&control_&&*last_>=*control_+90;}
    unsigned input(const NativePcSession& s,const std::filesystem::path& gam,const NativeActorVmSnapshot& player,bool locked){
        const auto u=s.completed_frames();if(last_==u){return mask_;}last_=u;mask_=0;
        if(room_.enabled()&&(room_.active()||(control_&&u>=*control_+90)))return mask_=room_.input(s,gam,player,locked);
        const auto* w=s.world();const auto* pad=w->primary_input();const auto* save=w->progress();const auto* progress=w->gameplay_progress();std::string error;
        if(!pad||!pad->pad_known||!save||!progress||!progress->ready||std::uint8_t(progress->scalars[45])!=expected_mask_)throw std::runtime_error("North input requires preserved expected mask");
        NativeActorVmSnapshot door,dest;
        if(!w->snapshot_actor_vm(gam,122,door,error)||door.entry.script_index!=29||door.state.position_q12[0]!=67584||door.state.position_q12[2]!=2048||!w->snapshot_actor_vm(gam,121,dest,error)||dest.entry.script_index!=29||dest.state.position_q12[0]!=83968||dest.state.position_q12[2]!=30720)throw std::runtime_error("Original Door122/121 identity unavailable: "+error);
        const auto& p=player.state.position_q12;
        if(!start_){start_=u;std::cout<<"PC_MAIN_CURSES_NORTH_START update="<<u<<" source_fields_forced=0\n";}
        if(!warp_&&std::hypot(double(p[0])-dest.state.position_q12[0],double(p[2])-dest.state.position_q12[2])<2500&&std::abs(p[1]-dest.state.position_q12[1])<2000){warp_=u;std::cout<<"PC_MAIN_CURSES_DOOR122_WARP update="<<u<<" pos="<<p[0]<<','<<p[1]<<','<<p[2]<<" source_fields_forced=0\n";}
        if(warp_){if(locked)control_.reset();else if(!control_){control_=u;std::cout<<"PC_MAIN_CURSES_NORTH_CONTROL update="<<u<<" source_fields_forced=0\n";}}
        else if(!locked){
            while(step_<path_.size()&&(!cauldrons_||cauldron_==7||(cauldron_==4?step_<74:step_<20))&&std::hypot(double(p[0])-path_[step_][0],double(p[2])-path_[step_][2])<250&&std::abs(p[1]-path_[step_][1])<500)++step_;
            if(cauldrons_&&cauldron_==4&&step_>=74){cauldron_=5;centering_=false;launch_.reset();}
            auto goal=step_<path_.size()?std::array<std::int32_t,2>{path_[step_][0],path_[step_][2]}:std::array<std::int32_t,2>{door.state.position_q12[0],door.state.position_q12[2]};
            if(cauldrons_&&step_>=20&&(cauldron_<4||cauldron_==5||cauldron_==6)){
                const auto* pools=w->actor_pools();const auto* globals=w->actor_globals();if(!pools||!globals||player.slot<pools->normal.base)throw std::runtime_error("North cauldron owners unavailable");
                const auto& pool=pools->normal;const auto at=std::size_t(player.slot-pool.base);
                if(!callback_bytes_known(pool.bytes,pool.byte_known,at+0xe8,4)||!callback_bytes_known(pool.bytes,pool.byte_known,at+0xee,2))throw std::runtime_error("North cauldron support unknown");
                const auto floor=std::int32_t(callback_read(pool.bytes,at+0xe8,4));const auto type=callback_read(pool.bytes,at+0xee,2);unsigned support=65535;
                if((type&3)==2){if(!callback_bytes_known(pool.bytes,pool.byte_known,at+0xf0,2))throw std::runtime_error("North cauldron support index unknown");support=callback_read(pool.bytes,at+0xf0,2);}
                if(cauldron_<3||cauldron_==5){const auto record=cauldron_==5?7u:2+cauldron_;NativeActorVmSnapshot vessel;if(!w->snapshot_actor_vm(gam,record,vessel,error)||vessel.entry.script_index!=2)throw std::runtime_error("Original northern cauldron unavailable: "+error);
                    const auto& q=vessel.state.position_q12;goal={q[0],q[2]};
                    if(!centering_&&(type&3)==2&&pool.base+support*pool.stride==vessel.slot&&std::abs(p[1]-floor)<200&&globals->values[16]<=0){centering_=true;launch_.reset();std::cout<<"PC_MAIN_CURSES_NORTH_CAULDRON_LANDED update="<<u<<" record="<<record<<" floor="<<floor<<" support="<<support<<" source_fields_forced=0\n";}
                    if(centering_&&std::hypot(double(p[0])-q[0],double(p[2])-q[2])<220){++cauldron_;centering_=false;launch_.reset();mask_=0;return mask_;}
                }else if(cauldron_==3){goal={61892,21300};if((type&3)==1&&p[0]>60000&&p[0]<64000&&p[1]>78000&&p[2]<21900&&std::abs(p[1]-floor)<200){cauldron_=4;step_=62;launch_.reset();std::cout<<"PC_MAIN_CURSES_NORTH_CAULDRONS_FAR_LANDED update="<<u<<" floor="<<floor<<" source_fields_forced=0\n";}}
                else{goal={66556,2517};if((type&3)==1&&p[0]>65000&&p[1]>78000&&p[2]<4000&&std::abs(p[1]-floor)<200){cauldron_=7;step_=103;launch_.reset();std::cout<<"PC_MAIN_CURSES_NORTH_CAULDRON7_FAR_LANDED update="<<u<<" floor="<<floor<<" source_fields_forced=0\n";}}
                if(!launch_&&!centering_)launch_=u;
                if(launch_&&u>*launch_+180)throw std::runtime_error("Northern cauldron run did not establish actual support");
            }
            navigation_.reset_route_steering();mask_=navigation_.steer_route_input(p,goal,pad->pad.camera_yaw,u);
            // Ordinary keyboard Shift / partial source stick, useful when a
            // walking descent must not trigger the running edge auto-jump.
            if(step_>=walk_begin_&&step_<walk_end_&&(mask_&15u))mask_|=1u<<8;
            const auto* globals=w->actor_globals();if(!globals)throw std::runtime_error("North input actor globals unavailable");
            if(climb_&&step_<path_.size()&&path_[step_][1]-p[1]>500&&globals->values[16]<=0&&(!jump_||u>*jump_+40)){
                mask_|=1u<<4;jump_=u;std::cout<<"PC_MAIN_CURSES_NORTH_LEDGE_INPUT update="<<u<<" step="<<step_<<" source_fields_forced=0\n";
            }
            if(step_>=path_.size()&&u%45<2)mask_|=1u<<4;
        }
        std::uint32_t health=0;for(unsigned i=0;i<4;++i){if(!save->primary_known[0x560+i])throw std::runtime_error("North input health unknown");health|=std::uint32_t(save->primary[0x560+i])<<(8*i);}
        const auto* pools=w->actor_pools();const auto* globals=w->actor_globals();if(!pools||!globals||player.slot<pools->normal.base)throw std::runtime_error("North movement observation unavailable");
        const auto at=std::size_t(player.slot-pools->normal.base);const auto& pool=pools->normal;
        if(!callback_bytes_known(pool.bytes,pool.byte_known,at+0xe8,4)||!callback_bytes_known(pool.bytes,pool.byte_known,at+0xee,2))throw std::runtime_error("North floor observation unknown");
        trace_<<u<<','<<p[0]<<','<<p[1]<<','<<p[2]<<','<<locked<<','<<mask_<<','<<step_<<','<<door.state.cursor<<','<<health<<','<<expected_mask_<<','<<bool(warp_)<<','<<std::int32_t(callback_read(pool.bytes,at+0xe8,4))<<','<<callback_read(pool.bytes,at+0xee,2)<<','<<globals->values[16]<<'\n';trace_.flush();
        if(!health)throw std::runtime_error("North input reached actual death");
        if(u>*start_+2200)throw std::runtime_error("North input budget reached; preserve actual state");
        return mask_;
    }
};
}
