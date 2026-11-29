#pragma once
#include <iostream>
#include "native-local-reference.h"
#include "native-actor-iterator.h"
#include "dpsx_load_prefix.h"
#include "native-primary-collision-word52.h"
#include "native-distance12c.h"
#include <cstring>
#include <cstdio>
#include <cstdlib>
namespace hp1native {
struct NativeActorReferenceLease {
    std::uint32_t owner=0,slot=0;
    std::uint64_t pool=0,generation=0,allocation_sequence=0;
};
inline bool same_actor_lease(const NativeActorReferenceLease& a,const NativeActorReferenceLease& b){
    return a.owner==b.owner&&a.slot==b.slot&&a.pool==b.pool&&a.generation==b.generation&&a.allocation_sequence==b.allocation_sequence;
}
struct NativeActorFieldWordLease {NativeActorReferenceLease actor;std::uint16_t selector=0;};
struct NativeWaypointReferenceLease {std::uint64_t generation=0,map=0;std::uint32_t base=0,offset=0;};
inline constexpr std::uint32_t native_waypoint_origin=0x00770007u;
struct NativeActorReferenceBank {std::uint64_t generation=0;std::vector<NativeActorReferenceLease> handles;std::vector<NativeActorFieldWordLease> field_words;std::vector<NativeWaypointReferenceLease> waypoints;std::uint64_t waypoint_owner=0;};
inline bool lease_native_actor_reference(const NativeLocalReferenceWorld& world,std::uint32_t slot,NativeActorReferenceLease& out){
    if(!world.order||!world.profile||!world.pools||!world.arena||!world.statics||!world.births||!world.states||!slot){return false;}
    NativeActorUpdateOrder order;std::string error;NativeActorReferenceLease lease;
    if(!observe_native_pool_identity(*world.pools,*world.arena,lease.pool)||
       !observe_native_mixed_actor_order(*world.order,*world.profile,*world.pools,*world.arena,*world.statics,*world.births,
          world.pools->snapshot().last_sequence,order,error)){return false;}
    auto member=std::find_if(order.normal.begin(),order.normal.end(),[&](const auto& m){return m.slot==slot;});
    // r607 item 209: a normal-pool actor hosted in the special list (D9 child of a special parent) is the same normal-pool reference.
    if(member==order.normal.end()){member=std::find_if(order.hosted.begin(),order.hosted.end(),[&](const auto& m){return m.slot==slot;});if(member==order.hosted.end())return false;}
    if(member->record_index>=world.states->size()){return false;}
    const auto& state=world.states->at(member->record_index);
    if(!state.known||state.record_index!=member->record_index||state.slot!=slot||state.generation!=world.pools->snapshot().generation){return false;}
    lease.owner=member->record_index;lease.slot=slot;lease.generation=state.generation;
    if(lease.owner<world.statics->size()){lease.allocation_sequence=world.statics->at(lease.owner).allocation.sequence;}
    else{
        const auto birth=std::find_if(world.births->begin(),world.births->end(),[&](const auto& b){return b.runtime_id()==lease.owner;});
        if(birth==world.births->end()){return false;}lease.allocation_sequence=birth->birth_sequence();
    }
    if(!lease.allocation_sequence){return false;}out=lease;return true;
}
// Current caller is a SUBJECT, not a reference to a target normal actor.
// Special200 subjects may read global bindings without inventing a normal lease.
inline bool qualify_native_actor_subject(const NativeLocalReferenceWorld& world,std::uint32_t slot,std::uint64_t& generation){
    NativeActorReferenceLease normal;
    if(lease_native_actor_reference(world,slot,normal)){generation=normal.generation;return true;}
    if(!world.order||!world.profile||!world.pools||!world.arena||!world.statics||!world.births||!world.states||!slot)return false;
    std::uint64_t identity=0;NativeActorUpdateOrder order;std::string error;
    if(!observe_native_pool_identity(*world.pools,*world.arena,identity)||!identity||
       !observe_native_mixed_actor_order(*world.order,*world.profile,*world.pools,*world.arena,*world.statics,*world.births,
           world.pools->snapshot().last_sequence,order,error))return false;
    const auto member=std::find_if(order.special.begin(),order.special.end(),[&](const auto& m){return m.slot==slot;});
    if(member==order.special.end()||member->record_index>=world.statics->size()||member->record_index>=world.states->size())return false;
    const auto& receipt=world.statics->at(member->record_index);const auto& state=world.states->at(member->record_index);
    if(!receipt.known||receipt.pending||!receipt.special||!receipt.list_completed||!receipt.allocation.sequence||
       !state.known||!state.special||state.state.normal_tail_present||state.slot!=slot||state.record_index!=member->record_index||
       state.generation!=world.pools->snapshot().generation)return false;
    generation=state.generation;return true;
}
// r607 item 201: the CALLER as a subject for services that need only its pool identity and generation (waypoint tokens): a normal
// lease, or a special static subject (qualify_native_actor_subject) with the same pool identity. owner/slot stay the caller's.
inline bool lease_native_actor_subject(const NativeLocalReferenceWorld& world,std::uint32_t slot,NativeActorReferenceLease& out){
    if(lease_native_actor_reference(world,slot,out))return true;
    std::uint64_t generation=0;if(!qualify_native_actor_subject(world,slot,generation))return false;
    NativeActorReferenceLease lease;if(!observe_native_pool_identity(*world.pools,*world.arena,lease.pool)||!lease.pool)return false;
    lease.slot=slot;lease.generation=generation;out=lease;return true;
}
inline bool native_waypoint_scope(const NativeActorReferenceBank& bank,const DpsxLoadPrefixSnapshot& scene,const CastleHubLevelRecords& level,std::uint64_t generation,std::uint64_t owner){
    return owner&&bank.waypoint_owner==owner&&generation&&bank.generation==generation&&scene.known&&scene.heap_generation==generation&&same_native_scene_image(scene.original_bytes,level.dpsx)&&scene.bytes.size()==scene.known_bytes.size();
}
inline bool encode_native_waypoint(const NativeActorReferenceBank& bank,const DpsxLoadPrefixSnapshot& scene,const CastleHubLevelRecords& level,std::uint64_t generation,std::uint64_t owner,std::int32_t token,std::uint32_t origin,std::uint32_t& out){
    if(!native_waypoint_scope(bank,scene,level,generation,owner)||origin!=native_waypoint_origin||token<0){return false;}
    if(!token){out=0;return true;}if(std::size_t(token)>bank.waypoints.size()){return false;}
    const auto& lease=bank.waypoints[std::size_t(token)-1];
    if(lease.generation!=generation||lease.map!=dynamic_scene_identity(level.dpsx)||lease.base!=scene.base||std::uint64_t(lease.offset)+36>scene.bytes.size()||std::uint64_t(scene.base)+lease.offset>UINT32_MAX||std::none_of(level.waypoints.begin(),level.waypoints.end(),[&](const auto& w){return w.offset==lease.offset;})){return false;}
    out=scene.base+lease.offset;return true;
}
inline bool issue_native_waypoint(NativeActorReferenceBank& bank,const DpsxLoadPrefixSnapshot& scene,const CastleHubLevelRecords& level,std::uint64_t generation,std::uint64_t owner,std::uint32_t link,std::int32_t& token,std::uint32_t& origin){
    auto next=bank;if(!next.generation){next.generation=generation;}
    if(!next.waypoint_owner){next.waypoint_owner=owner;}
    if(!native_waypoint_scope(next,scene,level,generation,owner)){return false;}
    std::int32_t result=0;
    if(link){
        if(link<scene.base){return false;}const auto offset=link-scene.base;
        if(std::uint64_t(offset)+36>scene.bytes.size()||std::none_of(level.waypoints.begin(),level.waypoints.end(),[&](const auto& w){return w.offset==offset;})){return false;}
        const NativeWaypointReferenceLease lease{generation,dynamic_scene_identity(level.dpsx),scene.base,offset};
        const auto found=std::find_if(next.waypoints.begin(),next.waypoints.end(),[&](const auto& old){return old.generation==lease.generation&&old.map==lease.map&&old.base==lease.base&&old.offset==lease.offset;});
        const auto index=std::size_t(found-next.waypoints.begin());if(index>=std::size_t(INT32_MAX)){return false;}
        if(found==next.waypoints.end()){next.waypoints.push_back(lease);}result=std::int32_t(index+1);
    }
    bank=std::move(next);token=result;origin=native_waypoint_origin;return true;
}
//0B35 borrows the word at waypoint+1C. Reuse the same immutable waypoint
//lease bank, with a DISTINCT value kind/origin; it is never a waypoint cursor.
inline constexpr std::uint32_t native_waypoint_word_origin=0x00770035u;
inline bool encode_native_waypoint_word(const NativeActorReferenceBank& bank,const DpsxLoadPrefixSnapshot& scene,const CastleHubLevelRecords& level,std::uint64_t generation,std::uint64_t owner,std::int32_t token,std::uint32_t origin,std::uint32_t& out){
    if(token<=0||origin!=native_waypoint_word_origin){return false;}
    std::uint32_t waypoint=0;
    if(!encode_native_waypoint(bank,scene,level,generation,owner,token,native_waypoint_origin,waypoint)||!waypoint||waypoint>UINT32_MAX-0x1cu){return false;}
    out=waypoint+0x1cu;return true;
}
struct NativeActorReferenceResolver {
    const NativeLocalReferenceWorld* world;const NativeActorReferenceBank* bank;
    const DpsxLoadPrefixSnapshot* scene=nullptr;const CastleHubLevelRecords* level=nullptr;
    static bool encode_waypoint(void* user,std::int32_t token,std::uint32_t origin,std::uint32_t& out)noexcept{
        if(!user){return false;}const auto& self=*static_cast<NativeActorReferenceResolver*>(user);
        try{std::uint64_t owner=0;return self.world&&self.world->pools&&self.world->arena&&self.bank&&self.scene&&self.level&&self.world->pools->snapshot().map_identity==dynamic_scene_identity(self.level->dpsx)&&observe_native_pool_identity(*self.world->pools,*self.world->arena,owner)&&encode_native_waypoint(*self.bank,*self.scene,*self.level,self.world->pools->snapshot().generation,owner,token,origin,out);}catch(...){return false;}
    }
    static bool encode_waypoint_word(void* user,std::int32_t token,std::uint32_t origin,std::uint32_t& out)noexcept{
        if(!user){return false;}const auto& self=*static_cast<NativeActorReferenceResolver*>(user);
        try{std::uint64_t owner=0;return self.world&&self.world->pools&&self.world->arena&&self.bank&&self.scene&&self.level&&
            self.world->pools->snapshot().map_identity==dynamic_scene_identity(self.level->dpsx)&&
            observe_native_pool_identity(*self.world->pools,*self.world->arena,owner)&&
            encode_native_waypoint_word(*self.bank,*self.scene,*self.level,self.world->pools->snapshot().generation,owner,token,origin,out);
        }catch(...){return false;}
    }
    static bool encode_field(void* user,std::int32_t token,std::uint32_t origin,std::uint32_t& raw)noexcept{
        if(!user||token<=0||(origin!=0x001c0025u&&origin!=0x001c001fu)){return false;}
        const auto& self=*static_cast<NativeActorReferenceResolver*>(user);
        try{
            if(!self.world||!self.world->pools||!self.bank||self.bank->generation!=self.world->pools->snapshot().generation||std::size_t(token)>self.bank->field_words.size()){return false;}
            const auto& old=self.bank->field_words[std::size_t(token)-1];NativeActorReferenceLease live;
            const bool signal=origin==0x001c0025u&&(old.selector==27||old.selector==28||old.selector==133||old.selector==61||old.selector==18||old.selector==26);const bool pose=origin==0x001c001fu&&old.selector>=1&&old.selector<=6;
            if((!signal&&!pose)||!lease_native_actor_reference(*self.world,old.actor.slot,live)||!same_actor_lease(old.actor,live)){return false;}
            if(old.selector==61){
                // r607 item 101: 3C560 selector 61 (0x3C67C) = *(actor+0xE4)+0x28; only the actor's own embedded block (+E4 = slot+E8).
                const auto& pool=self.world->pools->snapshot().normal;std::uint32_t binding=0;
                if(live.slot<pool.base||std::uint64_t(live.slot-pool.base)+364>pool.bytes.size()||pool.byte_known.size()!=pool.bytes.size()){return false;}
                const auto at=std::size_t(live.slot-pool.base);
                for(unsigned b=0;b<4;++b){if(pool.byte_known[at+0xe4+b]!=1){return false;}binding|=std::uint32_t(pool.bytes[at+0xe4+b])<<(8*b);}
                if(binding!=live.slot+0xe8){return false;}
            }
            const auto offset=signal?(old.selector==27?0x160u:old.selector==133?0x164u:old.selector==61?0x110u:old.selector==18?0x134u:old.selector==26?0xa4u:0x15cu):old.selector<=3?0x34u+4*(old.selector-1):0x24u+4*(old.selector-4);
            if(live.slot>UINT32_MAX-offset){return false;}raw=live.slot+offset;return true;
        }catch(...){return false;}
    }
    // Writeback of a word that still holds a reference whose actor was destroyed: the original keeps the dangling pointer value (the
    // old slot) unchanged. No liveness test; every operation that dereferences a reference keeps using the strict encode().
    static bool encode_historical(void* user,std::int32_t token,std::uint32_t origin,std::uint32_t& raw)noexcept{
        if(!user||token<0||origin!=129){return false;}
        const auto& self=*static_cast<NativeActorReferenceResolver*>(user);
        try{
            if(!self.world||!self.world->pools||!self.bank||self.bank->generation!=self.world->pools->snapshot().generation){return false;}
            if(token==0){raw=0;return true;}
            if(std::size_t(token)>self.bank->handles.size()){return false;}
            raw=self.bank->handles[std::size_t(token)-1].slot;return true;
        }catch(...){return false;}
    }
    static bool encode(void* user,std::int32_t token,std::uint32_t origin,std::uint32_t& raw)noexcept{
        if(!user||token<0||origin!=129){return false;}
        const auto& self=*static_cast<NativeActorReferenceResolver*>(user);
        try{
            if(!self.world||!self.world->pools||!self.bank||self.bank->generation!=self.world->pools->snapshot().generation){return false;}
            if(token==0){raw=0;return true;}
            if(std::size_t(token)>self.bank->handles.size()){return false;}
            const auto& old=self.bank->handles[std::size_t(token)-1];NativeActorReferenceLease live;
            if(!lease_native_actor_reference(*self.world,old.slot,live)||!same_actor_lease(old,live)){return false;}
            raw=live.slot;return true;
        }catch(...){return false;}
    }
};
// Source07/131 reads current shared78A2C, not callerDC or a guessed runtime id.
inline bool read_native_shared_actor_slot(const ActorPoolBootstrapSnapshot& pool,std::uint32_t coordinate,std::uint32_t& out){
    if(!pool.known||(coordinate!=0x78a2c&&coordinate!=0x78a1c&&coordinate!=0x78a28&&coordinate!=0x78a30&&coordinate!=0x78a24)){return false;} // 78A30: r607 item 175
    const auto found=std::find_if(pool.shared_words.begin(),pool.shared_words.end(),[&](const auto& w){return w[0]==coordinate;});
    if(found==pool.shared_words.end()||std::count_if(pool.shared_words.begin(),pool.shared_words.end(),[&](const auto& w){return w[0]==coordinate;})!=1){return false;}
    out=(*found)[1];return true;
}
inline bool read_native_book_actor_slot(const ActorPoolBootstrapSnapshot& pool,std::uint32_t& out){return read_native_shared_actor_slot(pool,0x78a2c,out);}
inline bool read_native_book_position(const ActorPoolBootstrapSnapshot& pool,std::uint32_t target,std::uint16_t selector,std::int32_t& out){
    const auto& r=pool.normal;
    if(!pool.known||r.stride!=364||((selector<1||selector>6)&&selector!=26)||target<r.base||(target-r.base)%364||std::uint64_t(target-r.base)+364>r.bytes.size()){return false;}
    const bool rotation=selector>=4&&selector<=6;
    const auto at=std::size_t(target-r.base)+(selector==26?0xa4:rotation?0x24+4*(selector-4):0x34+4*(selector-1));
    const auto bytes=rotation?3u:4u; //3C96C/988/9A4 mask FFffff; high padding is unconsumed.
    if(!callback_bytes_known(r.bytes,r.byte_known,at,bytes)){return false;}
    const auto bits=callback_read(r.bytes,at,bytes);std::memcpy(&out,&bits,4);return true;
}
inline bool store_native_actor_position(ActorPoolBootstrapSnapshot& pool,std::uint32_t slot,std::uint16_t selector,std::int32_t value){
    // r607 item 196: the target may be a SPECIAL (200-byte) actor, e.g. the camera [0x78A28]: the common writeback keeps the same
    // +0x34 position / +0x24 rotation words in both pools.
    const bool inNormal=pool.normal.stride==364&&slot>=pool.normal.base&&(slot-pool.normal.base)%364==0&&std::uint64_t(slot-pool.normal.base)+364<=pool.normal.bytes.size();
    const bool inSpecial=!inNormal&&pool.special.stride==200&&slot>=pool.special.base&&(slot-pool.special.base)%200==0&&std::uint64_t(slot-pool.special.base)+200<=pool.special.bytes.size();
    auto& r=inSpecial?pool.special:pool.normal;
    if(!pool.known||(!inNormal&&!inSpecial)||r.bytes.size()!=r.byte_known.size()||selector<1||selector>6){return false;}
    const auto at=std::size_t(slot-r.base)+(selector<=3?0x34+4*(selector-1):0x24+4*(selector-4));const auto bits=std::uint32_t(value);
    for(unsigned b=0;b<4;++b){r.bytes[at+b]=std::uint8_t(bits>>(8*b));r.byte_known[at+b]=1;}return true;
}
struct QuantumActorReferences {
    const NativeLocalReferenceWorld* world;NativeActorReferenceBank* bank;std::uint32_t caller;std::uint64_t sequence;
    OwnedActorPoolBootstrap* pools;std::vector<NativeActorVmSnapshot>* states;
    unsigned reference_calls=0,clear_calls=0,truth_calls=0,cursor_writes=0;
    const NativeActorCameraBindProfile* collision_source=nullptr;
    const NativeDistance12CProfile* sqrt_profile=nullptr; // r607: 0x28 selectors 75/76 (5DA54 square roots)
    unsigned e0_field_reads=0;std::uint32_t last_e0_target=0;std::int32_t last_e0_value=0;
    SelectedProgressImage* progress=nullptr; // r607 item 186: 3C560 selector 26 sets [0x7BA68] (progress dirty)
    static bool issue(QuantumActorReferences& self,std::uint32_t target,std::int32_t& token,std::uint32_t& origin){
        if(!self.world||!self.bank||!self.pools||!self.states||self.world->pools!=self.pools||self.world->states!=self.states){return false;}
        NativeActorReferenceLease lease;std::uint64_t subjectGeneration=0;
        if(!qualify_native_actor_subject(*self.world,self.caller,subjectGeneration)||(target&&!lease_native_actor_reference(*self.world,target,lease))||(self.bank->generation&&self.bank->generation!=subjectGeneration)){return false;}
        try{
            auto next=*self.bank;next.generation=subjectGeneration;std::int32_t value=0;
            if(target){
                const auto found=std::find_if(next.handles.begin(),next.handles.end(),[&](const auto& old){return same_actor_lease(old,lease);});
                const auto index=std::size_t(found-next.handles.begin());
                if(found==next.handles.end()){if(index>=std::size_t(INT32_MAX)){return false;}next.handles.push_back(lease);}
                value=std::int32_t(index+1);
            }
            *self.bank=std::move(next);token=value;origin=129;++self.reference_calls;return true;
        }catch(...){return false;}
    }
    static bool equal(void* user,std::int32_t left,std::uint32_t leftOrigin,std::int32_t right,std::uint32_t rightOrigin,bool& out){
        if(!user){return false;}const auto& self=*static_cast<QuantumActorReferences*>(user);
        NativeActorReferenceResolver resolver{self.world,self.bank};std::uint32_t a=0,b=0;
        if(!NativeActorReferenceResolver::encode(&resolver,left,leftOrigin,a)||!NativeActorReferenceResolver::encode(&resolver,right,rightOrigin,b)){return false;}
        out=a==b;return true;
    }
    static bool root_present(void* user,bool& present){
        if(!user)return false;
        auto& self=*static_cast<QuantumActorReferences*>(user);std::uint32_t raw=0;
        if(!self.pools||!read_native_shared_actor_slot(self.pools->snapshot(),0x78a1c,raw))return false;
        present=raw!=0;return true;
    }
    static bool reference_self(void* user,const hp1_native::gameplay::ActorState&,std::int32_t& token,std::uint32_t& origin){
        if(!user){return false;}auto& self=*static_cast<QuantumActorReferences*>(user);
        return issue(self,self.caller,token,origin);
    }
    static bool reference(void* user,const hp1_native::gameplay::ActorState&,std::int32_t& token,std::uint32_t& origin){
        if(!user){return false;}auto& self=*static_cast<QuantumActorReferences*>(user);NativeActorReferenceLease callerLease;
        if(!self.world||!self.pools||!lease_native_actor_reference(*self.world,self.caller,callerLease)){return false;}
        const auto& pool=self.pools->snapshot();const auto at=std::size_t(self.caller-pool.normal.base)+0xdc;
        if(!callback_bytes_known(pool.normal.bytes,pool.normal.byte_known,at,4)){return false;}
        return issue(self,callback_read(pool.normal.bytes,at,4),token,origin);
    }
    static bool reference_e0(void* user,const hp1_native::gameplay::ActorState&,std::int32_t& token,std::uint32_t& origin){
        if(!user){return false;}auto& self=*static_cast<QuantumActorReferences*>(user);NativeActorReferenceLease callerLease;
        if(!self.world||!self.pools||!lease_native_actor_reference(*self.world,self.caller,callerLease)){return false;}
        const auto& pool=self.pools->snapshot();const auto at=std::size_t(self.caller-pool.normal.base)+0xe0;
        if(!callback_bytes_known(pool.normal.bytes,pool.normal.byte_known,at,4)){return false;}
        return issue(self,callback_read(pool.normal.bytes,at,4),token,origin);
    }
    // r607 item 112: read selector 159 (0x3D9F4): v = lhu(*(actor+E4) + 8); push [0x7A4AC] + 364 * v (DB04, raw address). Only the actor's
    // own embedded collision block (+E4 = slot+E8, as selector 61); the index word must be known; the target must be a live actor.
    static bool reference_contact159(void* user,const hp1_native::gameplay::ActorState&,std::int32_t& token,std::uint32_t& origin){
        if(!user){return false;}auto& self=*static_cast<QuantumActorReferences*>(user);NativeActorReferenceLease callerLease;
        if(!self.world||!self.pools||!lease_native_actor_reference(*self.world,self.caller,callerLease)){return false;}
        const auto& pool=self.pools->snapshot();const auto& region=pool.normal;
        if(region.stride!=364||self.caller<region.base||(self.caller-region.base)%364||std::uint64_t(self.caller-region.base)+364>region.bytes.size()){return false;}
        const auto at=std::size_t(self.caller-region.base);
        if(!callback_bytes_known(region.bytes,region.byte_known,at+0xe4,4)||callback_read(region.bytes,at+0xe4,4)!=self.caller+0xe8){return false;}
        if(!callback_bytes_known(region.bytes,region.byte_known,at+0xf0,2)){return false;}
        const auto index=callback_read(region.bytes,at+0xf0,2);
        const auto target=std::uint64_t(region.base)+364u*std::uint64_t(index);if(target>UINT32_MAX){return false;}
        return issue(self,std::uint32_t(target),token,origin);
    }
    static bool read_e0_field(void* user,const hp1_native::gameplay::ActorState&,std::uint16_t selector,std::int32_t& out){
        // Read table 0x76750 on the E0 target: 28 = word +15C, 26 = word +A4 (r607), 1..3 = position +34/38/3C, 4..6 = rotation +24/28/2C (low 24 bits).
        // r607 item 101: 7..9 = raw words +54/58/5C (0x3C9C0 / 3C9D0 / 3C9E0).
        // r607 item 126: 133 = raw word +164 (0x3D624: lw v1,0x164(s0)).
        // r607 item 152: 27 = raw word +160 (0x3CB38); 147..149 = rotation +24/28/2C low 24 bits sign-extended (0x3D828..0x3D874).
        if(!user||(selector!=28&&selector!=26&&selector!=133&&selector!=27&&(selector<147||selector>149)&&(selector<1||selector>9)))return false;
        auto& self=*static_cast<QuantumActorReferences*>(user);NativeActorReferenceLease callerLease,targetLease;
        if(!self.collision_source||!self.collision_source->ready()||!self.world||!self.pools||!self.states||
           self.world->pools!=self.pools||self.world->states!=self.states||!lease_native_actor_reference(*self.world,self.caller,callerLease))return false;
        const auto& pool=self.pools->snapshot();const auto at=std::size_t(self.caller-pool.normal.base)+0xe0;
        if(!callback_bytes_known(pool.normal.bytes,pool.normal.byte_known,at,4))return false;
        const auto target=callback_read(pool.normal.bytes,at,4);
        if(!lease_native_actor_reference(*self.world,target,targetLease)||callerLease.pool!=targetLease.pool||callerLease.generation!=targetLease.generation)return false;
        if(target==self.caller)return false; // the executing actor's pending typed pose is not in the pool yet
        const auto field=std::size_t(target-pool.normal.base)+(selector>=147?0x24u+4u*(selector-147u):selector==27?0x160u:selector==133?0x164u:selector==28?0x15cu:selector==26?0xa4u:selector<=3?0x34u+4u*(selector-1u):selector>=7?0x54u+4u*(selector-7u):0x24u+4u*(selector-4u));
        if(!callback_bytes_known(pool.normal.bytes,pool.normal.byte_known,field,4))return false;
        auto bits=callback_read(pool.normal.bytes,field,4);if((selector>=4&&selector<=6)||selector>=147)bits&=0x00ffffffu;if(selector>=147&&(bits&0x800000u))bits-=0x1000000u;
        std::int32_t value=0;std::memcpy(&value,&bits,4);
        out=value;++self.e0_field_reads;self.last_e0_target=target;self.last_e0_value=value;return true;
    }
    static bool reference_book(void* user,const hp1_native::gameplay::ActorState&,std::int32_t& token,std::uint32_t& origin){
        if(!user){return false;}auto& self=*static_cast<QuantumActorReferences*>(user);std::uint32_t target=0;
        if(!self.pools||!read_native_book_actor_slot(self.pools->snapshot(),target)){return false;}
        return issue(self,target,token,origin);
    }
    static bool reference_root(void* user,const hp1_native::gameplay::ActorState&,std::int32_t& token,std::uint32_t& origin){
        if(!user){return false;}auto& self=*static_cast<QuantumActorReferences*>(user);std::uint32_t target=0;
        if(!self.pools||!read_native_shared_actor_slot(self.pools->snapshot(),0x78a1c,target)){return false;}
        return issue(self,target,token,origin);
    }
    static bool reference_camera(void* user,const hp1_native::gameplay::ActorState&,std::int32_t& token,std::uint32_t& origin){
        if(!user)return false;
        auto& self=*static_cast<QuantumActorReferences*>(user);std::uint32_t target=0;
        if(!self.pools||!read_native_shared_actor_slot(self.pools->snapshot(),0x78a28,target))return false;
        return issue(self,target,token,origin);
    }
    static bool book_field(void* user,const hp1_native::gameplay::ActorState& executing,std::uint16_t selector,std::int32_t& out){
        if(!user){return false;}const auto& self=*static_cast<QuantumActorReferences*>(user);NativeActorReferenceLease callerLease,targetLease;std::uint32_t target=0;
        if(!self.world||!self.pools||self.world->pools!=self.pools||!lease_native_actor_reference(*self.world,self.caller,callerLease)||!read_native_book_actor_slot(self.pools->snapshot(),target)||!target||!lease_native_actor_reference(*self.world,target,targetLease)){return false;}
        if(selector==52){
            return self.collision_source&&native_primary_collision_word52(*self.collision_source,targetLease.generation,target,self.pools->snapshot(),out);
        }
        if(selector>=75&&selector<=78){
            // r607: read table 0x76750 [75..78] -> 452CC/453C4/4534C/45424(book+0x34, caller+0x34): 3D/XZ squared q12>>6 distance (77/78)
            // and their 5DA54 roots (75/76); 76/78 never read Y. Same rule as native_read_linked_actor_field.
            if((selector==75||selector==76)&&!self.sqrt_profile)return false;
            std::array<std::int32_t,3> there{};
            if(target==self.caller)there=executing.position_q12;
            else{const auto& pools=self.pools->snapshot();const auto at=std::size_t(target-pools.normal.base)+0x34;
                for(unsigned axis=0;axis<3;++axis){if((selector==76||selector==78)&&axis==1)continue;
                    if(!callback_bytes_known(pools.normal.bytes,pools.normal.byte_known,at+4*axis,4))return false;
                    const auto bits=callback_read(pools.normal.bytes,at+4*axis,4);std::memcpy(&there[axis],&bits,4);}}
            auto here=executing.position_q12;if(selector==76||selector==78){here[1]=0;there[1]=0;}
            const auto squared=hp1_native::gameplay::squared_distance_q12(there,here);
            if(selector==75||selector==76)return native_sqrt_q12_word(*self.sqrt_profile,std::uint32_t(squared),out);
            out=squared;return true;
        }
        std::int32_t value=0;
        if(target==self.caller){
            if(selector>=1&&selector<=3)value=executing.position_q12[selector-1];
            else if(selector>=4&&selector<=6){const auto axis=selector-4;for(unsigned b=0;b<3;++b)if(!executing.rotation_known[4*axis+b])return false;value=std::int32_t(executing.rotation_words[axis]&0xffffffu);}
            else if(selector==26&&executing.field_a4_known)value=executing.field_a4;
            else return false;
        }else if(!read_native_book_position(self.pools->snapshot(),target,selector,value)){return false;}
        out=value;return true;
    }
    static bool store_shared_position(void* user,hp1_native::gameplay::ActorState& executing,std::uint16_t selector,std::int32_t value,std::uint32_t binding){
        if(!user||((selector<1||selector>6)&&!(selector==47&&binding==0x78a1c)&&!(selector==26&&binding!=0xdc))||(binding!=0x78a28&&binding!=0x78a1c&&binding!=0x78a2c&&binding!=0x78a30&&binding!=0xdc)){return false;}auto& self=*static_cast<QuantumActorReferences*>(user);NativeActorReferenceLease callerLease,targetLease;std::uint64_t callerGeneration=0; /* r607 item 200: a special (camera script) caller qualifies as a subject */std::uint32_t target=0;
        if(!self.world||!self.pools||!self.states||self.world->pools!=self.pools||self.world->states!=self.states||!self.sequence||
           !(binding==0xdc?lease_native_actor_reference(*self.world,self.caller,callerLease):qualify_native_actor_subject(*self.world,self.caller,callerGeneration))||!(binding==0xdc?read_caller_word(self,0xdc,target):read_native_shared_actor_slot(self.pools->snapshot(),binding,target))){std::cout<<"SHARED_STORE_REFUSAL stage=read binding="<<binding<<"\n";return false;}
        // r607 item 200 (NATIVE POLICY): a NULL shared binding (e.g. camera [0x78A28] before its actor binds, special word 201 of
        // T1L4M005 / T1L8M004) makes the original sw land at 0x34..0x2C+selector*4 = PS1 kernel RAM, no game state: no effect.
        if(!target&&binding!=0xdc&&selector>=1&&selector<=6){return true;}
        if(!target||!lease_native_actor_reference(*self.world,target,targetLease)){std::cout<<"SHARED_STORE_REFUSAL binding="<<binding<<" selector="<<selector<<" caller="<<self.caller<<" target="<<target<<"\n";return false;}
        if(selector==26){
            // r607 item 186: write table 0x76490[25] -> 0x3C604: [0x7BA68] := 1, address = target+0xA4 (typed A4 word); 0x37 / 0x3B /
            // 0x38 / 0x39 then sw the popped word raw. A4 of the executing actor is owned by the common writeback (as 0x40/26).
            if(!self.progress||!self.progress->observed||!self.progress->generation)return false;
            if(target==self.caller){std::memcpy(&executing.field_a4,&value,4);executing.field_a4_known=true;}
            else{
                auto& pool=NativeActorFramePrefixAccess::pools(*self.pools).normal;
                if(pool.stride!=364||target<pool.base||(target-pool.base)%364||std::uint64_t(target-pool.base)+364>pool.bytes.size()||pool.byte_known.size()!=pool.bytes.size())return false;
                const auto at=std::size_t(target-pool.base)+0xa4;
                for(unsigned b=0;b<4;++b){pool.bytes[at+b]=std::uint8_t(std::uint32_t(value)>>(8*b));pool.byte_known[at+b]=1;}
                auto& st=self.states->at(targetLease.owner);std::memcpy(&st.state.field_a4,&value,4);st.state.field_a4_known=true;st.revision=self.sequence;
            }
            self.progress->dirty_7ba68=1;self.progress->dirty_known=true;return true;
        }
        if(selector==47){
            // Write table 0x76490[46] -> 0x3C664: address = *(target+0xE4), the target's own collision block; store = word 0 (slot+0xE8), raw.
            auto& pool=NativeActorFramePrefixAccess::pools(*self.pools).normal;
            if(pool.stride!=364||target<pool.base||(target-pool.base)%364||std::uint64_t(target-pool.base)+364>pool.bytes.size()||pool.byte_known.size()!=pool.bytes.size())return false;
            const auto at=std::size_t(target-pool.base);std::uint32_t binding47=0;
            for(unsigned b=0;b<4;++b){if(pool.byte_known[at+0xe4+b]!=1||pool.byte_known[at+0xe8+b]!=1)return false;binding47|=std::uint32_t(pool.bytes[at+0xe4+b])<<(8*b);}
            if(binding47!=target+0xe8)return false;
            for(unsigned b=0;b<4;++b)pool.bytes[at+0xe8+b]=std::uint8_t(std::uint32_t(value)>>(8*b));
            return true;
        }
        if(target==self.caller){if(selector<=3){executing.position_q12[selector-1]=value;}else{hp1_native::gameplay::write_rotation_field(executing,selector,value);}return true;}
        if(!store_native_actor_position(NativeActorFramePrefixAccess::pools(*self.pools),target,selector,value)){std::cout<<"SHARED_STORE_REFUSAL stage=position target="<<target<<"\n";return false;}
        if(selector<=3){self.states->at(targetLease.owner).state.position_q12[selector-1]=value;}else{hp1_native::gameplay::write_rotation_field(self.states->at(targetLease.owner).state,selector,value);}self.states->at(targetLease.owner).revision=self.sequence;return true;
    }
    // r607: the caller's own link word (0x3A/3DE54 reads caller+0xDC, the iterator actor written by store_cursor); all 4 bytes must be known.
    static bool read_caller_word(const QuantumActorReferences& self,std::size_t offset,std::uint32_t& out){
        const auto& pool=NativeActorFramePrefixAccess::pools(*self.pools).normal;
        if(pool.stride!=364||self.caller<pool.base||(self.caller-pool.base)%364||std::uint64_t(self.caller-pool.base)+364>pool.bytes.size()||pool.byte_known.size()!=pool.bytes.size())return false;
        const auto at=std::size_t(self.caller-pool.base)+offset;out=0;
        for(unsigned b=0;b<4;++b){if(pool.byte_known[at+b]!=1)return false;out|=std::uint32_t(pool.bytes[at+b])<<(8*b);}
        return true;
    }
    //3A/3DE54 writes through3C560 into the caller's iterator actor (+0xDC), exactly as 37 does for ROOT.
    static bool iterator_store_position(void* user,hp1_native::gameplay::ActorState& executing,std::uint16_t selector,std::int32_t value){
        // r607 item 158: selectors 27 / 28 -> 3C560 cases 0x3C618 / 0x3C620 = iterator+0x160 / +0x15C; 3DE80 stores the popped word raw.
        if(selector==27||selector==28){
            if(!user){return false;}auto& self=*static_cast<QuantumActorReferences*>(user);NativeActorReferenceLease callerLease,targetLease;std::uint32_t target=0;
            if(!self.world||!self.pools||!self.states||self.world->pools!=self.pools||self.world->states!=self.states||!self.sequence||
               !lease_native_actor_reference(*self.world,self.caller,callerLease)||!read_caller_word(self,0xdc,target)||!target||!lease_native_actor_reference(*self.world,target,targetLease))return false;
            auto& pool=NativeActorFramePrefixAccess::pools(*self.pools).normal;
            if(pool.stride!=364||target<pool.base||(target-pool.base)%364||std::uint64_t(target-pool.base)+364>pool.bytes.size()||pool.byte_known.size()!=pool.bytes.size())return false;
            const auto at=std::size_t(target-pool.base)+(selector==27?0x160u:0x15cu);
            for(unsigned b=0;b<4;++b){pool.bytes[at+b]=std::uint8_t(std::uint32_t(value)>>(8*b));pool.byte_known[at+b]=1;}
            return true;
        }
        return store_shared_position(user,executing,selector,value,0xdc);
    }
    static bool iterator_store_reference(void* user,std::uint16_t selector,std::int32_t token,std::uint32_t origin){
        // r607 item 158: the popped actor reference is encoded to its raw slot word (as store_cursor) and stored at iterator+0x160 / +0x15C.
        if(!user||(selector!=27&&selector!=28)){return false;}auto& self=*static_cast<QuantumActorReferences*>(user);
        NativeActorReferenceResolver resolver{self.world,self.bank};std::uint32_t value=0;NativeActorReferenceLease callerLease,targetLease;std::uint32_t target=0;
        {const bool a1=self.world&&self.pools&&lease_native_actor_reference(*self.world,self.caller,callerLease);const bool a2=a1&&NativeActorReferenceResolver::encode(&resolver,token,origin,value);
         const bool a3=a2&&read_caller_word(self,0xdc,target);const bool a4=a3&&target&&lease_native_actor_reference(*self.world,target,targetLease);
         if(!a4){return false;}}
        auto& pool=NativeActorFramePrefixAccess::pools(*self.pools).normal;
        if(pool.stride!=364||target<pool.base||(target-pool.base)%364||std::uint64_t(target-pool.base)+364>pool.bytes.size()||pool.byte_known.size()!=pool.bytes.size()){return false;}
        const auto at=std::size_t(target-pool.base)+(selector==27?0x160u:0x15cu);
        for(unsigned b=0;b<4;++b){pool.bytes[at+b]=std::uint8_t(value>>(8*b));pool.byte_known[at+b]=1;}
        return true;
    }
    static bool camera_store_position(void* user,hp1_native::gameplay::ActorState& executing,std::uint16_t selector,std::int32_t value){
        return store_shared_position(user,executing,selector,value,0x78a28);
    }
    static bool root_store_position(void* user,hp1_native::gameplay::ActorState& executing,std::uint16_t selector,std::int32_t value){
        return store_shared_position(user,executing,selector,value,0x78a1c);
    }
    static bool bound_store_position(void* user,hp1_native::gameplay::ActorState& executing,std::uint16_t selector,std::int32_t value){
        return store_shared_position(user,executing,selector,value,0x78a2c);
    }
    // r607 item 175: 0x39 (3DF00) = 3C560 on the player actor [0x78A30] (C7 binding), raw sw of the popped word.
    static bool player_store_position(void* user,hp1_native::gameplay::ActorState& executing,std::uint16_t selector,std::int32_t value){
        return store_shared_position(user,executing,selector,value,0x78a30);
    }
    // r607 item 176: word-arena bridge. 0x1B0 (0x40368) of an actor reference stores the raw actor pointer word; 0x1AF reads it back.
    static bool arena_encode(void* user,std::int32_t token,std::uint32_t origin,std::uint32_t& raw){
        if(!user){return false;}auto& self=*static_cast<QuantumActorReferences*>(user);
        NativeActorReferenceResolver resolver{self.world,self.bank};std::uint32_t value=0;
        if(!self.world||!NativeActorReferenceResolver::encode(&resolver,token,origin,value)){return false;}raw=value;return true;
    }
    static bool arena_issue(void* user,std::uint32_t raw,std::int32_t& token,std::uint32_t& origin){
        if(!user){return false;}return issue(*static_cast<QuantumActorReferences*>(user),raw,token,origin);
    }
    static bool store_cursor(void* user,std::int32_t token,std::uint32_t origin){
        if(!user){return false;}auto& self=*static_cast<QuantumActorReferences*>(user);
        NativeActorReferenceResolver resolver{self.world,self.bank};std::uint32_t target=0;NativeActorReferenceLease caller;
        if(!self.world||!self.pools||!lease_native_actor_reference(*self.world,self.caller,caller)){return false;}
        if(!NativeActorReferenceResolver::encode(&resolver,token,origin,target)){
            // ASL 40/129 stores the raw address into caller+DC (3EC38 -> 3C760).
            // A saved pointer word follows a slot reused by the current allocation.
            // The original actor handle remains historical for every typed dereference.
            NativeActorReferenceLease occupant;
            if(!NativeActorReferenceResolver::encode_historical(&resolver,token,origin,target)||!target||
               !lease_native_actor_reference(*self.world,target,occupant)){return false;}
            const auto& historical=self.bank->handles[std::size_t(token)-1];
            if(historical.pool!=occupant.pool||historical.generation!=occupant.generation){return false;}
            if(std::getenv("HP1_LOG_ACTOR_LINK_REUSE")){
                std::cout<<"ACTOR_LINK_REUSE caller="<<caller.owner<<" target_slot="<<target
                    <<" historical_actor="<<historical.owner<<" current_actor="<<occupant.owner<<'\n';
            }
        }
        auto& pool=NativeActorFramePrefixAccess::pools(*self.pools);const auto at=std::size_t(self.caller-pool.normal.base)+0xdc;
        for(unsigned b=0;b<4;++b){pool.normal.bytes[at+b]=std::uint8_t(target>>(8*b));pool.normal.byte_known[at+b]=1;}
        ++self.cursor_writes;return true;
    }
    static bool store_link_raw(void* user,std::uint16_t selector,std::uint32_t raw){
        // r607 item 159: 0x40 129 / 130 (caller+0xDC / +0xD8) of a raw actor word; only a live normal-pool actor slot is accepted.
        if(!user||(selector!=129&&selector!=130)||!raw){return false;}auto& self=*static_cast<QuantumActorReferences*>(user);NativeActorReferenceLease callerLease,targetLease;
        if(!self.world||!self.pools||!lease_native_actor_reference(*self.world,self.caller,callerLease)||!lease_native_actor_reference(*self.world,raw,targetLease)){return false;}
        auto& pool=NativeActorFramePrefixAccess::pools(*self.pools).normal;
        if(pool.stride!=364||raw<pool.base||(raw-pool.base)%364||std::uint64_t(raw-pool.base)+364>pool.bytes.size()){return false;}
        const auto at=std::size_t(self.caller-pool.base)+(selector==129?0xdcu:0xd8u);
        for(unsigned b=0;b<4;++b){pool.bytes[at+b]=std::uint8_t(raw>>(8*b));pool.byte_known[at+b]=1;}
        ++self.cursor_writes;return true;
    }
    static bool store_parent(void* user,std::int32_t token,std::uint32_t origin){
        // Write table 0x76490[129] -> 0x3C768: address = caller+0xD8 (parent link); the popped actor word is stored raw like store_cursor (+0xDC).
        if(!user){return false;}auto& self=*static_cast<QuantumActorReferences*>(user);
        NativeActorReferenceResolver resolver{self.world,self.bank};std::uint32_t target=0;NativeActorReferenceLease caller;
        if(!self.world||!self.pools||!lease_native_actor_reference(*self.world,self.caller,caller)||
           !NativeActorReferenceResolver::encode(&resolver,token,origin,target)){return false;}
        auto& pool=NativeActorFramePrefixAccess::pools(*self.pools);const auto at=std::size_t(self.caller-pool.normal.base)+0xd8;
        for(unsigned b=0;b<4;++b){pool.normal.bytes[at+b]=std::uint8_t(target>>(8*b));pool.normal.byte_known[at+b]=1;}
        ++self.cursor_writes;return true;
    }
    static bool store_book(void* user,std::int32_t token,std::uint32_t origin){
        if(!user){return false;}auto& self=*static_cast<QuantumActorReferences*>(user);
        NativeActorReferenceResolver resolver{self.world,self.bank};std::uint32_t target=0;std::uint64_t subjectGeneration=0;
        if(!self.world||!self.pools||!qualify_native_actor_subject(*self.world,self.caller,subjectGeneration)||
           !NativeActorReferenceResolver::encode(&resolver,token,origin,target)){return false;}
        auto& pool=NativeActorFramePrefixAccess::pools(*self.pools);
        if(!pool.known||pool.shared_words[8][0]!=0x78a2c){return false;}
        pool.shared_words[8][1]=target;++self.cursor_writes;return true;
    }
    static bool truth(void* user,std::int32_t token,std::uint32_t origin,bool& out){
        if(!user){return false;}auto& self=*static_cast<QuantumActorReferences*>(user);
        NativeActorReferenceResolver resolver{self.world,self.bank};std::uint32_t diagnostic=0;
        if(!NativeActorReferenceResolver::encode(&resolver,token,origin,diagnostic)){return false;}
        out=diagnostic!=0;++self.truth_calls;return true;
    }
    static bool notify_e0(void* user,hp1_native::gameplay::ActorState& executing,std::int32_t token,std::uint32_t origin){
        // 0x42148: the popped actor gets +0xE0 = the CALLER and +0x9C |= 0x04000000. Self writes of +9C stay in the executing state
        // (common writeback); other actors update BOTH aliases (pool bytes and VM state), exactly like clear_flags.
        if(!user||token<=0){return false;}auto& self=*static_cast<QuantumActorReferences*>(user);
        NativeActorReferenceResolver resolver{self.world,self.bank};std::uint32_t slot=0;
        if(!NativeActorReferenceResolver::encode(&resolver,token,origin,slot)||!self.pools||!self.states){return false;}
        const auto owner=self.bank->handles[std::size_t(token)-1].owner;
        if(owner>=self.states->size()){return false;}
        auto& pool=NativeActorFramePrefixAccess::pools(*self.pools);
        if(pool.normal.stride!=364||slot<pool.normal.base||(slot-pool.normal.base)%364||std::uint64_t(slot-pool.normal.base)+364>pool.normal.bytes.size()||pool.normal.byte_known.size()!=pool.normal.bytes.size()){return false;}
        const auto flagsAt=std::size_t(slot-pool.normal.base)+0x9c,linkAt=std::size_t(slot-pool.normal.base)+0xe0;
        if(slot==self.caller){
            executing.flags|=0x04000000u;
        }else{
            if(!callback_bytes_known(pool.normal.bytes,pool.normal.byte_known,flagsAt,4)){return false;}
            const auto old=callback_read(pool.normal.bytes,flagsAt,4);
            if(self.states->at(owner).state.flags!=old){return false;}
            const auto bits=old|0x04000000u;
            for(unsigned b=0;b<4;++b){pool.normal.bytes[flagsAt+b]=std::uint8_t(bits>>(8*b));pool.normal.byte_known[flagsAt+b]=1;}
            self.states->at(owner).state.flags=bits;self.states->at(owner).revision=self.sequence;
        }
        for(unsigned b=0;b<4;++b){pool.normal.bytes[linkAt+b]=std::uint8_t(self.caller>>(8*b));pool.normal.byte_known[linkAt+b]=1;}
        ++self.cursor_writes;return true;
    }
    static bool position_xz(void* user,const hp1_native::gameplay::ActorState& executing,std::int32_t token,std::uint32_t origin,std::int32_t& x,std::int32_t& z){
        // r607: 0x3FD0C reads other+0x34/+0x3C. The caller's own pose lives in the executing state until writeback; other normal actors
        // read their committed pool bytes. A NULL actor or one outside the normal pool refuses.
        if(!user||token<=0){return false;}auto& self=*static_cast<QuantumActorReferences*>(user);
        NativeActorReferenceResolver resolver{self.world,self.bank};std::uint32_t slot=0;
        if(!NativeActorReferenceResolver::encode(&resolver,token,origin,slot)||!self.pools||!slot){return false;}
        if(slot==self.caller){x=executing.position_q12[0];z=executing.position_q12[2];return true;}
        const auto& pool=self.pools->snapshot().normal;
        if(pool.stride!=364||slot<pool.base||(slot-pool.base)%364||std::uint64_t(slot-pool.base)+364>pool.bytes.size()||pool.byte_known.size()!=pool.bytes.size()){return false;}
        const auto at=std::size_t(slot-pool.base);
        if(!callback_bytes_known(pool.bytes,pool.byte_known,at+0x34,12)){return false;}
        x=std::int32_t(callback_read(pool.bytes,at+0x34,4));z=std::int32_t(callback_read(pool.bytes,at+0x3c,4));return true;
    }
    static bool set_bytes158(void* user,std::int32_t token,std::uint32_t origin,std::uint8_t b158,std::uint8_t b159,std::uint8_t b15a){
        // r607: 0x3BC90 writes the target's pool bytes only (no typed alias), exactly like 0x11D on the executing actor.
        if(!user||token<=0){return false;}auto& self=*static_cast<QuantumActorReferences*>(user);
        NativeActorReferenceResolver resolver{self.world,self.bank};std::uint32_t slot=0;
        if(!NativeActorReferenceResolver::encode(&resolver,token,origin,slot)||!self.pools||!slot){return false;}
        auto& region=NativeActorFramePrefixAccess::pools(*self.pools).normal;
        if(region.stride!=364||slot<region.base||(slot-region.base)%364||std::uint64_t(slot-region.base)+364>region.bytes.size()||region.byte_known.size()!=region.bytes.size()){return false;}
        const auto at=std::size_t(slot-region.base)+0x158;const std::uint8_t values[4]={b158,b159,b15a,1};
        for(unsigned i=0;i<4;++i){region.bytes[at+i]=values[i];region.byte_known[at+i]=1;}
        return true;
    }
    static bool progress_slot152(void* user,bool write,std::uint16_t& value){
        // r607: 0x37E2C/0x37EF4 keep the scalar id at caller+0x152 (zeroed by the normal constructor); no typed alias exists.
        if(!user){return false;}auto& self=*static_cast<QuantumActorReferences*>(user);
        if(!self.pools||!self.caller){return false;}
        auto& region=NativeActorFramePrefixAccess::pools(*self.pools).normal;
        if(region.stride!=364||self.caller<region.base||(self.caller-region.base)%364||std::uint64_t(self.caller-region.base)+364>region.bytes.size()||region.byte_known.size()!=region.bytes.size()){return false;}
        const auto at=std::size_t(self.caller-region.base)+0x152;
        if(write){for(unsigned b=0;b<2;++b){region.bytes[at+b]=std::uint8_t(value>>(8*b));region.byte_known[at+b]=1;}return true;}
        if(!callback_bytes_known(region.bytes,region.byte_known,at,2)){return false;}
        value=std::uint16_t(callback_read(region.bytes,at,2));return true;
    }
    static bool clear_flags(void* user,hp1_native::gameplay::ActorState& executing,std::int32_t token,std::uint32_t origin){
        if(!user||token<=0){return false;}auto& self=*static_cast<QuantumActorReferences*>(user);
        NativeActorReferenceResolver resolver{self.world,self.bank};std::uint32_t slot=0;
        if(!NativeActorReferenceResolver::encode(&resolver,token,origin,slot)||!self.pools||!self.states){return false;}
        const auto owner=self.bank->handles[std::size_t(token)-1].owner;
        if(owner>=self.states->size()){return false;}
        auto& pool=NativeActorFramePrefixAccess::pools(*self.pools);const auto at=std::size_t(slot-pool.normal.base)+0xa0;
        if(!callback_bytes_known(pool.normal.bytes,pool.normal.byte_known,at,4)){return false;}
        const auto old=callback_read(pool.normal.bytes,at,4);
        // Self writes are kept in executing state until common writeback: its
        // preimage remains the original canonical bytes. Other actors use BOTH aliases.
        if(slot==self.caller){executing.flags_a0&=0xfffeff7fu;++self.clear_calls;return true;}
        if(self.states->at(owner).state.flags_a0!=old){return false;}
        const auto bits=old&0xfffeff7fu;
        for(unsigned b=0;b<4;++b){pool.normal.bytes[at+b]=std::uint8_t(bits>>(8*b));pool.normal.byte_known[at+b]=1;}
        self.states->at(owner).state.flags_a0=bits;self.states->at(owner).revision=self.sequence;++self.clear_calls;return true;
    }
};
}
