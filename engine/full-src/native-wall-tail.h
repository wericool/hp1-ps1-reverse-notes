#pragma once
#include "native-wall-observation.h"
#include "source_angles.h"
namespace hp1native {
//Original44108..443A4 STATIC receipt branch; caller proves dynamic result empty.
inline bool apply_native_static_wall_tail(const NativeActorCameraBindProfile& source,const SourceAngleTable& angles,
    const TerrainWallContacts& contacts,const hp1_native::gameplay::ActorState& before,
    const NativeActorCollisionSnapshot& old,hp1_native::gameplay::ActorState& after,NativeActorCollisionSnapshot& out,std::string& error){
    if(!source.ready()||old.actor_id<0||!old.owner_token.owner||!old.owner_token.generation||(old.known_bytes>>44)||contacts.contacts.size()>4096){error="Wall tail current source/receipt owner unavailable";return false;}
    auto next=old;auto actor=before;
    const auto write=[&](unsigned at,unsigned width,std::uint32_t value){for(unsigned b=0;b<width;++b){next.bytes[at+b]=std::uint8_t(value>>(8*b));next.known_bytes|=std::uint64_t{1}<<(at+b);}};
    const bool collision=!contacts.contacts.empty()&&contacts.penetration_sum!=0;
    if(collision){
        if((old.known_bytes&0xc0u)!=0xc0u||contacts.dominant_contact<0||std::size_t(contacts.dominant_contact)>=contacts.contacts.size()){error="Wall flags/dominant source unknown";return false;}
        write(30,1,contacts.contacts[std::size_t(contacts.dominant_contact)].surface);
        write(6,2,(std::uint32_t(old.bytes[6])|(std::uint32_t(old.bytes[7])<<8))|4u);
        if(!(before.flags&0x100000u)){
            std::int32_t angle=0;if(!source_atan2(angles,contacts.correction_sum[0],contacts.correction_sum[2],angle)){error="Wall source atan2 domain unavailable";return false;}
            write(36,2,0u-std::uint32_t(angle));
            const auto count=std::int64_t(contacts.contacts.size());
            for(unsigned axis:{0u,2u}){const auto delta=std::uint32_t(std::int64_t(contacts.correction_sum[axis])/count);const auto value=std::uint32_t(before.position_q12[axis])+delta;std::memcpy(&actor.position_q12[axis],&value,4);}
        }
    }else{write(36,2,0xffffu);write(30,1,14);}
    after=actor;out=next;error.clear();return true;
}
}
