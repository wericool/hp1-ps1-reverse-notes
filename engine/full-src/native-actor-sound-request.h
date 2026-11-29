#pragma once
#include "native-actor-reference.h"
#include "source_audio_spatial.h"
#include "native-sound-pitch-factor.h"
#include "native-sound-bank-selection.h"
namespace hp1native {
// Source3879C request preparation only. Not a voice claim or audio command.
struct NativeActorSoundRequest {
    NativeActorReferenceLease actor;
    std::int32_t raw_id=0;
    std::uint32_t bank=4,request_flags=0,volume=0,group_coordinate=0,distance=0;
    std::int32_t pitch=0;
    std::uint32_t pitch_factor=0;
    std::uint8_t manager_af=0;
    bool needs_group=false,manager_af_known=false;
};
// Qualified caller supplies the retained listener receipt; never recapture it here.
inline bool prepare_native_actor_sound_fields(const SourceAudioSpatialProfile& profile,
    const ActorPoolBootstrapSnapshot& pool,std::uint32_t slot,
    const hp1_native::gameplay::ActorState& executing,const SourceAudioListener& listener,
    std::uint64_t listenerOwner,std::uint64_t listenerLifetime,std::uint64_t listenerOrdinal,
    std::int32_t rawId,NativeActorSoundRequest& out,std::string& error,
    unsigned manager=2,unsigned bank=4,std::uint32_t volume=127){
    const auto refuse=[&](const char* why){error=why;return false;};
    // r607 item 210: a special (200-byte) actor keeps the same +AF/+B4/+B8/+BC/+C0/+C1 fields; 3879C reads them at the actor pointer.
    const bool special=pool.special.stride==200&&slot>=pool.special.base&&(slot-pool.special.base)%200==0&&std::uint64_t(slot-pool.special.base)+200<=pool.special.bytes.size();
    const auto& r=special?pool.special:pool.normal;const unsigned stride=special?200u:364u;
    if(!pool.known||!pool.generation||r.stride!=stride||r.bytes.size()!=r.byte_known.size()||slot<r.base||(slot-r.base)%stride||std::uint64_t(slot-r.base)+stride>r.bytes.size())return refuse("Sound request current normal slot unavailable");
    if(!listenerOwner||!listenerLifetime||!listener.known||listener.owner!=listenerOwner||listener.generation!=listenerLifetime||listener.quantum!=listenerOrdinal)return refuse("Sound request retained listener owner/lifetime/ordinal differs");
    const auto at=std::size_t(slot-r.base);
    if(!callback_bytes_known(r.bytes,r.byte_known,at+0xc0,2)||!callback_bytes_known(r.bytes,r.byte_known,at+0xb4,4)||!callback_bytes_known(r.bytes,r.byte_known,at+0xbc,4))return refuse("Sound request consumed actor fields unknown");
    NativeActorSoundRequest next;next.raw_id=rawId;next.bank=bank;next.group_coordinate=callback_read(r.bytes,at+0xbc,4);next.needs_group=next.group_coordinate==0;
    if(!next.needs_group&&r.byte_known[at+0xaf]>1)return refuse("Existing sound group manager AF knowledge invalid");
    // Source38878 writes manager2 on the actual new-group path. This plan does not write it.
    next.manager_af=next.needs_group?std::uint8_t(manager):r.bytes[at+0xaf];
    next.manager_af_known=next.needs_group||r.byte_known[at+0xaf]==1;
    next.volume=(volume*r.bytes[at+0xc0])>>7;
    const auto pitch=r.bytes[at+0xc1]<128?std::int32_t(r.bytes[at+0xc1]):std::int32_t(r.bytes[at+0xc1])-256;
    next.pitch=pitch*64;
    if(!native_sound_pitch_factor(next.pitch,next.pitch_factor))return refuse("Sound request clamped pitch factor unavailable");
    if(!source_audio_distance(profile,listener,executing.position_q12,next.distance,error))return false;
    next.request_flags=next.distance<std::uint32_t(executing.field_b4)?0u:0x80000000u;
    out=next;error.clear();return true;
}
// Authoritative wrapper: current normal membership and latest pending self pose/B4.
inline bool prepare_native_actor_sound_request(const SourceAudioSpatialProfile& profile,
    const NativeLocalReferenceWorld& world,std::uint32_t slot,
    const hp1_native::gameplay::ActorState& executing,const SourceAudioListener& listener,
    std::uint64_t owner,std::uint64_t lifetime,std::uint64_t ordinal,std::int32_t rawId,
    NativeActorSoundRequest& out,std::string& error,
    unsigned manager=2,unsigned bank=4,std::uint32_t volume=127){
    NativeActorReferenceLease lease;bool special=false;
    if(!lease_native_actor_reference(world,slot,lease)){
        // r607 item 210: a special static subject (qualify_native_actor_subject): owner = its record, allocation of its receipt.
        std::uint64_t generation=0;if(!qualify_native_actor_subject(world,slot,generation)){error="Sound request live actor authority unavailable";return false;}
        bool found=false;for(std::size_t i=0;i<world.states->size()&&i<world.statics->size();++i){const auto& st=world.states->at(i);
            if(st.known&&st.special&&st.slot==slot){if(found){error="Sound request special subject ambiguous";return false;}found=true;lease.owner=std::uint32_t(i);}}
        if(!found||!observe_native_pool_identity(*world.pools,*world.arena,lease.pool)){error="Sound request live actor authority unavailable";return false;}
        lease.slot=slot;lease.generation=generation;lease.allocation_sequence=world.statics->at(lease.owner).allocation.sequence;special=true;
    }
    const auto& pool=world.pools->snapshot();const auto& region=special?pool.special:pool.normal;const auto at=std::size_t(slot-region.base)+0xb4;
    if(!callback_bytes_known(region.bytes,region.byte_known,at,4)||callback_read(region.bytes,at,4)!=std::uint32_t(world.states->at(lease.owner).state.field_b4)){error="Sound request canonical B4 preimage differs";return false;}
    NativeActorSoundRequest next;
    if(!prepare_native_actor_sound_fields(profile,pool,slot,executing,listener,owner,lifetime,ordinal,rawId,next,error,manager,bank,volume))return false;
    next.actor=lease;out=next;return true;
}
}
