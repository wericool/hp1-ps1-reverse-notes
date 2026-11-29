#include "native-trigger-store.h"
#include "actor_pool_bootstrap.h"
#include "actor_vm_writeback.h"
#include "native-dynamic-actor-vm.h"
#include <algorithm>
#include <limits>
#include <new>
#include <type_traits>
namespace hp1native {
struct ActorPoolBootstrapAccess {
    static std::uint64_t identity(const OwnedWordArena& arena){return arena.identity_;}
    static bool ready(const ActorPoolBootstrapProfile& p){return p.ready_;}
    static auto words(const ActorPoolBootstrapProfile& p){return p.words_;}
    static auto normal(const ActorPoolBootstrapProfile& p){return p.normal_;}
    static auto special(const ActorPoolBootstrapProfile& p){return p.special_;}
    static auto identity(const ActorPoolBootstrapProfile& p){return p.map_identity_;}
    static const auto& arena(const ActorPoolBootstrapProfile& p){return p.arena_;}
    static const auto& heap(const ActorPoolBootstrapProfile& p){return p.heap_;}
    static const auto& globals(const ActorPoolBootstrapProfile& p){return p.globals_;}
    static auto& state(OwnedActorPoolBootstrap& p){return p.state_;}
    static auto& state(OwnedWordArena& a){return a.state_;}
    static bool owns(const OwnedActorPoolBootstrap& p,const OwnedWordArena& a){return p.arena_identity_&&p.arena_identity_==a.identity_;}
    static void bind(OwnedActorPoolBootstrap& p,const OwnedWordArena& arena){p.arena_identity_=arena.identity_;}
};
namespace {
bool fail(std::string& e,const char* s){e=s;return false;}
std::uint32_t u32(const std::uint8_t* p){return std::uint32_t(p[0])|(std::uint32_t(p[1])<<8)|(std::uint32_t(p[2])<<16)|(std::uint32_t(p[3])<<24);}
struct Store {unsigned offset,width;std::uint32_t value;};
constexpr std::array<Store,13> special_stores{{
    {0xB0,4,0x1000},{0,4,0},{4,4,0},{0x9C,4,0},{0xA0,4,0},{0xC,4,0},{0x10,4,0},
    {0x14,4,0},{0x18,4,0},{0x1C,4,0},{0xB4,4,0x8000},{0xB8,4,0},{0xBC,4,0}}};
constexpr std::array<Store,23> normal_extra{{
    {0x157,1,0xFF},{0x156,1,0xFF},{0x9C,4,0},{0xA0,4,0},{0xD8,4,0},{0xC8,4,0},
    {0x138,4,0},{0x140,2,0x1000},{0x13C,4,0},{0x144,4,0},{0x15B,1,0},{0xD4,2,0x1000},
    {0xD2,2,0x1000},{0xD0,2,0x1000},{0xE4,4,0},{0x116,2,0},{0x118,4,0},{0x120,2,0},
    {0x11E,2,0},{0x11C,2,0},{0x122,2,0x400},{0x15C,4,0},{0x154,1,0}}};
void put(ActorPoolRegion& region,std::size_t at,unsigned width,std::uint32_t value){
    for(unsigned j=0;j<width;++j){region.bytes[at+j]=std::uint8_t(value>>(8*j));region.byte_known[at+j]=1;}
}
bool materialize(ActorPoolRegion& out,std::uint32_t base,std::uint32_t count,std::uint32_t stride){
    const auto bytes=std::uint64_t(count)*stride;
    const auto physical=base&0x1FFFFFFFu,segment=base&0xE0000000u;
    if((base&3)||(segment!=0&&segment!=0x80000000u&&segment!=0xA0000000u)||
        physical<0x88744||physical>0x200000||bytes>0x200000-physical){return false;}
    out.base=base;out.count=count;out.stride=stride;
    out.bytes.resize(std::size_t(bytes));out.byte_known.resize(std::size_t(bytes));return true;
}
void reset_slots(ActorPoolRegion& region,bool normal,std::uint32_t& head){
    head=0;
    for(std::uint32_t i=0;i<region.count;++i){
        const auto at=std::size_t(i)*region.stride;
        for(const auto& s:special_stores){put(region,at+s.offset,s.width,s.value);}
        if(normal){for(const auto& s:normal_extra){put(region,at+s.offset,s.width,s.value);}}
        put(region,at+0xC,4,head);head=region.base+i*region.stride;
    }
}
}
bool prepare_actor_pool_bootstrap(const std::filesystem::path& path,const CastleHubLevelRecords& level,
    ActorPoolBootstrapProfile& out,std::string& error){
    error.clear();try{
        // Rewalk the source WAD with the structural parser. Public cached
        // model ranges cannot establish187A4's actual cursor by themselves.
        CastleHubLevelRecords actual;LevelRecordsError failure;
        if(load_castle_hub_records(level.source,actual,&failure)!=LevelRecordsStatus::Ok||
            actual.dpsx!=level.dpsx||actual.map_offset!=level.map_offset||actual.level_offset!=level.level_offset||
            actual.raw_map_header!=level.raw_map_header||actual.local_pool_kib!=level.local_pool_kib||actual.max_actors!=level.max_actors){
            return fail(error,"Actor pool structural source/cache binding differs");}
        if(level.map_offset>level.dpsx.size()||level.raw_map_header.size()>level.dpsx.size()-level.map_offset||
            !std::equal(level.raw_map_header.begin(),level.raw_map_header.end(),level.dpsx.begin()+level.map_offset)){
            return fail(error,"Actor pool own raw map header differs");}
        // The source pool count follows the terrain model payloads. Bound its
        // published value to actual bytes, not a legacy KiB field name.
        std::uint64_t pool_offset=std::uint64_t(actual.level_offset)+4+actual.terrain_models.size()*104ULL;
        for(const auto& model:actual.terrain_models){pool_offset=std::max(pool_offset,std::uint64_t(model.data.offset)+model.data.size);}
        if(pool_offset>actual.dpsx.size()||4>actual.dpsx.size()-pool_offset||
            u32(actual.dpsx.data()+pool_offset)!=actual.local_pool_kib){return fail(error,"Actor pool raw word-count producer differs");}
        ActorPoolBootstrapProfile next;
        if(!prepare_word_arena(path,next.arena_,error)||!prepare_front_end_heap(path,next.heap_,error)||
            !prepare_level_globals_reset(path,next.globals_,error)){return false;}
        next.words_=level.local_pool_kib<<10;
        const auto* h=level.raw_map_header.data();next.normal_=std::uint32_t(h[8])|(std::uint32_t(h[9])<<8);
        if(next.normal_!=level.max_actors){return fail(error,"Actor pool own normal count differs");}
        next.special_=u32(h+0x34);
        next.map_identity_=14695981039346656037ULL;
        for(auto byte:level.dpsx){next.map_identity_=(next.map_identity_^byte)*1099511628211ULL;}
        next.ready_=true;out=next;return true;
    }catch(const std::bad_alloc&){return fail(error,"Actor pool profile host allocation refused");}
}
bool execute_actor_pool_bootstrap(const ActorPoolBootstrapProfile& profile,const ActorPoolBootstrapCall& call,
    OwnedFrontEndHeap& heap,OwnedWordArena& arena,OwnedActorPoolBootstrap& pools,std::string& error){
    error.clear();const auto& old=pools.snapshot();
    if(!ActorPoolBootstrapAccess::ready(profile)||!call.observed||!call.word_count_publication_observed||call.source_address!=0x36CDC||
        call.published_words!=ActorPoolBootstrapAccess::words(profile)||!call.generation||call.generation<=old.generation||
        !call.sequence||call.sequence<=old.last_sequence||call.sequence>std::numeric_limits<std::uint64_t>::max()-3||
        !heap.snapshot().known||call.heap_generation!=heap.snapshot().generation){return fail(error,"Actor pool source/publication/generation/order unavailable");}
    const auto n=ActorPoolBootstrapAccess::normal(profile),s=ActorPoolBootstrapAccess::special(profile);
    const auto auxiliary_count=2*n+(n>>1);
    const auto record_bytes=std::uint64_t(n)*364+std::uint64_t(s)*200+std::uint64_t(auxiliary_count)*8;
    if(!call.max_record_bytes||record_bytes>call.max_record_bytes||record_bytes>0x200000){return fail(error,"Actor pool explicit native record budget refused");}
    try{
        auto next_heap=heap;auto next_arena=arena;ActorPoolBootstrapSnapshot next;
        next.known=true;next.generation=call.generation;next.heap_generation=call.heap_generation;
        next.map_identity=ActorPoolBootstrapAccess::identity(profile);
        constexpr std::array<std::uint32_t,14> prologue{{0x78A18,0x7D3FC,0x7D3F8,0x7B5B4,0x78A1C,0x78A20,0x78A28,
            0x78A24,0x78A2C,0x78A30,0x78A34,0x78A38,0x78A3C,0x78A40}};
        for(unsigned i=0;i<prologue.size();++i){next.shared_words[i]={prologue[i],0};}
        WordArenaHeapInitializeCall constructor;constructor.observed=true;constructor.source_address=0x429A0;
        constructor.words=call.published_words;constructor.generation=call.generation;
        constructor.heap_generation=call.heap_generation;constructor.sequence=call.sequence;
        std::uint32_t diagnostic=0;
        if(!initialize_word_arena_from_heap(ActorPoolBootstrapAccess::arena(profile),ActorPoolBootstrapAccess::heap(profile),
            constructor,next_heap,next_arena,diagnostic,error)){return false;}
        const auto allocate=[&](std::uint32_t count,std::uint32_t stride,std::uint64_t sequence,ActorPoolRegion& region){
            FrontEndHeapCall c;c.observed=true;c.source_address=0x107D4;c.argument=count*stride;
            c.generation=call.heap_generation;c.sequence=sequence;FrontEndHeapResult result;
            if(!execute_front_end_heap(ActorPoolBootstrapAccess::heap(profile),c,next_heap,result,error)){return false;}
            if(!materialize(region,result.value,count,stride)){return fail(error,"Actor pool modern physical backing refused");}return true;
        };
        if(!allocate(n,364,call.sequence+1,next.normal)||!allocate(s,200,call.sequence+2,next.special)||
            !allocate(auxiliary_count,8,call.sequence+3,next.auxiliary)){return false;}
        next.auxiliary_cursor=0; //Original36E00 shared7BA60 reset.
        reset_slots(next.normal,true,next.normal_free_head);reset_slots(next.special,false,next.special_free_head);
        next.shared_words[11][1]=next.normal_free_head;next.shared_words[13][1]=next.special_free_head;
        next.last_sequence=call.sequence+3;next.heap_frontier=next_heap.snapshot().frontier;
        next.next_source_address=0x36E88;
        heap=std::move(next_heap);arena=std::move(next_arena);ActorPoolBootstrapAccess::state(pools)=std::move(next);
        ActorPoolBootstrapAccess::bind(pools,arena);return true;
    }catch(const std::bad_alloc&){return fail(error,"Actor pool transaction host allocation refused");}
}
bool execute_actor_pool_globals_reset(const ActorPoolBootstrapProfile& profile,const ActorPoolGlobalsResetCall& call,
    OwnedActorPoolBootstrap& pools,hp1_native::gameplay::Globals& globals,LevelGlobalsContext& context,std::string& error){
    error.clear();const auto& old=pools.snapshot();
    if(!ActorPoolBootstrapAccess::ready(profile)||!call.observed||!call.saved_episode_observed||
        call.source_address!=0x36E88||!old.known||!call.generation||call.generation!=old.generation||
        old.map_identity!=ActorPoolBootstrapAccess::identity(profile)||old.next_source_address!=0x36E88||
        old.globals_reset_sequence||!call.sequence||call.sequence<=old.last_sequence||context.ready||call.saved_episode>255){
        return fail(error,"Actor pool globals source/phase/map/generation/order/context unavailable");}
    auto next_globals=globals;auto next_context=context;
    if(!initialize_level_globals(ActorPoolBootstrapAccess::globals(profile),call.saved_episode,
        next_globals,next_context,error)){return false;}
    // No allocation or record copy is necessary: all three writes below are
    // nonthrowing. The private phase is the receipt for the next static pass.
    globals=next_globals;context=next_context;
    auto& next=ActorPoolBootstrapAccess::state(pools);
    next.globals_reset_sequence=call.sequence;next.last_sequence=call.sequence;
    next.next_source_address=0x36E90;return true;
}
void invalidate_actor_pool_bootstrap(OwnedActorPoolBootstrap& pools) noexcept{ActorPoolBootstrapAccess::state(pools).known=false;}
}

namespace hp1native {
namespace {
struct ActorVmStorageReceipt {
    std::uint64_t generation=0,map_identity=0;
    std::uint32_t record_index=0,slot=0,slot_index=0,locals=0;
    WordArenaBuffer storage;
    bool special=false;
};
bool commit_actor_vm_storage(const WordArenaProfile& profile,const CastleHubLevelRecords& level,
    std::uint32_t scene,const ActorVmStorageReceipt& receipt,const NativeActorVmSnapshot& before,
    const hp1_native::gameplay::ActorState& after,const NativeActorVmWritebackCall& call,
    OwnedActorPoolBootstrap& pools,OwnedWordArena& arena,NativeActorVmSnapshot& out,std::string& error){
    error.clear();const auto& ps=pools.snapshot();const auto& as=arena.snapshot();const auto& old=before.state;
    const auto& region=receipt.special?ps.special:ps.normal;const unsigned stride=receipt.special?200u:364u;
    if(!before.known||!ps.known||!as.known||
       !ActorPoolBootstrapAccess::owns(pools,arena)||receipt.map_identity!=ps.map_identity||
       before.record_index!=receipt.record_index||before.slot!=receipt.slot||before.generation!=ps.generation||
       receipt.generation!=ps.generation||as.generation!=ps.generation||
       receipt.slot_index>=region.count||region.stride!=stride||before.slot!=region.base+receipt.slot_index*stride||
       before.entry.script_index>=level.scripts.size()||
       !call.sequence||call.sequence<=ps.last_sequence||call.sequence<=as.last_sequence||
       old.local_count!=after.local_count||old.local_count!=receipt.locals||
       old.local_count>hp1_native::gameplay::max_locals||old.stack_size>20||after.stack_size>20||call.stack_written>>20){
        error="Actor VM writeback live slot/allocation/order/extent unavailable";return false;
    }
    if(before.special!=receipt.special||old.normal_tail_present==receipt.special||after.normal_tail_present!=old.normal_tail_present||
       (receipt.special&&(old.model_reference.present||old.animation_reference.present||after.model_reference.present||after.animation_reference.present))||
       (old.field_a4_known&&!after.field_a4_known)||(!after.field_a4_known&&after.field_a4!=old.field_a4)||
       (old.debug_name_bound&&!after.debug_name_bound)){
        error="Actor VM pool kind/absent tail/field knowledge differs";return false;
    }
    const auto& script=level.scripts[before.entry.script_index];
    if(before.script_words!=script.words||old.cursor>script.words.size()||after.cursor>script.words.size()||before.entry.word_offset!=old.cursor||before.entry.dpsx_offset!=std::uint64_t(script.payload.offset)+4ULL*old.cursor){
        error="Actor VM writeback source script/cursor differs words_same="+std::to_string(before.script_words==script.words)+" old_cursor="+std::to_string(old.cursor)+" after_cursor="+std::to_string(after.cursor)+" size="+std::to_string(script.words.size())+" entry_word="+std::to_string(before.entry.word_offset)+" entry_dpsx="+std::to_string(before.entry.dpsx_offset)+" record="+std::to_string(before.record_index);return false;
    }
    std::uint32_t first=0;
    if(!read_word_arena_buffer(profile,arena,receipt.storage,0,first,error))return false;
    const auto payload=receipt.storage.raw_coordinate();
    if(payload<as.base||std::uint64_t(payload-as.base)+4ULL*(old.local_count+20)>as.bytes.size()||as.byte_known.size()!=as.bytes.size()){
        error="Actor VM writeback arena storage extent unavailable";return false;
    }
    const auto at=std::size_t(receipt.slot_index)*stride,storage=std::size_t(payload-as.base);
    auto matches=[&](unsigned offset,unsigned width,std::uint32_t value){
        if(at+offset+width>region.bytes.size()||region.byte_known.size()!=region.bytes.size())return false;
        for(unsigned j=0;j<width;++j)if(!region.byte_known[at+offset+j]||region.bytes[at+offset+j]!=std::uint8_t(value>>(8*j)))return false;
        return true;
    };
    auto coordinate=[&](std::uint64_t offset,std::uint32_t& raw){
        if(offset+scene>UINT32_MAX||std::uint64_t(scene&0x1fffffffu)+offset>0x200000)return false;
        raw=scene+std::uint32_t(offset);return true;
    };
    auto code=[&](std::size_t word,std::uint32_t& raw){return coordinate(std::uint64_t(script.payload.offset)+4ULL*word,raw);};
    auto resource=[&](const hp1_native::gameplay::ActorResourceBinding& ref,std::uint32_t& raw){
        if(!ref.present){raw=0;return true;}
        return ref.dpsx_offset<level.dpsx.size()&&coordinate(ref.dpsx_offset,raw);
    };
    ActorResourceReference checked;ActorInstantiationError resourceError;
    if((after.model_reference.present&&resolve_actor_resource_reference(level,ActorResourceReference::Kind::Model,after.model_reference.dpsx_offset,checked,&resourceError)!=ActorInstantiationStatus::Ok)||
       (after.animation_reference.present&&resolve_actor_resource_reference(level,ActorResourceReference::Kind::Model/* r607 item 192: +CC is the far (LOD) MODEL: 0x1F8E4 draws it by camera distance, 0x205C0 skips the clip for it; all 20 B1 operands of 0x1E4 over every WAD are model headers */,after.animation_reference.dpsx_offset,checked,&resourceError)!=ActorInstantiationStatus::Ok)){
        error="Actor VM writeback resource reference unresolved (record "+std::to_string(before.record_index)+" script "+std::to_string(before.entry.script_index)+" cursor "+std::to_string(after.cursor)+" model "+(after.model_reference.present?std::to_string(after.model_reference.dpsx_offset):std::string("-"))+" animation "+(after.animation_reference.present?std::to_string(after.animation_reference.dpsx_offset):std::string("-"))+")";return false;
    }
    auto encode=[&](std::int32_t value,hp1_native::gameplay::ValueKind kind,std::uint32_t origin,std::uint32_t& raw){
        if(kind==hp1_native::gameplay::ValueKind::Integer){raw=std::uint32_t(value);return true;}
        if(kind==hp1_native::gameplay::ValueKind::CounterEffectReference)return hp1_native::gameplay::encode_counter_reference(value,origin,raw);
        if(kind==hp1_native::gameplay::ValueKind::SceneReference){return call.scene_reference&&call.scene_reference(call.reference_user,value,origin,raw);}
        if(kind==hp1_native::gameplay::ValueKind::ActorLocalReference){return call.local_reference&&call.local_reference(call.reference_user,value,origin,raw);}
        if(kind==hp1_native::gameplay::ValueKind::GlobalWordReference){
            return call.global_word_reference&&call.global_word_reference(call.reference_user,value,origin,raw);
        }
        if(kind==hp1_native::gameplay::ValueKind::WordArenaBufferReference){
            return call.word_arena_reference&&call.word_arena_reference(call.reference_user,value,origin,raw);
        }
        if(kind==hp1_native::gameplay::ValueKind::WaypointReference){return call.waypoint_reference&&call.waypoint_reference(call.reference_user,value,origin,raw);}
        if(kind==hp1_native::gameplay::ValueKind::WaypointWordReference){return call.waypoint_word_reference&&call.waypoint_word_reference(call.reference_user,value,origin,raw);}

        if(kind==hp1_native::gameplay::ValueKind::ActorFieldWordReference&&origin==0x001c001au){
            // r607 item 148: 0x1C/26 pushes &self.A4 (token 1, never a bank lease). The original stack
            // cell holds the raw address actor+0xA4 of THIS actor; the slot is the committed one.
            if(value!=1||before.slot>UINT32_MAX-0xa4u)return false;
            raw=before.slot+0xa4u;return true;
        }
        if(kind==hp1_native::gameplay::ValueKind::ActorFieldWordReference){
            return call.actor_field_reference&&call.actor_field_reference(call.reference_user,value,origin,raw);
        }
        if(kind==hp1_native::gameplay::ValueKind::ActorReference){
            return call.actor_reference&&call.actor_reference(call.reference_user,value,origin,raw);
        }
        if(kind==hp1_native::gameplay::ValueKind::ParticleTemplateReference){
            return call.template_reference&&call.template_reference(call.reference_user,value,origin,raw);
        }
        if(kind==hp1_native::gameplay::ValueKind::CanonicalSaveWordReference){
            if((value!=0x3d8&&value!=0x3dc&&value!=0x3e4&&!(value>=0x3e8&&value<=0x3f4&&(value&3)==0))||origin!=0)return false;
            // Original82804 coordinate is a persisted diagnostic representation;
            // the native service operates on a bounded offset in this owner.
            raw=0x82420+std::uint32_t(value);return true;
        }
        if(kind==hp1_native::gameplay::ValueKind::SceneSharedWordReference){
            //3C560/137 returns this exact address. It is an opaque source
            // representation of the owned scene scalar, never a RAM dereference.
            if(!hp1_native::gameplay::is_scene_shared_address(value)||origin!=0)return false;
            raw=std::uint32_t(value);return true;
        }
        if(kind!=hp1_native::gameplay::ValueKind::ScriptReturn||origin!=script.payload.offset||value<0||std::size_t(value)>script.words.size())return false;
        return code(std::size_t(value),raw);
    };
    std::uint32_t oldCode=0,newCode=0,oldModel=0,newModel=0,oldAnim=0,newAnim=0;
    if(!code(old.cursor,oldCode)||!code(after.cursor,newCode)||
       !resource(old.model_reference,oldModel)||!resource(after.model_reference,newModel)||
       !resource(old.animation_reference,oldAnim)||!resource(after.animation_reference,newAnim)||
       !matches(0,4,oldCode)||!matches(8,4,payload)||!matches(4,4,payload+4*(old.local_count+old.stack_size))||
       !matches(0x9c,4,old.flags)||!matches(0xa0,4,old.flags_a0)||!matches(0xac,2,old.wait)||
       (!receipt.special&&(!matches(0xc8,4,oldModel)||!matches(0xcc,4,oldAnim)))||!matches(0x14,4,old.waypoint_field_14)||
       !matches(0x1c,4,old.link_field_1c)||(old.field_a4_known&&!matches(0xa4,4,std::uint32_t(old.field_a4)))||
       !matches(0xb0,4,std::uint32_t(old.field_b0))||!matches(0xb4,4,std::uint32_t(old.field_b4))||!matches(0xc2,2,old.progress_slot_c2)){
        error="Actor VM writeback mapped preimage/resource/cursor differs";return false;
    }
    std::uint32_t oldDebug=0,newDebug=0;
    if((old.debug_name_bound&&(!coordinate(std::uint64_t(script.payload.offset)+old.debug_name_offset,oldDebug)||!matches(0x20,4,oldDebug)))||
       (after.debug_name_bound&&(after.debug_name_offset>=std::uint64_t(script.words.size())*4||!coordinate(std::uint64_t(script.payload.offset)+after.debug_name_offset,newDebug)))){
        error="Actor VM CF name pointer preimage/source extent differs";return false;
    }
    for(unsigned i=0;i<3;++i)if(!matches(0x34+4*i,4,std::uint32_t(old.position_q12[i]))){error="Actor VM writeback position preimage differs";return false;}
    for(unsigned i=0;i<3;++i)for(unsigned b=0;b<4;++b){
        const auto angleAt=at+0x24+4*i+b;
        const auto oldByte=std::uint8_t(old.rotation_words[i]>>(8*b)),newByte=std::uint8_t(after.rotation_words[i]>>(8*b));
        if(angleAt>=region.bytes.size()||old.rotation_known[4*i+b]!=region.byte_known[angleAt]||
           oldByte!=region.bytes[angleAt]||after.rotation_known[4*i+b]>1||
           (((old.rotation_known[4*i+b]&&!after.rotation_known[4*i+b])||(!after.rotation_known[4*i+b]&&newByte!=oldByte))&&
            (!call.rotation_restore||!call.rotation_restore(call.restore_user,before.slot,before.generation,4*i+b,newByte,after.rotation_known[4*i+b])))){error="Actor VM angle preimage/knowledge differs";return false;}
    }
    std::vector<std::uint32_t> locals,stack;
    std::array<bool,20> stackWrites{};
    try{
        locals.resize(after.local_count);stack.resize(20);
        for(unsigned i=0;i<old.local_count+old.stack_size;++i){
            std::uint32_t raw=0,expected=0;
            const bool local=i<old.local_count;const auto index=local?i:i-old.local_count;
            if(!encode(local?old.locals[index]:old.stack[index],local?old.local_kind[index]:old.stack_kind[index],local?old.local_script[index]:old.stack_script[index],expected)||
               !read_word_arena_buffer(profile,arena,receipt.storage,i,raw,error)||raw!=expected){error="Actor VM writeback local/stack preimage or typed reference differs index="+std::to_string(i)+(local?" local":" stack")+" kind="+std::to_string(int(local?old.local_kind[index]:old.stack_kind[index]))+" value="+std::to_string(local?old.locals[index]:old.stack[index])+" origin="+std::to_string(local?old.local_script[index]:old.stack_script[index]);return false;}
        }
        for(unsigned i=0;i<after.local_count;++i)if(!encode(after.locals[i],after.local_kind[i],after.local_script[i],locals[i])){error="Actor VM writeback unsupported local reference";return false;}
        for(unsigned i=0;i<20;++i){
            // Source ASL pushes/replacements write their cell even when a later
            // operation pops it before this host transaction ends. ActorState
            // retains those final cell values/tags. Persist changed inactive
            // cells as well, making raw storage independent of host slicing.
            // Unchanged inactive references are historical data, not a fresh
            // capability use: do not re-encode a possibly retired old lease.
            stackWrites[i]=(call.stack_written&(1u<<i))||i<after.stack_size||after.stack[i]!=old.stack[i]||
                after.stack_kind[i]!=old.stack_kind[i]||after.stack_script[i]!=old.stack_script[i];
            if(stackWrites[i]&&!encode(after.stack[i],after.stack_kind[i],after.stack_script[i],stack[i])){
                error="Actor VM writeback unsupported changed stack reference record="+std::to_string(before.record_index)+
                    " slot="+std::to_string(i)+" active="+std::to_string(after.stack_size)+" kind="+std::to_string(unsigned(after.stack_kind[i]))+
                    " value="+std::to_string(after.stack[i])+" origin="+std::to_string(after.stack_script[i]);return false;
            }
        }
        auto result=before;result.state=after;result.entry.word_offset=std::uint32_t(after.cursor);result.entry.dpsx_offset=newCode-scene;
        static_assert(std::is_nothrow_move_assignable_v<NativeActorVmSnapshot>,"Prepared result publication must not throw");
        // All fallible source/preimage/lease/encoding checks and allocations
        // completed above, including the result's script vector copy. The
        // remaining tail only writes validated, already allocated spans and
        // noexcept-moves the prepared result. No callback or allocation follows
        // the first destination write; a second whole-owner clone is unnecessary.
        auto& target=ActorPoolBootstrapAccess::state(pools);auto& memory=ActorPoolBootstrapAccess::state(arena);
        auto& targetRegion=receipt.special?target.special:target.normal;
        auto putField=[&](unsigned offset,unsigned width,std::uint32_t value)noexcept{for(unsigned j=0;j<width;++j){targetRegion.bytes[at+offset+j]=std::uint8_t(value>>(8*j));targetRegion.byte_known[at+offset+j]=1;}};
        auto putWord=[&](unsigned index,std::uint32_t value)noexcept{for(unsigned j=0;j<4;++j){memory.bytes[storage+4*index+j]=std::uint8_t(value>>(8*j));memory.byte_known[storage+4*index+j]=1;}};
        putField(0,4,newCode);putField(4,4,payload+4*(after.local_count+after.stack_size));
        putField(0x9c,4,after.flags);putField(0xa0,4,after.flags_a0);putField(0xac,2,after.wait);
        if(!receipt.special){putField(0xc8,4,newModel);putField(0xcc,4,newAnim);}
        if(after.debug_name_bound){putField(0x20,4,newDebug);}putField(0x14,4,after.waypoint_field_14);putField(0x1c,4,after.link_field_1c);
        if(after.field_a4_known){putField(0xa4,4,std::uint32_t(after.field_a4));}putField(0xb0,4,std::uint32_t(after.field_b0));putField(0xb4,4,std::uint32_t(after.field_b4));putField(0xc2,2,after.progress_slot_c2);
        for(unsigned i=0;i<3;++i)putField(0x34+4*i,4,std::uint32_t(after.position_q12[i]));
        for(unsigned i=0;i<3;++i)for(unsigned b=0;b<4;++b){
            targetRegion.bytes[at+0x24+4*i+b]=std::uint8_t(after.rotation_words[i]>>(8*b));
            targetRegion.byte_known[at+0x24+4*i+b]=after.rotation_known[4*i+b];
        }
        // Raw pose stores do not write or invalidate the separate source
        // matrix cache.364E8 intentionally keeps that old cache when A0 skips
        // an invisible actor (and retains T for a NULL model). Its old bytes
        // remain known; stale source data is distinct from unknown memory.
        // Only actual cache producers change these bytes/masks. Rendering uses
        // the admitted A0 gate, so invisible stale poses never become a draw.
        for(unsigned i=0;i<locals.size();++i)putWord(i,locals[i]);
        for(unsigned i=0;i<stack.size();++i)if(stackWrites[i])putWord(unsigned(after.local_count)+i,stack[i]);
        target.last_sequence=memory.last_sequence=call.sequence;
        out=std::move(result);return true;
    }catch(const std::exception& ex){error=ex.what();return false;}
}
} // internal common storage writeback
bool store_native_trigger_words(const WordArenaProfile& profile,const OwnedActorPoolBootstrap& pools,OwnedWordArena& arena,
    const WordArenaAllocation& allocation,const WordArenaBuffer& storage,std::uint32_t word,const std::array<std::uint32_t,4>& values,std::string& error){
    std::uint32_t diagnostic=0;
    if(!ActorPoolBootstrapAccess::owns(pools,arena)||!encode_word_arena_reference(profile,arena,allocation,storage,diagnostic,error))return false;
    const auto payload=storage.raw_coordinate();
    auto& state=ActorPoolBootstrapAccess::state(arena);
    if(!state.known||word>storage.words()||storage.words()-word<4||payload<state.base||state.bytes.size()!=state.byte_known.size()){error="Trigger current allocation/extent unavailable";return false;}
    const auto at=std::uint64_t(payload-state.base)+std::uint64_t(word)*4;
    if(at>state.bytes.size()||16>state.bytes.size()-at){error="Trigger backing extent unavailable";return false;}
    for(unsigned i=0;i<4;++i)for(unsigned b=0;b<4;++b){state.bytes[std::size_t(at)+4*i+b]=std::uint8_t(values[i]>>(8*b));state.byte_known[std::size_t(at)+4*i+b]=1;}
    return true; //Outer quantum owns sequence/publication, not a fake40368 call.
}
bool store_native_trigger_counter(const WordArenaProfile& profile,const OwnedActorPoolBootstrap& pools,OwnedWordArena& arena,
    const WordArenaAllocation& allocation,const WordArenaBuffer& storage,std::uint32_t word,std::uint32_t value,std::string& error){
    std::uint32_t diagnostic=0;
    if(!ActorPoolBootstrapAccess::owns(pools,arena)||!encode_word_arena_reference(profile,arena,allocation,storage,diagnostic,error)){return false;}
    auto& state=ActorPoolBootstrapAccess::state(arena);const auto payload=storage.raw_coordinate();
    if(!state.known||word>=storage.words()||payload<state.base||state.bytes.size()!=state.byte_known.size()){error="Trigger counter allocation unavailable";return false;}
    const auto at=std::uint64_t(payload-state.base)+4ull*word;
    if(at>state.bytes.size()||4>state.bytes.size()-at){error="Trigger counter backing unavailable";return false;}
    for(unsigned b=0;b<4;++b){state.bytes[std::size_t(at)+b]=std::uint8_t(value>>(8*b));state.byte_known[std::size_t(at)+b]=1;}
    return true; //Source41AA8; outer quantum owns publication, no fake40368.
}
bool commit_native_actor_vm(const WordArenaProfile& profile,const CastleHubLevelRecords& level,std::uint32_t scene,
    const StaticActorPrefixSnapshot& receipt,const NativeActorVmSnapshot& before,const hp1_native::gameplay::ActorState& after,
    const NativeActorVmWritebackCall& call,OwnedActorPoolBootstrap& pools,OwnedWordArena& arena,NativeActorVmSnapshot& out,std::string& error){
    if(!receipt.known||receipt.pending||!receipt.list_completed||receipt.outcome!=StaticActorPrefixSnapshot::Outcome::Constructed||
       before.record_index>=level.actors.size()){
        error="Actor VM static map receipt/record unavailable";return false;
    }
    const ActorVmStorageReceipt storage{receipt.generation,receipt.map_identity,receipt.record_index,receipt.slot,receipt.slot_index,
        level.actors[before.record_index].locals&0xffffu,receipt.storage,receipt.special};
    return commit_actor_vm_storage(profile,level,scene,storage,before,after,call,pools,arena,out,error);
}
bool commit_native_dynamic_actor_vm(const WordArenaProfile& profile,const CastleHubLevelRecords& level,const NativeDynamicActorVmBinding& binding,
    const NativeActorVmSnapshot& before,const hp1_native::gameplay::ActorState& after,const NativeActorVmWritebackCall& call,
    OwnedActorPoolBootstrap& pools,OwnedWordArena& arena,NativeActorVmSnapshot& out,std::string& error){
    const auto& ps=pools.snapshot();std::uint32_t diagnostic=0;
    if(!binding.ready_||binding.runtime_id_<level.actors.size()||binding.runtime_id_!=before.record_index||
       binding.map_identity_!=dynamic_scene_identity(level.dpsx)||binding.generation_!=ps.generation||
       before.entry.script_index!=binding.descriptor_.entry.script_index||(!binding.publication_revision_||binding.publication_revision_>ps.last_sequence)||
       !encode_word_arena_reference(profile,arena,binding.allocation_,binding.storage_,diagnostic,error)){
        error="Actor VM dynamic birth/owner/source unavailable";return false;
    }
    const ActorVmStorageReceipt storage{binding.generation_,binding.map_identity_,binding.runtime_id_,binding.slot_,binding.slot_index_,
        binding.locals_,binding.storage_};
    if(!commit_actor_vm_storage(profile,level,binding.scene_,storage,before,after,call,pools,arena,out,error))return false;
    out.revision=call.sequence;return true;
}

}

namespace hp1native {
bool observe_native_pool_identity(const OwnedActorPoolBootstrap& pools,const OwnedWordArena& arena,std::uint64_t& out){
    if(!ActorPoolBootstrapAccess::owns(pools,arena)||!pools.snapshot().known||!arena.snapshot().known||
       pools.snapshot().generation!=arena.snapshot().generation)return false;
    const auto identity=ActorPoolBootstrapAccess::identity(arena);if(!identity)return false;out=identity;return true;
}
}
