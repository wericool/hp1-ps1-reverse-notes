#include "camera_service.h"
#include "actor_registry.h"
#include <cstring>
#include <limits>

namespace hp1native { namespace {
using Status=CameraServiceStatus;
using Producer=CameraServiceBindings::CameraWrite::Producer;
bool same(const ActorScriptEntry& a,const ActorScriptEntry& b) {
    return a.script_index==b.script_index&&a.word_offset==b.word_offset&&a.dpsx_offset==b.dpsx_offset;
}
bool descriptor(const ActorD9Descriptor& a,const ActorD9Descriptor& b) {
    return a.source_script_index==b.source_script_index&&a.instruction_word==b.instruction_word&&same(a.entry,b.entry)
        &&a.parameter_count==b.parameter_count&&a.local_count==b.local_count&&a.trigger_count_raw==b.trigger_count_raw
        &&a.extra_raw==b.extra_raw&&a.collision_words_raw==b.collision_words_raw
        &&a.next_source_word==b.next_source_word&&a.parent_stack_values_consumed==b.parent_stack_values_consumed;
}
bool profile_current(const CastleCameraServiceProfile& p,const CastleHubLevelRecords& level,std::string& e) {
    if(!p.ready||!p.binding_leaves.ready()){e="Qualified camera startup leaves required";return false;}
    CastleCameraServiceProfile own;
    if(!prepare_harry_camera_creation(level,own,e))return false;
    if(p.root_actor_id!=own.root_actor_id||!same(p.root_entry,own.root_entry)||!same(p.camera_entry,own.camera_entry)
       ||!descriptor(p.camera_spawn,own.camera_spawn)||p.root_bind_word!=own.root_bind_word
       ||p.player_bind_word!=own.player_bind_word||p.camera_bind_word!=own.camera_bind_word
       ||p.camera_order_word!=own.camera_order_word||p.camera_continuation_word!=own.camera_continuation_word
       ||p.max_active_actors!=own.max_active_actors||p.camera_debug_name!=own.camera_debug_name) {
        e="Camera startup profile does not match its own map";return false;
    }
    return true;
}
bool source(const CastleHubLevelRecords& level,const ActorScriptEntry& s,std::uint32_t script,std::uint32_t word,std::uint32_t opcode) {
    if(s.script_index!=script||s.word_offset!=word||script>=level.scripts.size())return false;
    const auto& bank=level.scripts[script];
    return word<bank.words.size()&&s.dpsx_offset==bank.payload.offset+word*4&&bank.words[word]==opcode;
}
bool owned_actor(const NativeActorRegistry& pool,const ActorInstance* a,std::uint64_t owner,std::uint64_t generation) {
    if(!a||a->actor_id<0||std::size_t(a->actor_id)>=pool.normal_contexts.size()
       ||!a->normal_defaults_initialized||a->construction_pool!=ActorInstance::ConstructionPool::Normal)return false;
    const auto& c=pool.normal_contexts[std::size_t(a->actor_id)];
    return c.actor_id==a->actor_id&&c.allocated&&c.allocation_identity&&c.owner==owner
        &&c.lifetime&&c.lifetime<=generation&&c.payload_words==a->allocation_word_count;
}
bool admission(const CameraStartupAdmission& o,std::uint64_t owner,std::uint64_t generation,std::uint64_t quantum) {
    return o.update_admitted&&o.owner&&o.generation&&o.owner==owner&&o.generation==generation&&o.quantum==quantum;
}
Status fail(std::string& e,const char* text){e=text;return Status::InvalidSource;}
} // namespace

bool begin_harry_camera_startup(const CastleCameraServiceProfile& p,const CastleHubLevelRecords& level,
    const CameraStartupAdmission& o,NativeActorRegistry& pool,CameraStartupState& output,std::string& e) {
    e.clear();
    if(!profile_current(p,level,e))return false;
    if(output.constructed_||!o.update_admitted||!o.owner||!o.generation||o.actor_id!=p.root_actor_id
       ||!source(level,o.source,p.camera_spawn.source_script_index,p.camera_spawn.instruction_word,0xd9)) {
        e="Actual fresh Harry D9 cursor/update admission required";return false;
    }
    const auto* root=find_native_actor(pool,o.actor_id);
    if(!owned_actor(pool,root,o.owner,o.generation)||!same(root->entry,p.root_entry)) {
        e="Actual owned map Harry constructor required";return false;
    }
    ActorParentSnapshot parent;parent.available=true;parent.actor_id=root->actor_id;
    parent.next_actor_id=root->next_actor_id;parent.flags_a0=root->flags_a0;parent.pose=root->pose;parent.waypoints=root->waypoints;
    CameraStartupState state;state.owner_=o.owner;state.generation_=o.generation;state.quantum_=o.quantum;
    state.root_=root->actor_id;state.root_entry_=p.root_entry;state.camera_entry_=p.camera_entry;
    state.root_cursor_=p.camera_spawn.next_source_word;state.camera_cursor_=p.camera_entry.word_offset;
    if(!spawn_native_actor(pool,level,p.camera_spawn,parent,nullptr,0,state.camera_,e))return false;
    // The private receipt follows the actual constructor/list/storage commit.
    state.constructed_=true;output=state;return true;
}

Status enter_camera_startup_prologue(const CastleCameraServiceProfile& p,const CastleHubLevelRecords& level,
    const CameraStartupAdmission& o,NativeActorRegistry& pool,CameraStartupState& state,std::string& e) {
    e.clear();if(!profile_current(p,level,e))return Status::InvalidProfile;
    const auto* camera=find_native_actor(pool,state.camera_);
    if(!state.constructed_||state.ordered_||!admission(o,state.owner_,state.generation_,state.quantum_)
       ||o.actor_id!=state.camera_||state.camera_cursor_!=p.camera_entry.word_offset
       ||!source(level,o.source,p.camera_entry.script_index,state.camera_cursor_,0xcf)
       ||!owned_actor(pool,camera,o.owner,o.generation)||!same(camera->entry,state.camera_entry_)
       ||camera->parent_actor_id!=state.root_)return fail(e,"Actual fresh camera CF cursor/constructor required");
    const auto& bank=level.scripts[p.camera_entry.script_index];
    std::int32_t relative;const auto bits=bank.words[p.camera_entry.word_offset+2];std::memcpy(&relative,&bits,4);
    const auto metadata=std::int64_t(p.camera_entry.dpsx_offset)+12+relative;
    if(metadata<0||std::uint64_t(metadata)>=level.dpsx.size())return fail(e,"Camera CF metadata extent differs");
    // Original CF consumes E2 and its relative operand, not a second E2 tick.
    // actor+20 is represented by this owned native startup companion.
    state.camera_metadata_=std::uint32_t(metadata);state.camera_cursor_=p.camera_bind_word;
    return Status::Ok;
}

Status apply_camera_startup_binding(const CastleCameraServiceProfile& p,const CastleHubLevelRecords& level,
    CameraBindCall call,const CameraStartupAdmission& o,NativeActorRegistry& pool,CameraStartupState& state,
    CameraServiceBindings& bindings,CameraServiceCallResult& output,std::string& e) {
    e.clear();if(!profile_current(p,level,e))return Status::InvalidProfile;
    const bool camera=call==CameraBindCall::CameraC6,player=call==CameraBindCall::PlayerC7;
    if(!camera&&!player&&call!=CameraBindCall::RootB4)return fail(e,"Unsupported startup binding opcode");
    const auto id=camera?state.camera_:state.root_;
    const auto word=camera?p.camera_bind_word:player?p.player_bind_word:p.root_bind_word;
    const auto script=camera?p.camera_entry.script_index:p.root_entry.script_index;
    const auto opcode=camera?0xc6u:player?0xc7u:0xb4u;
    auto* actual=find_native_actor(pool,id);
    if(!state.constructed_||state.ordered_||!admission(o,state.owner_,state.generation_,state.quantum_)
       ||o.actor_id!=id||!source(level,o.source,script,word,opcode)
       ||(camera?state.camera_cursor_:state.root_cursor_)!=word
       ||(camera?state.camera_bound_:player?state.player_bound_:state.root_bound_)
       ||!owned_actor(pool,actual,o.owner,o.generation)
       ||!same(actual->entry,camera?state.camera_entry_:state.root_entry_)
       ||(camera&&(!state.camera_metadata_||actual->parent_actor_id!=state.root_)))return fail(e,"Actual committed startup actor/current binding cursor required");
    auto& write=camera?bindings.camera_write:player?bindings.player_write:bindings.root_write;
    if(write.sequence==std::numeric_limits<std::uint64_t>::max())return fail(e,"Startup binding sequence exhausted");
    CameraServiceBindings::CameraWrite receipt;receipt.producer=camera?Producer::C6:player?Producer::C7:Producer::B4;
    receipt.sequence=write.sequence+1;receipt.actor_id=id;receipt.source=o.source;
    receipt.owner=o.owner;receipt.generation=o.generation;receipt.quantum=o.quantum;
    CameraServiceCallResult result;result.bound=true;result.caller_actor_id=result.target_actor_id=id;result.resume_word=word+1;
    if(camera){actual->flags_9c|=0x08000000;bindings.camera_actor_id=id;state.camera_bound_=true;state.camera_cursor_=word+1;}
    else if(player){bindings.player_actor_id=id;state.player_bound_=true;state.root_cursor_=word+1;}
    else{actual->flags_9c|=0x800;bindings.root_actor_id=id;state.root_bound_=true;state.root_cursor_=word+1;}
    write=receipt;output=result;return Status::Ok;
}

Status order_camera_startup(const CastleCameraServiceProfile& p,const CastleHubLevelRecords& level,
    const CameraStartupAdmission& o,NativeActorRegistry& pool,CameraStartupState& state,
    const CameraServiceBindings& bindings,CameraServiceCallResult& output,std::string& e) {
    e.clear();if(!profile_current(p,level,e))return Status::InvalidProfile;
    const auto& camera=bindings.camera_write;const auto& root=bindings.root_write;
    if(!state.constructed_||state.ordered_||!state.camera_bound_||!state.root_bound_||!state.player_bound_
       ||!admission(o,state.owner_,state.generation_,state.quantum_)||o.actor_id!=state.camera_
       ||state.camera_cursor_!=p.camera_order_word||!source(level,o.source,p.camera_entry.script_index,p.camera_order_word,0xec)
       ||bindings.camera_actor_id!=state.camera_||bindings.root_actor_id!=state.root_
       ||camera.producer!=Producer::C6||root.producer!=Producer::B4||!camera.sequence||!root.sequence
       ||camera.actor_id!=state.camera_||root.actor_id!=state.root_||camera.owner!=o.owner||root.owner!=o.owner
       ||camera.generation!=o.generation||root.generation!=o.generation||camera.quantum!=o.quantum||root.quantum!=o.quantum
       ||!source(level,camera.source,p.camera_entry.script_index,p.camera_bind_word,0xc6)
       ||!source(level,root.source,p.root_entry.script_index,p.root_bind_word,0xb4))return fail(e,"Current real startup C6/B4 receipts and EC cursor required");
    ActorOrderState order{pool.head_actor_id};CameraServiceCallResult result;
    const auto status=apply_camera_order(p,level,CameraOrderCall::CameraAfterRootEC,o.source,state.camera_,bindings,pool.actors,order,result,e);
    if(status!=Status::Ok)return status;
    pool.head_actor_id=order.head_actor_id;state.camera_cursor_=result.resume_word;state.ordered_=true;output=result;
    return Status::Ok;
}
} // namespace hp1native
