#pragma once
#include "native-trigger-event.h"
namespace hp1native {
// Whole41E6C: presence of a type8/code pair, regardless of pending counter.
// Reads short-circuit; unused unknown fields/records must remain unconsumed.
template<class ActorRead,class WordRead>
bool query_native_type8_trigger(std::uint32_t event,ActorRead&& actor,WordRead&& word,std::int32_t& out){
    std::uint32_t flags=0,count=0;if(!actor(0x9c,4,flags))return false;
    if(!(flags&0x100u)){out=0;return true;}
    if(!actor(0xae,1,count)||count>255)return false;
    for(unsigned i=0;i<count;++i){std::uint32_t type=0,code=0;
        if(!word(4*i,type)){return false;}
        if(type!=8){continue;}
        if(!word(4*i+1,code))return false;
        if(code==event){out=4096;return true;}
    }
    out=0;return true;
}
struct QuantumTriggerPresence {
    QuantumActorReferences* actors;const CastleHubLevelRecords* level;const OwnedWordArena* arena;
    unsigned calls=0,matches=0;std::string refusal;
    static bool read(void* user,const hp1_native::gameplay::ActorState& executing,std::int32_t token,
        std::uint32_t origin,std::uint32_t event,std::int32_t& out){
        if(!user)return false;
        auto& self=*static_cast<QuantumTriggerPresence*>(user);self.refusal.clear();
        const auto fail=[&](const char* why){self.refusal=why;return false;};
        if(!self.actors||!self.actors->world||!self.actors->bank||!self.actors->pools||!self.level||!self.arena||token<=0||origin!=129)
            return fail("trigger presence actor reference unavailable");
        const auto& world=*self.actors->world;
        if(world.arena!=self.arena||world.pools!=self.actors->pools)return fail("trigger presence SAME staged owner differs");
        NativeActorReferenceResolver resolver{&world,self.actors->bank};std::uint32_t slot=0;
        if(!NativeActorReferenceResolver::encode(&resolver,token,origin,slot)||!slot)return fail("trigger presence actor lease unavailable");
        const auto& pool=self.actors->pools->snapshot();const auto offset=std::size_t(slot-pool.normal.base);
        if(slot<pool.normal.base||offset+pool.normal.stride>pool.normal.bytes.size())return fail("trigger presence normal target extent unavailable");
        const auto actor=[&](unsigned field,unsigned bytes,std::uint32_t& value){
            if(field==0x9c&&slot==self.actors->caller){value=executing.flags;return true;}
            if(field+bytes>pool.normal.stride||!callback_bytes_known(pool.normal.bytes,pool.normal.byte_known,offset+field,bytes))return fail("trigger presence consumed actor field unknown");
            value=callback_read(pool.normal.bytes,offset+field,bytes);return true;
        };
        WordArenaBuffer storage;std::uint32_t first=0;bool resolved=false;
        const auto word=[&](std::uint32_t index,std::uint32_t& value){
            if(!resolved){
                const auto owner=self.actors->bank->handles.at(std::size_t(token)-1).owner;
                if(!world.states||owner>=world.states->size())return fail("trigger presence state unavailable");
                WordArenaAllocation allocation;std::uint32_t locals=0,capacity=0;
                if(owner<world.statics->size()){
                    if(owner>=self.level->actors.size())return fail("trigger presence static source unavailable");
                    const auto& receipt=world.statics->at(owner);allocation=receipt.allocation;storage=receipt.storage;
                    locals=self.level->actors[owner].locals&65535u;capacity=self.level->actors[owner].triggers&255u;
                }else{
                    const auto birth=std::find_if(world.births->begin(),world.births->end(),[&](const auto& b){return b.runtime_id()==owner;});
                    if(birth==world.births->end())return fail("trigger presence dynamic source unavailable");
                    allocation=NativeDynamicActorMembershipAccess::allocation(*birth);storage=NativeDynamicActorMembershipAccess::storage(*birth);
                    locals=NativeDynamicActorMembershipAccess::local_count(*birth);capacity=NativeDynamicActorMembershipAccess::trigger_count(*birth);
                }
                first=locals+20;std::uint32_t count=0,array=0,diagnostic=0;
                if(world.states->at(owner).state.local_count!=locals||!actor(0xae,1,count)||count!=capacity||!actor(0xa8,4,array)||
                   std::uint64_t(storage.raw_coordinate())+4ull*first!=array||std::uint64_t(first)+4ull*count>storage.words()||
                   !encode_word_arena_reference(*world.profile,*self.arena,allocation,storage,diagnostic,self.refusal))return fail("trigger presence array alias/capacity/lifetime differs");
                resolved=true;
            }
            return read_word_arena_buffer(*world.profile,*self.arena,storage,first+index,value,self.refusal);
        };
        std::int32_t value=0;if(!query_native_type8_trigger(event,actor,word,value))return false;
        ++self.calls;self.matches+=value!=0;out=value;return true;
    }
};
}
