#pragma once
#include "actor_animation_context.h"
#include <iterator>
#include "native-actor-reference.h"
namespace hp1native {
struct NativeActorAnimationContextEntry {
    NativeActorReferenceLease lease;
    OwnedActorAnimationContext context;
    ActorAnimationContextHostCapacity capacity;
};
struct NativeActorAnimationContextBank {
    std::uint64_t generation=0,pool_identity=0,call_sequence=0;
    std::vector<NativeActorAnimationContextEntry> entries;
};
// actor144 has no fabricated original/native pointer. After native allocation,
// the typed bank owns the context and all four source-pointer bytes are UNKNOWN.
inline bool native_context_pointer_matches(const ActorPoolBootstrapSnapshot& pool,std::uint32_t slot,bool owned){
    const auto& r=pool.normal;
    if(!pool.known||slot<r.base||r.stride!=364||(slot-r.base)%364||std::uint64_t(slot-r.base)+364>r.bytes.size()||r.byte_known.size()!=r.bytes.size())return false;
    const auto at=std::size_t(slot-r.base)+0x144;
    for(unsigned b=0;b<4;++b)if(r.bytes[at+b]!=0||r.byte_known[at+b]!=(owned?0:1))return false;
    return true;
}
inline bool snapshot_native_actor_animation_context(const NativeLocalReferenceWorld& world,
    const NativeActorAnimationContextBank& bank,std::uint32_t runtime,std::uint32_t slot,
    OwnedActorAnimationContext& out,std::string& error){
    NativeActorReferenceLease live;
    if(!world.pools||!lease_native_actor_reference(world,slot,live)||live.owner!=runtime||bank.generation!=live.generation||bank.pool_identity!=live.pool){error="Animation context current world/actor lease unavailable";return false;}
    const auto found=std::find_if(bank.entries.begin(),bank.entries.end(),[&](const auto& e){return e.lease.owner==runtime;});
    if(found==bank.entries.end()||!same_actor_lease(found->lease,live)||!native_context_pointer_matches(world.pools->snapshot(),slot,true)||
       found->context.owner.actor_id!=std::int32_t(runtime)||found->context.owner.lifetime!=live.allocation_sequence||
       found->context.allocation!=ActorAnimationContextAllocation::OwnedPresent||!found->context.allocation_generation||!found->context.last_call_sequence||found->context.last_call_sequence>bank.call_sequence){error="Animation context typed allocation/knownness unavailable";return false;}
    out=found->context;error.clear();return true;
}
inline bool prepare_native_actor_animation_context(const ActorAnimationContextProfile& profile,
    const NativeLocalReferenceWorld& world,OwnedActorPoolBootstrap& pools,const NativeActorAnimationContextBank& bank,
    std::uint32_t runtime,std::uint32_t slot,NativeActorAnimationContextBank& next,std::size_t& entry,std::string& error){
    error.clear();NativeActorReferenceLease live;
    if(world.pools!=&pools||!lease_native_actor_reference(world,slot,live)||live.owner!=runtime||runtime>std::uint32_t(INT32_MAX)||
       (!bank.entries.empty()&&(!bank.generation||!bank.pool_identity))||(bank.generation&&bank.generation!=live.generation)||(bank.pool_identity&&bank.pool_identity!=live.pool)){
        error="Animation mask source actor/current pool ownership differs";return false;
    }
    if(bank.call_sequence>UINT64_MAX-2){error="Animation mask native call ledger exhausted";return false;}
    next=bank;next.generation=live.generation;next.pool_identity=live.pool;
    auto found=std::find_if(next.entries.begin(),next.entries.end(),[&](const auto& e){return e.lease.owner==runtime;});
    const ActorAnimationContextOwner owner{std::int32_t(runtime),live.allocation_sequence};
    const ActorAnimationContextOwnerObservation observation{true,owner};
    if(found==next.entries.end()){
        // A normal constructor receipt is required by the canonical actor lease;
        // its still-known34930 NULL store is the absence producer, not a default.
        if(!native_context_pointer_matches(pools.snapshot(),slot,false)){
            error="Animation context constructor absence is not known";return false;
        }
        if(next.entries.size()>=pools.snapshot().normal.count){
            // Host lifetime cleanup only: expired native leases cannot own a
            // context. No source heap free/reuse address is manufactured.
            next.entries.erase(std::remove_if(next.entries.begin(),next.entries.end(),[&](const auto& entry){NativeActorReferenceLease current;return !lease_native_actor_reference(world,entry.lease.slot,current)||!same_actor_lease(entry.lease,current);}),next.entries.end());
        }
        if(next.entries.size()>=pools.snapshot().normal.count){error="Animation context native inline owner slots exhausted";return false;}
        next.entries.push_back({});found=std::prev(next.entries.end());found->lease=live;
        ActorAnimationContextCallReceipt constructor;constructor.observed=constructor.admitted=constructor.normal_constructor_admitted=true;constructor.owner=owner;
        constructor.kind=ActorAnimationContextCallKind::NormalConstructor34930;constructor.source_address=0x34930;constructor.sequence=++next.call_sequence;
        ActorAnimationContextResult result;
        if(initialize_actor_animation_context_absence(profile,constructor,observation,found->context,result,error)!=ActorAnimationContextStatus::Applied)return false;
        // The vector entry is an actually allocated native inline owner slot.
        //32 is its reserved source payload size; metadata is native storage.
        found->capacity={true,true,owner,live.generation,0,32};
    }else if(!same_actor_lease(found->lease,live)||!native_context_pointer_matches(pools.snapshot(),slot,true)){
        error="Animation context stale lease/source pointer writer";return false;
    }
    entry=std::size_t(std::distance(next.entries.begin(),found));return true;
}
inline bool apply_native_actor_animation_mask(const ActorAnimationContextProfile& profile,
    const NativeLocalReferenceWorld& world,OwnedActorPoolBootstrap& pools,NativeActorAnimationContextBank& bank,
    std::uint32_t runtime,std::uint32_t slot,std::uint32_t raw,std::string& error){
    NativeActorAnimationContextBank next;std::size_t entry=0;
    if(!prepare_native_actor_animation_context(profile,world,pools,bank,runtime,slot,next,entry,error))return false;
    auto found=next.entries.begin()+entry;const auto owner=found->context.owner;
    const ActorAnimationContextOwnerObservation observation{true,owner};
    ActorAnimationContextCallReceipt call;call.observed=call.admitted=call.context_ensure_observed=true;call.owner=owner;
    call.kind=ActorAnimationContextCallKind::MaskWriter1D4;call.source_address=0x41460;call.sequence=++next.call_sequence;
    ActorAnimationContextResult result;
    if(write_actor_animation_context_mask(profile,call,observation,{true,owner,raw},found->capacity,found->context,result,error)!=ActorAnimationContextStatus::Applied)return false;
    bank=std::move(next);
    auto& r=NativeActorFramePrefixAccess::pools(pools).normal;const auto at=std::size_t(slot-r.base)+0x144;
    for(unsigned b=0;b<4;++b)r.byte_known[at+b]=0;
    return true;
}
// ASL 0x1D1: ensure the owned context, clear the primary layer and the actor 9C bit 0x4000 (typed flags of the executing quantum).
inline bool apply_native_actor_animation_clear_layer(const ActorAnimationContextProfile& profile,
    const NativeLocalReferenceWorld& world,OwnedActorPoolBootstrap& pools,NativeActorAnimationContextBank& bank,
    std::uint32_t runtime,std::uint32_t slot,hp1_native::gameplay::ActorState& actor,bool secondary,std::string& error){
    NativeActorAnimationContextBank next;std::size_t entry=0;
    if(!prepare_native_actor_animation_context(profile,world,pools,bank,runtime,slot,next,entry,error))return false;
    auto found=next.entries.begin()+entry;const auto owner=found->context.owner;
    const ActorAnimationContextOwnerObservation observation{true,owner};
    ActorAnimationContextCallReceipt call;call.observed=call.admitted=call.context_ensure_observed=true;call.owner=owner;
    call.kind=secondary?ActorAnimationContextCallKind::ClearSecondary1D8:ActorAnimationContextCallKind::ClearPrimary1D1;call.source_address=secondary?0x41714:0x41348;call.sequence=++next.call_sequence;
    ActorAnimationContextResult result;auto flags=actor.flags;
    const auto status=secondary?clear_actor_secondary_animation_context(profile,call,observation,{true,owner,actor.flags},found->capacity,found->context,flags,result,error)
        :clear_actor_primary_animation_context(profile,call,observation,{true,owner,actor.flags},found->capacity,found->context,flags,result,error);
    if(status!=ActorAnimationContextStatus::Applied)return false;
    bank=std::move(next);actor.flags=flags;
    auto& r=NativeActorFramePrefixAccess::pools(pools).normal;const auto at=std::size_t(slot-r.base)+0x144;
    for(unsigned b=0;b<4;++b)r.byte_known[at+b]=0;
    return true;
}
struct QuantumAnimationClear1D1 {
    const ActorAnimationContextProfile* profile;const NativeLocalReferenceWorld* world;
    OwnedActorPoolBootstrap* pools;NativeActorAnimationContextBank* bank;std::uint32_t runtime,slot;
    unsigned applied=0;std::string refusal;bool secondary=false; // ASL 0x1D8 (0x41714) clears the secondary layer and 9C bit 0x10000
    static bool clear(void* p,hp1_native::gameplay::ActorState& actor){
        if(!p){return false;}
        auto& q=*static_cast<QuantumAnimationClear1D1*>(p);
        if(!q.profile||!q.world||!q.pools||!q.bank){return false;}
        try{
            if(!apply_native_actor_animation_clear_layer(*q.profile,*q.world,*q.pools,*q.bank,q.runtime,q.slot,actor,q.secondary,q.refusal)){return false;}
            ++q.applied;return true;
        }catch(const std::exception& ex){q.refusal=ex.what();return false;}
    }
};
struct QuantumAnimationMask {
    const ActorAnimationContextProfile* profile;const NativeLocalReferenceWorld* world;
    OwnedActorPoolBootstrap* pools;NativeActorAnimationContextBank* bank;std::uint32_t runtime,slot;
    unsigned applied=0;std::string refusal;
    static bool write(void* p,std::uint32_t raw){
        if(!p)return false;
        auto& q=*static_cast<QuantumAnimationMask*>(p);
        if(!q.profile||!q.world||!q.pools||!q.bank)return false;
        try{if(!apply_native_actor_animation_mask(*q.profile,*q.world,*q.pools,*q.bank,q.runtime,q.slot,raw,q.refusal))return false;++q.applied;return true;}
        catch(const std::exception& ex){q.refusal=ex.what();return false;}
    }
};
}
