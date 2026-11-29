#include "stream_child_startup.h"
#include <cstring>
#include <fstream>
#include <stdexcept>
namespace hp1native {namespace {
using S=StreamChildStartupStatus;
std::uint64_t fnv(const std::uint8_t* b,std::size_t n){std::uint64_t h=14695981039346656037ull;while(n--)h=(h^*b++)*1099511628211ull;return h;}
bool entry(const ActorScriptEntry& a,const ActorScriptEntry& b){return a.script_index==b.script_index&&a.word_offset==b.word_offset&&a.dpsx_offset==b.dpsx_offset;}
bool token(CutsceneParentOwnerToken a){return a.owner&&a.generation;}
bool same(CutsceneParentOwnerToken a,CutsceneParentOwnerToken b){return a.owner==b.owner&&a.generation==b.generation;}
bool child(const ActorInstance& a,const StreamProgramSite& site){return a.actor_id>=0&&a.parent_actor_id>=0&&a.actor_id!=a.parent_actor_id&&a.normal_defaults_initialized&&a.construction_pool==ActorInstance::ConstructionPool::Normal&&entry(a.entry,site.entry)&&a.locals.size()==16&&a.trigger_count_raw==3&&a.triggers.size()==3;}
S fail(S s,std::string& e,const char* text){e=text;return s;}
bool descriptor(const ActorD9Descriptor& a,const ActorD9Descriptor& b){return a.source_script_index==b.source_script_index&&a.instruction_word==b.instruction_word&&entry(a.entry,b.entry)&&a.parameter_count==b.parameter_count&&a.local_count==b.local_count&&a.trigger_count_raw==b.trigger_count_raw&&a.extra_raw==b.extra_raw&&a.collision_words_raw==b.collision_words_raw&&a.next_source_word==b.next_source_word&&a.parent_stack_values_consumed==b.parent_stack_values_consumed;}
} // namespace
bool prepare_stream_child_startup(const std::filesystem::path& path,const CastleHubLevelRecords& l,StreamChildStartupProfile& output,std::string& error){
 error.clear();try{
 StreamChildStartupProfile p;ActorInstantiationError failure;
 if(discover_stream_program_site(l,p.site_,error)!=StreamProgramStatus::Present) return false;
 if(resolve_actor_script_entry(l,p.site_.inbox[1][2],p.callback_,&failure)!=ActorInstantiationStatus::Ok)throw std::runtime_error("Stream-child callback reference differs");
 p.inbox_=p.site_.inbox;
 std::ifstream f(path,std::ios::binary|std::ios::ate);if(!f||f.tellg()!=432128)throw std::runtime_error("Original stream-child executable size/open");std::vector<std::uint8_t> b(432128);f.seekg(0);if(!f.read(reinterpret_cast<char*>(b.data()),std::streamsize(b.size()))||std::memcmp(b.data(),"PS-X EXE",8))throw std::runtime_error("Original stream-child executable read/header");
 struct Body{unsigned pc,size;std::uint64_t hash;};for(auto body:{Body{0x3f10c,0x28,0x318c27165d896f6dull},Body{0x3b8b4,0x178,0xdd10295764442f11ull},Body{0x3ea20,0x1c,0x12973f84397ad48bull},Body{0x3ef34,0x2c,0x06a1ac7809b31347ull},Body{0x55ea4,0x30,0x3474b2b22f3d7047ull},Body{0x3f058,0x38,0xd87e7adfadd9d47eull},Body{0x3ef94,0x14,0x28590f6296bfcb09ull},Body{0x3e8f4,0x28,0x318da0dc504e4c37ull},Body{0x3e7d4,0x18,0x480618bf1bbd310full},Body{0x3ec80,0x24,0x1301d2320d9ba377ull},Body{0x3eae4,0x90,0x3d88c4ef6ced4811ull},Body{0x358bc,0x414,0x9685bea211818d2bull},Body{0x36ec4,0xe0,0x773e3904c3b67bd6ull}})if(fnv(b.data()+0x800+body.pc-0x10000,body.size)!=body.hash)throw std::runtime_error("Original stream-child registration/callback leaf changed");
 const unsigned ops[][2]={{0xcf,0x3f10c},{0xc,0x3b8b4},{0xb2,0x3ea20},{0x11,0x3ef34},{0xb5,0x55ea4},{0x14,0x3f058},{0x16,0x3ef94},{4,0x3e8f4},{0x44,0x3e7d4},{0x41,0x3ec80},{2,0x3eae4}};
 for(auto& d:ops){const auto at=0x800+(d[0]<0x45?0x6b7fc+d[0]*4:0x6b0ec+(d[0]-0x45)*4)-0x10000;const auto w=unsigned(b[at])|(unsigned(b[at+1])<<8)|(unsigned(b[at+2])<<16)|(unsigned(b[at+3])<<24);if(w!=d[1])throw std::runtime_error("Original stream-child dispatch changed");}
 p.ready_=true;output=p;return true;
 }catch(const std::exception& ex){error=ex.what();return false;}
}
S register_stream_child_startup(const StreamChildStartupProfile& p,const ActorInstance& parent,ActorInstance& a,const CutsceneParentSecondChildCommit& commit,const CutsceneParentDispatchObservation& dispatch,StreamChildStartupState& state,StreamChildStartupResult& output,std::string& error){
 error.clear();if(!p.ready_)return fail(S::InvalidProfile,error,"Qualified stream-child profile required");
 if(!child(a,p.site_))return fail(S::InvalidChild,error,"Actual normal second child45+414/16locals/3inboxes required");
 if(state.registered)return fail(S::InvalidState,error,"Stream-child registration already committed");
 if(!token(dispatch.current_owner)||!same(dispatch.current_owner,dispatch.selector_snapshot_owner)||!same(commit.owner,dispatch.current_owner))return fail(S::StaleObservation,error,"Current actual owner/commit/snapshot generation required");
 if(commit.quantum!=dispatch.quantum)return fail(S::InvalidQuantum,error,"Undispatched second D9 must start in same quantum");
 const auto& request=commit.request;const auto& before=request.parent;
 bool qualified_spawn=false;for(const auto& d:p.site_.literal_spawns)if(descriptor(request.descriptor,d))qualified_spawn=true;
 if(!commit.committed||!commit.child_not_dispatched||!commit.current_dc||*commit.current_dc!=a.actor_id||!qualified_spawn||!before.available||before.actor_id!=parent.actor_id||a.parent_actor_id!=parent.actor_id||parent.entry.script_index!=request.descriptor.source_script_index||parent.next_actor_id!=a.actor_id||a.previous_actor_id!=parent.actor_id||a.next_actor_id!=before.next_actor_id)return fail(S::InvalidCommit,error,"Actual second D9 request, parent/DC and live insertion links required");
 for(unsigned i=0;i<16;++i)if(a.locals[i]!=(i<5?request.parameters[i]:0))return fail(S::InvalidCommit,error,"Undispatched child constructor locals changed");
 if(a.wait||a.flags_9c)return fail(S::InvalidChild,error,"Undispatched normal child flags/wait differ");
 for(const auto& r:a.triggers)for(auto word:r)if(word)return fail(S::InvalidInbox,error,"Live child inbox cannot be reset");
 StreamChildStartupState next;next.registered=true;next.actor_id=a.actor_id;next.parent_id=a.parent_actor_id;next.owner=dispatch.current_owner.owner;next.registration_generation=dispatch.current_owner.generation;next.registration_quantum=dispatch.quantum;next.source_word=0x444/4;next.metadata_dpsx=p.site_.metadata_dpsx;
 StreamChildStartupResult result;result.registered=result.needs_camera_order=true;result.source_byte=0x444;
 for(unsigned i=0;i<3;++i){a.triggers[i]=p.inbox_[i];}a.flags_9c|=0x100;state=next;output=result;return S::RegisteredNeedsCameraOrder;
}
S dispatch_stream_child_stop_message(const StreamChildStartupProfile& p,ActorInstance& a,const CutsceneParentDispatchObservation& dispatch,const CutsceneParentCompletionQueueObservation& queue,const StreamChildSuspensionObservation& suspension,CutsceneParentCompletionReturnStack& stack,StreamChildStartupState& state,StreamChildStartupResult& output,std::string& error){
 error.clear();if(!p.ready_)return fail(S::InvalidProfile,error,"Qualified stream-child profile required");if(!child(a,p.site_))return fail(S::InvalidChild,error,"Actual second child45 required");
 if(!state.registered||state.actor_id!=a.actor_id||state.parent_id!=a.parent_actor_id||state.source_word!=0x444/4||state.metadata_dpsx!=p.site_.metadata_dpsx)return fail(S::InvalidState,error,"Actual child startup registration state required");
 if(!token(dispatch.current_owner)||!same(dispatch.current_owner,dispatch.selector_snapshot_owner)||dispatch.current_owner.owner!=state.owner||dispatch.current_owner.generation<state.registration_generation)return fail(S::StaleObservation,error,"Current child owner snapshot required");
 if(dispatch.quantum<=state.registration_quantum||dispatch.quantum<=state.last_callback_quantum)return fail(S::InvalidQuantum,error,"Actual later child source dispatch required");
 if(!(a.flags_9c&0x100))return fail(S::InvalidInbox,error,"Actual registered child flag100 required");
 for(unsigned i=0;i<3;++i)for(unsigned j=0;j<3;++j)if(a.triggers[i][j]!=p.inbox_[i][j])return fail(S::InvalidInbox,error,"Actual three child registrations differ");
 if(!a.triggers[1][3])return fail(S::NoPending,error,"No pending child44E000 callback");
 if(a.triggers[1][3]!=1||a.triggers[0][3]||a.triggers[2][3])return fail(S::ConcurrentPendingUnsupported,error,"Multiple/concurrent child callback frames unqualified");
 if(a.wait||(a.flags_9c&0x54))return fail(S::DispatchBlocked,error,"Child wait/hold/deletion blocks callback");
 const auto& source=suspension.suspended_source;const bool retry=source.script_index==p.site_.entry.script_index&&source.word_offset==0x444/4&&source.dpsx_offset==p.site_.payload+0x444&&suspension.original_yield_byte==0x444;
 const bool stream=source.script_index==p.site_.entry.script_index&&source.word_offset==0x298/4&&source.dpsx_offset==p.site_.payload+0x298&&suspension.original_yield_byte==0x2ec;
 if(!suspension.source_observed||!suspension.update_admitted||(!retry&&!stream)||suspension.yielded_quantum<state.registration_quantum||suspension.yielded_quantum>=dispatch.quantum)return fail(S::UnknownSuspension,error,"Genuine prior171 retry or2EC child yield required; registration444 is not yield");
 if(!stack.source_observed||(retry&&stack.depth)||(stream&&(stack.depth!=1||stack.frames[0].script_index!=p.site_.entry.script_index||stack.frames[0].word_offset!=0x49c/4||stack.frames[0].dpsx_offset!=p.site_.payload+0x49c)))return fail(S::InvalidReturnStack,error,"Actual typed child suspension stack required");
 if(a.locals[0]!=32||a.locals[2]!=4096||a.locals[3]!=0||a.locals[4]!=4096||(retry&&a.locals[1]!=409600)||(stream&&a.locals[1]!=4000))return fail(S::ContinuationUnsupported,error,"Only actual local2&&local4 scalar44E000 branch qualified");
 const auto& receipt=queue.enqueue_receipt;
 if(!queue.pending_source_observed||queue.observed_pending_count!=1||queue.slot!=1||queue.type!=8||queue.raw_message!=0x44e000||queue.recipient_actor_id!=a.actor_id||!queue.enqueue_sequence||queue.enqueue_sequence<=state.consumed_enqueue_sequence||!token(queue.enqueue_owner)||queue.enqueue_owner.owner!=state.owner||queue.enqueue_owner.generation<state.registration_generation||queue.enqueue_owner.generation>dispatch.current_owner.generation||receipt.status!=ActorEventStatus::Ok||!receipt.applied||receipt.matching_records!=1||receipt.enqueued_records!=1||receipt.callbacks_executed)return fail(S::MissingQueueReceipt,error,"Actual matching child44E000 enqueue acknowledgement required");
 StreamChildStartupResult result;result.source_byte=0x40c;result.pending_consumed=1;result.callback_returned=true;result.callback=p.callback_;result.suspended_return=source;
 //358BC pushes suspended main.408 calls358 (push40C); actualB5 true writes
 //local5=12288.388B2 pops40C;40CB2 pops suspended main. Existing frame retained.
 a.triggers[1][3]=0;a.flags_9c&=~2u;a.locals[5]=12288;state.last_callback_quantum=dispatch.quantum;state.consumed_enqueue_sequence=queue.enqueue_sequence;output=result;return S::CallbackReturned;
}
} // namespace hp1native
