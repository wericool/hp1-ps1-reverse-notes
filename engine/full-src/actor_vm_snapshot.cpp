#include "actor_vm_snapshot.h"
#include <limits>
namespace hp1native {
bool snapshot_constructed_actor_vm(const WordArenaProfile& profile,const CastleHubLevelRecords& level,
    std::uint32_t scene,const OwnedActorPoolBootstrap& pools,const OwnedWordArena& arena,
    const StaticActorPrefixSnapshot& receipt,NativeActorVmSnapshot& out,std::string& error){
    error.clear();const auto& ps=pools.snapshot();const auto& as=arena.snapshot();
    const auto& region=receipt.special?ps.special:ps.normal;const unsigned stride=receipt.special?200u:364u;
    if(!ps.known||!as.known||!receipt.known||receipt.pending||!receipt.list_completed||
       receipt.outcome!=StaticActorPrefixSnapshot::Outcome::Constructed||
       receipt.generation!=ps.generation||receipt.generation!=as.generation||receipt.map_identity!=ps.map_identity||
       receipt.record_index>=level.actors.size()||receipt.slot_index>=region.count||
       receipt.slot!=region.base+receipt.slot_index*region.stride||region.stride!=stride){
        error="VM snapshot requires actual constructed record/live generation";return false;
    }
    const auto& record=level.actors[receipt.record_index];const auto locals=record.locals&0xffffu;
    if(locals>hp1_native::gameplay::max_locals||record.parameters.size()>locals){
        error="VM snapshot local/parameter domain unsupported";return false;
    }
    const auto at=std::size_t(receipt.slot_index)*region.stride;
    auto read=[&](unsigned offset,unsigned width,std::uint32_t& value){
        value=0;
        if(at+offset+width>region.bytes.size()||region.byte_known.size()!=region.bytes.size())return false;
        for(unsigned j=0;j<width;++j){if(!region.byte_known[at+offset+j])return false;value|=std::uint32_t(region.bytes[at+offset+j])<<(8*j);}
        return true;
    };
    auto signed_word=[](std::uint32_t bits){return bits<=std::uint32_t(INT32_MAX)?std::int32_t(bits):std::int32_t(std::int64_t(bits)-0x100000000LL);};
    try{
        NativeActorVmSnapshot next;next.special=receipt.special;next.record_index=receipt.record_index;next.slot=receipt.slot;next.generation=receipt.generation;
        std::uint32_t entry=0,payload=0,stack=0,model=0,animation=0;
        if(!read(0,4,entry)||!read(8,4,payload)||!read(4,4,stack)||
           (!receipt.special&&(!read(0xc8,4,model)||!read(0xcc,4,animation)))||
           entry<scene||entry-scene!=record.entry_offset||payload!=receipt.storage.raw_coordinate()||
           stack!=payload+4*locals||model||animation){
            error="VM snapshot current entry/allocation/empty-stack/null-resource binding differs";return false;
        }
        ActorInstantiationError failure;
        if(resolve_actor_script_entry(level,entry-scene,next.entry,&failure)!=ActorInstantiationStatus::Ok){
            error="VM snapshot source entry unresolved";return false;
        }
        auto& state=next.state;state.normal_tail_present=!receipt.special;state.local_count=locals;state.cursor=next.entry.word_offset;
        for(unsigned i=0;i<locals;++i){std::uint32_t value=0;
            if(!read_word_arena_buffer(profile,arena,receipt.storage,i,value,error))return false;
            state.locals[i]=signed_word(value);
        }
        std::uint32_t value=0;
        if(!read(0x9c,4,state.flags)||!read(0xa0,4,state.flags_a0)||!read(0xac,2,value)){
            error="VM snapshot flags/wait unknown";return false;
        }
        state.wait=std::uint16_t(value);
        for(unsigned i=0;i<3;++i){if(!read(0x34+4*i,4,value)){error="VM snapshot position unknown";return false;}state.position_q12[i]=signed_word(value);}
        for(unsigned i=0;i<3;++i)for(unsigned b=0;b<4;++b){
            const auto angleAt=at+0x24+4*i+b;
            if(angleAt>=region.bytes.size()||region.byte_known.size()!=region.bytes.size()){error="VM angle extent unavailable";return false;}
            state.rotation_words[i]|=std::uint32_t(region.bytes[angleAt])<<(8*b);
            state.rotation_known[4*i+b]=region.byte_known[angleAt];
        }
        if(!read(0x14,4,state.waypoint_field_14)||!read(0x1c,4,state.link_field_1c)){
            error="VM snapshot waypoint/A4 unknown";return false;
        }
        state.field_a4_known=read(0xa4,4,value);
        if(!state.field_a4_known&&!receipt.special){error="Normal actor A4 preimage unknown";return false;}
        if(state.field_a4_known)state.field_a4=signed_word(value);
        if(!read(0xb0,4,value)){error="VM snapshot B0 unknown";return false;}state.field_b0=signed_word(value);
        if(!read(0xb4,4,value)){error="VM snapshot B4 unknown";return false;}state.field_b4=signed_word(value);
        if(!read(0xc2,2,value)){error="VM snapshot progress slot unknown";return false;}state.progress_slot_c2=std::uint16_t(value);
        next.script_words=level.scripts.at(next.entry.script_index).words;next.known=true;
        out=std::move(next);return true;
    }catch(const std::exception& ex){error=ex.what();return false;}
}
}
