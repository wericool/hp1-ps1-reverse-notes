#pragma once
#include "native-floor-observation.h"
#include "native-actor-camera-bind.h"
#include "terrain_collision.h"
namespace hp1native {
struct NativeWallDomain {
    std::size_t visited=0;bool bypassed=false;
    std::vector<std::int32_t> candidates;
};
inline bool observe_native_wall_domain(const NativeActorCameraBindProfile& source,const CastleHubLevelRecords& level,
    const NpcFloorDomainPoolObservation& pool,const NpcFloorDomainQueryObservation& query,NativeWallDomain& out,std::string& error){
    const auto fail=[&](const char* text){error=text;return false;};
    if(!source.ready()||!pool.complete||!query.flags_observed||!query.probe_observed||query.actor_id<0||pool.normal_actors.empty()||
       !pool.snapshot_token.owner||!pool.snapshot_token.generation||pool.snapshot_token.owner!=pool.current_owner_token.owner||pool.snapshot_token.generation!=pool.current_owner_token.generation||
       query.owner_token.owner!=pool.current_owner_token.owner||query.owner_token.generation!=pool.current_owner_token.generation)return fail("Wall current owner/domain unavailable");
    NativeWallDomain next;bool found=false;
    for(std::size_t i=0;i<pool.normal_actors.size();++i){const auto& a=pool.normal_actors[i];
        if(!a.normal_member_observed||a.actor_id<0||a.previous_actor_id!=(i?pool.normal_actors[i-1].actor_id:-1)||a.next_actor_id!=(i+1<pool.normal_actors.size()?pool.normal_actors[i+1].actor_id:-1)||(i==0&&a.actor_id!=pool.normal_head_actor_id))return fail("Wall complete reciprocal traversal differs");
        for(std::size_t j=0;j<i;++j)if(pool.normal_actors[j].actor_id==a.actor_id)return fail("Wall duplicate actor ID");
        if(a.actor_id==query.actor_id){if(!a.flags_observed||a.flags_9c!=query.flags_9c||a.flags_a0!=query.flags_a0)return fail("Wall pending query flags differ");found=true;}
    }
    if(!found)return fail("Wall current query actor absent");
    next.visited=pool.normal_actors.size();next.bypassed=(query.flags_9c&0x200u)!=0; //440E8, not floor400.
    if(!next.bypassed)for(const auto& a:pool.normal_actors){
        if(a.actor_id==query.actor_id)continue;
        if(!a.flags_observed)return fail("Wall candidate flags unknown");
        if(!(a.flags_a0&0x20u))continue;
        if(!a.scales_observed)return fail("Wall candidate scales unknown");
        if(!a.scale[0]&&!a.scale[2])continue;
        if(!a.position_observed)return fail("Wall candidate position unknown");
        const auto dx=std::uint32_t(query.probe[0])-std::uint32_t(a.position[0]);const auto dzBits=std::uint32_t(query.probe[2])-std::uint32_t(a.position[2]);std::int32_t dz=0;std::memcpy(&dz,&dzBits,4);
        if(dx+4096u>=8193u||dz>4096||dz<-4096)continue;
        if(!a.model_observed||a.model_index<0||std::size_t(a.model_index)>=level.models.size())return fail("Wall candidate model unknown");
        const auto& model=level.models[std::size_t(a.model_index)];const auto at=model.header.offset;
        if(at>level.dpsx.size()||model.raw_header.size()>level.dpsx.size()-at||!std::equal(model.raw_header.begin(),model.raw_header.end(),level.dpsx.begin()+at))return fail("Wall model header differs from actual source");
        const auto half=[&](unsigned off){return unsigned(model.raw_header[off])|(unsigned(model.raw_header[off+1])<<8);};
        if(half(0x5c)+half(0x5e)+half(0x60))next.candidates.push_back(a.actor_id);
    }
    out=std::move(next);error.clear();return true;
}
struct NativeOwnedWallObservation {
    TerrainWallQuery query;NativeActorCollisionSnapshot collision;
    std::size_t domain_visited=0;bool dynamic_bypassed=false;
    std::vector<std::int32_t> dynamic_candidates;
    NpcFloorDomainPoolObservation pool; // the authenticated pool the domain was observed from (dynamic wall candidate data)
};
inline bool observe_native_wall_world(const NativeActorCameraBindProfile& source,const ActorUpdateOrderProfile& orderProfile,const WordArenaProfile& arenaProfile,
    const CastleHubLevelRecords& level,std::uint32_t scene,const OwnedActorPoolBootstrap& pools,const OwnedWordArena& arena,
    const std::vector<StaticActorPrefixSnapshot>& statics,const std::vector<NativeDynamicActorVmBinding>& births,
    const std::vector<NativeActorVmSnapshot>& states,std::uint32_t subject,const hp1_native::gameplay::ActorState& pending,NativeOwnedWallObservation& out,std::string& error){
    NativeOwnedFloorObservation base;
    if(!observe_native_floor_world(orderProfile,arenaProfile,level,scene,pools,arena,statics,births,states,subject,pending,base,error))return false;
    //Reuse authenticated observation storage, restoring REAL wall flags (1B6 does not clear40000).
    base.query.flags_9c=pending.flags;
    for(auto& a:base.pool.normal_actors)if(a.actor_id==std::int32_t(subject))a.flags_9c=pending.flags;
    NativeWallDomain domain;if(!observe_native_wall_domain(source,level,base.pool,base.query,domain,error))return false;
    NativeOwnedWallObservation next;next.collision=base.collision;next.domain_visited=domain.visited;next.dynamic_bypassed=domain.bypassed;next.dynamic_candidates=std::move(domain.candidates);next.pool=base.pool;
    next.query.position=pending.position_q12;next.query.actor_flags=pending.flags;next.query.interaction_flags=pending.flags_a0;
    const auto& region=pools.snapshot().normal;const auto at=std::size_t(states[subject].slot-region.base);
    for(unsigned axis=0;axis<3;++axis){std::uint32_t value=0;for(unsigned b=0;b<4;++b){if(region.byte_known[at+0x54+4*axis+b]!=1){error="Wall previous position byte unknown";return false;}value|=std::uint32_t(region.bytes[at+0x54+4*axis+b])<<(8*b);}std::memcpy(&next.query.previous[axis],&value,4);}
    for(unsigned b=38;b<44;++b)if(!(base.collision.known_bytes&(std::uint64_t{1}<<b))){error="Wall radius/vertical offset unknown";return false;}
    const auto radius=std::uint32_t(base.collision.bytes[40])|(std::uint32_t(base.collision.bytes[41])<<8)|(std::uint32_t(base.collision.bytes[42])<<16)|(std::uint32_t(base.collision.bytes[43])<<24);std::memcpy(&next.query.radius,&radius,4);
    const auto vertical=unsigned(base.collision.bytes[38])|(unsigned(base.collision.bytes[39])<<8);next.query.vertical_offset=std::int16_t(vertical<32768?int(vertical):int(vertical)-65536);
    out=std::move(next);error.clear();return true;
}
}
