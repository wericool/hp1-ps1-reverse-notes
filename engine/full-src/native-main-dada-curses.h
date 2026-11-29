#pragma once
#include "native-main-library-check.h"
#include <fstream>
#include "native-main-dada-ascent.h"
#include "native-main-dada-healing.h"
#include "native-main-dada-north.h"
namespace hp1native {
// Optional observer/input route. It never writes source state.
class NativeMainDadaCurses {
    NativeMainLibraryCheck navigation_;std::ofstream trace_;NativeMainDadaAscent ascent_;NativeMainDadaHealing healing_;NativeMainDadaNorth north_;
    std::vector<std::array<std::int32_t,2>> route_;std::vector<std::int32_t> heights_;
    std::optional<std::uint64_t> last_,seen_,complete_,control_;
    std::optional<unsigned> conversation_bit_;
    std::optional<std::size_t> door_record_;
    unsigned mask_=0,step_=0;bool enabled_=false,doors_=false,portal_=false,room_seen_=false;std::optional<std::uint64_t> jump_;
public:
    NativeMainDadaCurses(const std::filesystem::path& out,bool enabled):ascent_(out,enabled&&std::getenv("HP1_DADA_CURSES_ASCENT_CHECK")),healing_(out,enabled&&std::getenv("HP1_DADA_CURSES_HEALING_CHECK")),north_(out,enabled&&std::getenv("HP1_DADA_CURSES_NORTH_CHECK")),enabled_(enabled){
        if(!enabled_)return;
        doors_=std::getenv("HP1_DADA_CURSES_DOORS_CHECK")!=nullptr;portal_=std::getenv("HP1_DADA_CURSES_PORTAL_CHECK")!=nullptr;
        const auto file=std::getenv("HP1_CURSES_ROUTE_FILE");if(!file)throw std::runtime_error("Curses input route file required");
        std::ifstream in(file);std::string line;if(!in||!std::getline(in,line)||line!="x,y,z")throw std::runtime_error("Curses route header unavailable");
        while(std::getline(in,line)){std::replace(line.begin(),line.end(),',',' ');std::istringstream row(line);std::int32_t x,y,z;if(!(row>>x>>y>>z))throw std::runtime_error("Curses route row malformed");route_.push_back({x,z});heights_.push_back(y);}
        if(route_.empty()||route_.size()>256)throw std::runtime_error("Curses route size invalid");
        trace_.open(out/"dada-curses.csv");if(!trace_)throw std::runtime_error("Curses trace unavailable");
        trace_<<"update,x,y,z,locked,input,step,nick_cursor,dialogue,seen,complete,conversation_bit,conversation_done,health,door_cursor,player_yaw\n";
    }
    bool enabled()const noexcept{return enabled_;}
    bool done()const noexcept{return north_.enabled()?north_.done():healing_.enabled()?healing_.done():ascent_.enabled()?ascent_.done():last_&&control_&&*last_>=*control_+90;}
    bool destination_matches(const NativePcSession& s)const noexcept{return s.world()&&s.world()->entry()&&s.world()->entry()->filename=="T1L3M002.WAD"&&s.scene_activations()==0&&s.scene_completed_frames()>=120;}
    unsigned input(const NativePcSession& s,const std::filesystem::path& gam){
        const auto u=s.completed_frames();if(last_==u){return mask_;}
        last_=u;mask_=0;if(!u||done()){return 0;}
        const auto* w=s.world();NativeActorUpdateOrder order;std::string error;bool learned=false,cleared=false;
        if(!w||!w->entry()||w->entry()->filename!="T1L3M002.WAD"||s.scene_activations()||!w->actor_pools()||!w->gameplay_progress()||!hp1_native::gameplay::progress_bit(*w->gameplay_progress(),102,learned)||!learned||!hp1_native::gameplay::progress_bit(*w->gameplay_progress(),83,cleared)||(cleared&&!(std::getenv("HP1_DADA_CURSES_FINAL_SKULL_CHECK")&&std::uint8_t(w->gameplay_progress()->scalars[45])==15))||!w->snapshot_actor_update_order(order,error))throw std::runtime_error("Curses requires actual uncleared M132: "+error);
        NativeActorVmSnapshot player,nick;const auto slot=w->actor_pools()->shared_words[9][1];const auto m=std::find_if(order.normal.begin(),order.normal.end(),[&](const auto& a){return a.slot==slot;});
        if(m==order.normal.end()||!w->snapshot_actor_vm(gam,m->record_index,player,error)||player.state.local_count<=63)throw std::runtime_error("Curses original player unavailable: "+error);
        const auto* g=w->actor_globals();const auto* text=w->dialogue_window();const auto* pad=w->primary_input();if(!g||!text||!pad||!pad->pad_known)throw std::runtime_error("Curses controls unavailable");
        const auto& p=player.state.position_q12;const bool locked=g->values[4]||g->values[12]||g->script_frame_counter||text->active||player.state.locals[63];
        // Once delegated, the northern route owns its own observations. The
        // source final quest scene legitimately removes Nick after bit83.
        if(north_.enabled()&&north_.active())return mask_=north_.input(s,gam,player,locked);
        if(!w->snapshot_actor_vm(gam,11,nick,error)||nick.entry.script_index!=6||nick.state.local_count<=32||nick.state.locals[2]!=83*4096||nick.state.locals[4]!=35*4096)throw std::runtime_error("Curses original Nick11 unavailable: "+error);
        bool talked=false;
        if(!doors_&&!conversation_bit_&&nick.state.locals[16]>0&&nick.state.locals[16]%4096==0){conversation_bit_=unsigned(nick.state.locals[16]/4096);if(!hp1_native::gameplay::progress_bit(*w->gameplay_progress(),*conversation_bit_,talked)||talked)throw std::runtime_error("Nick conversation already complete before this route");}
        if(conversation_bit_&&!hp1_native::gameplay::progress_bit(*w->gameplay_progress(),*conversation_bit_,talked))throw std::runtime_error("Nick conversation bit unavailable");
        if(!doors_&&text->active&&nick.state.cursor!=1409&&!seen_){seen_=u;std::cout<<"PC_MAIN_CURSES_NICK_SCENE update="<<u<<" source_fields_forced=0\n";}
        if(!doors_&&seen_&&talked&&!complete_){complete_=u;std::cout<<"PC_MAIN_CURSES_NICK_PROGRESS update="<<u<<" bit="<<*conversation_bit_<<" source_fields_forced=0\n";}
        if(portal_&&!room_seen_&&step_>=27&&p[0]<25000&&p[2]<30000&&p[1]<2000){room_seen_=true;navigation_.reset_route_steering();std::cout<<"PC_MAIN_CURSES_FIRST_ROOM update="<<u<<" source_fields_forced=0\n";}
        if(doors_){
            bool saved=false;if(!hp1_native::gameplay::progress_bit(*w->gameplay_progress(),1421,saved)||!saved)throw std::runtime_error("Curses onward requires saved Nick conversation");
            if(!complete_&&(portal_?(p[0]>50000&&p[1]>65000&&p[2]<30000):(p[2]<30000&&p[0]<25000))){complete_=u;std::cout<<"PC_MAIN_CURSES_ORIGINAL_DOOR_WARP update="<<u<<" pos="<<p[0]<<','<<p[1]<<','<<p[2]<<" source_fields_forced=0\n";}
        }
        if(complete_){if(locked)control_.reset();else if(!control_){control_=u;std::cout<<"PC_MAIN_CURSES_ROUTE_CONTROL update="<<u<<" source_fields_forced=0\n";}}
        else if(u>=120&&!locked){
            while(step_<route_.size()&&(!portal_||room_seen_||step_<27)&&std::hypot(double(p[0])-route_[step_][0],double(p[2])-route_[step_][1])<250&&(!portal_||std::abs(p[1]-heights_[step_])<500)){++step_;}
            if(step_<route_.size()&&(!portal_||room_seen_||step_<27)){navigation_.reset_route_steering();mask_=navigation_.steer_route_input(p,route_[step_],pad->pad.camera_yaw,u);if(portal_&&step_>=27&&heights_[step_]-p[1]>500&&g->values[16]<=0&&(!jump_||u>*jump_+40)){mask_|=1u<<4;jump_=u;std::cout<<"PC_MAIN_CURSES_LEDGE_JUMP update="<<u<<" source_fields_forced=0\n";}}
            else if(doors_){
                NativeActorVmSnapshot door;const bool found=portal_&&room_seen_?w->snapshot_actor_vm(gam,123,door,error)&&door.entry.script_index==30:native_main_source_door(*w,gam,29,door_record_,door,error);if(!found)throw std::runtime_error("Curses original Door97/portal unavailable: "+error);
                navigation_.reset_route_steering();mask_=navigation_.steer_route_input(p,{door.state.position_q12[0],door.state.position_q12[2]},pad->pad.camera_yaw,u);
                if(u%45<2)mask_|=1u<<4;
            }else{mask_=u%45<2?1u<<4:0;}
        }
        if(portal_&&!complete_&&!locked&&step_>=27&&p[2]>45000&&u%45<2)mask_|=1u<<4;
        if(north_.enabled()&&(north_.active()||(complete_&&control_&&u>=*control_+90)))return mask_=north_.input(s,gam,player,locked);
        if(healing_.enabled()&&(healing_.active()||(complete_&&control_&&u>=*control_+90)))return mask_=healing_.input(s,gam,player,locked);
        if(ascent_.enabled()&&(ascent_.active()||(complete_&&control_&&u>=*control_+90)))return mask_=ascent_.input(s,gam,player,locked);
        std::uint32_t health=0;const auto* save=w->progress();if(!save)throw std::runtime_error("Curses health unavailable");
        for(unsigned i=0;i<4;++i){if(!save->primary_known[0x560+i])throw std::runtime_error("Curses health unknown");health|=std::uint32_t(save->primary[0x560+i])<<(8*i);}
        trace_<<u<<','<<p[0]<<','<<p[1]<<','<<p[2]<<','<<locked<<','<<mask_<<','<<step_<<','<<nick.state.cursor<<','<<unsigned(text->active)<<','<<bool(seen_)<<','<<bool(complete_)<<','<<(conversation_bit_?*conversation_bit_:0)<<','<<talked<<','<<health;NativeActorVmSnapshot d;if(doors_&&((portal_&&room_seen_)||door_record_)&&w->snapshot_actor_vm(gam,portal_&&room_seen_?123:*door_record_,d,error))trace_<<','<<d.state.cursor;else trace_<<",0";trace_<<','<<player.state.rotation_words[1]<<'\n';trace_.flush();
        if(u>(doors_?1800u:3000u))throw std::runtime_error("Curses Nick input budget reached; preserve observed state");
        return mask_;
    }
};
}


