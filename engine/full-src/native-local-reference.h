#pragma once
#include "native-mixed-actor-order.h"
namespace hp1native {
bool observe_native_pool_identity(const OwnedActorPoolBootstrap&,const OwnedWordArena&,std::uint64_t&);
struct NativeLocalReferenceLease {
    std::uint32_t owner=0,index=0,slot=0;
    std::uint64_t arena=0,generation=0,allocation_sequence=0;
};
inline bool same_local_lease(const NativeLocalReferenceLease& a,const NativeLocalReferenceLease& b){return a.owner==b.owner&&a.index==b.index&&a.slot==b.slot&&a.arena==b.arena&&a.generation==b.generation&&a.allocation_sequence==b.allocation_sequence;}
struct NativeLocalReferenceBank {
    std::uint64_t generation=0;
    std::vector<NativeLocalReferenceLease> handles; // Positive tokens, never recycled.
};
// Produced references use immutable bank tokens for a local index + runtime
// owner lease. Encoding revalidates membership, allocation and scene generation.
struct NativeLocalReferenceWorld {
    const ActorUpdateOrderProfile* order;const WordArenaProfile* profile;
    const OwnedActorPoolBootstrap* pools;const OwnedWordArena* arena;
    const std::vector<StaticActorPrefixSnapshot>* statics;const std::vector<NativeDynamicActorVmBinding>* births;
    const std::vector<NativeActorVmSnapshot>* states;
    static bool encode(void* p,std::int32_t index,std::uint32_t owner,std::uint32_t& out)noexcept{
        if(!p||index<0)return false;
        const auto& self=*static_cast<NativeLocalReferenceWorld*>(p);
        try{
            if(!self.order||!self.profile||!self.pools||!self.arena||!self.statics||!self.births||!self.states||owner>=self.states->size())return false;
            std::uint64_t identity=0;std::string error;NativeActorUpdateOrder order;
            if(!observe_native_pool_identity(*self.pools,*self.arena,identity)||!observe_native_mixed_actor_order(*self.order,*self.profile,*self.pools,*self.arena,*self.statics,*self.births,self.pools->snapshot().last_sequence,order,error))return false;
            const auto& state=self.states->at(owner);
            if(!state.known||state.record_index!=owner||state.generation!=self.pools->snapshot().generation||std::size_t(index)>=state.state.local_count||
               std::none_of((state.special?order.special:order.normal).begin(),(state.special?order.special:order.normal).end(),[&](const auto& m){return m.record_index==owner&&m.slot==state.slot;}))return false;
            // Special200 actors keep the same +8 storage word in their own 200-byte pool region.
            const auto& region=state.special?self.pools->snapshot().special:self.pools->snapshot().normal;
            if(!region.stride||state.slot<region.base||std::uint64_t(state.slot-region.base)+region.stride>region.bytes.size()||region.byte_known.size()!=region.bytes.size())return false;
            WordArenaBuffer storage;
            if(owner<self.statics->size())storage=self.statics->at(owner).storage;
            else {const auto binding=std::find_if(self.births->begin(),self.births->end(),[&](const auto& b){return b.runtime_id()==owner;});if(binding==self.births->end())return false;storage=NativeDynamicActorMembershipAccess::storage(*binding);}
            std::uint32_t known=0;if(!read_word_arena_buffer(*self.profile,*self.arena,storage,unsigned(index),known,error))return false;
            const auto at=std::size_t(state.slot-region.base)+8;std::uint32_t payload=0;
            for(unsigned b=0;b<4;++b){if(region.byte_known[at+b]!=1)return false;payload|=std::uint32_t(region.bytes[at+b])<<(8*b);}
            if(payload!=storage.raw_coordinate()||std::uint64_t(payload)+4ULL*unsigned(index)>UINT32_MAX)return false;
            out=payload+4*unsigned(index);return true;
        }catch(...){return false;}
    }
    bool lease(std::int32_t index,std::uint32_t owner,NativeLocalReferenceLease& out,std::uint32_t& raw)const{
        if(!encode(const_cast<NativeLocalReferenceWorld*>(this),index,owner,raw))return false;
        NativeLocalReferenceLease next;next.owner=owner;next.index=std::uint32_t(index);next.slot=states->at(owner).slot;next.generation=pools->snapshot().generation;
        if(!observe_native_pool_identity(*pools,*arena,next.arena))return false;
        if(owner<statics->size())next.allocation_sequence=statics->at(owner).allocation.sequence;
        else {const auto binding=std::find_if(births->begin(),births->end(),[&](const auto& b){return b.runtime_id()==owner;});if(binding==births->end())return false;next.allocation_sequence=binding->birth_sequence();}
        if(!next.allocation_sequence)return false;
        out=next;return true;
    }
};
struct NativeLocalReferenceResolver {
    const NativeLocalReferenceWorld* world;const NativeLocalReferenceBank* references;
    static bool encode(void* p,std::int32_t token,std::uint32_t origin,std::uint32_t& raw)noexcept{
        if(!p||token<=0||origin!=0x08)return false;
        const auto& self=*static_cast<NativeLocalReferenceResolver*>(p);
        try{
            if(!self.world||!self.world->pools||!self.references||self.references->generation!=self.world->pools->snapshot().generation||std::size_t(token)>self.references->handles.size())return false;
            const auto& handle=self.references->handles[std::size_t(token)-1];NativeLocalReferenceLease current;std::uint32_t diagnostic=0;
            if(!self.world->lease(std::int32_t(handle.index),handle.owner,current,diagnostic)||!same_local_lease(handle,current))return false;
            raw=diagnostic;return true;
        }catch(...){return false;}
    }
};
inline bool subtract_native_local_word(hp1_native::gameplay::ActorState& actor,std::uint32_t local,std::uint32_t amount)noexcept{
    if(local>=actor.local_count||actor.local_kind[local]!=hp1_native::gameplay::ValueKind::Integer)return false;
    const auto bits=std::uint32_t(actor.locals[local])-amount;
    actor.locals[local]=bits<=INT32_MAX?std::int32_t(bits):std::int32_t(std::int64_t(bits)-0x100000000LL);return true;
}
inline bool multiply_native_local_word_q12(hp1_native::gameplay::ActorState& actor,std::uint32_t local,std::int32_t factor)noexcept{
    if(local>=actor.local_count||actor.local_kind[local]!=hp1_native::gameplay::ValueKind::Integer)return false;
    const auto product=std::int64_t(actor.locals[local])*std::int64_t(factor);
    // Source MULT combines LO>>12 with HI<<20. Unsigned shift plus low32
    // produces those exact bits without relying on signed right-shift semantics.
    const auto bits=std::uint32_t(std::uint64_t(product)>>12);
    actor.locals[local]=bits<=INT32_MAX?std::int32_t(bits):std::int32_t(std::int64_t(bits)-0x100000000LL);return true;
}
// r607: original 40F34 (SLLV) / 40F6C (SRAV) shift the referenced word by (popped>>12) (MIPS uses the low 5 bits).
inline bool shift_native_local_word(hp1_native::gameplay::ActorState& actor,std::uint32_t local,std::uint32_t amount,bool right)noexcept{
    if(local>=actor.local_count||actor.local_kind[local]!=hp1_native::gameplay::ValueKind::Integer)return false;
    const unsigned shift=(amount>>12)&31u;const auto before=std::uint32_t(actor.locals[local]);
    const auto bits=right?((before>>shift)|((before&0x80000000u)&&shift?~(0xffffffffu>>shift):0u)):(before<<shift);
    actor.locals[local]=bits<=INT32_MAX?std::int32_t(bits):std::int32_t(std::int64_t(bits)-0x100000000LL);return true;
}
// Original40FDC/40FA4 mutate a word through the existing local lease.
inline bool bitwise_native_local_word(hp1_native::gameplay::ActorState& actor,std::uint32_t local,std::uint32_t mask,bool intersection)noexcept{
    if(local>=actor.local_count||actor.local_kind[local]!=hp1_native::gameplay::ValueKind::Integer)return false;
    const auto before=std::uint32_t(actor.locals[local]);
    const auto bits=intersection?(before&mask):(before|mask);
    actor.locals[local]=bits<=INT32_MAX?std::int32_t(bits):std::int32_t(std::int64_t(bits)-0x100000000LL);return true;
}
struct QuantumLocalReferences {
    const NativeLocalReferenceWorld* world;NativeLocalReferenceBank* references;std::uint32_t owner;
    // r607 item 122: 0x19 issues a lease on the PARENT's local; 0x47/0x48 on it (0x3EB74/0x3EBA0 lw/addiu/sw at the raw word)
    // change another actor's typed local + arena word through the caller's staged writer. Unset = refusal as before.
    void* foreign=nullptr;bool (*foreign_subtract)(void*,std::uint32_t owner,std::uint32_t local,std::uint32_t amount)=nullptr;
    static bool reference(void* p,const hp1_native::gameplay::ActorState& actor,std::int32_t index,std::int32_t& out,std::uint32_t& origin){
        if(!p||index<0||std::size_t(index)>=actor.local_count)return false;
        auto& self=*static_cast<QuantumLocalReferences*>(p);std::uint32_t raw=0;NativeLocalReferenceLease lease;
        if(!self.world||!self.references||!self.world->lease(index,self.owner,lease,raw)||(self.references->generation&&self.references->generation!=lease.generation))return false;
        try{
            auto next=*self.references;next.generation=lease.generation;
            const auto prior=std::find_if(next.handles.begin(),next.handles.end(),[&](const auto& h){return same_local_lease(h,lease);});
            std::size_t slot=std::size_t(prior-next.handles.begin());
            if(prior==next.handles.end()){if(next.handles.size()>=std::size_t(INT32_MAX))return false;next.handles.push_back(lease);}
            out=std::int32_t(slot+1);origin=0x08;*self.references=std::move(next);return true;
        }catch(...){return false;}
    }
    static bool subtract(void* p,hp1_native::gameplay::ActorState& actor,std::int32_t index,std::uint32_t origin,std::uint32_t amount){
        if(!p||index<=0)return false;
        auto& self=*static_cast<QuantumLocalReferences*>(p);std::uint32_t raw=0;
        if(!self.world||!self.references)return false;
        NativeLocalReferenceResolver resolver{self.world,self.references};
        if(!NativeLocalReferenceResolver::encode(&resolver,index,origin,raw))return false;
        const auto& handle=self.references->handles[std::size_t(index)-1];const auto local=handle.index;
        if(handle.owner!=self.owner)return self.foreign_subtract&&self.foreign_subtract(self.foreign,handle.owner,local,amount);
        return subtract_native_local_word(actor,local,amount);
        // Common writeback publishes typed local + arena together.
    }
    static bool bitwise(void* p,hp1_native::gameplay::ActorState& actor,std::int32_t token,std::uint32_t origin,std::uint32_t mask,bool intersection){
        if(!p||token<=0)return false;
        auto& self=*static_cast<QuantumLocalReferences*>(p);std::uint32_t raw=0;
        if(!self.world||!self.references)return false;
        NativeLocalReferenceResolver resolver{self.world,self.references};
        if(!NativeLocalReferenceResolver::encode(&resolver,token,origin,raw))return false;
        const auto& handle=self.references->handles[std::size_t(token)-1];
        // Only the current pending actor's locals may be changed here; the
        // common writeback publishes that same typed state and arena together.
        return handle.owner==self.owner&&bitwise_native_local_word(actor,handle.index,mask,intersection);
    }
    static bool shift_word(void* p,hp1_native::gameplay::ActorState& actor,std::int32_t token,std::uint32_t origin,std::uint32_t amount,bool right){
        if(!p||token<=0)return false;
        auto& self=*static_cast<QuantumLocalReferences*>(p);std::uint32_t raw=0;
        if(!self.world||!self.references)return false;
        NativeLocalReferenceResolver resolver{self.world,self.references};
        if(!NativeLocalReferenceResolver::encode(&resolver,token,origin,raw))return false;
        const auto& handle=self.references->handles[std::size_t(token)-1];
        return handle.owner==self.owner&&shift_native_local_word(actor,handle.index,amount,right);
    }
    static bool and_word(void* p,hp1_native::gameplay::ActorState& actor,std::int32_t token,std::uint32_t origin,std::uint32_t mask){return bitwise(p,actor,token,origin,mask,true);}
    static bool or_word(void* p,hp1_native::gameplay::ActorState& actor,std::int32_t token,std::uint32_t origin,std::uint32_t mask){return bitwise(p,actor,token,origin,mask,false);}
    static bool multiply_q12(void* p,hp1_native::gameplay::ActorState& actor,std::int32_t token,std::uint32_t origin,std::int32_t factor){
        if(!p||token<=0)return false;
        auto& self=*static_cast<QuantumLocalReferences*>(p);std::uint32_t raw=0;
        if(!self.world||!self.references)return false;
        NativeLocalReferenceResolver resolver{self.world,self.references};
        if(!NativeLocalReferenceResolver::encode(&resolver,token,origin,raw))return false;
        const auto& handle=self.references->handles[std::size_t(token)-1];
        return handle.owner==self.owner&&multiply_native_local_word_q12(actor,handle.index,factor);
    }

};
}
