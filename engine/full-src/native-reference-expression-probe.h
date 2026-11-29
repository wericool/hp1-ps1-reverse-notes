#pragma once
#include "native-raw-word-store.h"
namespace hp1native {
// Opt-in service integration on live allocation owners, with isolated pending-state/bank copies only.
inline bool verify_native_reference_expression_owners(const QuantumRawWordStore& bound,const hp1_native::gameplay::ActorState& executing,std::string& error){
    using K=hp1_native::gameplay::ValueKind;
    if(!bound.locals||!bound.locals->world||!bound.locals->references||!bound.actors||!bound.actors->bank||!bound.actors->states||!bound.globals||!bound.globals->globals||!executing.local_count){error="Reference expression owner probe missing actual world";return false;}
    const auto& world=*bound.locals->world;
    auto localBank=*bound.locals->references;auto actorBank=*bound.actors->bank;
    auto localService=*bound.locals;localService.references=&localBank;
    auto actorService=*bound.actors;actorService.bank=&actorBank;
    auto reader=bound;reader.locals=&localService;reader.actors=&actorService;
    auto pending=executing;pending.locals[0]=0x12345678;pending.local_kind[0]=K::Integer;pending.local_script[0]=0;
    pending.position_q12[0]=0x23456789;pending.rotation_words[0]=0xf1234567u;pending.rotation_known.fill(1);
    std::int32_t token=0;std::uint32_t origin=0,value=0;
    if(!QuantumLocalReferences::reference(&localService,pending,0,token,origin)||!reader.read_word(pending,*bound.globals->globals,token,K::ActorLocalReference,origin,value)||value!=0x12345678u){error="Reference expression own local lease/pending alias differs";return false;}
    QuantumActorFieldWords fields{&actorService};
    if(!QuantumActorFieldWords::self_reference(&fields,pending,1,token,origin)||!reader.read_word(pending,*bound.globals->globals,token,K::ActorFieldWordReference,origin,value)||value!=0x23456789u){error="Reference expression own pose lease/pending alias differs";return false;}
    if(!QuantumActorFieldWords::self_reference(&fields,pending,4,token,origin)||!reader.read_word(pending,*bound.globals->globals,token,K::ActorFieldWordReference,origin,value)||value!=0xf1234567u){error="Reference expression fullword rotation alias differs";return false;}
    pending.rotation_known[3]=0;value=777;
    if(reader.read_word(pending,*bound.globals->globals,token,K::ActorFieldWordReference,origin,value)||value!=777){error="Reference expression unknown rotation padding did not refuse";return false;}
    std::uint32_t foreign=UINT32_MAX;
    for(std::uint32_t i=0;i<bound.actors->states->size();++i){
        const auto& other=bound.actors->states->at(i);
        if(i==localService.owner||!other.known||other.special||!other.state.local_count||other.state.local_kind[0]!=K::Integer)continue;
        auto issuer=localService;issuer.owner=i;
        if(!QuantumLocalReferences::reference(&issuer,other.state,0,token,origin))continue;
        if(!reader.read_word(pending,*bound.globals->globals,token,K::ActorLocalReference,origin,value)||value!=std::uint32_t(other.state.locals[0])){error="Reference expression foreign local owner differs";return false;}
        if(!QuantumActorFieldWords::target_reference(&fields,other.slot,1,token,origin)){error="Reference expression foreign pose borrow failed";return false;}
        const auto& pool=world.pools->snapshot().normal;const auto at=std::size_t(other.slot-pool.base)+0x34;
        if(!callback_bytes_known(pool.bytes,pool.byte_known,at,4)){error="Reference expression foreign source pose unknown";return false;}
        if(!reader.read_word(pending,*bound.globals->globals,token,K::ActorFieldWordReference,origin,value)||value!=callback_read(pool.bytes,at,4)){error="Reference expression foreign pose owner differs";return false;}
        foreign=i;break;
    }
    if(foreign==UINT32_MAX){error="Reference expression foreign live allocation not found";return false;}
    std::cout<<"REFERENCE_OWNER_CHECK current="<<localService.owner<<" foreign="<<foreign<<" conditions=6 private_pending_and_banks=1 gameplay_writes=0\n";
    return true;
}
}
