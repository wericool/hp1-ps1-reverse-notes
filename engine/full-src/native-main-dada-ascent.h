#pragma once
#include "native-main-library-check.h"
#include <fstream>
#include "native-main-dada-skull.h"
#include "native-main-dada-right.h"
#include "native-main-source-door.h"
namespace hp1native {
// Input-only ascent after the original M132 portal and Peeves introduction.
class NativeMainDadaAscent {
    NativeMainLibraryCheck navigation_;std::ofstream trace_;NativeMainDadaSkull skull_;NativeMainDadaRight right_;
    std::vector<std::array<std::int32_t,3>> path_,bridge_path_;
    std::optional<std::uint64_t> last_,start_,jump_,warp_,control_;
    std::optional<std::size_t> door_record_;unsigned door_identity_=0;
    std::optional<unsigned> drop_step_;unsigned step_=0,mask_=0,stage_=0;bool enabled_=false,bridge_=false,exit45_=false,cauldron48_=false,bookcase_=false,boarded_=false,centered_=false,far_landed_=false;unsigned book_index_=0;std::optional<std::uint64_t> book_jump_,exit_jump_;
public:
    NativeMainDadaAscent(const std::filesystem::path& out,bool enabled):skull_(out,enabled&&std::getenv("HP1_DADA_CURSES_SKULL_CHECK")),right_(out,enabled&&std::getenv("HP1_DADA_CURSES_RIGHT_CHECK")),enabled_(enabled){
        if(!enabled_){return;}
        const auto name=std::getenv("HP1_CURSES_ASCENT_FILE");if(!name)throw std::runtime_error("Curses ascent input file required");
        std::ifstream in(name);std::string line;if(!in||!std::getline(in,line)||line!="x,y,z")throw std::runtime_error("Curses ascent header unavailable");
        while(std::getline(in,line)){std::replace(line.begin(),line.end(),',',' ');std::istringstream row(line);std::array<std::int32_t,3> p;if(!(row>>p[0]>>p[1]>>p[2]))throw std::runtime_error("Curses ascent malformed point");path_.push_back(p);}
        if(path_.empty()||path_.size()>256)throw std::runtime_error("Curses ascent point count invalid");
        bridge_=std::getenv("HP1_DADA_CURSES_BRIDGE_CHECK")!=nullptr;
        if(bridge_){const auto next=std::getenv("HP1_CURSES_BRIDGE_FILE");if(!next)throw std::runtime_error("Curses bridge input file required");std::ifstream input(next);if(!input||!std::getline(input,line)||line!="x,y,z")throw std::runtime_error("Curses bridge header unavailable");while(std::getline(input,line)){std::replace(line.begin(),line.end(),',',' ');std::istringstream row(line);std::array<std::int32_t,3> q;if(!(row>>q[0]>>q[1]>>q[2]))throw std::runtime_error("Curses bridge malformed point");bridge_path_.push_back(q);}if(bridge_path_.empty()||bridge_path_.size()>256)throw std::runtime_error("Curses bridge size invalid");}
        exit45_=std::getenv("HP1_DADA_CURSES_EXIT45_CHECK")!=nullptr;
        cauldron48_=std::getenv("HP1_DADA_CURSES_CAULDRON48_CHECK")!=nullptr;
        bookcase_=std::getenv("HP1_DADA_CURSES_BOOKCASE_CHECK")!=nullptr||cauldron48_;
        if(bookcase_){if(!bridge_)throw std::runtime_error("Bookcase route requires original Door98 continuation");unsigned count=0;for(unsigned i=0;i<bridge_path_.size();++i)if(bridge_path_[i][0]==(cauldron48_?53248:62976)&&bridge_path_[i][2]==(cauldron48_?57344:63104)){book_index_=i;++count;}if(count!=1||book_index_<2||book_index_+1>=bridge_path_.size())throw std::runtime_error("Bookcase route marker differs");}
        trace_.open(out/"dada-ascent.csv");if(!trace_)throw std::runtime_error("Curses ascent trace unavailable");
        trace_<<"update,x,y,z,locked,input,step,door_cursor,floor,floor_type,vertical,warp,health,stage,book_x,book_y,book_z,support,book_contact,boarded,far_landed,player_cursor\n";
    }
    bool enabled()const noexcept{return enabled_;}
    bool active()const noexcept{return bool(start_);}
    bool done()const noexcept{return right_.enabled()?right_.done():skull_.enabled()?skull_.done():(!bridge_||stage_==1)&&last_&&control_&&*last_>=*control_+90;}
    unsigned input(const NativePcSession& s,const std::filesystem::path& gam,const NativeActorVmSnapshot& player,bool locked){
        const auto u=s.completed_frames();if(last_==u){return mask_;}
        last_=u;mask_=0;if(done()){return 0;}
        if(bridge_&&stage_==0&&control_&&u>=*control_+90){stage_=1;path_=bridge_path_;step_=0;warp_.reset();control_.reset();jump_.reset();navigation_.reset_route_steering();std::cout<<"PC_MAIN_CURSES_BRIDGE_START update="<<u<<" source_fields_forced=0\n";}
        if(right_.enabled()&&(right_.active()||(bridge_&&stage_==1&&control_&&u>=*control_+90)))return mask_=right_.input(s,gam,player,locked);
        if(skull_.enabled()&&(skull_.active()||(bridge_&&stage_==1&&control_&&u>=*control_+90)))return mask_=skull_.input(s,gam,player,locked);
        if(!start_){start_=u;std::cout<<"PC_MAIN_CURSES_ASCENT_START update="<<u<<" source_fields_forced=0\n";}
        const auto* w=s.world();const auto* g=w->actor_globals();const auto* pad=w->primary_input();std::string error;
        bool talked=false;if(!w->gameplay_progress()||!hp1_native::gameplay::progress_bit(*w->gameplay_progress(),1419,talked)||!talked)throw std::runtime_error("Curses ascent requires original completed Peeves introduction");
        if(!g||!pad||!pad->pad_known||!w->actor_pools())throw std::runtime_error("Curses ascent source controls unavailable");
        const unsigned identity=stage_?(exit45_?24:17):30;if(door_identity_!=identity){door_record_.reset();door_identity_=identity;}
        NativeActorVmSnapshot door;if(!native_main_source_door(*w,gam,identity,door_record_,door,error))throw std::runtime_error("Curses ascent original door unavailable: "+error);
        if(stage_&&exit45_&&door.state.locals[4]!=24*4096)throw std::runtime_error("Original Door45 source identity differs");
        const auto& p=player.state.position_q12;
        NativeActorVmSnapshot book;bool book_contact=false;unsigned current_support=65535,current_type=0;std::int32_t current_floor=0;
        if(bookcase_&&stage_==1){
            if(!w->snapshot_actor_vm(gam,cauldron48_?48:64,book,error)||book.entry.script_index!=(cauldron48_?2u:18u))throw std::runtime_error("Original floating bookcase64 unavailable: "+error);
            const auto& raw=w->actor_pools()->normal;const auto off=std::size_t(player.slot-raw.base);
            if(!callback_bytes_known(raw.bytes,raw.byte_known,off+0xe8,4)||!callback_bytes_known(raw.bytes,raw.byte_known,off+0xee,2))throw std::runtime_error("Bookcase actual support unavailable");
            current_floor=std::int32_t(callback_read(raw.bytes,off+0xe8,4));current_type=callback_read(raw.bytes,off+0xee,2);
            if((current_type&3)==2){if(!callback_bytes_known(raw.bytes,raw.byte_known,off+0xf0,2))throw std::runtime_error("Bookcase dynamic support unknown");current_support=callback_read(raw.bytes,off+0xf0,2);book_contact=raw.base+current_support*raw.stride==book.slot&&std::abs(p[1]-current_floor)<200&&g->values[16]<=0;}
            path_[book_index_]={book.state.position_q12[0],book.state.position_q12[1]+(cauldron48_?137:3798),book.state.position_q12[2]}; // Input goal only; visual bounds hint. Acceptance uses the real support above.
            if(step_==book_index_&&book_contact&&!boarded_){boarded_=true;++step_;navigation_.reset_route_steering();std::cout<<"PC_MAIN_CURSES_"<<(cauldron48_?"CAULDRON48":"BOOKCASE")<<"_LANDED update="<<u<<" floor="<<current_floor<<" support="<<current_support<<" source_fields_forced=0\n";}
            if(boarded_&&!centered_&&std::hypot(double(p[0])-book.state.position_q12[0],double(p[2])-book.state.position_q12[2])<220)centered_=true;
            if(exit_jump_&&!far_landed_&&(current_type&3)==1&&(cauldron48_?(p[0]>54000&&p[0]<60000&&p[1]>80000&&p[2]<56200):(p[0]>67000&&p[1]>74000))&&std::abs(p[1]-current_floor)<200){far_landed_=true;std::cout<<"PC_MAIN_CURSES_"<<(cauldron48_?"CAULDRON48":"BOOKCASE")<<"_FAR_LANDED update="<<u<<" floor="<<current_floor<<" source_fields_forced=0\n";}
        }

        if(!warp_&&(stage_?(exit45_?(p[0]>163000&&p[0]<170000&&p[1]>77000&&p[2]>53000&&p[2]<58000):(p[0]>140000&&p[1]>77000&&p[2]>63000)):(p[0]>45000&&p[0]<50000&&p[2]>53000&&p[1]>77000))){warp_=u;std::cout<<"PC_MAIN_CURSES_ASCENT_DOOR_WARP update="<<u<<" stage="<<stage_<<" pos="<<p[0]<<','<<p[1]<<','<<p[2]<<" source_fields_forced=0\n";}
        if(warp_){if(locked)control_.reset();else if(!control_){control_=u;std::cout<<"PC_MAIN_CURSES_ASCENT_CONTROL update="<<u<<" source_fields_forced=0\n";}}
        else if(!locked){
            while(step_<path_.size()&&(!bookcase_||stage_!=1||(step_!=book_index_&&(step_!=book_index_+1||far_landed_)))&&std::hypot(double(p[0])-path_[step_][0],double(p[2])-path_[step_][2])<250&&std::abs(p[1]-path_[step_][1])<500){++step_;}
            auto goal=step_<path_.size()?std::array<std::int32_t,2>{{path_[step_][0],path_[step_][2]}}:std::array<std::int32_t,2>{{door.state.position_q12[0],door.state.position_q12[2]}};
            if(bookcase_&&stage_==1&&boarded_&&!centered_)goal={book.state.position_q12[0],book.state.position_q12[2]};
            navigation_.reset_route_steering();mask_=navigation_.steer_route_input(p,goal,pad->pad.camera_yaw,u);
            const bool book_leg=bookcase_&&stage_==1&&(step_==book_index_||step_==book_index_+1);
            if(bookcase_&&stage_==1&&((step_>=book_index_-2&&step_<book_index_)||(boarded_&&!centered_)))mask_|=1u<<8;
            const bool launch_ready=!cauldron48_||book.state.position_q12[1]+137-p[1]<=1100;
            if(book_leg&&!locked){
                if(step_==book_index_&&!book_jump_&&!launch_ready)mask_=0;
                if(step_==book_index_&&!book_jump_&&launch_ready&&g->values[16]<=0){book_jump_=u;std::cout<<"PC_MAIN_CURSES_"<<(cauldron48_?"CAULDRON48":"BOOKCASE")<<"_BOARD_RUN update="<<u<<" source_fields_forced=0\n";}
                if(boarded_&&centered_&&!exit_jump_&&g->values[16]<=0){exit_jump_=u;std::cout<<"PC_MAIN_CURSES_"<<(cauldron48_?"CAULDRON48":"BOOKCASE")<<"_EXIT_RUN update="<<u<<" source_fields_forced=0\n";}
                if(book_jump_&&!boarded_&&u>*book_jump_+100)throw std::runtime_error("Bookcase jump did not establish actual support");
                if(exit_jump_&&!far_landed_&&u>*exit_jump_+100)throw std::runtime_error("Bookcase exit did not reach the real far platform");
            }

            if(!(bookcase_&&stage_==1)&&!book_leg&&step_<path_.size()&&(path_[step_][1]-p[1]>500||(p[1]-path_[step_][1]>1000&&std::hypot(double(p[0])-path_[step_][0],double(p[2])-path_[step_][2])>1000&&(!drop_step_||*drop_step_!=step_)))&&g->values[16]<=0&&(!jump_||u>*jump_+45)){mask_|=1u<<4;jump_=u;if(p[1]-path_[step_][1]>1000)drop_step_=step_;std::cout<<"PC_MAIN_CURSES_ASCENT_JUMP update="<<u<<" step="<<step_<<" stage="<<stage_<<" pos="<<p[0]<<','<<p[1]<<','<<p[2]<<" source_fields_forced=0\n";}
            if(step_>=path_.size()&&u%45<2)mask_|=1u<<4;
        }
        const auto& pool=w->actor_pools()->normal;const auto at=std::size_t(player.slot-pool.base);
        if(!callback_bytes_known(pool.bytes,pool.byte_known,at+0xe8,4)||!callback_bytes_known(pool.bytes,pool.byte_known,at+0xee,2))throw std::runtime_error("Curses ascent real floor unavailable");
        const auto floor=std::int32_t(callback_read(pool.bytes,at+0xe8,4));const auto type=callback_read(pool.bytes,at+0xee,2);
        const auto* save=w->progress();std::uint32_t health=0;if(!save)throw std::runtime_error("Curses ascent progress unavailable");for(unsigned i=0;i<4;++i){if(!save->primary_known[0x560+i])throw std::runtime_error("Curses ascent health unknown");health|=std::uint32_t(save->primary[0x560+i])<<(8*i);}
        trace_<<u<<','<<p[0]<<','<<p[1]<<','<<p[2]<<','<<locked<<','<<mask_<<','<<step_<<','<<door.state.cursor<<','<<floor<<','<<type<<','<<g->values[16]<<','<<bool(warp_)<<','<<health<<','<<stage_<<','<<book.state.position_q12[0]<<','<<book.state.position_q12[1]<<','<<book.state.position_q12[2]<<','<<current_support<<','<<book_contact<<','<<boarded_<<','<<far_landed_<<','<<player.state.cursor<<'\n';trace_.flush();
        if(!health)throw std::runtime_error("Curses bridge navigation reached actual death; preserve evidence");
        if(u>*start_+2200)throw std::runtime_error("Curses ascent input budget reached; preserve actual state");
        return mask_;
    }
};
}
