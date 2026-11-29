#include <cstring>
#pragma once
#include "native-floor-observation.h"
#include "native-actor-camera-bind.h"
#include "source_angles.h"
#include "camera_release_clearance.h"
namespace hp1native {
struct NativeOwnedCameraFloorProfile {
    bool ready=false,terrain_ready=false;std::string refusal;
    CameraReleaseClearanceProfile camera;NpcFloorDomainProfile domain;TerrainCollision terrain;
};
inline bool same_floor_entry(const ActorScriptEntry& a,const ActorScriptEntry& b){return a.script_index==b.script_index&&a.word_offset==b.word_offset&&a.dpsx_offset==b.dpsx_offset;}
inline bool prepare_owned_camera_floor(const std::filesystem::path& gam,const CastleHubLevelRecords& level,
    NativeOwnedCameraFloorProfile& out,std::string& error){
    NativeOwnedCameraFloorProfile next;TerrainError failure;
    if(!prepare_npc_floor_domain(gam,level,next.domain,error)){
        next.refusal=error;out=std::move(next);return false;
    }
    if(build_terrain_collision(level,next.terrain,&failure)!=TerrainStatus::Ok){error="C0 terrain profile unavailable: "+std::string(failure.stage);next.refusal=error;out=std::move(next);return false;}
    next.terrain_ready=true;
    if(!prepare_camera_release_clearance(gam,level,next.camera,error)){next.refusal=error;out=std::move(next);return false;}
    next.ready=true;out=std::move(next);return true;
}
// Exact no-static/no-dynamic floor tail43220..4349C with A0&100 clear and
// query9C40000 clear. Caller establishes those real geometry/source predicates.
inline bool native_camera_no_floor(const NativeActorCameraBindProfile& source,
    const NativeActorCollisionSnapshot& old,NativeActorCollisionSnapshot& out,std::string& error){
    if(!source.ready()||old.actor_id<0||!old.owner_token.owner||!old.owner_token.generation||
       (old.known_bytes&0xc0u)!=0xc0u||(old.known_bytes>>44)){error="No-floor collision source/preimage unavailable";return false;}
    auto next=old;
    const auto write=[&](unsigned at,unsigned width,std::uint32_t value){for(unsigned b=0;b<width;++b){next.bytes[at+b]=std::uint8_t(value>>(8*b));next.known_bytes|=std::uint64_t{1}<<(at+b);}};
    const auto flags=std::uint32_t(old.bytes[6])|(std::uint32_t(old.bytes[7])<<8);
    write(4,1,14);write(0,4,0xffff0000u);write(6,2,flags&0xfffcu);
    write(20,4,0xffff0000u);write(28,1,14);write(24,4,0xffff0000u);write(29,1,14);
    out=next;error.clear();return true;
}
//Exact post-query42E44..434CC when every static/dynamic floor/ceiling face is-1.
inline bool native_camera_query_bias(const NativeActorCameraBindProfile& source,
    std::uint32_t queryFlags,const NativeActorCollisionSnapshot& old,std::int32_t& out){
    if(!source.ready()||old.actor_id<0||!old.owner_token.owner||!old.owner_token.generation||(old.known_bytes>>44))return false;
    if(!(queryFlags&0x200000u)){out=1024;return true;}
    if((old.known_bytes&(std::uint64_t{15}<<16))!=(std::uint64_t{15}<<16))return false;
    std::uint32_t raw=0;for(unsigned b=0;b<4;++b)raw|=std::uint32_t(old.bytes[16+b])<<(8*b);
    std::int32_t height=0;std::memcpy(&height,&raw,4);
    out=std::int32_t(height>=0?std::int64_t(height)/2:-((-std::int64_t(height)+1)/2));return true;
}
inline bool native_camera_no_contacts(const NativeActorCameraBindProfile& source,
    std::uint32_t queryFlags,std::uint32_t flagsA0,const NativeActorCollisionSnapshot& old,
    NativeActorCollisionSnapshot& out,std::string& error){
    if((queryFlags&0x40000u)||(flagsA0&0x100u)){error="No-contact query/rollback tail unsupported";return false;}
    NativeActorCollisionSnapshot next;
    if(!native_camera_no_floor(source,old,next,error))return false;
    if(queryFlags&0x200000u){
        next.bytes[5]=14;next.known_bytes|=std::uint64_t{1}<<5;
        const auto flags=(std::uint32_t(next.bytes[6])|(std::uint32_t(next.bytes[7])<<8))&~0x10u;
        next.bytes[6]=std::uint8_t(flags);next.bytes[7]=std::uint8_t(flags>>8);
        for(unsigned b=0;b<4;++b){next.bytes[32+b]=std::uint8_t(0x3e8000u>>(8*b));next.known_bytes|=std::uint64_t{1}<<(32+b);}
    }
    out=next;error.clear();return true;
}
inline bool native_ceiling_word49(const NativeActorCameraBindProfile& source,std::uint32_t slot,
    const ActorPoolBootstrapSnapshot& pools,std::int32_t& out){
    if(!source.ready()||!pools.known||pools.normal.stride!=364||slot<pools.normal.base||(slot-pools.normal.base)%364||
       std::uint64_t(slot-pools.normal.base)+364>pools.normal.bytes.size()||pools.normal.byte_known.size()!=pools.normal.bytes.size())return false;
    const auto at=std::size_t(slot-pools.normal.base);std::uint32_t binding=0;
    for(unsigned b=0;b<4;++b){if(pools.normal.byte_known[at+0xe4+b]!=1)return false;binding|=std::uint32_t(pools.normal.bytes[at+0xe4+b])<<(8*b);}
    if(binding!=slot+0xe8)return false;
    std::uint32_t value=0;
    for(unsigned b=0;b<4;++b){if(pools.normal.byte_known[at+0x108+b]!=1)return false;value|=std::uint32_t(pools.normal.bytes[at+0x108+b])<<(8*b);}
    std::memcpy(&out,&value,4);return true;
}
// Selector 58 (read table 0x76750[58] -> 0x3CE00): lw v0,0xE4(actor); lw v0,0x18(v0). Same own-primary-record binding check as selector 47.
// r607: generalized *(actor+0xE4 + field) over the actor's OWN collision block (binding == slot+0xE8); selector 56 reads field 0x14.
inline bool native_collision_word(const NativeActorCameraBindProfile& source,std::uint32_t slot,
    const ActorPoolBootstrapSnapshot& pools,unsigned field,std::int32_t& out){
    if(!source.ready()||!pools.known||pools.normal.stride!=364||slot<pools.normal.base||(slot-pools.normal.base)%364||field>40||(field&3)||
       std::uint64_t(slot-pools.normal.base)+364>pools.normal.bytes.size()||pools.normal.byte_known.size()!=pools.normal.bytes.size())return false;
    const auto at=std::size_t(slot-pools.normal.base);std::uint32_t binding=0,value=0;
    for(unsigned b=0;b<4;++b){if(pools.normal.byte_known[at+0xe4+b]!=1)return false;binding|=std::uint32_t(pools.normal.bytes[at+0xe4+b])<<(8*b);}
    if(binding!=slot+0xe8)return false;
    for(unsigned b=0;b<4;++b){if(pools.normal.byte_known[at+0xe8+field+b]!=1)return false;value|=std::uint32_t(pools.normal.bytes[at+0xe8+field+b])<<(8*b);}
    std::memcpy(&out,&value,4);return true;
}
inline bool native_collision_word18(const NativeActorCameraBindProfile& source,std::uint32_t slot,
    const ActorPoolBootstrapSnapshot& pools,std::int32_t& out){
    if(!source.ready()||!pools.known||pools.normal.stride!=364||slot<pools.normal.base||(slot-pools.normal.base)%364||
       std::uint64_t(slot-pools.normal.base)+364>pools.normal.bytes.size()||pools.normal.byte_known.size()!=pools.normal.bytes.size())return false;
    const auto at=std::size_t(slot-pools.normal.base);std::uint32_t binding=0,value=0;
    for(unsigned b=0;b<4;++b){if(pools.normal.byte_known[at+0xe4+b]!=1)return false;binding|=std::uint32_t(pools.normal.bytes[at+0xe4+b])<<(8*b);}
    if(binding!=slot+0xe8)return false;
    for(unsigned b=0;b<4;++b){if(pools.normal.byte_known[at+0x100+b]!=1)return false;value|=std::uint32_t(pools.normal.bytes[at+0x100+b])<<(8*b);}
    std::memcpy(&out,&value,4);return true;
}
inline bool native_floor_word47(const NativeActorCameraBindProfile& source,std::uint32_t slot,
    const ActorPoolBootstrapSnapshot& pools,std::int32_t& out){
    if(!source.ready()||!pools.known||pools.normal.stride!=364||slot<pools.normal.base||(slot-pools.normal.base)%364||
       std::uint64_t(slot-pools.normal.base)+364>pools.normal.bytes.size()||pools.normal.byte_known.size()!=pools.normal.bytes.size())return false;
    const auto at=std::size_t(slot-pools.normal.base);std::uint32_t binding=0;
    for(unsigned b=0;b<4;++b){if(pools.normal.byte_known[at+0xe4+b]!=1)return false;binding|=std::uint32_t(pools.normal.bytes[at+0xe4+b])<<(8*b);}
    if(binding!=slot+0xe8)return false;
    std::uint32_t value=0;
    for(unsigned b=0;b<4;++b){if(pools.normal.byte_known[at+0xe8+b]!=1)return false;value|=std::uint32_t(pools.normal.bytes[at+0xe8+b])<<(8*b);}
    std::memcpy(&out,&value,4);return true;
}
// Actual ASL op 0x07 selector 51 (read table 0x7681C -> 0x3CD78..0x3CD90): lw v0,0xE4(actor) primary pointer; lh v0,0x24(v0)
// (SIGNED16 current primary wall angle); sll v0,v0,12. Reads the SAME canonical primary collision bytes as selectors 47-50
// (actor+0xE8+0x24 = actor+0x10C); both halfword bytes must be known and the primary pointer must be this actor's own record.
inline bool native_wall_angle51(const NativeActorCameraBindProfile& source,std::uint32_t slot,
    const ActorPoolBootstrapSnapshot& pools,std::int32_t& out){
    if(!source.ready()||!pools.known||pools.normal.stride!=364||slot<pools.normal.base||(slot-pools.normal.base)%364||
       std::uint64_t(slot-pools.normal.base)+364>pools.normal.bytes.size()||pools.normal.byte_known.size()!=pools.normal.bytes.size()){
        return false;
    }
    const auto at=std::size_t(slot-pools.normal.base);std::uint32_t binding=0;
    for(unsigned b=0;b<4;++b){
        if(pools.normal.byte_known[at+0xe4+b]!=1){return false;}
        binding|=std::uint32_t(pools.normal.bytes[at+0xe4+b])<<(8*b);
    }
    if(binding!=slot+0xe8){return false;}
    std::uint32_t half=0;
    for(unsigned b=0;b<2;++b){
        if(pools.normal.byte_known[at+0x10c+b]!=1){return false;}
        half|=std::uint32_t(pools.normal.bytes[at+0x10c+b])<<(8*b);
    }
    const auto signedHalf=std::int32_t(half<0x8000u?std::int32_t(half):std::int32_t(half)-0x10000);
    out=std::int32_t(std::uint32_t(signedHalf)<<12);
    return true;
}
inline bool native_ceiling_surface50(const NativeActorCameraBindProfile& source,std::uint32_t slot,
    const ActorPoolBootstrapSnapshot& pools,std::int32_t& out){
    if(!source.ready()||!pools.known||pools.normal.stride!=364||slot<pools.normal.base||(slot-pools.normal.base)%364||
       std::uint64_t(slot-pools.normal.base)+364>pools.normal.bytes.size()||pools.normal.byte_known.size()!=pools.normal.bytes.size())return false;
    const auto at=std::size_t(slot-pools.normal.base);std::uint32_t binding=0;
    for(unsigned b=0;b<4;++b){if(pools.normal.byte_known[at+0xe4+b]!=1)return false;binding|=std::uint32_t(pools.normal.bytes[at+0xe4+b])<<(8*b);}
    if(binding!=slot+0xe8||pools.normal.byte_known[at+0xed]!=1)return false;
    out=std::int32_t(pools.normal.bytes[at+0xed]&15u)<<12;return true;
}
inline bool native_floor_surface48(const NativeActorCameraBindProfile& source,std::uint32_t slot,
    const ActorPoolBootstrapSnapshot& pools,std::int32_t& out){
    if(!source.ready()||!pools.known||pools.normal.stride!=364||slot<pools.normal.base||(slot-pools.normal.base)%364||
       std::uint64_t(slot-pools.normal.base)+364>pools.normal.bytes.size()||pools.normal.byte_known.size()!=pools.normal.bytes.size())return false;
    const auto at=std::size_t(slot-pools.normal.base);std::uint32_t binding=0;
    for(unsigned b=0;b<4;++b){if(pools.normal.byte_known[at+0xe4+b]!=1)return false;binding|=std::uint32_t(pools.normal.bytes[at+0xe4+b])<<(8*b);}
    if(binding!=slot+0xe8||pools.normal.byte_known[at+0xec]!=1)return false;
    out=std::int32_t(pools.normal.bytes[at+0xec]&15u)<<12;return true;
}
// Full no-contact42CC8 tail with40000 X/Z rollback to real previousXYZ.
// Caller proves all static/dynamic floor/ceiling query faces absent.
inline bool native_camera_no_contacts_motion(const NativeActorCameraBindProfile& source,const SourceAngleTable& angles,
    const std::array<std::int32_t,3>& previous,const hp1_native::gameplay::ActorState& before,
    const NativeActorCollisionSnapshot& old,hp1_native::gameplay::ActorState& after,NativeActorCollisionSnapshot& out,std::string& error){
    if(before.flags_a0&0x100u){error="No-contact retained-surface A0 branch unqualified";return false;}
    NativeActorCollisionSnapshot next;
    if(!native_camera_no_contacts(source,before.flags&~0x40000u,before.flags_a0,old,next,error))return false;
    auto actor=before;
    if(before.flags&0x40000u){
        if(!(old.known_bytes&(std::uint64_t{1}<<4))){error="No-contact rollback prior surface unknown";return false;}
        //43248 rollback does NOT execute432B0's surface14 store.432BC
        // clearsheight only if that retained prior surface is14.
        next.bytes[4]=old.bytes[4];next.known_bytes=(next.known_bytes&~(std::uint64_t{1}<<4))|(old.known_bytes&(std::uint64_t{1}<<4));
        if(old.bytes[4]!=14){for(unsigned b=0;b<4;++b)next.bytes[b]=old.bytes[b];next.known_bytes=(next.known_bytes&~std::uint64_t{15})|(old.known_bytes&15u);}
        const auto signedBits=[](std::uint32_t bits){return bits<=INT32_MAX?std::int32_t(bits):std::int32_t(std::int64_t(bits)-0x100000000LL);};
        const auto dx=signedBits(std::uint32_t(previous[0])-std::uint32_t(before.position_q12[0]));
        const auto dz=signedBits(std::uint32_t(previous[2])-std::uint32_t(before.position_q12[2]));
        std::int32_t angle=0;if(!source_atan2(angles,dx,dz,angle)){error="No-contact rollback angle source unavailable";return false;}
        const auto raw=0u-std::uint32_t(angle);next.bytes[36]=std::uint8_t(raw);next.bytes[37]=std::uint8_t(raw>>8);next.known_bytes|=std::uint64_t{3}<<36;
        auto flags=(std::uint32_t(next.bytes[6])|(std::uint32_t(next.bytes[7])<<8));flags=(flags&0xfffdu)|5u;
        //432BC follows rollback too: a retained surface14 clears bits0/1 AFTER
        //432A4 sets5. Keep the wall mask4 and all unrelated collision flags.
        if(old.bytes[4]==14)flags&=0xfffcu;
        next.bytes[6]=std::uint8_t(flags);next.bytes[7]=std::uint8_t(flags>>8);next.known_bytes|=0xc0u;
        actor.position_q12[0]=previous[0];actor.position_q12[2]=previous[2];
    }
    after=actor;out=next;error.clear();return true;
}

}
