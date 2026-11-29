#pragma once
#include "native-static-floor.h"
namespace hp1native {
// Full static-only42E44..4349C selection/response. Dynamic domain must be
// proven empty by caller. Reuses the39934 contact plan with EXPLICIT changes
// for real40000: ignore above-probe fallback/auxiliary; retain surface on the
// no-below branch; apply43248 rollback only when A0&100 is clear.
inline bool plan_native_post_static_floor(const NativeActorCameraBindProfile& source,
    const SourceAngleTable& angles,const std::array<std::int32_t,3>* previous,
    const hp1_native::gameplay::ActorState& before,const TerrainVerticalContacts& contacts,
    const NativeActorCollisionSnapshot& old,hp1_native::gameplay::ActorState& after,
    NativeActorCollisionSnapshot& out,std::string& error){
    const bool motion=(before.flags&0x40000u)!=0;
    const bool rollback=motion&&!contacts.floor_below_probe.found&&!(before.flags_a0&0x100u);
    if(rollback&&!previous){error="Post floor rollback requires actual previous X/Z";return false;}
    auto selected=contacts;
    if(motion)selected.floor_above_probe.found=false;
    auto planA0=before.flags_a0;
    if(motion&&!contacts.floor_below_probe.found)planA0|=0x100u;
    NativeActorCollisionSnapshot collision;
    if(!plan_native_static_floor_contacts(source,before.flags&~0x40000u,planA0,before.position_q12,selected,old,collision,error))return false;
    auto actor=before;
    if(rollback){
        const auto signedBits=[](std::uint32_t bits){std::int32_t value;std::memcpy(&value,&bits,4);return value;};
        const auto dx=signedBits(std::uint32_t((*previous)[0])-std::uint32_t(before.position_q12[0]));
        const auto dz=signedBits(std::uint32_t((*previous)[2])-std::uint32_t(before.position_q12[2]));
        std::int32_t angle=0;
        if(!source_atan2(angles,dx,dz,angle)){error="Post floor rollback source angle unavailable";return false;}
        const auto write=[&](unsigned at,unsigned width,std::uint32_t value){for(unsigned b=0;b<width;++b){collision.bytes[at+b]=std::uint8_t(value>>(8*b));collision.known_bytes|=std::uint64_t{1}<<(at+b);}};
        if((collision.known_bytes&0xc0u)!=0xc0u){error="Post floor rollback collision flags unknown";return false;}
        auto flags=(std::uint32_t(collision.bytes[6])|(std::uint32_t(collision.bytes[7])<<8));flags=(flags&0xfffdu)|5u;
        // Source432BC follows rollback; retained surface14 clears bits0/1.
        if(collision.bytes[4]==14)flags&=0xfffcu;
        write(36,2,0u-std::uint32_t(angle));write(6,2,flags);
        actor.position_q12[0]=(*previous)[0];actor.position_q12[2]=(*previous)[2];
    }
    after=actor;out=collision;error.clear();return true;
}
}
