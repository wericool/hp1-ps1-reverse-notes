#pragma once
#include "native-actor-camera-bind.h"
#include <cstring>
namespace hp1native {
struct NativeWaypointPoseLoader;
class NativePoseRestoreReceipt {
    bool ready_=false;std::uint32_t slot_=0;std::uint64_t generation_=0;
    friend struct NativeWaypointPoseLoader;
    std::array<std::uint8_t,12> angular_{},known_{};
    friend bool native_restore_actor_pose(const NativeActorCameraBindProfile&,std::uint32_t,const ActorPoolBootstrapSnapshot&,hp1_native::gameplay::ActorState&,NativePoseRestoreReceipt&,std::string&,bool);
    friend bool native_copy_camera_pose(std::uint32_t,std::uint32_t,ActorPoolBootstrapSnapshot&,hp1_native::gameplay::ActorState&,NativePoseRestoreReceipt&);
public:
    static bool allow(void* p,std::uint32_t slot,std::uint64_t generation,unsigned byte,std::uint8_t value,std::uint8_t known){
        if(!p||byte>=12)return false;
        const auto& self=*static_cast<NativePoseRestoreReceipt*>(p);
        return self.ready_&&self.slot_==slot&&self.generation_==generation&&self.angular_[byte]==value&&self.known_[byte]==known;
    }
};
// Source3B658 copies backup into primary. Collision fields remain independent.
inline bool native_restore_actor_pose(const NativeActorCameraBindProfile& source,std::uint32_t slot,
    const ActorPoolBootstrapSnapshot& pools,hp1_native::gameplay::ActorState& actor,
    NativePoseRestoreReceipt& receipt,std::string& error,bool special=false){
    error.clear();
    // 0x3B658 only touches +0x24..+0x98: inside both the normal (364-byte) and the special (200-byte) record.
    const auto stride=special?200u:364u;const auto& base=special?pools.special:pools.normal;
    if(!source.ready()||!pools.known||!pools.generation||base.stride!=stride||slot<base.base||(slot-base.base)%stride||
       std::uint64_t(slot-base.base)+stride>base.bytes.size()||base.byte_known.size()!=base.bytes.size()){
        error="Pose restore source/slot/extent unavailable";return false;
    }
    auto next=actor;NativePoseRestoreReceipt proof;proof.slot_=slot;proof.generation_=pools.generation;
    const auto at=std::size_t(slot-base.base);
    for(unsigned i=0;i<3;++i){
        std::uint32_t position=0,angle=0;
        for(unsigned b=0;b<4;++b){
            if(base.byte_known[at+0x90+4*i+b]!=1||base.byte_known[at+0x84+4*i+b]>1){error="Pose restore backup coordinates/knowledge unavailable";return false;}
            position|=std::uint32_t(base.bytes[at+0x90+4*i+b])<<(8*b);
            const auto value=base.bytes[at+0x84+4*i+b],known=base.byte_known[at+0x84+4*i+b];
            angle|=std::uint32_t(value)<<(8*b);next.rotation_known[4*i+b]=known;proof.angular_[4*i+b]=value;proof.known_[4*i+b]=known;
        }
        std::memcpy(&next.position_q12[i],&position,4);next.rotation_words[i]=angle;
    }
    proof.ready_=true;actor=std::move(next);receipt=proof;return true;
}
// Source40260..402B0 copies CURRENT camera24..43 to executing actor.
// Caller wrapper supplies authenticated live slots. Preserve destination pose preimage.
inline bool native_copy_camera_pose(std::uint32_t target,std::uint32_t slot,
    ActorPoolBootstrapSnapshot& pools,hp1_native::gameplay::ActorState& actor,NativePoseRestoreReceipt& receipt){
    auto& r=pools.normal;
    auto& destination=actor.normal_tail_present?pools.normal:pools.special;
    const auto destinationStride=actor.normal_tail_present?364u:200u;
    if(!pools.known||!pools.generation||r.stride!=364||r.bytes.size()!=r.byte_known.size()||
       destination.stride!=destinationStride||destination.bytes.size()!=destination.byte_known.size())return false;
    const auto valid=[](const auto& region,std::uint32_t p,std::uint32_t stride){return p>=region.base&&(p-region.base)%stride==0&&std::uint64_t(p-region.base)+stride<=region.bytes.size();};
    if(!valid(r,target,364)||!valid(destination,slot,destinationStride))return false;
    if(target==slot)return true; // Includes latest pending self pose; exact self copy.
    const auto from=std::size_t(target-r.base),to=std::size_t(slot-destination.base);
    for(unsigned b=0x24;b<0x44;++b){
        if(r.byte_known[from+b]>1)return false;
        if(b>=0x34&&b<0x40&&r.byte_known[from+b]!=1)return false;
    }
    auto next=actor;NativePoseRestoreReceipt proof;proof.slot_=slot;proof.generation_=pools.generation;
    for(unsigned i=0;i<3;++i){
        std::uint32_t position=0,angle=0;
        for(unsigned b=0;b<4;++b){
            position|=std::uint32_t(r.bytes[from+0x34+4*i+b])<<(8*b);
            const auto v=r.bytes[from+0x24+4*i+b],k=r.byte_known[from+0x24+4*i+b];
            angle|=std::uint32_t(v)<<(8*b);next.rotation_known[4*i+b]=k;
            proof.angular_[4*i+b]=v;proof.known_[4*i+b]=k;
        }
        std::memcpy(&next.position_q12[i],&position,4);next.rotation_words[i]=angle;
    }
    // Copy opaque pads into the staged pool only, never initialize unknown bytes.
    for(unsigned offset: {0x30u,0x40u})for(unsigned b=0;b<4;++b){destination.bytes[to+offset+b]=r.bytes[from+offset+b];destination.byte_known[to+offset+b]=r.byte_known[from+offset+b];}
    proof.ready_=true;actor=std::move(next);receipt=proof;return true;
}

}
