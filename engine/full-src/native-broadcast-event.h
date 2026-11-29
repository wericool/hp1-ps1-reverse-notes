#pragma once
#include "native-trigger-event.h"
namespace hp1native {
// Source41AC8: candidate A4 always consumed; subsequent reads short-circuit.
// Outputs are plans only. Unknown later records never publish earlier increments.
template<class ReadActor,class ReadWord>
bool plan_native_broadcast_actor(std::uint32_t mask,std::uint32_t event,ReadActor&& actor,ReadWord&& word,
    std::vector<std::pair<std::uint32_t,std::uint32_t>>& out,bool filtered=false){
    std::vector<std::pair<std::uint32_t,std::uint32_t>> writes;
    std::uint32_t category=0,flags=0,count=0;
    if(!actor(0xa4,4,category)){return false;}
    if(mask&&!(category&mask)){out=std::move(writes);return true;}
    if(!actor(0x9c,4,flags)){return false;}
    if(!(flags&0x100u)){out=std::move(writes);return true;}
    if(filtered){if(!actor(0xa0,4,flags)){return false;}if((flags&0x18000u)==0x18000u||(flags&0x880u)==0x880u){out=std::move(writes);return true;}}
    if(!actor(0xae,1,count)||count>255){return false;}
    for(unsigned i=0;i<count;++i){
        const auto at=4*i;std::uint32_t type=0,code=0,counter=0;
        if(!word(at,type)){return false;}if(type!=8){continue;}
        if(!word(at+1,code)){return false;}if(code!=event){continue;}
        if(!word(at+3,counter)){return false;}
        if(!filtered&&counter){if(!actor(0xa0,4,flags)){return false;}if((flags&0x18000u)==0x18000u){continue;}}
        writes.emplace_back(at+3,counter+1u);
    }
    out=std::move(writes);return true;
}
struct QuantumActorBroadcastEvent {
    const NativeLocalReferenceWorld* world;const CastleHubLevelRecords* level;
    OwnedActorPoolBootstrap* pools;OwnedWordArena* arena;
    unsigned calls=0,increments=0;std::string refusal;
    std::uint32_t caller=0;const hp1_native::gameplay::ActorState* executing=nullptr;
    static bool notify(void* user,std::uint32_t mask,std::uint32_t event){return apply(user,mask,event,false);}
    static bool notify_filtered(void* user,std::uint32_t mask,std::uint32_t event){return apply(user,mask,event,true);}
    static bool apply(void* user,std::uint32_t mask,std::uint32_t event,bool filtered){
        if(!user){return false;}auto& self=*static_cast<QuantumActorBroadcastEvent*>(user);self.refusal.clear();
        const auto fail=[&](const char* why){self.refusal=why;return false;};
        if(!self.world||!self.level||!self.pools||!self.arena){return fail("broadcast world unavailable");}
        const auto& w=*self.world;
        if(!w.order||!w.profile||w.pools!=self.pools||w.arena!=self.arena||!w.statics||!w.births){return fail("broadcast canonical owner differs");}
        std::uint64_t identity=0;NativeActorUpdateOrder order;
        if(!observe_native_pool_identity(*self.pools,*self.arena,identity)||!observe_native_mixed_actor_order(*w.order,*w.profile,*self.pools,*self.arena,*w.statics,*w.births,self.pools->snapshot().last_sequence,order,self.refusal)){return false;}
        struct TargetPlan {WordArenaAllocation allocation;WordArenaBuffer storage;std::uint32_t first=0;std::vector<std::pair<std::uint32_t,std::uint32_t>> writes;};
        std::vector<TargetPlan> plans;
        for(unsigned group=0;group<2;++group){for(const auto& member:group?order.special_pass:order.normal){ // r607 item 209: 41BB4 walks the special LIST
            const auto& region=member.special?self.pools->snapshot().special:self.pools->snapshot().normal;
            const auto offset=std::size_t(member.slot-region.base);TargetPlan plan;bool arrayResolved=false;
            const auto actor=[&](unsigned field,unsigned bytes,std::uint32_t& value){
                // Source41AC8 always loads the category word A4 first, but when the flag word +9C is known and lacks bit 0x100 the
                // original returns without any write for EVERY category value (both the mask test and the flag test end the visit).
                // Special constructors never store A4, so its residual RAM is unknown; the result is independent of it, hence the
                // visit is decided without inventing the word. Any other unknown still refuses.
                if(field==0xa4&&bytes==4&&field+bytes<=region.stride&&!callback_bytes_known(region.bytes,region.byte_known,offset+field,bytes)&&
                   !(self.executing&&member.slot==self.caller)&&callback_bytes_known(region.bytes,region.byte_known,offset+0x9c,4)&&
                   !(callback_read(region.bytes,offset+0x9c,4)&0x100u)){value=0;return true;}
                if(field+bytes>region.stride||!callback_bytes_known(region.bytes,region.byte_known,offset+field,bytes)){self.refusal="broadcast consumed actor bytes unknown slot="+std::to_string(member.slot)+" record="+std::to_string(member.record_index)+" field="+std::to_string(field)+" bytes="+std::to_string(bytes)+(group?" special":" normal");return false;}
                value=callback_read(region.bytes,offset+field,bytes);
                if(self.executing&&member.slot==self.caller&&bytes==4){if(field==0xa4){value=std::uint32_t(self.executing->field_a4);}else if(field==0x9c){value=self.executing->flags;}else if(field==0xa0){value=self.executing->flags_a0;}}
                return true;
            };
            const auto word=[&](std::uint32_t index,std::uint32_t& value){
                if(!arrayResolved){
                    const auto owner=member.record_index;std::uint32_t locals=0,capacity=0,count=0,array=0;
                    if(owner<w.statics->size()){
                        if(owner>=self.level->actors.size()){return fail("broadcast static map unavailable");}
                        const auto& receipt=w.statics->at(owner);
                        if(receipt.slot!=member.slot||receipt.special!=member.special||receipt.generation!=order.generation||receipt.map_identity!=order.map_identity){return fail("broadcast static membership differs");}
                        plan.allocation=receipt.allocation;plan.storage=receipt.storage;locals=self.level->actors[owner].locals&65535u;capacity=self.level->actors[owner].triggers&255u;
                    }else{
                        if(member.special){return fail("broadcast special dynamic membership unsupported");}
                        const auto birth=std::find_if(w.births->begin(),w.births->end(),[&](const auto& b){return b.runtime_id()==owner;});
                        if(birth==w.births->end()||birth->slot()!=member.slot){return fail("broadcast dynamic membership unavailable");}
                        plan.allocation=NativeDynamicActorMembershipAccess::allocation(*birth);plan.storage=NativeDynamicActorMembershipAccess::storage(*birth);
                        locals=NativeDynamicActorMembershipAccess::local_count(*birth);capacity=NativeDynamicActorMembershipAccess::trigger_count(*birth);
                    }
                    plan.first=locals+20;std::uint32_t diagnostic=0;
                    if(!actor(0xae,1,count)||!actor(0xa8,4,array)||count!=capacity||std::uint64_t(plan.storage.raw_coordinate())+4ull*plan.first!=array||
                       std::uint64_t(plan.first)+4ull*count>plan.storage.words()||!encode_word_arena_reference(*w.profile,*self.arena,plan.allocation,plan.storage,diagnostic,self.refusal)){return fail("broadcast trigger array alias/capacity/lease differs");}
                    arrayResolved=true;
                }
                return read_word_arena_buffer(*w.profile,*self.arena,plan.storage,plan.first+index,value,self.refusal);
            };
            if(!plan_native_broadcast_actor(mask,event,actor,word,plan.writes,filtered)){return false;}
            if(!plan.writes.empty()){plans.push_back(std::move(plan));}
        }}
        // One unpublished arena clone across BOTH source lists, not per target.
        auto staged=*self.arena;unsigned increments=0;
        for(const auto& plan:plans){for(const auto& write:plan.writes){
            if(!store_native_trigger_counter(*w.profile,*self.pools,staged,plan.allocation,plan.storage,plan.first+write.first,write.second,self.refusal)){return false;}++increments;
        }}
        if(increments){*self.arena=std::move(staged);}++self.calls;self.increments+=increments;self.refusal.clear();return true;
    }
};
}
