#include "cutscene_parent_wait_stop.h"
#include <fstream>
#include <cstring>
#include <stdexcept>

namespace hp1native {namespace {
using S=CutsceneParentWaitStopStatus;
std::uint64_t fnv(const std::uint8_t* p,std::size_t n){std::uint64_t h=14695981039346656037ull;while(n--)h=(h^*p++)*1099511628211ull;return h;}
bool token(CutsceneParentOwnerToken a){return a.owner&&a.generation;}
bool same(CutsceneParentOwnerToken a,CutsceneParentOwnerToken b){return a.owner==b.owner&&a.generation==b.generation;}
bool entry(const ActorScriptEntry& a,const ActorScriptEntry& b){return a.script_index==b.script_index&&a.word_offset==b.word_offset&&a.dpsx_offset==b.dpsx_offset;}
bool pose(const ActorInstancePose& a,const ActorInstancePose& b){return a.position==b.position&&a.angles_q12==b.angles_q12&&a.rotation_padding==b.rotation_padding&&a.position_padding==b.position_padding&&a.rotation_padding_known==b.rotation_padding_known;}
const ActorInstance* find(const std::vector<ActorInstance>& actors,int id){const ActorInstance* found=nullptr;for(const auto& a:actors)if(a.actor_id==id){if(found)return nullptr;found=&a;}return found;}
S fail(S status,std::string& error,const char* text){error=text;return status;}
} // namespace
bool prepare_cutscene_parent_wait_stop(const std::filesystem::path& path,
    const CastleHubLevelRecords& level,CutsceneParentWaitStopProfile& output,std::string& error){
    error.clear();try{
        if(level.scripts.size()!=64||level.actors.size()!=120||level.scripts[13].payload.offset!=0x78594||level.scripts[13].payload.size!=0x420||level.scripts[13].words.size()!=0x420/4)
            throw std::runtime_error("Original parent wait/stop scene differs");
        const auto& s=level.scripts[13];if(s.payload.offset>level.dpsx.size()||s.payload.size>level.dpsx.size()-s.payload.offset||fnv(level.dpsx.data()+s.payload.offset,s.payload.size)!=0x8fba4acd0ffa9324ull)throw std::runtime_error("Original wait/stop script changed");
        for(unsigned i=0;i<s.words.size();++i)for(unsigned j=0;j<4;++j)if(std::uint8_t(s.words[i]>>(8*j))!=level.dpsx[s.payload.offset+i*4+j])throw std::runtime_error("Wait/stop script word provenance differs");
        CutsceneParentWaitStopProfile p;ActorInstantiationError failure;
        if(resolve_actor_script_entry(level,level.actors[15].entry_offset,p.parent_entry_,&failure)!=ActorInstantiationStatus::Ok||p.parent_entry_.script_index!=13||p.parent_entry_.word_offset!=0x12c/4||resolve_actor_script_entry(level,0x92cd0,p.camera_entry_,&failure)!=ActorInstantiationStatus::Ok||p.camera_entry_.script_index!=53||p.camera_entry_.word_offset!=0x13d0/4)
            throw std::runtime_error("Original wait/stop parent/camera references differ");
        std::ifstream f(path,std::ios::binary|std::ios::ate);if(!f||f.tellg()!=432128)throw std::runtime_error("Wait/stop original executable size/open");std::vector<std::uint8_t> b(432128);f.seekg(0);if(!f.read(reinterpret_cast<char*>(b.data()),std::streamsize(b.size()))||std::memcmp(b.data(),"PS-X EXE",8))throw std::runtime_error("Wait/stop original executable read/header");
        struct Body{unsigned pc,size;std::uint64_t hash;};for(auto body:{Body{0x40260,0x54,0xa5623d27b2b5b0b2ull},Body{0x3efa8,0x20,0x551a3587d79cc11cull},Body{0x3eae4,0x90,0x3d88c4ef6ced4811ull},Body{0x3ed54,0x34,0xb6224de0b8f6ce2aull},Body{0x3d5e0,0x10,0x6a10466ccabf193bull},Body{0x41a24,0xa4,0x5dbd58a9508c065cull},Body{0x3e79c,0x14,0xe0f6617879408e38ull}})
            if(fnv(b.data()+0x800+body.pc-0x10000,body.size)!=body.hash)throw std::runtime_error("Original wait/stop leaf changed");
        const unsigned dispatch[][2]={{0x6b76c,0x41a24},{0x76954,0x3d5e0},{0x6b2c4,0x3ed54}};
        for(auto& d:dispatch){const auto i=0x800+d[0]-0x10000;const auto w=unsigned(b[i])|(unsigned(b[i+1])<<8)|(unsigned(b[i+2])<<16)|(unsigned(b[i+3])<<24);if(w!=d[1])throw std::runtime_error("Original wait/stop dispatch changed");}
        p.ready_=true;output=p;return true;
    }catch(const std::exception& ex){error=ex.what();return false;}
}
S advance_cutscene_parent_wait_stop(const CutsceneParentWaitStopProfile& p,
    const CutsceneParentCompletionState& completion,const CutsceneParentDispatchObservation& dispatch,
    const CutsceneParentWaitStopObservation& observation,const std::vector<ActorInstance>& actors,
    ActorInstance& a,const CutsceneParentStopEventCommit& commit,CutsceneParentWaitStopState& state,
    CutsceneParentWaitStopResult& output,std::string& error){
    error.clear();try{
        if(!p.ready_)return fail(S::InvalidProfile,error,"Qualified wait/stop profile required");
        if(a.actor_id!=15||!a.normal_defaults_initialized||a.construction_pool!=ActorInstance::ConstructionPool::Normal||!entry(a.entry,p.parent_entry_)||a.locals.size()!=15||a.locals[6]!=32||a.trigger_count_raw!=1||a.triggers.size()!=1)
            return fail(S::InvalidParent,error,"Actual actor15/script13 parent required");
        if(!completion.registered||completion.parent_actor_id!=a.actor_id||completion.source_word!=0x3dc/4||!(a.flags_9c&0x100)||a.triggers[0][0]!=8||a.triggers[0][1]!=0xa5a000||a.triggers[0][2]!=0x786b4)
            return fail(S::InvalidState,error,"Actual registered waiting main3DC required");
        if(state.stopped)return fail(S::AlreadyStopped,error,"Parent source41C already stopped");
        if(state.initialized&&(state.parent_actor_id!=a.actor_id||state.owner!=completion.owner))return fail(S::InvalidState,error,"Wait/stop owner state differs");
        if(dispatch.quantum<completion.registration_quantum||(state.initialized&&dispatch.quantum<state.last_quantum))return fail(S::InvalidQuantum,error,"Parent dispatch quantum regressed");
        if(state.initialized&&state.yielded&&dispatch.quantum==state.last_quantum)return fail(S::AwaitingNextQuantum,error,"Source3E8 yield forbids same-quantum revisit");
        if(!token(dispatch.current_owner)||!same(dispatch.current_owner,dispatch.selector_snapshot_owner)||dispatch.current_owner.owner!=completion.owner||dispatch.current_owner.generation<completion.registration_generation||!observation.current_actors_observed)
            return fail(S::StaleObservation,error,"Actual current owner/actor snapshot required");
        const auto* current=find(actors,a.actor_id);
        if(!current||current->flags_9c!=a.flags_9c||current->flags_a0!=a.flags_a0||current->wait!=a.wait||current->trigger_count_raw!=a.trigger_count_raw||!entry(current->entry,a.entry)||!pose(current->pose,a.pose)||current->locals!=a.locals||current->triggers!=a.triggers||current->next_actor_id!=a.next_actor_id)return fail(S::StaleObservation,error,"Current parent differs from owned actor snapshot");
        if(!observation.update_admitted||a.wait||(a.flags_9c&0x54))return fail(S::DispatchBlocked,error,"Parent update/wait/hold/deletion blocks source execution");
        if(a.triggers[0][3])return fail(S::PendingCallbackRequired,error,"Pending completion must be dispatched before main");
        auto next=state;next.initialized=true;next.parent_actor_id=a.actor_id;next.owner=completion.owner;CutsceneParentWaitStopResult result;
        if(!a.locals[14]){
            if(completion.callback_returned||next.awaiting_event)return fail(S::InvalidState,error,"Waitinglocal14 changed after completion/request");
            if(!observation.camera_binding_observed||observation.bindings.camera_actor_id<0)return fail(S::UnknownCamera,error,"Actual current camera78A28 binding required");
            const auto* camera=find(actors,observation.bindings.camera_actor_id);
            if(!camera||camera->actor_id==a.actor_id||!entry(camera->entry,p.camera_entry_)||!(camera->flags_9c&0x08000000))return fail(S::UnknownCamera,error,"Actual bound qualified camera is missing or stale");
            if(!observation.camera_rotation_padding_observed||!observation.camera_position_padding_observed)return fail(S::UnknownCameraPadding,error,"Both actual camera padding words must be observed");
            next.yielded=true;next.last_quantum=dispatch.quantum;next.source_word=0x3dc/4;result.source_byte=0x3e8;result.camera_pose_copied=result.yielded=true;
            a.pose=camera->pose;a.flags_9c|=2;state=std::move(next);output=result;return S::Yielded;
        }
        if(a.locals[14]!=4096||!completion.callback_returned||completion.last_quantum!=dispatch.quantum)return fail(S::InvalidState,error,"Actual120/B2 completion must resume main in same quantum");
        if(!observation.current_dc_observed)return fail(S::UnknownDc,error,"Actual current parentDC must be observed");
        if(!observation.current_dc)return fail(S::NullDcUnsupported,error,"Original1E5 dereferences nullDC target+9C without a null guard");
        const auto* target=find(actors,*observation.current_dc);if(!target)return fail(S::MissingDcTarget,error,"Actual currentDC target is missing or duplicated");
        if(!next.awaiting_event){
            next.event_target_id=target->actor_id;next.target_flags_9c=target->flags_9c;next.target_trigger_count_raw=target->trigger_count_raw;next.expected_target_records=target->triggers;next.expected_matching_records=0;
            if(target->flags_9c&0x100){const auto count=target->trigger_count_raw&255u;if(target->triggers.size()<count)return fail(S::InvalidTargetInbox,error,"Current DC target trigger storage is unobserved/short");
                for(unsigned i=0;i<count;++i){auto& r=next.expected_target_records[i];if(r[0]==8&&r[1]==0x44e000){++r[3];++next.expected_matching_records;}}}
            next.awaiting_event=true;next.yielded=false;next.last_quantum=dispatch.quantum;next.event_request_generation=dispatch.current_owner.generation;next.source_word=0x418/4;
            result.source_byte=0x418;result.event_request_ready=true;result.expected_matching_records=next.expected_matching_records;result.event.opcode=0x1e5;result.event.target_actor_id=target->actor_id;result.event.message=0x44e000;
            state=std::move(next);output=result;return S::EventRequested;
        }
        if(dispatch.quantum!=next.last_quantum)return fail(S::InvalidQuantum,error,"No source yield between418 enqueue and41C stop");
        if(target->actor_id!=next.event_target_id||target->flags_9c!=next.target_flags_9c||target->trigger_count_raw!=next.target_trigger_count_raw||target->triggers!=next.expected_target_records)return fail(S::MissingEventCommit,error,"Actual currentDC target/inbox differs from418 enqueue result");
        const auto& receipt=commit.receipt;
        if(!same(commit.owner,dispatch.current_owner)||dispatch.current_owner.generation<next.event_request_generation||commit.quantum!=dispatch.quantum||!commit.operation_sequence||commit.target_actor_id!=next.event_target_id||commit.raw_message!=0x44e000||receipt.status!=ActorEventStatus::Ok||!receipt.applied||receipt.callbacks_executed||receipt.matching_records!=next.expected_matching_records||receipt.enqueued_records!=next.expected_matching_records)
            return fail(S::MissingEventCommit,error,"Actual matching418 enqueue operation acknowledgement required");
        next.awaiting_event=false;next.stopped=true;next.yielded=true;next.source_word=0x41c/4;next.last_quantum=dispatch.quantum;result.source_byte=0x41c;result.stopped=true;result.expected_matching_records=next.expected_matching_records;
        a.flags_9c|=6;state=std::move(next);output=result;return S::Stopped;
    }catch(const std::bad_alloc&){return fail(S::AllocationFailure,error,"Wait/stop observation allocation");}
}
} // namespace hp1native
