#pragma once
#include "native-main-library-check.h"
#include <fstream>
namespace hp1native {
// Ordinary approach/charged Cross for original ZapWall123; progress stays source-owned.
class NativeMainPeevesWall {
    NativeMainLibraryCheck navigation_;bool enabled_=false,active_=false,done_=false;
    std::optional<std::uint64_t> start_,cast_;
    std::optional<std::array<std::int32_t,3>> previous_;
    unsigned casts_=0;std::ofstream trace_;
public:
    NativeMainPeevesWall(const std::filesystem::path& out,bool enabled):enabled_(enabled){if(enabled_){trace_.open(out/"peeves-wall.csv");if(!trace_)throw std::runtime_error("Peeves wall trace unavailable");trace_<<"update,x,y,z,locked,input,wall_cursor,wall_hits,target,charge,casts,cleared1726\n";}}
    bool active()const noexcept{return active_;}
    bool done()const noexcept{return done_;}
    std::optional<unsigned> input(const NativePcSession& session,const std::filesystem::path& gam,const NativeActorVmSnapshot& player,bool locked,bool grounded){
        if(!enabled_)return {};
        const auto* w=session.world();const auto* g=w->actor_globals();const auto* progress=w->gameplay_progress();const auto* pad=w->primary_input();std::string error;
        bool cleared=false;if(!g||!progress||!pad||!pad->pad_known||!hp1_native::gameplay::progress_bit(*progress,1726,cleared))throw std::runtime_error("Peeves wall actual progress unavailable");
        const auto u=session.completed_frames();const auto& p=player.state.position_q12;
        if(cleared){if(!done_&&active_)std::cout<<"PC_MAIN_PEEVES_WALL_CLEARED update="<<u<<" source_bit1726=1 source_fields_forced=0\n";done_=true;return {};}
        if(!active_&&grounded&&std::abs(p[0]-34816)<2000&&p[2]<99600&&p[2]>95000&&p[1]>17000&&p[1]<22000){active_=true;start_=u;std::cout<<"PC_MAIN_PEEVES_WALL_APPROACH update="<<u<<" source_fields_forced=0\n";}
        if(!active_)return {};
        NativeActorVmSnapshot wall;if(!w->snapshot_actor_vm(gam,123,wall,error)||wall.entry.script_index!=22||wall.state.local_count<10||wall.state.progress_slot_c2!=1726)throw std::runtime_error("Original ZapWall123/1726 unavailable");
        const auto speed=previous_?std::hypot(double(p[0])-(*previous_)[0],double(p[2])-(*previous_)[2]):1000;previous_=p;
        std::uint32_t target=0;if(g->value_kind[59]==hp1_native::gameplay::ValueKind::ActorReference){if(!w->snapshot_actor_reference(g->values[59],g->value_origin[59],target,error))throw std::runtime_error("Peeves wall source target unavailable");}else if(g->values[59]!=0)throw std::runtime_error("Peeves wall source target is not a nullable actor reference");
        unsigned mask=0;
        if(cast_&&u>=*cast_+140)cast_.reset();
        if(cast_){if(u<*cast_+45)mask=1u<<5;}
        else if(!locked){
            const std::array<std::int32_t,2> point{{34816,98304}};const auto distance=std::hypot(double(p[0])-point[0],double(p[2])-point[1]);
            std::int32_t facing=0;if(!hp1_native::gameplay::read_rotation_field(player.state,5,facing))throw std::runtime_error("Peeves wall actual facing unavailable");
            const auto& q=wall.state.position_q12;const auto desired=std::int32_t(std::lround(std::atan2(double(q[0])-p[0],double(q[2])-p[2])*4096/6.283185307179586));const auto turn=(((facing>>12)-desired+2048)&4095)-2048;
            const auto wall_distance=std::hypot(double(p[0])-q[0],double(p[2])-q[2]);const bool in_range=wall_distance>700&&wall_distance<4500&&std::abs(p[0]-q[0])<900;
            if(in_range&&grounded&&speed<60&&(target==wall.slot||(!target&&std::abs(turn)<192))){if(casts_>=3)throw std::runtime_error("Three ordinary casts did not clear original ZapWall");cast_=u;++casts_;mask=1u<<5;std::cout<<"PC_MAIN_PEEVES_WALL_CAST update="<<u<<" target="<<target<<" casts="<<casts_<<" source_fields_forced=0\n";}
            else if(in_range){if(grounded&&speed<60&&!target&&std::abs(turn)>=192){navigation_.reset_route_steering();mask=navigation_.steer_route_input(p,{q[0],q[2]},pad->pad.camera_yaw,u)|(1u<<8);}}
            else if(distance>250){navigation_.reset_route_steering();mask=navigation_.steer_route_input(p,point,pad->pad.camera_yaw,u);}
        }
        trace_<<u<<','<<p[0]<<','<<p[1]<<','<<p[2]<<','<<locked<<','<<mask<<','<<wall.state.cursor<<','<<wall.state.locals[7]<<','<<target<<','<<player.state.locals[39]<<','<<casts_<<','<<cleared<<'\n';trace_.flush();
        if(start_&&u>*start_+600)throw std::runtime_error("Peeves original wall input budget reached");
        return mask;
    }
};
}
