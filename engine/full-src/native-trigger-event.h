#pragma once
#include "native-actor-reference.h"
#include "native-trigger-store.h"
namespace hp1native {
bool store_native_trigger_counter(const WordArenaProfile&,const OwnedActorPoolBootstrap&,OwnedWordArena&,
    const WordArenaAllocation&,const WordArenaBuffer&,std::uint32_t,std::uint32_t,std::string&);
template<class Read>
bool plan_native_type8_event(std::uint8_t count,std::uint32_t event,Read&& read,
    std::vector<std::pair<std::uint32_t,std::uint32_t>>& out){
    std::vector<std::pair<std::uint32_t,std::uint32_t>> writes;
    for(unsigned i=0;i<count;++i){
        const auto word=4*i;std::uint32_t type=0,code=0,value=0;
        if(!read(word,type)){return false;}if(type!=8){continue;}
        if(!read(word+1,code)){return false;}if(code!=event){continue;}
        if(!read(word+3,value)){return false;}writes.emplace_back(word+3,value+1u);
    }
    out=std::move(writes);return true;
}
struct QuantumActorTriggerEvent {
    QuantumActorReferences* actors;const CastleHubLevelRecords* level;OwnedWordArena* arena;
    unsigned calls=0,increments=0;std::string refusal;
    static bool notify(void* user,std::int32_t token,std::uint32_t origin,std::uint32_t event){
        if(!user){return false;}auto& self=*static_cast<QuantumActorTriggerEvent*>(user);
        self.refusal.clear();
        const auto fail=[&](const char* why){self.refusal=why;return false;};
        if(!self.actors||!self.actors->world||!self.actors->bank||!self.actors->pools||!self.actors->states||!self.level||!self.arena||token<=0||origin!=129){return fail("event actor reference unavailable");}
        const auto& world=*self.actors->world;NativeActorReferenceResolver resolver{&world,self.actors->bank};std::uint32_t slot=0;
        if(!NativeActorReferenceResolver::encode(&resolver,token,origin,slot)||!slot){
            // r607 item 151: the referenced actor was destroyed. 41A24 still dereferences the kept pointer (the old slot), so the
            // event reads whatever +9C / +AE the slot holds now: the current live occupant, or the released slot bytes.
            if(!NativeActorReferenceResolver::encode_historical(&resolver,token,origin,slot)||!slot||!self.actors->world->states){return fail("event actor lease unavailable");}
            const auto& pool=self.actors->pools->snapshot();
            if(slot<pool.normal.base||(slot-pool.normal.base)%pool.normal.stride||std::uint64_t(slot-pool.normal.base)+pool.normal.stride>pool.normal.bytes.size()){return fail("event stale pointer outside normal pool");}
            const auto& states=*self.actors->world->states;std::uint32_t owner=UINT32_MAX;
            for(std::size_t i=0;i<states.size();++i)if(states[i].known&&states[i].slot==slot){owner=std::uint32_t(i);break;}
            return apply(self,slot,owner,event);
        }
        return apply(self,slot,self.actors->bank->handles[std::size_t(token)-1].owner,event);
    }
    // r607 item 147: 41A24 dereferences the popped word as an actor pointer; a raw normal-pool slot address (e.g. 0x07 selector 130 =
    // actor+0xD8, pushed raw) is admitted when it is the slot of a live actor state.
    static bool notify_raw(void* user,std::int32_t raw,std::uint32_t event){
        if(!user){return false;}auto& self=*static_cast<QuantumActorTriggerEvent*>(user);self.refusal.clear();
        if(!self.actors||!self.actors->world||!self.actors->bank||!self.actors->pools||!self.actors->world->states||!self.level||!self.arena){self.refusal="event raw actor unavailable";return false;}
        const auto slot=std::uint32_t(raw);const auto& pool=self.actors->pools->snapshot();
        if(slot<pool.normal.base||(slot-pool.normal.base)%pool.normal.stride||std::uint64_t(slot-pool.normal.base)+pool.normal.stride>pool.normal.bytes.size()){self.refusal="event raw pointer outside normal pool";return false;}
        const auto& states=*self.actors->world->states;std::uint32_t owner=UINT32_MAX;
        for(std::size_t i=0;i<states.size();++i)if(states[i].known&&states[i].slot==slot){owner=std::uint32_t(i);break;}
        if(owner==UINT32_MAX){self.refusal="event raw pointer has no live actor";return false;}
        return apply(self,slot,owner,event);
    }
    static bool apply(QuantumActorTriggerEvent& self,std::uint32_t slot,std::uint32_t owner,std::uint32_t event){
        const auto fail=[&](const char* why){self.refusal=why;return false;};const auto& world=*self.actors->world;
        const auto& pool=self.actors->pools->snapshot();const auto at=std::size_t(slot-pool.normal.base);
        if(!callback_bytes_known(pool.normal.bytes,pool.normal.byte_known,at+0x9c,4)){return fail("event consumed flags9C unknown");}
        if(!(callback_read(pool.normal.bytes,at+0x9c,4)&0x100u)){++self.calls;return true;}
        if(!callback_bytes_known(pool.normal.bytes,pool.normal.byte_known,at+0xae,1)){return fail("event consumed AE unknown");}
        const auto count=pool.normal.bytes[at+0xae];if(!count){++self.calls;return true;}
        if(owner>=world.states->size()){return fail("event target state unavailable");}
        WordArenaAllocation allocation;WordArenaBuffer storage;std::uint32_t locals=0,capacity=0;
        if(owner<world.statics->size()){
            if(owner>=self.level->actors.size()){return fail("event static source unavailable");}
            const auto& receipt=world.statics->at(owner);allocation=receipt.allocation;storage=receipt.storage;
            locals=self.level->actors[owner].locals&65535u;capacity=self.level->actors[owner].triggers&255u;
        }else{
            const auto birth=std::find_if(world.births->begin(),world.births->end(),[&](const auto& b){return b.runtime_id()==owner;});
            if(birth==world.births->end()){return fail("event dynamic source unavailable");}
            allocation=NativeDynamicActorMembershipAccess::allocation(*birth);storage=NativeDynamicActorMembershipAccess::storage(*birth);
            locals=NativeDynamicActorMembershipAccess::local_count(*birth);capacity=NativeDynamicActorMembershipAccess::trigger_count(*birth);
        }
        const auto first=locals+20;
        if(world.states->at(owner).state.local_count!=locals||count!=capacity||
           !callback_bytes_known(pool.normal.bytes,pool.normal.byte_known,at+0xa8,4)||
           std::uint64_t(storage.raw_coordinate())+4ull*first!=callback_read(pool.normal.bytes,at+0xa8,4)||
           std::uint64_t(first)+4ull*count>storage.words()){return fail("event trigger array alias/capacity unavailable");}
        std::vector<std::pair<std::uint32_t,std::uint32_t>> writes;
        if(!plan_native_type8_event(count,event,[&](std::uint32_t word,std::uint32_t& value){
            return read_word_arena_buffer(*world.profile,*self.arena,storage,first+word,value,self.refusal);
        },writes)){return false;}
        // No early increments escape if a later consumed record is unknown.
        auto staged=*self.arena;
        for(const auto& write:writes){if(!store_native_trigger_counter(*world.profile,*self.actors->pools,staged,allocation,storage,first+write.first,write.second,self.refusal)){return false;}}
        if(!writes.empty()){*self.arena=std::move(staged);}
        ++self.calls;self.increments+=unsigned(writes.size());self.refusal.clear();return true;
    }
};
}
