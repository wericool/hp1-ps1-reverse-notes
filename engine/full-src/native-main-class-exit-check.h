#pragma once

#include "native-actor-contact-halves.h"
#include "native-pc-session.h"
#include <array>
#include <cmath>
#include <iostream>
#include <optional>
#include <stdexcept>

namespace hp1native {

inline unsigned route_direction(unsigned cameraYaw,double dx,double dz){
    constexpr std::array<unsigned,8> directions{{1,3,2,6,4,12,8,9}};
    double best=-1e100;
    unsigned mask=0;
    for(unsigned i=0;i<directions.size();++i){
        const double angle=(double(cameraYaw)+512*i)*6.283185307179586/4096.0;
        const double score=std::sin(angle)*dx+std::cos(angle)*dz;
        if(score>best){best=score;mask=directions[i];}
    }
    return mask;
}

// Input driver for the existing r628 route. Every result is observed from Main.
class NativeMainClassExitCheck {
public:
    void begin(std::size_t input){flightInput_=input;}
    bool running() const{return flightInput_.has_value();}
    bool rode_platform() const{return phase_==Phase::ledge||phase_==Phase::door;}

    unsigned input(const NativePcSession& session,const std::filesystem::path& gam,std::size_t tick){
        if(lastTick_!=tick){
            lastTick_=tick;
            mask_=sample(session,gam,tick);
        }
        return mask_;
    }

private:
    enum class Phase {settle, approach, board, ledge, door};
    Phase phase_=Phase::settle;
    std::optional<std::size_t> flightInput_,lastTick_,approachInput_,lastJump_;
    std::optional<std::array<std::int32_t,3>> lastPlatform_;
    unsigned mask_=0;
    bool contact_=false;

    static bool supported(const NativeColdSceneContext& world,const NativeActorVmSnapshot& player,
                          const NativeActorVmSnapshot& platform){
        if(player.special||platform.special)return false;
        const auto& pool=world.actor_pools()->normal;
        if(player.slot<pool.base||platform.slot<pool.base)return false;
        const auto playerOffset=std::size_t(player.slot-pool.base);
        const auto platformOffset=std::size_t(platform.slot-pool.base);
        if(platformOffset%364||platformOffset/364>=pool.count||
           !callback_bytes_known(pool.bytes,pool.byte_known,playerOffset+0xee,4))return false;
        return (callback_read(pool.bytes,playerOffset+0xee,2)&2u)&&
               callback_read(pool.bytes,playerOffset+0xf0,2)==platformOffset/364;
    }

    unsigned sample(const NativePcSession& session,const std::filesystem::path& gam,std::size_t tick){
        const auto* world=session.world();
        const auto* globals=world->actor_globals();
        const auto* pad=world->primary_input();
        NativeActorVmSnapshot player,platform;
        std::string error;
        if(!world->snapshot_actor_vm(gam,54,player,error)||
           player.slot!=world->actor_pools()->shared_words[9][1]||
           !world->snapshot_actor_vm(gam,64,platform,error))
            throw std::runtime_error("Class exit check could not observe the player and platform: "+error);
        const auto& p=player.state.position_q12;
        const auto& target=platform.state.position_q12;
        const double vx=lastPlatform_ ? double(target[0])-(*lastPlatform_)[0] : 0.0;
        const double vz=lastPlatform_ ? double(target[2])-(*lastPlatform_)[2] : 0.0;
        lastPlatform_=target;
        const bool onPlatform=supported(*world,player,platform);
        const bool busy=globals->values[4]||globals->values[12]||globals->script_frame_counter||
                        player.state.locals[63]||world->dialogue_window()->active||!pad||!pad->pad_known;
        if(tick%10==0)std::cout<<"PC_MAIN_CLASS_EXIT_SAMPLE input="<<tick+1
            <<" phase="<<int(phase_)<<" player="<<p[0]<<','<<p[1]<<','<<p[2]
            <<" platform="<<target[0]<<','<<target[1]<<','<<target[2]
            <<" on_platform="<<onPlatform<<" busy="<<busy<<'\n';
        if(phase_==Phase::settle){
            if(tick-*flightInput_<180||busy)return 0;
            phase_=Phase::approach;
            approachInput_=tick;
        }
        if(phase_==Phase::approach){
            const double dx=62000.0-p[0],dz=32000.0-p[2];
            if(!onPlatform&&tick-*approachInput_<100&&std::hypot(dx,dz)>=300.0)
                return busy ? 0 : route_direction(pad->pad.camera_yaw,dx,dz);
            phase_=Phase::board;
        }
        if(phase_==Phase::board&&onPlatform){
            if(!contact_){
                contact_=true;
                std::cout<<"PC_MAIN_CLASS_PLATFORM_CONTACT input="<<tick<<" record=64\n";
            }
            if(p[1]>=4550){
                phase_=Phase::ledge;
                std::cout<<"PC_MAIN_CLASS_PLATFORM_RIDDEN input="<<tick<<" record=64 y="<<p[1]<<'\n';
            }
            return 0;
        }
        if(busy)return 0;
        const auto yaw=pad->pad.camera_yaw;
        if(phase_==Phase::board){
            const double dx=double(target[0])-p[0],dz=double(target[2])-p[2];
            const double distance=std::hypot(dx,dz);
            if((!lastJump_||tick-*lastJump_>=36)&&distance<1300.0&&std::abs(double(target[1])-p[1])<=1550.0){
                lastJump_=tick;
                std::cout<<"PC_MAIN_CLASS_PLATFORM_JUMP input="<<tick+1<<" distance="<<int(distance)<<'\n';
            }
            unsigned result=distance>350.0 ? route_direction(yaw,dx+15.0*vx,dz+15.0*vz) : 0;
            if(lastJump_&&tick-*lastJump_<4)result|=1u<<5;
            return result;
        }
        if(phase_==Phase::ledge){
            const double dx=59392.0-p[0],dz=27500.0-p[2];
            if(std::hypot(dx,dz)>=300.0)return route_direction(yaw,dx,dz);
            phase_=Phase::door;
        }
        const double dx=59392.0-p[0],dz=26624.0-p[2];
        unsigned result=route_direction(yaw,dx,dz);
        if(std::hypot(dx,dz)<2000.0&&tick%12<2)result|=1u<<4;
        return result;
    }
};

} // namespace hp1native
