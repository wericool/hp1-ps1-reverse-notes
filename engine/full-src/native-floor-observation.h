#pragma once
#include "native-mixed-actor-order.h"
#include "native_actor_contacts.h"
#include <cstring>
namespace hp1native {
bool observe_native_pool_identity(const OwnedActorPoolBootstrap&,const OwnedWordArena&,std::uint64_t&);
// Resolve the current query view without publishing a pending VM C8 store.
// The raw slot must still match its previously committed cache. Nonquery
//callers pass the same binding twice and retain the original strict behavior.
inline bool resolve_native_floor_model_view(const CastleHubLevelRecords& level,std::uint32_t scene,std::uint32_t raw,
    const hp1_native::gameplay::ActorResourceBinding& before,const hp1_native::gameplay::ActorResourceBinding& pending,
    std::int32_t& out,std::string& error){
    error.clear();ActorResourceReference resolved;
    if(before.present){
        if(std::uint64_t(scene)+before.dpsx_offset!=raw||resolve_actor_resource_reference(level,ActorResourceReference::Kind::Model,before.dpsx_offset,resolved)!=ActorInstantiationStatus::Ok){error="Floor committed model preimage differs";return false;}
    }else if(raw){error="Floor committed null model preimage differs";return false;}
    std::int32_t next=-1;
    if(pending.present){
        if(std::uint64_t(scene)+pending.dpsx_offset>UINT32_MAX||resolve_actor_resource_reference(level,ActorResourceReference::Kind::Model,pending.dpsx_offset,resolved)!=ActorInstantiationStatus::Ok){error="Floor current pending model binding invalid";return false;}
        next=std::int32_t(resolved.index);
    }
    out=next;return true;
}
struct NativeOwnedFloorObservation {
    bool known=false;std::uint64_t revision=0;
    NpcFloorDomainPoolObservation pool;NpcFloorDomainQueryObservation query;
    NativeActorCollisionSnapshot collision;
};
// Read-only current observations. Pending subject state is supplied exclusively
// by the owning VM quantum; no ActorInstance registry/default values are used.
inline bool observe_native_floor_world(const ActorUpdateOrderProfile& orderProfile,const WordArenaProfile& arenaProfile,
    const CastleHubLevelRecords& level,std::uint32_t scene,const OwnedActorPoolBootstrap& pools,const OwnedWordArena& arena,
    const std::vector<StaticActorPrefixSnapshot>& statics,const std::vector<NativeDynamicActorVmBinding>& births,
    const std::vector<NativeActorVmSnapshot>& states,std::uint32_t subject,
    const hp1_native::gameplay::ActorState& pending,NativeOwnedFloorObservation& out,std::string& error){
    error.clear();const auto fail=[&](const char* text){error=text;return false;};
    try{
        NativeActorUpdateOrder order;std::uint64_t identity=0;
        if(!observe_native_pool_identity(pools,arena,identity))return fail("Floor current pool/arena identity unavailable");
        if(!observe_native_mixed_actor_order(orderProfile,arenaProfile,pools,arena,statics,births,pools.snapshot().last_sequence,order,error))return false;
        const auto& ps=pools.snapshot();if(subject>=states.size()||order.normal.empty())return fail("Floor subject/current list unavailable");
        NativeOwnedFloorObservation next;next.revision=ps.last_sequence;
        next.pool.snapshot_token=next.pool.current_owner_token={identity,ps.generation};
        next.pool.normal_head_actor_id=std::int32_t(order.normal.front().record_index);
        bool subjectFound=false;std::uint32_t previous=0;
        const auto read=[&](std::size_t at,unsigned width,std::uint32_t& value){
            value=0;if(at>ps.normal.bytes.size()||width>ps.normal.bytes.size()-at||ps.normal.byte_known.size()!=ps.normal.bytes.size())return false;
            for(unsigned i=0;i<width;++i){if(ps.normal.byte_known[at+i]!=1)return false;value|=std::uint32_t(ps.normal.bytes[at+i])<<(8*i);}return true;};
        for(std::size_t i=0;i<order.normal.size();++i){
            const auto& member=order.normal[i];const auto id=member.record_index;const auto at=std::size_t(member.slot-ps.normal.base);
            if(id>=states.size()||!states[id].known||states[id].slot!=member.slot||states[id].generation!=ps.generation)return fail("Floor VM membership/lifetime differs");
            WordArenaBuffer storage;
            if(id<statics.size())storage=statics[id].storage;
            else {const auto binding=std::find_if(births.begin(),births.end(),[&](const auto& b){return b.runtime_id()==id;});if(binding==births.end())return fail("Floor dynamic storage absent");storage=NativeDynamicActorMembershipAccess::storage(*binding);}
            std::uint32_t value=0,dummy=0;
            if(!read_word_arena_buffer(arenaProfile,arena,storage,0,dummy,error)||!read(at+8,4,value)||value!=storage.raw_coordinate()||
               !read(at+16,4,value)||value!=previous||member.next!=(i+1<order.normal.size()?order.normal[i+1].slot:0))return fail("Floor current storage/reciprocal links differ");
            previous=member.slot;
            const auto& typed=id==subject?pending:states[id].state;
            NpcFloorDomainActorObservation actor;actor.actor_id=std::int32_t(id);
            actor.previous_actor_id=i?std::int32_t(order.normal[i-1].record_index):-1;
            actor.next_actor_id=i+1<order.normal.size()?std::int32_t(order.normal[i+1].record_index):-1;
            actor.flags_9c=typed.flags;actor.flags_a0=typed.flags_a0;actor.position=typed.position_q12;
            if(id!=subject){
                if(typed.flags!=member.flags_9c||typed.flags_a0!=member.flags_a0)return fail("Floor nonquery flags cache differs");
                for(unsigned axis=0;axis<3;++axis)if(!read(at+0x34+4*axis,4,value)||value!=std::uint32_t(typed.position_q12[axis]))return fail("Floor nonquery position cache differs");
            }
            for(unsigned axis=0;axis<3;++axis){if(!read(at+0xd0+2*axis,2,value))return fail("Floor scale unknown");actor.scale[axis]=std::int16_t(value<=0x7fff?std::int32_t(value):std::int32_t(value)-65536);}
            if(!read(at+0xc8,4,value))return fail("Floor raw model unknown");
            if(!resolve_native_floor_model_view(level,scene,value,states[id].state.model_reference,typed.model_reference,actor.model_index,error))return false;
            actor.normal_member_observed=actor.flags_observed=actor.scales_observed=actor.position_observed=actor.model_observed=true;
            if(id==subject){
                subjectFound=true;actor.flags_9c&=~0x40000u;
                next.query.owner_token=next.pool.current_owner_token;next.query.actor_id=std::int32_t(id);
                next.query.probe=pending.position_q12;next.query.flags_9c=actor.flags_9c;next.query.flags_a0=actor.flags_a0;
                next.query.probe_observed=next.query.flags_observed=true;
                if(!read(at+0xe4,4,value)||value!=member.slot+0xe8)return fail("Floor primary collision binding differs");
                next.collision.actor_id=std::int32_t(id);next.collision.owner_token=next.query.owner_token;
                for(unsigned b=0;b<44;++b){
                    next.collision.bytes[b]=ps.normal.bytes[at+0xe8+b];
                    if(ps.normal.byte_known[at+0xe8+b]>1)return fail("Floor collision knowledge invalid");
                    if(ps.normal.byte_known[at+0xe8+b])next.collision.known_bytes|=std::uint64_t{1}<<b;
                }
            }
            next.pool.normal_actors.push_back(actor);
        }
        if(!subjectFound)return fail("Floor query not current normal member");
        next.pool.complete=true;next.known=true;out=std::move(next);return true;
    }catch(const std::exception& ex){error=ex.what();return false;}
}
}
