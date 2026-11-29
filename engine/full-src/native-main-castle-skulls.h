#pragma once
#include "native-main-library-check.h"
#include <fstream>
namespace hp1native {
// Ordinary controller input for M001's original double-skull puzzle.
// Actor references, levitation, placement and transition remain source-owned.
class NativeMainCastleSkulls {
    NativeMainLibraryCheck navigation_;
    std::ofstream trace_;
    std::optional<std::uint64_t> started_,casting_,released_,completed_;
    std::array<bool,2> cast_seen_{},drop_seen_{};
    unsigned skull_=0;
    bool approached_=false,bound_=false;
    inline static constexpr std::array<unsigned,2> records_{{14,19}};
    inline static constexpr std::array<std::array<std::int32_t,2>,2> approaches_{{{{105000,10800}},{{96500,12000}}}};
    inline static constexpr std::array<std::array<std::int32_t,3>,2> holders_{{{{103424,2560,6144}},{{97280,2560,6144}}}};
public:
    explicit NativeMainCastleSkulls(const std::filesystem::path& output,bool enabled){
        if(enabled){trace_.open(output/"castle-skulls.csv");if(!trace_)throw std::runtime_error("Castle skull trace open failed");
            trace_<<"update,skull,px,py,pz,target,sx,sy,sz,cursor,levitating,manual,c8,c9,c10,c11,complete267,locked,input\n";}
    }
    bool completed()const noexcept{return completed_.has_value();}
    unsigned input(const NativePcSession& session,const std::filesystem::path& gam,const NativeActorVmSnapshot& player){
        const auto update=session.completed_frames();const auto* world=session.world();std::string error;
        bool placed=false;if(!world->gameplay_progress()||!hp1_native::gameplay::progress_bit(*world->gameplay_progress(),267,placed))
            throw std::runtime_error("Castle double-skull source267 unavailable");
        if(placed){
            if(!cast_seen_[0]||!cast_seen_[1]||!drop_seen_[0]||!drop_seen_[1])throw std::runtime_error("Castle skull completion lacks two ordinary cast/drop witnesses");
            if(!completed_){completed_=update;std::cout<<"PC_MAIN_CASTLE_SKULLS_COMPLETE update="<<update<<" source267=1 source_fields_forced=0\n";}
            return 0;
        }
        NativeActorVmSnapshot controller,skull;
        if(!world->snapshot_actor_vm(gam,18,controller,error)||controller.entry.script_index!=12||controller.state.local_count<20||
           !world->snapshot_actor_vm(gam,records_[skull_],skull,error)||skull.entry.script_index!=12||skull.state.local_count<45)
            throw std::runtime_error("Castle double-skull actual source actors unavailable: "+error);
        if(!bound_){
            for(unsigned i=0;i<2;++i){NativeActorVmSnapshot actual;std::uint32_t slot=0;
                if(controller.state.local_kind[6+i]!=hp1_native::gameplay::ValueKind::ActorReference||
                   !world->snapshot_actor_reference(controller.state.locals[6+i],controller.state.local_script[6+i],slot,error)||
                   !world->snapshot_actor_vm(gam,records_[i],actual,error)||slot!=actual.slot)
                    throw std::runtime_error("Castle double-skull reference identity differs: "+error);
            }
            std::uint32_t target=0;if(controller.state.local_kind[4]!=hp1_native::gameplay::ValueKind::ActorReference||
               !world->snapshot_actor_reference(controller.state.locals[4],controller.state.local_script[4],target,error))
                throw std::runtime_error("Castle double-skull target reference unavailable: "+error);
            bound_=true;std::cout<<"PC_MAIN_CASTLE_SKULLS_BOUND update="<<update<<" controller=18 right=14 left=19 target_slot="<<target<<" source_fields_forced=0\n";
        }
        if(!started_)started_=update;
        if(skull_==0&&controller.state.locals[10]){
            if(!cast_seen_[0]||!drop_seen_[0])throw std::runtime_error("First castle skull placement lacks actual cast/drop");
            std::cout<<"PC_MAIN_CASTLE_SKULL_PLACED update="<<update<<" record=14 source_controller_l10="<<controller.state.locals[10]<<'\n';
            skull_=1;started_=update;casting_.reset();released_.reset();approached_=false;navigation_.reset_route_steering();return 0;
        }
        const auto* g=world->actor_globals();const auto* pad=world->primary_input();const auto& p=player.state.position_q12;const auto& s=skull.state.position_q12;
        const bool locked=g->values[4]||g->values[12]||g->script_frame_counter||player.state.locals[63]||world->dialogue_window()->active;
        std::uint32_t target=0;if(g->value_kind[59]==hp1_native::gameplay::ValueKind::ActorReference)
            world->snapshot_actor_reference(g->values[59],g->value_origin[59],target,error);
        unsigned desired=0;
        if(pad&&pad->pad_known){
            if(!casting_&&skull.state.locals[5]>0){casting_=update;cast_seen_[skull_]=true;
                std::cout<<"PC_MAIN_CASTLE_SKULL_CAST update="<<update<<" record="<<records_[skull_]<<" actual_target="<<target<<" source_fields_forced=0\n";}
            if(casting_){
                const auto& goal=holders_[skull_];const auto distance=std::hypot(double(s[0])-goal[0],double(s[2])-goal[2]);
                if(!released_){
                    if(distance<300&&s[1]>goal[1]+200&&skull.state.locals[19]==4096){released_=update;drop_seen_[skull_]=true;desired=1u<<7;
                        std::cout<<"PC_MAIN_CASTLE_SKULL_DROP update="<<update<<" record="<<records_[skull_]<<" pos="<<s[0]<<','<<s[1]<<','<<s[2]<<" ordinary_triangle=1\n";
                    }else{
                        if(distance>200){constexpr std::array<unsigned,8> directions{{1,3,2,6,4,12,8,9}};
                            const auto angle=std::atan2(double(goal[0])-s[0],double(goal[2])-s[2])*4096/6.283185307179586;
                            const auto direction=std::int32_t(std::lround((angle-pad->pad.camera_yaw)/512.0));desired=directions[unsigned(direction)&7u];}
                        if(s[1]<goal[1]+600)desired|=1u<<5;
                    }
                }else if(update>*released_+30&&skull.state.locals[5]>0&&(update-*released_)%32<2)desired=1u<<7;
                if(released_&&update>*released_+300)throw std::runtime_error("Castle skull release did not reach original controller placement");
            }else if(!locked){
                const auto& approach=approaches_[skull_];
                if(!approached_&&std::hypot(double(p[0])-approach[0],double(p[2])-approach[1])<400){approached_=true;navigation_.reset_route_steering();}
                if(!approached_)desired=navigation_.steer_route_input(p,approach,pad->pad.camera_yaw,update);
                else if(target==skull.slot)desired=1u<<5;
                else desired=navigation_.steer_route_input(p,{s[0],s[2]},pad->pad.camera_yaw,update);
            }
        }
        trace_<<update<<','<<skull_<<','<<p[0]<<','<<p[1]<<','<<p[2]<<','<<target<<','<<s[0]<<','<<s[1]<<','<<s[2]<<','<<skull.state.cursor<<','<<skull.state.locals[5]<<','<<skull.state.locals[19];
        for(unsigned i:{8u,9u,10u,11u})trace_<<','<<controller.state.locals[i];
        trace_<<','<<placed<<','<<locked<<','<<desired<<'\n';if(!trace_)throw std::runtime_error("Castle skull trace write failed");
        if(update>*started_+1800)throw std::runtime_error("Castle skull ordinary input budget exhausted");
        return desired;
    }
};
}
