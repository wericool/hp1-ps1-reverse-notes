#pragma once
#include <array>
#include "native-d9-prefix.h"
#include "actor_vm_snapshot.h"
#include "actor_vm_writeback.h"
namespace hp1native {
// Distinct from map constructor receipts; runtime IDs may exceed map actor count.
class NativeDynamicActorVmBinding {
    friend struct NativeDynamicActorMembershipAccess;
    bool ready_=false;
    std::uint32_t runtime_id_=0,scene_=0,locals_=0,slot_=0,slot_index_=0;
    std::uint64_t generation_=0,map_identity_=0,birth_sequence_=0,publication_revision_=0;
    ActorD9Descriptor descriptor_;
    WordArenaAllocation allocation_;
    WordArenaBuffer storage_;
public:
    const ActorScriptEntry& birth_entry()const noexcept{return descriptor_.entry;}
    bool ready()const noexcept{return ready_;}
    std::uint32_t runtime_id()const noexcept{return runtime_id_;}
    std::uint32_t slot()const noexcept{return slot_;}
    std::uint64_t birth_sequence()const noexcept{return birth_sequence_;}
    std::uint64_t publication_revision()const noexcept{return publication_revision_;}
    friend bool commit_native_dynamic_actor_vm(const WordArenaProfile&,const CastleHubLevelRecords&,const NativeDynamicActorVmBinding&,
        const NativeActorVmSnapshot&,const hp1_native::gameplay::ActorState&,const NativeActorVmWritebackCall&,
        OwnedActorPoolBootstrap&,OwnedWordArena&,NativeActorVmSnapshot&,std::string&);
    friend bool bind_native_dynamic_actor_vm(const WordArenaProfile&,const CastleHubLevelRecords&,std::uint32_t,std::uint32_t,
        const NativeD9PrefixReceipt&,const ActorD9Descriptor&,const OwnedActorPoolBootstrap&,const OwnedWordArena&,NativeDynamicActorVmBinding&,NativeActorVmSnapshot&,std::string&,std::uint64_t);
    friend bool snapshot_native_dynamic_actor_vm(const WordArenaProfile&,const CastleHubLevelRecords&,const NativeDynamicActorVmBinding&,
        const OwnedActorPoolBootstrap&,const OwnedWordArena&,NativeActorVmSnapshot&,std::string&);
};
inline std::uint64_t dynamic_scene_identity_full(const std::vector<std::uint8_t>& bytes){
    std::uint64_t h=14695981039346656037ULL;for(auto b:bytes)h=(h^b)*1099511628211ULL;return h;
}
// r607 item 102 (performance): the level image is immutable after load, yet services hashed the whole WAD (~1 MB, byte
// serial) on every dynamic actor commit / waypoint reference. Same FNV value; the full hash runs once per buffer, later
// calls on the same buffer re-check its size and a 257-point byte sample against the remembered one.
inline std::uint64_t dynamic_scene_identity(const std::vector<std::uint8_t>& bytes){
    struct Memo{const std::uint8_t* data=nullptr;std::size_t size=0;std::uint64_t hash=0;std::array<std::uint8_t,257> sample{};};
    thread_local Memo memo[4];thread_local unsigned next=0;
    const std::size_t n=bytes.size();
    const auto sampleAt=[&](std::size_t k){return std::size_t((unsigned long long)(n-1)*k/256);};
    if(n)for(const auto& m:memo)if(m.data==bytes.data()&&m.size==n){
        bool same=true;for(std::size_t k=0;k<=256&&same;++k)same=bytes[sampleAt(k)]==m.sample[k];
        if(same)return m.hash;
    }
    const auto h=dynamic_scene_identity_full(bytes);
    if(n){auto& m=memo[next];next=(next+1)%4;m.data=bytes.data();m.size=n;m.hash=h;for(std::size_t k=0;k<=256;++k)m.sample[k]=bytes[sampleAt(k)];}
    return h;
}
inline bool snapshot_native_dynamic_actor_vm(const WordArenaProfile& profile,const CastleHubLevelRecords& level,
    const NativeDynamicActorVmBinding& binding,const OwnedActorPoolBootstrap& pools,const OwnedWordArena& arena,NativeActorVmSnapshot& out,std::string& error){
    error.clear();const auto& ps=pools.snapshot();const auto& as=arena.snapshot();
    if(!binding.ready_||!binding.publication_revision_||binding.publication_revision_>ps.last_sequence||!ps.known||!as.known||binding.generation_!=ps.generation||ps.generation!=as.generation||
       binding.map_identity_!=ps.map_identity||dynamic_scene_identity(level.dpsx)!=binding.map_identity_||
       ps.normal.stride!=364||binding.slot_index_>=ps.normal.count||binding.slot_!=ps.normal.base+binding.slot_index_*364||
       binding.locals_>hp1_native::gameplay::max_locals||binding.runtime_id_<level.actors.size()){
        error="Dynamic VM binding/current scene/generation/slot differs";return false;
    }
    std::uint32_t diagnostic=0;
    if(!encode_word_arena_reference(profile,arena,binding.allocation_,binding.storage_,diagnostic,error))return false;
    const auto at=std::size_t(binding.slot_index_)*364;const auto& r=ps.normal;
    const auto read=[&](unsigned off,unsigned count,std::uint32_t& value){
        value=0;if(at>r.bytes.size()||off+count>r.bytes.size()-at||r.byte_known.size()!=r.bytes.size())return false;
        for(unsigned b=0;b<count;++b){if(!r.byte_known[at+off+b])return false;value|=std::uint32_t(r.bytes[at+off+b])<<(8*b);}return true;
    };
    const auto signedValue=[](std::uint32_t v){return v<=0x7fffffffu?std::int32_t(v):std::int32_t(std::int64_t(v)-0x100000000LL);};
    try{
        NativeActorVmSnapshot next;next.record_index=binding.runtime_id_;next.slot=binding.slot_;next.generation=binding.generation_;next.revision=ps.last_sequence;
        auto& state=next.state;state.local_count=binding.locals_;
        std::uint32_t pc=0,payload=0,stack=0,model=0,animation=0;
        if(!read(0,4,pc)||pc<binding.scene_||!read(8,4,payload)||payload!=binding.storage_.raw_coordinate()||
           !read(4,4,stack)||stack!=payload+state.local_count*4||!read(0xc8,4,model)||model||!read(0xcc,4,animation)||animation||
           resolve_actor_script_entry(level,pc-binding.scene_,next.entry)!=ActorInstantiationStatus::Ok||
           next.entry.script_index!=binding.descriptor_.entry.script_index||next.entry.word_offset!=binding.descriptor_.entry.word_offset){
            error="Dynamic VM newborn entry/payload/empty-stack/resources differ";return false;
        }
        // Initial snapshot only: subsequent execution uses the current typed VM cache.
        state.cursor=next.entry.word_offset;
        for(unsigned i=0;i<state.local_count;++i){std::uint32_t v=0;if(!read_word_arena_buffer(profile,arena,binding.storage_,i,v,error))return false;state.locals[i]=signedValue(v);}
        std::uint32_t value=0;
        if(!read(0x9c,4,state.flags)||!read(0xa0,4,state.flags_a0)||!read(0xac,2,value)){error="Dynamic VM flags/wait unknown";return false;}
        state.wait=std::uint16_t(value);
        for(unsigned i=0;i<3;++i){if(!read(0x34+i*4,4,value)){error="Dynamic VM position unknown";return false;}state.position_q12[i]=signedValue(value);}
        for(unsigned i=0;i<3;++i)for(unsigned b=0;b<4;++b){
            const auto angleAt=at+0x24+4*i+b;
            if(angleAt>=ps.normal.bytes.size()||ps.normal.byte_known.size()!=ps.normal.bytes.size()){error="VM angle extent unavailable";return false;}
            state.rotation_words[i]|=std::uint32_t(ps.normal.bytes[angleAt])<<(8*b);
            state.rotation_known[4*i+b]=ps.normal.byte_known[angleAt];
        }
        if(!read(0x14,4,state.waypoint_field_14)||!read(0x1c,4,state.link_field_1c)||!read(0xa4,4,value)){error="Dynamic VM waypoint/category unknown";return false;}
        state.field_a4=signedValue(value);
        if(!read(0xb0,4,value)){error="Dynamic VM B0 unknown";return false;}state.field_b0=signedValue(value);
        if(!read(0xb4,4,value)){error="Dynamic VM B4 unknown";return false;}state.field_b4=signedValue(value);
        if(!read(0xc2,2,value)){error="Dynamic VM progress slot unknown";return false;}state.progress_slot_c2=std::uint16_t(value);
        next.script_words=level.scripts.at(next.entry.script_index).words;next.known=true;out=std::move(next);return true;
    }catch(const std::exception& ex){error=ex.what();return false;}
}
// r607: runtime ids are NATIVE bookkeeping (monotonic, = VM state index; the original only has pool slots). The former bound
// actors+pool capacity was a policy guess that a long scene exhausts (M008: id 255 = 88+167); only a sanity cap remains.
inline bool bind_native_dynamic_actor_vm(const WordArenaProfile& profile,const CastleHubLevelRecords& level,std::uint32_t scene,
    std::uint32_t runtimeId,const NativeD9PrefixReceipt& birth,const ActorD9Descriptor& d,const OwnedActorPoolBootstrap& pools,
    const OwnedWordArena& arena,NativeDynamicActorVmBinding& out,NativeActorVmSnapshot& vm,std::string& error,std::uint64_t publication_revision=0){
    error.clear();const auto& ps=pools.snapshot();ActorD9Descriptor checked;
    if(out.ready_||!birth.known||!birth.returned||!birth.matrix_produced||(birth.next_source_pc!=(birth.placement==0?0x3e300u:birth.placement==2?0x3e3d8u:0x3e36cu))||
       birth.new_cursor_7b590!=birth.slot||birth.placement!=d.placement||runtimeId<level.actors.size()||runtimeId>=(1u<<24)||
       birth.allocation.generation!=ps.generation||!birth.allocation.sequence||
       (publication_revision&&publication_revision>ps.last_sequence)||
       decode_actor_spawn(level,d.source_script_index,d.instruction_word,d.entry.dpsx_offset,d.opcode,checked)!=ActorInstantiationStatus::Ok||
       d.local_count!=checked.local_count||d.trigger_count_raw!=checked.trigger_count_raw||d.parameter_count!=checked.parameter_count||
       birth.requested_words!=d.local_count+20+4*(d.trigger_count_raw&255u)+(d.collision_words_raw&0x3fffffffu)){
        error="Dynamic VM requires complete qualified birth and fresh runtime identity";
        error+=" ready="+std::to_string(out.ready_)+" known="+std::to_string(birth.known)+" returned="+std::to_string(birth.returned)+" matrix="+std::to_string(birth.matrix_produced)+
            " pc="+std::to_string(birth.next_source_pc)+" cursor_ok="+std::to_string(birth.new_cursor_7b590==birth.slot)+" runtime="+std::to_string(runtimeId)+" actors="+std::to_string(level.actors.size())+
            " count="+std::to_string(ps.normal.count)+" gen_ok="+std::to_string(birth.allocation.generation==ps.generation)+" seq="+std::to_string(birth.allocation.sequence)+
            " requested="+std::to_string(birth.requested_words)+" expect="+std::to_string(d.local_count+20+4*(d.trigger_count_raw&255u)+(d.collision_words_raw&0x3fffffffu));
        return false;
    }
    try{
        const auto& region=ps.normal;
        const auto rawRead=[&](std::uint32_t actor,unsigned off,unsigned width,std::uint32_t& value){
            value=0;if(actor<region.base||(actor-region.base)%364)return false;
            const auto at=std::size_t(actor-region.base);
            if(at>region.bytes.size()||off+width>region.bytes.size()-at||region.byte_known.size()!=region.bytes.size())return false;
            for(unsigned b=0;b<width;++b){if(!region.byte_known[at+off+b])return false;value|=std::uint32_t(region.bytes[at+off+b])<<(8*b);}return true;
        };
        std::uint32_t parentNext=0,previous=0,following=0,triggerBase=0,triggerCount=0;
        // r607 item 101: the list words depend on the placement (native-spawn-list.h, source 34C18..34CF4). 1 (D9): after the
        // parent. 2 (0x1E8): appended, child+C = 0 and child+10 = old tail (tail+C = child) or the child is the new head of an
        // empty list. 0 (0x93): child is the new head, child+C = old head (whose +10 = child); child+10 is not written.
        bool listOk=false;
        if(birth.placement==1){
            // r607 item 209: a special parent (200-byte pool) links the child into the special list.
            const auto parentRead=[&](unsigned off,std::uint32_t& value){
                if(!birth.parent_special)return rawRead(birth.parent,off,4,value);
                const auto& sp=ps.special;value=0;if(birth.parent<sp.base||(birth.parent-sp.base)%200||std::uint64_t(birth.parent-sp.base)+200>sp.bytes.size()||sp.byte_known.size()!=sp.bytes.size())return false;
                const auto at=std::size_t(birth.parent-sp.base);for(unsigned b=0;b<4;++b){if(!sp.byte_known[at+off+b])return false;value|=std::uint32_t(sp.bytes[at+off+b])<<(8*b);}return true;};
            listOk=parentRead(0xc,parentNext)&&parentNext==birth.slot&&rawRead(birth.slot,0x10,4,previous)&&previous==birth.parent&&
                rawRead(birth.slot,0xc,4,following)&&following!=birth.slot&&following!=birth.parent;
        }else if(birth.placement==2){
            listOk=rawRead(birth.slot,0xc,4,following)&&following==0&&
                ((ps.shared_words[10][1]==birth.slot)||(rawRead(birth.slot,0x10,4,previous)&&previous&&previous!=birth.slot&&
                 rawRead(previous,0xc,4,parentNext)&&parentNext==birth.slot));
        }else if(birth.placement==0){
            listOk=ps.shared_words[10][1]==birth.slot&&rawRead(birth.slot,0xc,4,following)&&following!=birth.slot;
        }
        if(!listOk||
           !rawRead(birth.slot,0xa8,4,triggerBase)||triggerBase!=birth.storage.raw_coordinate()+4*(d.local_count+20)||
           !rawRead(birth.slot,0xae,1,triggerCount)||triggerCount!=(d.trigger_count_raw&255u)){
            error="Dynamic VM completed birth list/trigger binding differs";
            error+=" placement="+std::to_string(birth.placement)+" parent="+std::to_string(birth.parent)+" slot="+std::to_string(birth.slot)+" parent_next="+std::to_string(parentNext)+
                " previous="+std::to_string(previous)+" following="+std::to_string(following)+" trigger_base="+std::to_string(triggerBase)+" expect_base="+
                std::to_string(birth.storage.raw_coordinate()+4*(d.local_count+20))+" trigger_count="+std::to_string(triggerCount)+" expect_count="+std::to_string(d.trigger_count_raw&255u);
            return false;
        }
        if(following){std::uint32_t successorPrevious=0;
            // r607 item 209: in the special list the successor may be a special (200-byte) actor.
            const auto& sp=ps.special;bool read=false;
            if(birth.parent_special&&following>=sp.base&&(following-sp.base)%200==0&&std::uint64_t(following-sp.base)+200<=sp.bytes.size()&&sp.byte_known.size()==sp.bytes.size()){
                const auto at=std::size_t(following-sp.base);read=true;for(unsigned b=0;b<4;++b){if(!sp.byte_known[at+0x10+b]){read=false;break;}successorPrevious|=std::uint32_t(sp.bytes[at+0x10+b])<<(8*b);}
            }else read=rawRead(following,0x10,4,successorPrevious);
            if(!read||successorPrevious!=birth.slot){error="Dynamic VM successor link differs";return false;}
        }
        for(unsigned field=0;field<18;++field){std::uint32_t value=0;
            if(!rawRead(birth.slot,0x64+field,1,value)){error="Dynamic VM matrix completion bytes unknown";return false;}
        }
        for(unsigned field=0;field<12;++field){std::uint32_t value=0;
            if(!rawRead(birth.slot,0x78+field,1,value)){error="Dynamic VM matrix translation unknown";return false;}
        }
        NativeDynamicActorVmBinding next;next.ready_=true;next.runtime_id_=runtimeId;next.scene_=scene;next.locals_=d.local_count;
        next.slot_=birth.slot;next.slot_index_=birth.slot_index;next.generation_=ps.generation;next.map_identity_=ps.map_identity;
        next.birth_sequence_=birth.allocation.sequence;next.publication_revision_=publication_revision?publication_revision:ps.last_sequence;next.descriptor_=checked;next.allocation_=birth.allocation;next.storage_=birth.storage;
        NativeActorVmSnapshot initial;
        if(!snapshot_native_dynamic_actor_vm(profile,level,next,pools,arena,initial,error))return false;
        vm=std::move(initial);out=next;return true;
    }catch(const std::exception& ex){error=ex.what();return false;}
}
}
