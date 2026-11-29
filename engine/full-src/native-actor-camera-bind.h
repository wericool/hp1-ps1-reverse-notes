#pragma once
#include "actor_frame_prefix.h"
#include "recovered_gameplay.h"
namespace hp1native {
class NativeActorCameraBindProfile {
    bool ready_=false;
public:
    bool ready()const noexcept{return ready_;}
    friend bool prepare_native_actor_camera_bind(const std::filesystem::path&,NativeActorCameraBindProfile&,std::string&);
};
inline bool prepare_native_actor_camera_bind(const std::filesystem::path& gam,NativeActorCameraBindProfile& out,std::string& error){
    FrontEndHeapProfile source;if(!prepare_front_end_heap(gam,source,error))return false;
    NativeActorCameraBindProfile next;next.ready_=true;out=next;return true;
}
struct NativeActorCameraBindReceipt {
    bool known=false;
    std::uint64_t generation=0,sequence=0;
    std::uint32_t runtime_id=0,slot=0,previous_slot=0,flags_after=0;
};
inline bool apply_native_actor_camera_bind(const NativeActorCameraBindProfile& profile,std::uint32_t runtime,std::uint32_t slot,
    std::uint64_t generation,std::uint64_t sequence,OwnedActorPoolBootstrap& pools,hp1_native::gameplay::ActorState& actor,
    NativeActorCameraBindReceipt& out,std::string& error){
    error.clear();const auto& ps=pools.snapshot();
    if(!profile.ready()||!ps.known||!generation||generation!=ps.generation||sequence<=ps.last_sequence||
       ps.shared_words[6][0]!=0x78a28||slot<ps.normal.base||ps.normal.stride!=364||(slot-ps.normal.base)%364||
       std::uint64_t(slot-ps.normal.base)+364>ps.normal.bytes.size()){
        error="C6 current canonical actor/world/source order unavailable";return false;
    }
    NativeActorCameraBindReceipt next;next.known=true;next.generation=generation;next.sequence=sequence;next.runtime_id=runtime;
    next.slot=slot;next.previous_slot=ps.shared_words[6][1];next.flags_after=actor.flags|0x08000000u;
    NativeActorFramePrefixAccess::pools(pools).shared_words[6][1]=slot;
    actor.flags=next.flags_after;out=next;return true;
}
// Same full-Europe source qualification, distinct canonical root word/receipt.
inline bool apply_native_actor_root_bind(const NativeActorCameraBindProfile& profile,std::uint32_t runtime,std::uint32_t slot,
    std::uint64_t generation,std::uint64_t sequence,OwnedActorPoolBootstrap& pools,hp1_native::gameplay::ActorState& actor,
    NativeActorCameraBindReceipt& out,std::string& error){
    error.clear();const auto& ps=pools.snapshot();
    if(!profile.ready()||!ps.known||generation!=ps.generation||!generation||sequence<=ps.last_sequence||
       ps.shared_words[4][0]!=0x78a1c||slot<ps.normal.base||ps.normal.stride!=364||(slot-ps.normal.base)%364||
       std::uint64_t(slot-ps.normal.base)+364>ps.normal.bytes.size()){
        error="B4 current canonical subject/source/order unavailable";return false;
    }
    NativeActorCameraBindReceipt next;next.known=true;next.generation=generation;next.sequence=sequence;next.runtime_id=runtime;
    next.slot=slot;next.previous_slot=ps.shared_words[4][1];next.flags_after=actor.flags|0x800u;
    NativeActorFramePrefixAccess::pools(pools).shared_words[4][1]=slot;actor.flags=next.flags_after;out=next;return true;
}

inline bool apply_native_actor_player_bind(const NativeActorCameraBindProfile& profile,std::uint32_t runtime,std::uint32_t slot,
    std::uint64_t generation,std::uint64_t sequence,OwnedActorPoolBootstrap& pools,hp1_native::gameplay::ActorState& actor,
    NativeActorCameraBindReceipt& out,std::string& error){
    error.clear();const auto& ps=pools.snapshot();
    if(!profile.ready()||!ps.known||generation!=ps.generation||!generation||sequence<=ps.last_sequence||
       ps.shared_words[9][0]!=0x78a30||slot<ps.normal.base||ps.normal.stride!=364||(slot-ps.normal.base)%364||
       std::uint64_t(slot-ps.normal.base)+364>ps.normal.bytes.size()){
        error="C7 current canonical subject/source/order unavailable";return false;
    }
    NativeActorCameraBindReceipt next;next.known=true;next.generation=generation;next.sequence=sequence;next.runtime_id=runtime;
    next.slot=slot;next.previous_slot=ps.shared_words[9][1];next.flags_after=actor.flags;
    NativeActorFramePrefixAccess::pools(pools).shared_words[9][1]=slot;actor.flags=next.flags_after;out=next;return true;
}
}
