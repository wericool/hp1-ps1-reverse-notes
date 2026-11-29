#pragma once
#include "particle-point-kernel.h"
#include "particle-actor-point.h"
#include "particle_boot.h"
#include "particle_reference_bank.h"
#include "native-actor-reference.h"
#include "process_frame_budget.h"
#include <limits>
#include <iostream>
namespace hp1native {
struct NativeParticlePointAccess {
    static auto& pool(OwnedParticleBoot& p){return p.state_;}
    static auto& templates(OwnedParticleTemplates& p){return p.state_;}
};
// Source-coordinate links are resolved only inside this actual allocation.
// NULL+4 uses the SAME alias word as the template pool, never a second copy.
inline bool plan_native_particle_point_pool(ParticleBootSnapshot& pool,
    ParticleTemplateSnapshot& templates,const ParticlePointBytes& payload,
    const std::array<std::uint32_t,3>& point,std::uint32_t actor,
    std::uint16_t yaw,bool yaw_known,NativeRandomState& random,std::string& error,const std::array<std::int32_t,3>* vector=nullptr){
    const auto fail=[&](const char* message){error=message;return false;};
    if(!pool.known||!pool.generation||!pool.heap_generation||!templates.pool_known||
       !pool.allocation_base||pool.records.size()>2000||
       std::uint64_t(pool.allocation_base)+pool.records.size()*68!=pool.heap_frontier)
        return fail("Particle point live allocation identity unavailable");
    const auto index=[&](std::uint32_t address)->int{
        if(address<pool.allocation_base||(address-pool.allocation_base)%68)return -1;
        const auto i=(address-pool.allocation_base)/68;return i<pool.records.size()?int(i):-1;
    };
    auto next=pool;auto aliases=templates;auto rng=random;
    ParticlePointBytes record;
    const auto node=index(pool.free_head);
    if(pool.free_head&&node<0)return fail("Particle point free head outside owned allocation");
    if(pool.active_head&&index(pool.active_head)<0)return fail("Particle point active head outside owned allocation");
    if(node>=0){record.bytes=pool.records[std::size_t(node)].bytes;record.known=pool.records[std::size_t(node)].known;}
    if(!plan_particle_point_record(payload,point,actor,yaw,yaw_known,node>=0,rng,record,vector))
        return fail("Particle point source payload/yaw/RNG unknown");
    if(node>=0){
        const auto& original=pool.records[std::size_t(node)];std::uint32_t following=0;
        for(unsigned i=0;i<4;++i){if(!original.known.test(i))return fail("Particle point free next unknown");following|=std::uint32_t(original.bytes[i])<<(8*i);}
        if((following&&index(following)<0)||following==pool.free_head||pool.active_head==pool.free_head||
           (following&&following==pool.active_head))return fail("Particle point free/active list alias invalid");
        auto& destination=next.records[std::size_t(node)];destination.bytes=record.bytes;destination.known=record.known;
        const auto put=[&](ParticleLiveRecord& r,unsigned at,std::uint32_t value){
            for(unsigned i=0;i<4;++i){r.bytes[at+i]=std::uint8_t(value>>(8*i));r.known.set(at+i);}
        };
        const auto previous=[&](std::uint32_t address,std::uint32_t value){
            if(!address){aliases.null_link_known=true;aliases.null_link_word4=value;}
            else put(next.records[std::size_t(index(address))],4,value);
        };
        next.active_head=pool.free_head;next.free_head=following;
        previous(following,0);put(destination,0,pool.active_head);previous(pool.active_head,pool.free_head);
    }
    pool=std::move(next);templates=std::move(aliases);random=rng;error.clear();return true;
}
struct QuantumParticlePoint {
    const NativeActorCameraBindProfile* profile;const NativeLocalReferenceWorld* world;
    OwnedParticleBoot* pool;OwnedParticleTemplates* templates;const ParticleReferenceBank* references;
    OwnedProcessFrameBudget* process;std::uint64_t process_id,sequence,world_generation;
    std::uint32_t runtime,slot;unsigned applied=0,draws=0;std::string refusal;
    const std::array<std::int32_t,3>* pending_vector=nullptr; // r607: set only during emit_vector (0x1A6)
    const OwnedParticleBoot* published_pool=nullptr;
    const OwnedParticleTemplates* published_templates=nullptr;
    const OwnedProcessFrameBudget* published_process=nullptr;
    ParticleBootSnapshot public_before{};NativeRandomState random_before{};
    bool alias_known_before=false;std::uint32_t alias_before=0;
    bool public_unchanged()const{
        if(!applied||!published_pool||!published_templates||!published_process)return false;
        const auto& a=public_before;const auto& b=published_pool->snapshot();
        if(a.known!=b.known||a.generation!=b.generation||a.last_sequence!=b.last_sequence||a.heap_generation!=b.heap_generation||
           a.allocation_base!=b.allocation_base||a.heap_frontier!=b.heap_frontier||a.active_head!=b.active_head||a.free_head!=b.free_head||a.records.size()!=b.records.size())return false;
        for(std::size_t i=0;i<a.records.size();++i)if(a.records[i].bytes!=b.records[i].bytes||a.records[i].known!=b.records[i].known)return false;
        if(a.counter_process!=b.counter_process)return false;
        for(std::size_t i=0;i<a.counters.size();++i)if(a.counters[i].bytes!=b.counters[i].bytes||a.counters[i].known!=b.counters[i].known)return false;
        const auto& aliases=published_templates->snapshot();const auto& rng=published_process->snapshot().native_random;
        return aliases.null_link_known==alias_known_before&&aliases.null_link_word4==alias_before&&
            rng.ready==random_before.ready&&rng.value==random_before.value&&rng.draws==random_before.draws;
    }
    // r607 item 133: the executing SUBJECT may be a normal actor (lease) or a special 200-byte actor (qualify_native_actor_subject,
    // the existing special-subject rule); the emitters only need the subject's identity and generation, never a normal lease.
    static bool subject(QuantumParticlePoint& self,NativeActorReferenceLease& lease){
        if(lease_native_actor_reference(*self.world,self.slot,lease))return lease.owner==self.runtime&&lease.generation==self.world_generation;
        std::uint64_t generation=0;
        return qualify_native_actor_subject(*self.world,self.slot,generation)&&generation==self.world_generation&&
            self.world->states&&self.runtime<self.world->states->size()&&self.world->states->at(self.runtime).slot==self.slot;
    }
    // Knowledge of the subject's +34/+38/+3C in its own pool region (364-byte normal or 200-byte special record, same prefix).
    static bool position_known(const ActorPoolBootstrapSnapshot& pools,std::uint32_t slot){
        std::int32_t ignored=0;bool all=true;
        for(std::uint16_t axis=1;axis<=3;++axis)if(!read_native_book_position(pools,slot,axis,ignored))all=false;
        if(all)return true;
        const auto& r=pools.special;
        if(!pools.known||r.stride!=200||slot<r.base||(slot-r.base)%200||std::uint64_t(slot-r.base)+200>r.bytes.size()||r.byte_known.size()!=r.bytes.size())return false;
        return callback_bytes_known(r.bytes,r.byte_known,std::size_t(slot-r.base)+0x34,12);
    }
    static bool emit(void* user,const hp1_native::gameplay::ActorState& actor,
        std::int32_t token,std::uint32_t origin,const std::array<std::int32_t,3>& point){
        return emit_impl(user,actor,token,origin,point,false);
    }
    static bool emit_actor(void* user,const hp1_native::gameplay::ActorState& actor,std::int32_t token,std::uint32_t origin){
        return emit_impl(user,actor,token,origin,actor.position_q12,true);
    }
    static bool emit_impl(void* user,const hp1_native::gameplay::ActorState& actor,
        std::int32_t token,std::uint32_t origin,const std::array<std::int32_t,3>& point,bool from_actor){
        if(!user)return false;
        auto& self=*static_cast<QuantumParticlePoint*>(user);NativeActorReferenceLease lease;
        if(!self.applied&&self.published_pool&&self.published_templates&&self.published_process){
            self.public_before=self.published_pool->snapshot();self.random_before=self.published_process->snapshot().native_random;
            self.alias_known_before=self.published_templates->snapshot().null_link_known;self.alias_before=self.published_templates->snapshot().null_link_word4;
        }
        if(!self.profile||!self.profile->ready()||!self.world||!self.pool||!self.templates||!self.references||!self.process||
           !self.process_id||self.process->snapshot().process_id!=self.process_id||!self.sequence||
           !subject(self,lease)){self.refusal="Particle point actual actor/process lease unavailable";return false;}
        std::uint32_t raw=0;ParticleReferenceResolver resolver{self.templates,self.references,self.world_generation};
        if(!ParticleReferenceResolver::encode(&resolver,token,origin,raw)||!raw){self.refusal="Particle point live template handle unavailable";return false;}
        const auto& handle=self.references->handles[std::size_t(token)-1];
        const auto& record=self.templates->snapshot().records[handle.slot];ParticlePointBytes payload;
        for(unsigned i=0;i<68;++i){payload.bytes[i]=record.bytes[i+16];payload.known.set(i,record.known.test(i+16));}
        return commit(self,actor,payload,point,from_actor,token);
    }
    // r607: ASL 0x1A6 (0x4F544 -> 0x4DBC8(actor, template+16, point, vx, vy, vz)): a template emitter whose vector halves come from the
    // script instead of the template (see plan_particle_point_record `given`).
    static bool emit_actor_vector(void* user,const hp1_native::gameplay::ActorState& actor,std::int32_t token,std::uint32_t origin,
        const std::array<std::int32_t,3>& vector){
        if(!user)return false;
        auto& self=*static_cast<QuantumParticlePoint*>(user);
        self.pending_vector=&vector;const auto ok=emit_impl(user,actor,token,origin,actor.position_q12,true);self.pending_vector=nullptr;return ok;
    }
    static bool emit_vector(void* user,const hp1_native::gameplay::ActorState& actor,std::int32_t token,std::uint32_t origin,
        const std::array<std::int32_t,3>& point,const std::array<std::int32_t,3>& vector){
        if(!user)return false;
        auto& self=*static_cast<QuantumParticlePoint*>(user);
        self.pending_vector=&vector;const auto ok=emit_impl(user,actor,token,origin,point,false);self.pending_vector=nullptr;return ok;
    }
    // r607: ASL 0x1A7 (4F600 -> 4E430(actor, builder 788C0)) and 0x1A8 (4F644 -> 4E0E8(actor, builder, popped point)) use the SAME
    // record/pool/RNG path as the template emitters, with the normalized builder block as the 68-byte payload. This replaces the earlier
    // request-only policy that skipped the original rand() draws.
    static bool emit_builder(void* user,const hp1_native::gameplay::ActorState& actor,const std::array<std::uint8_t,68>& builder,
        const std::array<std::int32_t,3>& point,bool from_actor){
        if(!user)return false;
        auto& self=*static_cast<QuantumParticlePoint*>(user);NativeActorReferenceLease lease;
        if(!self.applied&&self.published_pool&&self.published_templates&&self.published_process){
            self.public_before=self.published_pool->snapshot();self.random_before=self.published_process->snapshot().native_random;
            self.alias_known_before=self.published_templates->snapshot().null_link_known;self.alias_before=self.published_templates->snapshot().null_link_word4;
        }
        if(!self.profile||!self.profile->ready()||!self.world||!self.pool||!self.templates||!self.references||!self.process||
           !self.process_id||self.process->snapshot().process_id!=self.process_id||!self.sequence||
           !subject(self,lease)){self.refusal="Particle builder actual actor/process lease unavailable";return false;}
        ParticlePointBytes payload;for(unsigned i=0;i<68;++i){payload.bytes[i]=builder[i];payload.known.set(i);}
        return commit(self,actor,payload,from_actor?actor.position_q12:point,from_actor,0);
    }
    static bool commit(QuantumParticlePoint& self,const hp1_native::gameplay::ActorState& actor,const ParticlePointBytes& payload,
        const std::array<std::int32_t,3>& point,bool from_actor,std::int32_t token){
        auto pool=*self.pool;auto templates=*self.templates;auto process=*self.process;
        auto rng=process.snapshot().native_random;const auto prior=rng;
        std::array<std::uint32_t,3> xyz={std::uint32_t(point[0]),std::uint32_t(point[1]),std::uint32_t(point[2])};
        if(from_actor){
            // Knowledge comes from the same live lease. Values come from the
            // currently executing pending actor, including earlier VM movement.
            if(!position_known(self.world->pools->snapshot(),self.slot)){
                self.refusal="Particle actor current XYZ knowledge unavailable";return false;
            }
            const auto actor_point=xyz;
            if(!plan_particle_actor_point(payload,actor_point,rng,xyz)){
                self.refusal="Particle actor source offset/spread/RNG unknown";return false;
            }
        }
        if(!plan_native_particle_point_pool(NativeParticlePointAccess::pool(pool),NativeParticlePointAccess::templates(templates),payload,xyz,self.slot,
            std::uint16_t(actor.rotation_words[1]),actor.rotation_known[4]==1&&actor.rotation_known[5]==1,rng,self.refusal,self.pending_vector))return false;
        const auto count=rng.draws-prior.draws;
        if(count>(from_actor?11u:8u)){self.refusal="Particle point draw count outside source domain";return false;}
        for(std::uint64_t i=0;i<count;++i){std::uint32_t value=0;if(!next_process_native_random(self.process_id,process,value)){self.refusal="Particle point SAME process RNG refused";return false;}}
        if(process.snapshot().native_random.value!=rng.value||process.snapshot().native_random.draws!=rng.draws){self.refusal="Particle point RNG commit differs from plan";return false;}
        auto& output=NativeParticlePointAccess::pool(pool);
        if(self.sequence<output.last_sequence){self.refusal="Particle point sequence stale";return false;}
        output.last_sequence=self.sequence;
        *self.pool=std::move(pool);*self.templates=std::move(templates);*self.process=std::move(process);
        ++self.applied;self.draws+=unsigned(count);
        std::cout<<(from_actor?"PARTICLE_ACTOR":"PARTICLE_POINT")<<" staged=1 record="<<self.runtime<<" token="<<token<<" draws="<<count<<" active="<<self.pool->snapshot().active_head<<"\n";
        return true;
    }
};
}
