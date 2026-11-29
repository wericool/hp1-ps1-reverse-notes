#pragma once
#include "native-actor-reference.h"
#include "levelsetup_prefix.h"
namespace hp1native {
constexpr std::uint32_t actor_field_word_origin=0x001c0025u;
inline bool native_read_field_reference_target(const ActorPoolBootstrapSnapshot& pool,std::uint32_t caller,std::uint16_t op,std::uint32_t& out){
    if(op==0x21||op==0x27)return read_native_shared_actor_slot(pool,op==0x21?0x78a30:0x78a24,out);
    if(!pool.known||(op!=0x1b&&op!=0x23))return false;
    const auto& normal=pool.normal;
    if(normal.stride!=364||caller<normal.base||(caller-normal.base)%364||std::uint64_t(caller-normal.base)+364>normal.bytes.size()||normal.byte_known.size()!=normal.bytes.size())return false;
    const auto at=std::size_t(caller-normal.base)+(op==0x1b?0xd8u:0xe0u);
    if(!callback_bytes_known(normal.bytes,normal.byte_known,at,4))return false;
    out=callback_read(normal.bytes,at,4);return true;
}
struct QuantumActorFieldWords {
    QuantumActorReferences* actors;unsigned borrows=0,writes=0;
    SelectedProgressImage* progress=nullptr; // SAME private raw owner as actor82/frame reset/pair rebuild
    static bool reference(void* user,const hp1_native::gameplay::ActorState& executing,std::int32_t selector,std::int32_t& token,std::uint32_t& origin){
        // r607 item 187: 0x25 (3DEBC) = 3C560 on the iterator actor (+0xDC); selector 26 = 0x3C604 (+0xA4, sets [0x7BA68] at borrow).
        if(!user||(selector!=28&&selector!=26)){return false;}auto& self=*static_cast<QuantumActorFieldWords*>(user);
        if(!self.actors||!self.actors->bank){return false;}
        if(selector==26&&(!self.progress||!self.progress->observed||!self.progress->generation)){return false;}
        // Borrowing does not read the field word; unknown old bytes are refused
        // only by a consumer that actually reads them, such as1DB.
        auto bank=*self.actors->bank;auto actorService=*self.actors;actorService.bank=&bank;
        std::int32_t value=0;std::uint32_t actorOrigin=0;
        if(!QuantumActorReferences::reference(&actorService,executing,value,actorOrigin)||value<=0){return false;}
        const auto actor=bank.handles[std::size_t(value)-1];
        if(selector==26&&actor.slot==self.actors->caller){return false;} // own A4 is the typed 0x0B/26 path (common writeback owner)
        const auto found=std::find_if(bank.field_words.begin(),bank.field_words.end(),[&](const auto& old){return old.selector==selector&&same_actor_lease(old.actor,actor);});
        const auto index=std::size_t(found-bank.field_words.begin());
        if(found==bank.field_words.end()){if(index>=std::size_t(INT32_MAX)){return false;}bank.field_words.push_back({actor,std::uint16_t(selector)});}
        *self.actors->bank=std::move(bank);if(selector==26){self.progress->dirty_7ba68=1;self.progress->dirty_known=true;}token=std::int32_t(index+1);origin=selector>=1&&selector<=6?0x001c001fu:actor_field_word_origin;++self.borrows;return true;
    }
    static bool self_reference(void* user,const hp1_native::gameplay::ActorState&,std::int32_t selector,std::int32_t& token,std::uint32_t& origin){
        if(!user||((selector<1||selector>6)&&selector!=27&&selector!=28&&selector!=133&&selector!=61&&selector!=18))return false; // r607 item 107: 18 = 3C5FC actor+0x134 (fade word)
        auto& self=*static_cast<QuantumActorFieldWords*>(user);
        try{
            NativeActorReferenceLease current;
            if(!self.actors||!self.actors->world||!self.actors->pools||!self.actors->states||!self.actors->bank||self.actors->world->pools!=self.actors->pools||self.actors->world->states!=self.actors->states||!lease_native_actor_reference(*self.actors->world,self.actors->caller,current))return false;
            if(selector==133&&(!self.progress||!self.progress->observed||!self.progress->generation))return false;
            auto bank=*self.actors->bank;if(bank.generation&&bank.generation!=current.generation)return false;
            if(!bank.generation&&(!bank.handles.empty()||!bank.field_words.empty()))return false;
            bank.generation=current.generation;
            const auto found=std::find_if(bank.field_words.begin(),bank.field_words.end(),[&](const auto& old){return old.selector==selector&&same_actor_lease(old.actor,current);});
            const auto index=std::size_t(found-bank.field_words.begin());if(index>=std::size_t(INT32_MAX))return false;
            if(found==bank.field_words.end())bank.field_words.push_back({current,std::uint16_t(selector)});
            *self.actors->bank=std::move(bank);
            if(selector==133){self.progress->dirty_7ba68=1;self.progress->dirty_known=true;} //3C788 SW1, no old field/dirty read
            token=std::int32_t(index+1);origin=selector>=1&&selector<=6?0x001c001fu:actor_field_word_origin;++self.borrows;return true;
        }catch(...){return false;}
    }
    // Source1B/21/23/27 all call3C560; target selection is separate from field addressing.
    static bool target_reference(void* user,std::uint32_t target,std::int32_t selector,std::int32_t& token,std::uint32_t& origin){
        if(!user||((selector<1||selector>6)&&selector!=18&&selector!=26&&selector!=27&&selector!=28&&selector!=61&&selector!=133))return false;
        auto& self=*static_cast<QuantumActorFieldWords*>(user);
        try{
            NativeActorReferenceLease lease;std::uint64_t generation=0;
            if(!self.actors||!self.actors->world||!self.actors->pools||!self.actors->bank||!self.actors->states||
               self.actors->world->pools!=self.actors->pools||self.actors->world->states!=self.actors->states||
               !qualify_native_actor_subject(*self.actors->world,self.actors->caller,generation)||
               !lease_native_actor_reference(*self.actors->world,target,lease))return false;
            // OwnA4 uses the existing typed pending-state path; do not create a stale pool alias.
            if(selector==26&&target==self.actors->caller)return false;
            if((selector==26||selector==133)&&(!self.progress||!self.progress->observed||!self.progress->generation))return false;
            auto bank=*self.actors->bank;
            if((bank.generation&&bank.generation!=generation)||(!bank.generation&&(!bank.handles.empty()||!bank.field_words.empty())))return false;
            bank.generation=generation;
            const auto found=std::find_if(bank.field_words.begin(),bank.field_words.end(),[&](const auto& old){return old.selector==selector&&same_actor_lease(old.actor,lease);});
            const auto index=std::size_t(found-bank.field_words.begin());if(index>=std::size_t(INT32_MAX))return false;
            if(found==bank.field_words.end())bank.field_words.push_back({lease,std::uint16_t(selector)});
            const auto nextOrigin=selector<=6?0x001c001fu:actor_field_word_origin;
            NativeActorReferenceResolver resolver{self.actors->world,&bank};std::uint32_t address=0;
            // In particular61 dereferences targetE4 while borrowing, before publishing any token.
            if(!NativeActorReferenceResolver::encode_field(&resolver,std::int32_t(index+1),nextOrigin,address))return false;
            *self.actors->bank=std::move(bank);
            if(selector==26||selector==133){self.progress->dirty_7ba68=1;self.progress->dirty_known=true;}
            token=std::int32_t(index+1);origin=nextOrigin;++self.borrows;return true;
        }catch(...){return false;}
    }
    static bool linked_reference(void* user,const hp1_native::gameplay::ActorState&,std::int32_t selector,std::int32_t& token,std::uint32_t& origin,std::uint16_t link){
        if(!user||(link!=0xd8&&link!=0xe0))return false;
        auto& self=*static_cast<QuantumActorFieldWords*>(user);std::uint32_t target=0;std::uint64_t generation=0;
        if(!self.actors||!self.actors->world||!self.actors->pools||!qualify_native_actor_subject(*self.actors->world,self.actors->caller,generation))return false;
        // D8/E0 lie past a special200-byte record; never read its neighbour as a link.
        if(!native_read_field_reference_target(self.actors->pools->snapshot(),self.actors->caller,link==0xd8?0x1b:0x23,target))return false;
        return target_reference(user,target,selector,token,origin);
    }
    static bool parent_reference(void* u,const hp1_native::gameplay::ActorState& a,std::int32_t s,std::int32_t& t,std::uint32_t& o){return linked_reference(u,a,s,t,o,0xd8);}
    static bool transient_reference(void* u,const hp1_native::gameplay::ActorState& a,std::int32_t s,std::int32_t& t,std::uint32_t& o){return linked_reference(u,a,s,t,o,0xe0);}
    static bool selected_reference(void* u,const hp1_native::gameplay::ActorState&,std::uint16_t op,std::int32_t selector,std::int32_t& token,std::uint32_t& origin){
        if(!u||(op!=0x21&&op!=0x27))return false;
        auto& self=*static_cast<QuantumActorFieldWords*>(u);std::uint32_t target=0;
        return self.actors&&self.actors->pools&&native_read_field_reference_target(self.actors->pools->snapshot(),self.actors->caller,op,target)&&target_reference(u,target,selector,token,origin);
    }
    static bool shared_reference(void* user,std::uint32_t shared,std::int32_t selector,std::int32_t& token,std::uint32_t& origin){
        if(!user||selector<1||selector>6){return false;}auto& self=*static_cast<QuantumActorFieldWords*>(user);NativeActorReferenceLease caller,lease;std::uint32_t target=0;
        if(!self.actors||!self.actors->world||!self.actors->pools||!self.actors->bank||!self.actors->states||self.actors->world->pools!=self.actors->pools||self.actors->world->states!=self.actors->states||!lease_native_actor_reference(*self.actors->world,self.actors->caller,caller)||!read_native_shared_actor_slot(self.actors->pools->snapshot(),shared,target)||!target||!lease_native_actor_reference(*self.actors->world,target,lease)){return false;}
        auto bank=*self.actors->bank;if(bank.generation&&bank.generation!=caller.generation){return false;}bank.generation=caller.generation;
        const auto found=std::find_if(bank.field_words.begin(),bank.field_words.end(),[&](const auto& old){return old.selector==selector&&same_actor_lease(old.actor,lease);});
        const auto index=std::size_t(found-bank.field_words.begin());if(index>=std::size_t(INT32_MAX)){return false;}if(found==bank.field_words.end()){bank.field_words.push_back({lease,std::uint16_t(selector)});}
        *self.actors->bank=std::move(bank);token=std::int32_t(index+1);origin=0x001c001fu;++self.borrows;return true;
    }
    static bool camera_reference(void* user,const hp1_native::gameplay::ActorState&,std::int32_t selector,std::int32_t& token,std::uint32_t& origin){return shared_reference(user,0x78a28,selector,token,origin);}
    static bool book_reference(void* user,const hp1_native::gameplay::ActorState&,std::int32_t selector,std::int32_t& token,std::uint32_t& origin){return shared_reference(user,0x78a2c,selector,token,origin);}
    // r607 item 182: ASL 0x1D (0x3E0D8 -> 3C560 on [0x78A1C]): the same pose-word borrow on the ROOT actor.
    static bool root_reference(void* user,const hp1_native::gameplay::ActorState&,std::int32_t selector,std::int32_t& token,std::uint32_t& origin){return shared_reference(user,0x78a1c,selector,token,origin);}
    static bool add_pose(void* user,hp1_native::gameplay::ActorState& executing,std::int32_t token,std::uint32_t origin,std::uint32_t amount){
        // r607 item 101: 0x1C3 / 0x1C4 on the selector-61 collision word (+E8+28): a raw pool word without an ActorState alias.
        if(user&&origin==actor_field_word_origin&&token>0){auto& self=*static_cast<QuantumActorFieldWords*>(user);
            if(!self.actors||!self.actors->bank||std::size_t(token)>self.actors->bank->field_words.size()||(self.actors->bank->field_words[std::size_t(token)-1].selector!=61&&self.actors->bank->field_words[std::size_t(token)-1].selector!=18)){return false;}
            return add_word(user,token,origin,amount);}
        if(!user||origin!=0x001c001fu){return false;}auto& self=*static_cast<QuantumActorFieldWords*>(user);
        if(!self.actors||!self.actors->world||!self.actors->pools||!self.actors->bank||!self.actors->states||self.actors->world->pools!=self.actors->pools||self.actors->world->states!=self.actors->states){return false;}
        NativeActorReferenceResolver resolver{self.actors->world,self.actors->bank};std::uint32_t address=0;
        if(!NativeActorReferenceResolver::encode_field(&resolver,token,origin,address)){return false;}
        const auto& field=self.actors->bank->field_words[std::size_t(token)-1];const auto& pool=self.actors->pools->snapshot();const auto at=std::size_t(address-pool.normal.base);
        if(!callback_bytes_known(pool.normal.bytes,pool.normal.byte_known,at,4)){return false;}
        auto old=callback_read(pool.normal.bytes,at,4);
        if(field.actor.slot==self.actors->caller){
            if(field.selector<=3){old=std::uint32_t(executing.position_q12[field.selector-1]);}
            else{for(unsigned b=0;b<4;++b){if(!executing.rotation_known[4*(field.selector-4)+b]){return false;}}old=executing.rotation_words[field.selector-4];}
        }
        const auto bits=old+amount;std::int32_t value=0;std::memcpy(&value,&bits,4);
        if(field.actor.slot==self.actors->caller){if(field.selector<=3){executing.position_q12[field.selector-1]=value;}else{hp1_native::gameplay::write_rotation_field(executing,field.selector,value);}}
        else{
            if(!store_native_actor_position(NativeActorFramePrefixAccess::pools(*self.actors->pools),field.actor.slot,field.selector,value)){return false;}
            auto& state=self.actors->states->at(field.actor.owner);if(field.selector<=3){state.state.position_q12[field.selector-1]=value;}else{hp1_native::gameplay::write_rotation_field(state.state,field.selector,value);}state.revision=self.actors->sequence;
        }
        ++self.writes;return true;
    }
    static bool mutate_word(void* user,std::int32_t token,std::uint32_t origin,std::uint32_t mask,bool intersection){
        if(!user||token<=0||origin!=actor_field_word_origin){return false;}auto& self=*static_cast<QuantumActorFieldWords*>(user);
        if(!self.actors||!self.actors->world||!self.actors->bank||!self.actors->pools||!self.actors->states||self.actors->world->pools!=self.actors->pools||self.actors->world->states!=self.actors->states){return false;}
        NativeActorReferenceResolver resolver{self.actors->world,self.actors->bank};std::uint32_t diagnostic=0;
        if(!NativeActorReferenceResolver::encode_field(&resolver,token,origin,diagnostic)){return false;}
        auto& pool=NativeActorFramePrefixAccess::pools(*self.actors->pools);const auto at=std::size_t(diagnostic-pool.normal.base);
        if(!callback_bytes_known(pool.normal.bytes,pool.normal.byte_known,at,4)){return false;}
        const auto owner=self.actors->bank->field_words[std::size_t(token)-1].actor.owner;
        if(owner>=self.actors->states->size()){return false;}
        const auto old=callback_read(pool.normal.bytes,at,4);const auto bits=intersection?(old&mask):(old|mask);
        for(unsigned b=0;b<4;++b){pool.normal.bytes[at+b]=std::uint8_t(bits>>(8*b));pool.normal.byte_known[at+b]=1;}
        //15C/160/164 have no ActorState scalar alias. Its canonical owner is the pool.
        if(self.actors->bank->field_words[std::size_t(token)-1].selector==26){std::memcpy(&self.actors->states->at(owner).state.field_a4,&bits,4);self.actors->states->at(owner).state.field_a4_known=true;} // item 187: typed A4 alias
        self.actors->states->at(owner).revision=self.actors->sequence;++self.writes;return true;
    }
    static bool add_word(void* user,std::int32_t token,std::uint32_t origin,std::uint32_t amount){
        if(!user||token<=0||origin!=actor_field_word_origin){return false;}auto& self=*static_cast<QuantumActorFieldWords*>(user);
        if(!self.actors||!self.actors->world||!self.actors->bank||!self.actors->pools||!self.actors->states||self.actors->world->pools!=self.actors->pools||self.actors->world->states!=self.actors->states){return false;}
        NativeActorReferenceResolver resolver{self.actors->world,self.actors->bank};std::uint32_t address=0;
        if(!NativeActorReferenceResolver::encode_field(&resolver,token,origin,address)){return false;}
        auto& pool=NativeActorFramePrefixAccess::pools(*self.actors->pools);const auto at=std::size_t(address-pool.normal.base);
        if(!callback_bytes_known(pool.normal.bytes,pool.normal.byte_known,at,4)){return false;}
        const auto owner=self.actors->bank->field_words[std::size_t(token)-1].actor.owner;if(owner>=self.actors->states->size()){return false;}
        const auto bits=callback_read(pool.normal.bytes,at,4)+amount;
        for(unsigned b=0;b<4;++b){pool.normal.bytes[at+b]=std::uint8_t(bits>>(8*b));}
        if(self.actors->bank->field_words[std::size_t(token)-1].selector==26){std::memcpy(&self.actors->states->at(owner).state.field_a4,&bits,4);} // item 187
        self.actors->states->at(owner).revision=self.actors->sequence;++self.writes;return true;
    }
    static bool or_word(void* user,std::int32_t token,std::uint32_t origin,std::uint32_t mask){return mutate_word(user,token,origin,mask,false);}
    static bool and_word(void* user,std::int32_t token,std::uint32_t origin,std::uint32_t mask){return mutate_word(user,token,origin,mask,true);}

};
}
