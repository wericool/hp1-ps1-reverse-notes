#pragma once
#include "native-post-actor-pairs.h"
namespace hp1native {
// Full369F0 traversal with current3684C no-command branches. BC is an
// opaque original value used for a null gate; never a native pointer cast.
// Caller-owned verification of an ACTIVE actor sound group (B8!=0, source 0x3684C
// updates). Read-only: returns false (with reason) unless the actor's whole
// source update is a proven no-op under the documented native policy.
struct NativeActorSoundFrameService {
    void* user=nullptr;
    bool (*verify)(void*,const ActorPoolRegion&,std::size_t actor_offset,std::uint32_t slot,std::string&)=nullptr;
    // Optional: true when the actor with UNKNOWN BC is a live front-end (manager 0, ASL 0xD0) sound owned by the native
    // backend (see native-actor-sound-start99.h); the source update of such an actor is then not replayed.
    bool (*front_end_active)(void*,const ActorPoolRegion&,std::size_t actor_offset,std::uint32_t slot)=nullptr;
    //36880..36898 may KEEP a flagged group. Only the current mode owner may
    //qualify that comparison; an absent service still refuses the branch.
    bool (*mode_kept)(void*,const ActorPoolRegion&,std::size_t actor_offset,std::uint32_t slot,std::string&)=nullptr;
};
inline bool native_frame_actor_audio_gates(const NativeActorCameraBindProfile& profile,
    const NativeActorUpdateOrder& order,const ActorPoolBootstrapSnapshot& pools,std::string& error,
    const NativeActorSoundFrameService* sound=nullptr){
    const auto refuse=[&](const char* why){error=why;return false;};
    if(!profile.ready()||!pools.known||!order.known||order.generation!=pools.generation||
       order.map_identity!=pools.map_identity||order.world_revision<pools.last_sequence||
       order.normal.size()+order.hosted.size()!=pools.normal_used||order.special.size()!=pools.special_used||
       pools.shared_words[10][0]!=0x78a34||pools.shared_words[12][0]!=0x78a3c){
        return refuse("Actor audio frame requires actual normal/special membership");
    }
    // r607 item 209: 36A24 walks the normal list then the special LIST, which may host normal-pool D9 children (special_pass).
    for(unsigned pool=0;pool<2;++pool){
        const auto& members=pool?order.special_pass:order.normal;
        for(unsigned g=0;g<2;++g){const auto& r=g?pools.special:pools.normal;const auto stride=g?200u:364u;
            if(r.stride!=stride||r.bytes.size()!=std::uint64_t(r.count)*stride||r.byte_known.size()!=r.bytes.size())return refuse("Actor audio pool/head extent differs");}
        if(pools.shared_words[pool?12:10][1]!=(members.empty()?0:members.front().slot)){
            return refuse("Actor audio pool/head extent differs");
        }
        for(std::size_t i=0;i<members.size();++i){
            const auto& r=members[i].special?pools.special:pools.normal;const auto stride=members[i].special?200u:364u;
            const auto slot=members[i].slot;
            if(slot<r.base||(slot-r.base)%stride||std::uint64_t(slot-r.base)+stride>r.bytes.size()){
                return refuse("Actor audio current slot unavailable");
            }
            const auto at=std::size_t(slot-r.base);
            if(!callback_bytes_known(r.bytes,r.byte_known,at+12,4)||callback_read(r.bytes,at+12,4)!=(i+1<members.size()?members[i+1].slot:0)){
                return refuse("Actor audio consumed next/BC unknown or mismatched");
            }
            if(!callback_bytes_known(r.bytes,r.byte_known,at+0xbc,4)){
                if(sound&&sound->front_end_active&&sound->front_end_active(sound->user,r,at,slot)){continue;}
                return refuse("Actor audio consumed next/BC unknown or mismatched");
            }
            if(!callback_read(r.bytes,at+0xbc,4)){continue;}
            if(!callback_bytes_known(r.bytes,r.byte_known,at+0xa0,4)){
                return refuse("Nonnull actor audio consumed A0 unknown");
            }
            if(callback_read(r.bytes,at+0xa0,4)&0x800000u){
                if(!sound||!sound->mode_kept)return refuse("Actor audio mode release needs actual manager/mode service");
                if(!sound->mode_kept(sound->user,r,at,slot,error))return false;
            }
            if(!callback_bytes_known(r.bytes,r.byte_known,at+0xb8,4)){return refuse("Nonnull actor audio consumed B8 unknown");}
            if(callback_read(r.bytes,at+0xb8,4)){
                if(!sound||!sound->verify){return refuse("Active actor audio needs actual owned group/listener/queue service");}
                std::string why;
                if(!sound->verify(sound->user,r,at,slot,why)){error="Active actor audio update not composed: "+why;return false;}
            }
        }
    }
    error.clear();return true;
}
}
