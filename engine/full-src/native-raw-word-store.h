#pragma once
#include "native-actor-field-word.h"
#include "global_word_reference.h"
#include "word_arena_reference_bank.h"
#include "native-trigger-event.h"
namespace hp1native {
inline bool native_raw_save_word(std::int32_t offset)noexcept{return offset==0x3d8||offset==0x3dc||offset==0x3e4||(offset>=0x3e8&&offset<=0x3f4&&(offset&3)==0);}
inline bool native_raw_field_address(const ActorPoolBootstrapSnapshot& pools,std::uint32_t target,std::uint16_t selector,std::uint32_t& address){
    if(!pools.known)return false;
    const auto& p=pools.normal;
    if(p.stride!=364||target<p.base||(target-p.base)%364||std::uint64_t(target-p.base)+364>p.bytes.size()||p.byte_known.size()!=p.bytes.size())return false;
    unsigned offset=0;
    if(selector>=1&&selector<=3)offset=0x34+4*(selector-1);
    else if(selector>=4&&selector<=6)offset=0x24+4*(selector-4);
    else if(selector>=7&&selector<=9)offset=0x54+4*(selector-7);
    else if(selector>=10&&selector<=12)offset=0x44+4*(selector-10);
    else if(selector==18)offset=0x134;
    else if(selector==26)offset=0xa4;
    else if(selector==27)offset=0x160;
    else if(selector==28)offset=0x15c;
    else if(selector==133)offset=0x164;
    else if(selector==47||selector==52||selector==61){
        const auto at=std::size_t(target-p.base)+0xe4;
        if(!callback_bytes_known(p.bytes,p.byte_known,at,4)||callback_read(p.bytes,at,4)!=target+0xe8)return false;
        offset=0xe8+(selector==47?0:selector==52?0x10:0x28);
    }else return false;
    if(target>UINT32_MAX-offset)return false;
    address=target+offset;return true;
}
// Fullword SW never reads its destination. Pending pose/A4 must use the VM's owner.
inline bool native_store_raw_actor_field(ActorPoolBootstrapSnapshot& pools,std::uint32_t target,std::uint32_t caller,std::uint16_t selector,std::uint32_t bits,hp1_native::gameplay::ActorState& executing,hp1_native::gameplay::ActorState* foreign){
    std::uint32_t address=0;if(!native_raw_field_address(pools,target,selector,address)||(target!=caller&&!foreign))return false;
    std::int32_t value=0;std::memcpy(&value,&bits,4);
    auto& state=target==caller?executing:*foreign;
    if(selector<=3)state.position_q12[selector-1]=value;
    else if(selector<=6)hp1_native::gameplay::write_rotation_field(state,selector,value);
    else if(selector==26){state.field_a4=value;state.field_a4_known=true;}
    if(target!=caller||(selector>6&&selector!=26)){
        const auto at=std::size_t(address-pools.normal.base);
        for(unsigned b=0;b<4;++b){pools.normal.bytes[at+b]=std::uint8_t(bits>>(8*b));pools.normal.byte_known[at+b]=1;}
    }
    return true;
}
struct QuantumRawWordStore {
    QuantumActorReferences* actors;QuantumActorFieldWords* fields;
    QuantumGlobalWords* globals;QuantumLocalReferences* locals;
    OwnedWordArena* arena;hp1_native::gameplay::Context* context;NativeReferenceResolver* references;
    SelectedProgressImage* save=nullptr;
    hp1_native::gameplay::ScriptView code{};
    bool read_word(const hp1_native::gameplay::ActorState&,hp1_native::gameplay::Globals&,std::int32_t,hp1_native::gameplay::ValueKind,std::uint32_t,std::uint32_t&);
    bool script_word(std::uint32_t,std::uint32_t,std::uint32_t&);
    static bool literal_minus_word(void*,const hp1_native::gameplay::ActorState&,hp1_native::gameplay::Globals&,std::int32_t,hp1_native::gameplay::ValueKind,std::uint32_t,std::uint32_t,std::uint32_t,std::uint32_t&);
    bool raw(std::int32_t value,hp1_native::gameplay::ValueKind kind,std::uint32_t origin,std::uint32_t& bits){
        using K=hp1_native::gameplay::ValueKind;
        if(kind==K::Integer){bits=std::uint32_t(value);return true;}
        if(kind==K::CounterEffectReference)return hp1_native::gameplay::encode_counter_reference(value,origin,bits);
        if(kind==K::ActorFieldWordReference&&origin==0x001c001au){if(value!=1||!actors||actors->caller>UINT32_MAX-0xa4)return false;bits=actors->caller+0xa4;return true;}
        if(kind==K::CanonicalSaveWordReference&&native_raw_save_word(value)&&origin==0){bits=0x82420+std::uint32_t(value);return true;}
        if(kind==K::SceneSharedWordReference&&hp1_native::gameplay::is_scene_shared_address(value)&&origin==0){bits=std::uint32_t(value);return true;}
        if(!references)return false;
        switch(kind){
        case K::ActorReference:return NativeReferenceResolver::encode_actor(references,value,origin,bits);
        case K::ActorFieldWordReference:return NativeReferenceResolver::encode_actor_field(references,value,origin,bits);
        case K::ActorLocalReference:return NativeReferenceResolver::encode_local(references,value,origin,bits);
        case K::GlobalWordReference:return NativeReferenceResolver::encode_global(references,value,origin,bits);
        case K::WordArenaBufferReference:return NativeReferenceResolver::encode_word(references,value,origin,bits);
        case K::ParticleTemplateReference:return NativeReferenceResolver::encode_template_historical(references,value,origin,bits);
        case K::SceneReference:return NativeReferenceResolver::encode_scene(references,value,origin,bits);
        case K::WaypointReference:return NativeReferenceResolver::encode_waypoint(references,value,origin,bits);
        case K::WaypointWordReference:return NativeReferenceResolver::encode_waypoint_word(references,value,origin,bits);
        default:return false;
        }
    }
    bool target(hp1_native::gameplay::ActorState& executing,std::uint32_t slot,std::uint16_t selector,std::uint32_t bits,bool borrow){
        NativeActorReferenceLease lease;std::uint64_t generation=0;
        if(!actors||!actors->world||!actors->pools||!actors->states||!actors->sequence||actors->world->pools!=actors->pools||actors->world->states!=actors->states||
           !qualify_native_actor_subject(*actors->world,actors->caller,generation)||!lease_native_actor_reference(*actors->world,slot,lease))return false;
        if(borrow&&(selector==26||selector==133)&&(!fields||!fields->progress||!fields->progress->observed||!fields->progress->generation))return false;
        if(!native_store_raw_actor_field(NativeActorFramePrefixAccess::pools(*actors->pools),slot,actors->caller,selector,bits,executing,&actors->states->at(lease.owner).state))return false;
        if(slot!=actors->caller)actors->states->at(lease.owner).revision=actors->sequence;
        if(borrow&&(selector==26||selector==133)){fields->progress->dirty_7ba68=1;fields->progress->dirty_known=true;}
        return true;
    }
    static bool selected(void* p,hp1_native::gameplay::ActorState& a,std::uint16_t op,std::uint16_t selector,std::int32_t value,hp1_native::gameplay::ValueKind kind,std::uint32_t origin){
        if(!p||(op!=0x3d&&op!=0x3f))return false;
        auto& s=*static_cast<QuantumRawWordStore*>(p);std::uint32_t bits=0,slot=0;
        if(!s.raw(value,kind,origin,bits)||!s.actors||!s.actors->pools)return false;
        const auto& pool=s.actors->pools->snapshot();
        if(!(op==0x3d?read_native_shared_actor_slot(pool,0x78a24,slot):native_read_field_reference_target(pool,s.actors->caller,0x1b,slot)))return false;
        return s.target(a,slot,selector,bits,true);
    }
    static bool indirect(void* p,hp1_native::gameplay::ActorState& a,hp1_native::gameplay::Globals& g,std::int32_t token,hp1_native::gameplay::ValueKind targetKind,std::uint32_t targetOrigin,std::int32_t value,hp1_native::gameplay::ValueKind kind,std::uint32_t origin){
        if(!p)return false;
        auto& s=*static_cast<QuantumRawWordStore*>(p);using K=hp1_native::gameplay::ValueKind;std::uint32_t bits=0;
        if(!s.raw(value,kind,origin,bits))return false;
        if(targetKind==K::GlobalWordReference){
            // Legacy ownA4 tokens contain no actor owner; never let them escape into a different caller's context.
            if(kind==K::ActorFieldWordReference&&origin==0x001c001au)return false;
            if(!s.globals||!s.globals->ready(g))return false;
            GlobalWordReferenceResolver r{s.globals->bank,s.globals->world_generation};std::uint32_t index=0;if(!r.index(token,targetOrigin,index))return false;
            g.values[index]=value;g.value_kind[index]=kind;g.value_origin[index]=origin;return true;
        }
        if(targetKind==K::ActorLocalReference){
            if(!s.locals||!s.locals->world||!s.locals->references||!s.actors||!s.actors->states||!s.arena)return false;
            NativeLocalReferenceResolver r{s.locals->world,s.locals->references};std::uint32_t address=0;if(!NativeLocalReferenceResolver::encode(&r,token,targetOrigin,address))return false;
            const auto& h=s.locals->references->handles[std::size_t(token)-1];
            if(h.owner==s.locals->owner){if(h.index>=a.local_count)return false;a.locals[h.index]=value;a.local_kind[h.index]=kind;a.local_script[h.index]=origin;return true;}
            if(kind==K::ActorFieldWordReference&&origin==0x001c001au)return false;
            if(!s.actors->world||h.owner>=s.actors->states->size())return false;
            WordArenaAllocation allocation;WordArenaBuffer storage;const auto& world=*s.actors->world;
            if(h.owner<world.statics->size()){allocation=world.statics->at(h.owner).allocation;storage=world.statics->at(h.owner).storage;}
            else{const auto b=std::find_if(world.births->begin(),world.births->end(),[&](const auto& birth){return birth.runtime_id()==h.owner;});if(b==world.births->end())return false;allocation=NativeDynamicActorMembershipAccess::allocation(*b);storage=NativeDynamicActorMembershipAccess::storage(*b);}
            std::string error;if(!store_native_trigger_counter(*world.profile,*s.actors->pools,*s.arena,allocation,storage,h.index,bits,error))return false;
            auto& st=s.actors->states->at(h.owner);st.state.locals[h.index]=value;st.state.local_kind[h.index]=kind;st.state.local_script[h.index]=origin;st.revision=s.actors->sequence;return true;
        }
        if(targetKind==K::ActorFieldWordReference){
            if(targetOrigin==0x001c001au){if(token!=1)return false;std::memcpy(&a.field_a4,&bits,4);a.field_a4_known=true;return true;}
            if(!s.actors||!s.actors->bank)return false;
            NativeActorReferenceResolver r{s.actors->world,s.actors->bank};std::uint32_t address=0;if(!NativeActorReferenceResolver::encode_field(&r,token,targetOrigin,address))return false;
            const auto& h=s.actors->bank->field_words[std::size_t(token)-1];return s.target(a,h.actor.slot,h.selector,bits,false);
        }
        if(targetKind==K::CanonicalSaveWordReference&&native_raw_save_word(token)&&targetOrigin==0){
            if(!s.save||!s.save->observed||!s.save->generation)return false;
            for(unsigned b=0;b<4;++b){s.save->primary[std::size_t(token)+b]=std::uint8_t(bits>>(8*b));s.save->primary_known[std::size_t(token)+b]=1;}
            return true;
        }
        if(!s.context)return false;
        if(targetKind==K::WordArenaBufferReference){const auto& w=s.context->word_arena;return w.store_value&&w.store_value(w.user,token,targetOrigin,value,kind,origin);}
        if(targetKind==K::SceneSharedWordReference&&hp1_native::gameplay::is_scene_shared_address(token)&&targetOrigin==0){const auto& w=*hp1_native::gameplay::scene_shared_service(*s.context,token);return w.store&&w.store(w.user,bits);}
        return false;
    }
};
}

#include "native-reference-word-read.h"
