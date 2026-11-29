#include "cutscene_parent_completion.h"
#include <cstring>
#include <fstream>
#include <stdexcept>

namespace hp1native {namespace {
using S=CutsceneParentCompletionStatus;
std::uint64_t fnv(const std::uint8_t* p,std::size_t n){std::uint64_t h=14695981039346656037ull;while(n--)h=(h^*p++)*1099511628211ull;return h;}
bool entry(const ActorScriptEntry& a,const ActorScriptEntry& b){return a.script_index==b.script_index&&a.word_offset==b.word_offset&&a.dpsx_offset==b.dpsx_offset;}
bool pose(const ActorInstancePose& a,const ActorInstancePose& b){return a.position==b.position&&a.angles_q12==b.angles_q12&&a.rotation_padding==b.rotation_padding&&a.position_padding==b.position_padding&&a.rotation_padding_known==b.rotation_padding_known;}
bool token(CutsceneParentOwnerToken a){return a.owner&&a.generation;}
bool same(CutsceneParentOwnerToken a,CutsceneParentOwnerToken b){return a.owner==b.owner&&a.generation==b.generation;}
bool descriptor(const ActorD9Descriptor& a,const ActorD9Descriptor& b){return a.source_script_index==b.source_script_index&&a.instruction_word==b.instruction_word&&entry(a.entry,b.entry)&&a.parameter_count==b.parameter_count&&a.local_count==b.local_count&&a.trigger_count_raw==b.trigger_count_raw&&a.extra_raw==b.extra_raw&&a.collision_words_raw==b.collision_words_raw&&a.next_source_word==b.next_source_word&&a.parent_stack_values_consumed==b.parent_stack_values_consumed;}
bool parent(const ActorInstance& a,const ActorScriptEntry& e){return a.actor_id==15&&a.normal_defaults_initialized&&a.construction_pool==ActorInstance::ConstructionPool::Normal&&entry(a.entry,e)&&a.locals.size()==15&&a.locals[6]==32&&a.trigger_count_raw==1&&a.triggers.size()==1;}
S fail(S s,std::string& e,const char* text){e=text;return s;}
} // namespace
bool prepare_cutscene_parent_completion(const std::filesystem::path& executable,
    const CastleHubLevelRecords& level,CutsceneParentCompletionProfile& output,std::string& error){
    error.clear();try{
        if(level.scripts.size()!=64||level.actors.size()!=120||level.scripts[13].payload.offset!=0x78594||level.scripts[13].payload.size!=0x420||level.scripts[13].words.size()!=0x420/4||level.actors[15].locals!=15||level.actors[15].triggers!=1)
            throw std::runtime_error("Original completion parent/script layout differs");
        const auto& s=level.scripts[13];
        if(s.payload.offset>level.dpsx.size()||s.payload.size>level.dpsx.size()-s.payload.offset||fnv(level.dpsx.data()+s.payload.offset,s.payload.size)!=0x8fba4acd0ffa9324ull)
            throw std::runtime_error("Original completion script changed");
        for(unsigned i=0;i<s.words.size();++i)for(unsigned j=0;j<4;++j)if(std::uint8_t(s.words[i]>>(8*j))!=level.dpsx[s.payload.offset+i*4+j])throw std::runtime_error("Completion script words/provenance differ");
        CutsceneParentCompletionProfile p;ActorInstantiationError failure;
        if(resolve_actor_script_entry(level,level.actors[15].entry_offset,p.parent_entry_,&failure)!=ActorInstantiationStatus::Ok||p.parent_entry_.script_index!=13||p.parent_entry_.word_offset!=0x12c/4||resolve_actor_script_entry(level,s.payload.offset+0x120,p.callback_,&failure)!=ActorInstantiationStatus::Ok||resolve_actor_script_entry(level,s.payload.offset+0x3dc,p.suspended_main_,&failure)!=ActorInstantiationStatus::Ok||decode_actor_d9(level,13,0x3b0/4,0x8e660,p.second_spawn_,&failure)!=ActorInstantiationStatus::Ok||p.second_spawn_.entry.script_index!=45||p.second_spawn_.entry.word_offset!=0x414/4||p.second_spawn_.entry.dpsx_offset!=0x8e660)
            throw std::runtime_error("Original completion asset references differ");
        std::ifstream f(executable,std::ios::binary|std::ios::ate);if(!f||f.tellg()!=432128)throw std::runtime_error("Completion original executable size/open");
        std::vector<std::uint8_t> b(432128);f.seekg(0);if(!f.read(reinterpret_cast<char*>(b.data()),std::streamsize(b.size()))||std::memcmp(b.data(),"PS-X EXE",8))throw std::runtime_error("Completion original executable read/header");
        struct Body{unsigned address,size;std::uint64_t hash;};for(auto body:{Body{0x3b8b4,0x178,0xdd10295764442f11ull},Body{0x358bc,0x414,0x9685bea211818d2bull},Body{0x36ec4,0xe0,0x773e3904c3b67bd6ull},Body{0x3ea20,0x1c,0x12973f84397ad48bull},Body{0x3ec80,0x24,0x1301d2320d9ba377ull},Body{0x3e7d4,0x18,0x480618bf1bbd310full}})
            if(fnv(b.data()+0x800+body.address-0x10000,body.size)!=body.hash)throw std::runtime_error("Original completion registration/scheduler/scalar leaf changed");
        const unsigned dispatch[][2]={{0x6b82c,0x3b8b4},{0x6b2a0,0x3ea20},{0x6b900,0x3ec80},{0x6b90c,0x3e7d4}};
        for(auto& d:dispatch){const auto i=0x800+d[0]-0x10000;const auto w=unsigned(b[i])|(unsigned(b[i+1])<<8)|(unsigned(b[i+2])<<16)|(unsigned(b[i+3])<<24);if(w!=d[1])throw std::runtime_error("Original completion dispatch changed");}
        p.ready_=true;output=p;return true;
    }catch(const std::exception& ex){error=ex.what();return false;}
}
S register_cutscene_parent_completion(const CutsceneParentCompletionProfile& p,
    const CutsceneParentContinuationState& continuation,ActorInstance& a,const ActorInstance& child,
    const CutsceneParentSecondChildCommit& commit,const CutsceneParentDispatchObservation& dispatch,
    CutsceneParentCompletionState& state,CutsceneParentCompletionResult& output,std::string& error){
    error.clear();if(!p.ready_)return fail(S::InvalidProfile,error,"Qualified completion profile required");
    if(!parent(a,p.parent_entry_))return fail(S::InvalidParent,error,"Actual actor15/script13 parent locals/inbox required");
    if(state.registered||state.callback_returned||continuation.phase!=CutsceneParentContinuationPhase::AwaitingSecondChildCommit||continuation.parent_actor_id!=a.actor_id||continuation.source_word!=0x3b0/4)
        return fail(S::InvalidState,error,"Actual pending second D9 required before registration once");
    if(dispatch.quantum!=continuation.last_quantum||commit.quantum!=dispatch.quantum)return fail(S::InvalidQuantum,error,"Registration must follow actual second D9 in same quantum");
    if(!token(dispatch.current_owner)||!same(dispatch.current_owner,dispatch.selector_snapshot_owner)||!same(commit.owner,dispatch.current_owner)||continuation.owner!=dispatch.current_owner.owner)
        return fail(S::StaleObservation,error,"Current owner/pool/second commit generation differs");
    const auto& request=commit.request;const auto& before=request.parent;
    if(!commit.committed||!commit.child_not_dispatched||!commit.current_dc||*commit.current_dc!=child.actor_id||child.actor_id<0||child.actor_id==a.actor_id||child.parent_actor_id!=a.actor_id||!child.normal_defaults_initialized||child.construction_pool!=ActorInstance::ConstructionPool::Normal||!entry(child.entry,p.second_spawn_.entry)||child.locals.size()!=16||!descriptor(request.descriptor,p.second_spawn_)||request.parameters!=std::array<std::int32_t,5>{{32,409600,4096,0,4096}}||!before.available||before.actor_id!=a.actor_id||before.flags_a0!=a.flags_a0||!pose(before.pose,a.pose)||!pose(child.pose,before.pose)||before.waypoints.first!=a.waypoints.first||before.waypoints.last!=a.waypoints.last||before.waypoints.current!=a.waypoints.current||a.next_actor_id!=child.actor_id||child.previous_actor_id!=a.actor_id||child.next_actor_id!=before.next_actor_id)
        return fail(S::InvalidSecondCommit,error,"Actual undispatched second child, request, links and source DC required");
    for(unsigned i=0;i<5;++i)if(child.locals[i]!=request.parameters[i])return fail(S::InvalidSecondCommit,error,"Actual second child constructor parameters differ");
    for(auto w:a.triggers[0])if(w)return fail(S::InvalidInbox,error,"Existing live parent registration cannot be reset");
    CutsceneParentCompletionState next;next.registered=true;next.parent_actor_id=a.actor_id;next.second_child_id=child.actor_id;next.owner=dispatch.current_owner.owner;next.registration_generation=dispatch.current_owner.generation;next.registration_quantum=next.last_quantum=dispatch.quantum;next.source_word=0x3dc/4;
    CutsceneParentCompletionResult result;result.registered=true;result.source_byte=0x3d8;result.callback=p.callback_;
    a.triggers[0]={{8,0xa5a000,p.callback_.dpsx_offset,0}};a.flags_9c|=0x100;a.locals[14]=0;state=next;output=result;return S::Registered;
}
S dispatch_cutscene_parent_completion(const CutsceneParentCompletionProfile& p,ActorInstance& a,
    const CutsceneParentDispatchObservation& dispatch,const CutsceneParentCompletionQueueObservation& observation,
    CutsceneParentCompletionReturnStack& stack,CutsceneParentCompletionState& state,
    CutsceneParentCompletionResult& output,std::string& error){
    error.clear();if(!p.ready_)return fail(S::InvalidProfile,error,"Qualified completion profile required");
    if(!parent(a,p.parent_entry_))return fail(S::InvalidParent,error,"Actual completion parent required");
    if(!state.registered||state.parent_actor_id!=a.actor_id||state.source_word!=0x3dc/4)return fail(S::InvalidState,error,"Actual registered parent waiting main3DC required");
    if(state.callback_returned)return fail(S::ContinuationUnsupported,error,"Later repeated completion callback outside finite service");
    if(dispatch.quantum<=state.last_quantum)return fail(S::InvalidQuantum,error,"Completion callback requires later parent dispatch");
    if(!token(dispatch.current_owner)||!same(dispatch.current_owner,dispatch.selector_snapshot_owner)||dispatch.current_owner.owner!=state.owner||dispatch.current_owner.generation<state.registration_generation)
        return fail(S::StaleObservation,error,"Current parent/pool generation differs or regressed");
    const auto& inbox=a.triggers[0];if(!(a.flags_9c&0x100)||inbox[0]!=8||inbox[1]!=0xa5a000||inbox[2]!=p.callback_.dpsx_offset)return fail(S::InvalidInbox,error,"Actual slot0/type8/A5A000/callback120 required");
    if(!inbox[3])return fail(S::NoPending,error,"No actual pending completion message");
    if(inbox[3]!=1)return fail(S::ConcurrentPendingUnsupported,error,"Multiple pending completion return frames unqualified");
    if(a.wait||(a.flags_9c&0x54))return fail(S::DispatchBlocked,error,"Actual wait, callback/interpreter hold or deletion blocks dispatch");
    if(!observation.update_admitted||!observation.suspended_source_observed||!observation.parent_yield_observed||!entry(observation.suspended_source,p.suspended_main_)||observation.parent_yield_quantum<state.registration_quantum||observation.parent_yield_quantum>=dispatch.quantum)
        return fail(S::UnknownSchedulerObservation,error,"Admitted source dispatch and genuine prior parent yield/main3DC required");
    const auto& receipt=observation.enqueue_receipt;
    if(!observation.pending_source_observed||observation.observed_pending_count!=1||observation.slot||observation.type!=8||observation.raw_message!=0xa5a000||observation.recipient_actor_id!=a.actor_id||!observation.enqueue_sequence||observation.enqueue_sequence<=state.consumed_enqueue_sequence||!token(observation.enqueue_owner)||observation.enqueue_owner.owner!=state.owner||observation.enqueue_owner.generation<state.registration_generation||observation.enqueue_owner.generation>dispatch.current_owner.generation||receipt.status!=ActorEventStatus::Ok||!receipt.applied||!receipt.enqueued_records||!receipt.matching_records||receipt.callbacks_executed)
        return fail(S::MissingQueueReceipt,error,"Genuine matching owner completion enqueue receipt required");
    if(!stack.source_observed||stack.depth)return fail(S::InvalidReturnStack,error,"Observed empty typed ASL return stack required");
    if(a.locals[14])return fail(S::InvalidState,error,"Parent local14 waiting state changed before callback");
    CutsceneParentCompletionResult result;result.source_byte=0x128;result.pending_consumed=1;result.callback_started=result.callback_returned=true;result.callback=p.callback_;result.suspended_return=p.suspended_main_;
    //358BC pushes main3DC and consumes pending1;36EC4 clears yield;120/124
    //write4096;128B2 pops main3DC. No source yield occurs inside this callback.
    stack.frames[0]=p.suspended_main_;stack.depth=0;a.triggers[0][3]=0;a.flags_9c&=~2u;a.locals[14]=4096;
    state.callback_returned=true;state.last_quantum=dispatch.quantum;state.consumed_enqueue_sequence=observation.enqueue_sequence;output=result;return S::CallbackReturned;
}
} // namespace hp1native
