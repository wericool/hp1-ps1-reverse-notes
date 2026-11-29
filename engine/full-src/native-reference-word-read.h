#pragma once
namespace hp1native {
// This header is included from native-raw-word-store.h after its owner/encoder declaration.
inline bool QuantumRawWordStore::read_word(const hp1_native::gameplay::ActorState& executing,hp1_native::gameplay::Globals& g,std::int32_t token,hp1_native::gameplay::ValueKind kind,std::uint32_t origin,std::uint32_t& out){
    using K=hp1_native::gameplay::ValueKind;
    if(kind==K::GlobalWordReference){
        if(!globals||!globals->ready(g))return false;
        GlobalWordReferenceResolver r{globals->bank,globals->world_generation};std::uint32_t index=0;
        return r.index(token,origin,index)&&raw(g.values[index],g.value_kind[index],g.value_origin[index],out);
    }
    if(kind==K::ActorLocalReference){
        if(!locals||!locals->world||!locals->references||!actors||!actors->states)return false;
        NativeLocalReferenceResolver r{locals->world,locals->references};std::uint32_t address=0;
        if(!NativeLocalReferenceResolver::encode(&r,token,origin,address))return false;
        const auto& h=locals->references->handles[std::size_t(token)-1];
        if(h.owner>=actors->states->size())return false;
        const auto& owner=actors->states->at(h.owner);const auto& state=h.owner==locals->owner?executing:owner.state;
        if(h.index>=state.local_count)return false;
        const auto k=state.local_kind[h.index];const auto o=state.local_script[h.index];const auto v=state.locals[h.index];
        // A legacy ownA4 marker in another actor's local means THAT actor's address.
        if(k==K::ActorFieldWordReference&&o==0x001c001au){if(v!=1||h.slot>UINT32_MAX-0xa4)return false;out=h.slot+0xa4;return true;}
        if(k==K::ScriptReturn){
            if(!references||v<0||std::size_t(v)>owner.script_words.size()||owner.entry.dpsx_offset<4ull*owner.entry.word_offset)return false;
            const auto base=std::uint64_t(owner.entry.dpsx_offset)-4ull*owner.entry.word_offset;
            const auto offset=base+4ull*std::uint32_t(v);
            if(base!=o||offset>UINT32_MAX||references->scene_references.owner>UINT32_MAX)return false;
            return references->scene_references.encode(std::int32_t(std::uint32_t(offset)),std::uint32_t(references->scene_references.owner),out);
        }
        return raw(v,k,o,out);
    }
    if(kind==K::ActorFieldWordReference){
        if(origin==0x001c001au){if(token!=1||!executing.field_a4_known)return false;out=std::uint32_t(executing.field_a4);return true;}
        if(!actors||!actors->world||!actors->bank||!actors->pools)return false;
        NativeActorReferenceResolver r{actors->world,actors->bank};std::uint32_t address=0;
        if(!NativeActorReferenceResolver::encode_field(&r,token,origin,address))return false;
        const auto& h=actors->bank->field_words[std::size_t(token)-1];
        if(h.actor.slot==actors->caller){
            if(h.selector<=3){out=std::uint32_t(executing.position_q12[h.selector-1]);return true;}
            if(h.selector<=6){const auto axis=h.selector-4;for(unsigned b=0;b<4;++b)if(!executing.rotation_known[4*axis+b])return false;out=executing.rotation_words[axis];return true;}
            if(h.selector==26){if(!executing.field_a4_known)return false;out=std::uint32_t(executing.field_a4);return true;}
        }
        const auto& pool=actors->pools->snapshot().normal;
        if(address<pool.base||!callback_bytes_known(pool.bytes,pool.byte_known,std::size_t(address-pool.base),4))return false;
        out=callback_read(pool.bytes,address-pool.base,4);return true;
    }
    if(kind==K::CanonicalSaveWordReference){
        if(origin||!native_raw_save_word(token)||!save||!save->observed||!save->generation)return false;
        std::uint32_t value=0;for(unsigned b=0;b<4;++b){if(!save->primary_known[std::size_t(token)+b])return false;value|=std::uint32_t(save->primary[std::size_t(token)+b])<<(8*b);}
        out=value;return true;
    }
    if(!context)return false;
    if(kind==K::SceneSharedWordReference&&origin==0&&hp1_native::gameplay::is_scene_shared_address(token)){
        const auto& service=*hp1_native::gameplay::scene_shared_service(*context,token);std::int32_t value=0;
        if(!service.read||!service.read(service.user,value))return false;
        out=std::uint32_t(value);return true;
    }
    if(kind==K::WordArenaBufferReference){
        const auto& service=context->word_arena;std::int32_t value=0;K k=K::Integer;std::uint32_t o=0;
        return service.read_value&&service.read_value(service.user,token,origin,value,k,o)&&raw(value,k,o,out);
    }
    if(kind==K::SceneReference){
        std::uint32_t address=0;
        if(!context->scene_references.encode(token,origin,address)||std::uint32_t(token)<code.dpsx_byte_offset)return false;
        const auto delta=std::uint32_t(token)-code.dpsx_byte_offset;
        if((delta&3)||delta/4>=code.count)return false;
        return script_word(delta/4,code.words[delta/4],out);
    }
    // Other native address domains need their own qualified word owner, never an integer-RAM fallback.
    return false;
}
inline bool QuantumRawWordStore::script_word(std::uint32_t index,std::uint32_t fallback,std::uint32_t& out){
    if(!context){out=fallback;return true;}
    const auto& service=context->script_word_store42;
    if(service.kind){hp1_native::gameplay::ValueKind k=hp1_native::gameplay::ValueKind::Integer;std::uint32_t origin=0,value=0;
        if(!service.kind(service.user,index,k,origin,value))return false;
        std::int32_t signedValue=0;std::memcpy(&signedValue,&value,4);return raw(signedValue,k,origin,out);
    }
    if(service.read)return service.read(service.user,index,out);
    out=fallback;return true;
}
inline bool QuantumRawWordStore::literal_minus_word(void* p,const hp1_native::gameplay::ActorState& a,hp1_native::gameplay::Globals& g,std::int32_t token,hp1_native::gameplay::ValueKind kind,std::uint32_t origin,std::uint32_t index,std::uint32_t literal,std::uint32_t& out){
    if(!p)return false;
    auto& s=*static_cast<QuantumRawWordStore*>(p);std::uint32_t value=0,current=0;
    if(!s.read_word(a,g,token,kind,origin,value)||!s.script_word(index,literal,current))return false;
    out=current-value;return true;
}
}
