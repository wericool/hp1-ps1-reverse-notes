#include "selector_target_continuation.h"
#include <fstream>
#include <new>

namespace hp1native { namespace {
using Status=SelectorTargetContinuationStatus;
struct Span {std::uint32_t address,bytes;std::uint64_t hash;};
constexpr Span spans[]={
 {0x3E5D0,0x28,0xB15604003AEE86E3ULL},{0x3E4CC,0x8C,0x1BEF993819A7BD55ULL},
 {0x3B624,0x34,0x9E66DFE14D4930F8ULL},{0x3AF9C,0x70,0x4C45AD769856B2F6ULL},
 {0x3B8B4,0x178,0xDD10295764442F11ULL},{0x3F058,0x38,0xD87E7ADFADD9D47EULL},
 {0x3EFA8,0x20,0x551A3587D79CC11CULL}
};
constexpr std::uint32_t words[]={
 0xCF,0xE2,0xFFFFFC48,0x45,0x800000,0x1A0040,4,0x1B0040,0xED,
 0x71,0x0001002F,0x15E,1,0xC,0xFFFFFEF3,0,0x00030004,
 0x00040014,0x00030004,0x174,0xFFFD0012,0x00010016,0xFFFF002B,0xB3
};
// The scene site comes from the SHARED accessor (selector_target_scene.h): bank
// index, entry byte, payload offset/size and the entering actor are read from
// THIS map. The former "all four parameters are zero" assertion is GONE, exactly
// as it already was in selector_target_startup.cpp: it is SCENE DATA, satisfied
// by only 3 of the 14 scene-carrying maps (r62/r63 measurement) - the four
// parameters are this scene's own values. MEASURED r64 over the eight single-entry
// carriers: parameters are [0,0,0,0] in ONE map and [114688,0,0,0],
// [106496,0,0,0], [8192,4096,0,0], [90112,0,0,0], [20480,4096,0,0],
// [4096,0,0,0], [4096,0,0,0] in the other seven. The parameter COUNT (4) and
// every other per-record assertion (locals, triggers, flags, the bank own first
// three words) are UNCHANGED, so a present scene is checked exactly as strictly
// as before. A site entered by several map actors has no map-derived choice here
// and refuses by name.
bool source(const CastleHubLevelRecords& l,const SelectorTargetSceneSite& scene) {
 if(!scene.program_ready||scene.entry_actors!=1||!l.max_actors||l.max_actors>4096)return false;
 const auto& a=l.actors[scene.actor_index];const auto& s=l.scripts[scene.script_index];
 if(a.script_index!=scene.script_index||a.entry_byte_offset!=scene.entry_byte||
    a.entry_offset!=scene.entry_dpsx_offset()||
    a.parameters.size()!=4||a.locals!=7||a.triggers!=1||a.flags!=0||
    s.payload.offset!=scene.payload_offset||s.payload.size!=scene.payload_size||
    s.words.size()!=scene.payload_size/4)return false;
 for(unsigned i=0;i<sizeof(words)/sizeof(words[0]);++i)if(s.words[scene.entry_byte/4+i]!=words[i])return false;
 return s.words[0]==8&&s.words[1]==0x44D000&&s.words[2]==0xFFFFFF5F;
}
ActorInstance* find(std::vector<ActorInstance>& v,std::int32_t id) noexcept {
 for(auto& a:v)if(a.actor_id==id)return &a;
 return nullptr;
}
bool valid_list(std::vector<ActorInstance>& v,const ActorOrderState& order,std::uint32_t cap) {
 if(v.empty()||v.size()>cap||order.head_actor_id<0)return false;
 for(std::size_t i=0;i<v.size();++i) {
  if(v[i].actor_id<0||v[i].construction_pool!=ActorInstance::ConstructionPool::Normal)return false;
  for(std::size_t j=0;j<i;++j)if(v[i].actor_id==v[j].actor_id)return false;
 }
 auto id=order.head_actor_id;std::int32_t previous=-1;
 for(std::size_t count=0;count<v.size();++count) {
  const auto* a=find(v,id);if(!a||a->previous_actor_id!=previous)return false;
  previous=id;id=a->next_actor_id;
 }
 return id==-1;
}
Status fail(Status s,const char* why,SelectorTargetContinuationResult& r,std::string& e) {
 r.status=s;e=why;return s;
}
}
bool prepare_selector_target_continuation(const std::filesystem::path& path,
 const CastleHubLevelRecords& l,SelectorTargetContinuationProfile& out,std::string& error) {
 error.clear();
 SelectorTargetSceneSite scene;
 {const auto status=discover_selector_target_scene(l,scene,error);
  if(status!=SelectorTargetSceneStatus::ProgramPresent)return false;
  if(scene.entry_actors!=1){error="Original selector target scene entry actor is ambiguous in this map";return false;}}
 if(!source(l,scene)){error="Actual actor63 continuation words/record differ";return false;}
 std::ifstream f(path,std::ios::binary);unsigned char header[8]{};
 if(!f.read(reinterpret_cast<char*>(header),8)||std::string(reinterpret_cast<char*>(header),8)!="PS-X EXE") {
  error="Original actor63 continuation executable absent";return false;
 }
 for(const auto& s:spans) {
  f.seekg(0x800+s.address-0x10000);std::uint64_t hash=14695981039346656037ULL;
  for(std::uint32_t i=0;i<s.bytes;++i) {char b=0;if(!f.get(b)){error="Truncated actor63 continuation leaf";return false;}
   hash=(hash^static_cast<unsigned char>(b))*1099511628211ULL;}
  if(hash!=s.hash){error="Original actor63 continuation leaf differs";return false;}
 }
 const std::uint32_t table[][2]={{0x6B38C,0x3E5D0},{0x6B19C,0x3B624},
  {0x6B8B8,0x3AF9C},{0x6B550,0x3AFCC},{0x6B82C,0x3B8B4},{0x6B84C,0x3F058},{0x6B8A8,0x3EFA8}};
 for(const auto& t:table) {
  f.seekg(0x800+t[0]-0x10000);unsigned char b[4]{};
  if(!f.read(reinterpret_cast<char*>(b),4)||
    (std::uint32_t(b[0])|(std::uint32_t(b[1])<<8)|(std::uint32_t(b[2])<<16)|(std::uint32_t(b[3])<<24))!=t[1]) {
   error="Original actor63 continuation dispatch differs";return false;}
 }
 out.ready=true;out.max_active_actors=l.max_actors;out.scene=scene;return true;
}
Status advance_selector_target_continuation(const SelectorTargetContinuationProfile& p,
 const CastleHubLevelRecords& l,bool admitted,std::uint64_t quantum,
 const CameraServiceBindings& bindings,bool complete,std::vector<ActorInstance>& actors,
 ActorOrderState& order,SelectorTargetStartupState& prefix,SelectorTargetContinuationState& state,
 SelectorTargetContinuationResult& r,std::string& error) {
 error.clear();r={};r.source_byte=prefix.source_byte;r.target_actor_id=bindings.root_actor_id;
 r.caller_actor_id=std::int32_t(p.scene.actor_index);
 if(!p.ready||p.max_active_actors!=l.max_actors)return fail(Status::InvalidProfile,"Actor63 continuation profile absent",r,error);
 if(!source(l,p.scene))return fail(Status::InvalidSource,"Actor63 continuation source differs",r,error);
 if(!prefix.prefix_applied||!prefix.metadata_known||prefix.metadata_dpsx_offset!=p.scene.metadata_dpsx_offset()||
    (prefix.source_byte!=p.scene.cursor_after_prefix()&&prefix.source_byte!=p.scene.cursor_suspended())||
    (!state.initialized&&(prefix.source_byte!=p.scene.cursor_after_prefix()||state.registered||state.yielded))||
    (state.initialized&&(!state.yielded||state.registered!=(prefix.source_byte==p.scene.cursor_suspended()))))
  return fail(Status::InvalidState,"Actual applied actor63 prefix/cursor required",r,error);
 if(quantum<prefix.dispatch_quantum||(state.initialized&&quantum<state.last_quantum))
  return fail(Status::InvalidQuantum,"Actor63 dispatch quantum moved backwards",r,error);
 if(state.initialized&&state.yielded&&quantum==state.last_quantum)
  return fail(Status::AwaitingNextQuantum,"Actor63 already yielded this quantum",r,error);
 if(state.registered||prefix.source_byte==p.scene.cursor_suspended())
  return fail(Status::ContinuationUnsupported,"Actor63 idle/callback/FSM after first yield is outside scope",r,error);
 if(!complete)return fail(Status::IncompleteNormalList,"Complete current normal list required",r,error);
 if(!valid_list(actors,order,p.max_active_actors))return fail(Status::InvalidList,"Current normal links/head differ",r,error);
 auto* actor=find(actors,std::int32_t(p.scene.actor_index));
 if(!actor||actor->entry.script_index!=p.scene.script_index||actor->entry.word_offset!=p.scene.entry_byte/4||
    actor->entry.dpsx_offset!=p.scene.entry_dpsx_offset()||!actor->normal_defaults_initialized||actor->locals.size()!=7)
  return fail(Status::InvalidActor,"Actual normal actor63/current locals required",r,error);
 if(!admitted){r.status=Status::NotAdmitted;return r.status;}
 if(actor->wait||(actor->flags_9c&0x14))return fail(Status::DispatchBlocked,"Actor63 wait/hold/stop prevents admitted dispatch",r,error);
 if(bindings.root_actor_id==-1) {
  actor->flags_9c|=2;state.initialized=true;state.yielded=true;state.last_quantum=quantum;
  r.status=Status::RetryRootMissing;r.yielded=true;return r.status;
 }
 auto* target=find(actors,bindings.root_actor_id);
 if(!target)return fail(Status::MissingRootActor,"Non-null original root binding absent from normal list",r,error);
 if(target==actor)return fail(Status::UnsupportedSelfTarget,"Original self-root ordering is outside finite scope",r,error);
 if(actor->locals[3]!=0)return fail(Status::UnsupportedLocals,"Actor63 nonzero local3 progress branch is unqualified",r,error);
 if(actor->triggers.size()!=1||actor->trigger_count_raw!=1||actor->triggers[0][0]!=0||(actor->flags_9c&0x100))
  return fail(Status::InvalidInbox,"Fresh actor63 slot0 storage required; cannot reset live registration",r,error);
 // All admission/fallible work is complete. Original3E4CC detach and insert
 // BEFORE target; pointers remain stable because the vector is not resized.
 auto* previous=find(actors,actor->previous_actor_id);auto* next=find(actors,actor->next_actor_id);
 if(previous)previous->next_actor_id=actor->next_actor_id;else order.head_actor_id=actor->next_actor_id;
 if(next)next->previous_actor_id=actor->previous_actor_id;
 const auto caller=std::int32_t(p.scene.actor_index);
 auto* before=find(actors,target->previous_actor_id);
 if(before)before->next_actor_id=caller;else order.head_actor_id=caller;
 actor->next_actor_id=target->actor_id;actor->previous_actor_id=target->previous_actor_id;target->previous_actor_id=caller;
 actor->backup_pose={actor->pose.angles_q12,actor->pose.position};
 actor->flags_a0|=0x10080;actor->flags_9c=(actor->flags_9c&~2u)|0x102;
 actor->triggers[0]={8,0x44D000,p.scene.dpsx_offset(0x1B0),0};
 prefix.source_byte=p.scene.cursor_suspended();state.initialized=true;state.registered=true;state.yielded=true;state.last_quantum=quantum;
 r.status=Status::Yielded;r.source_byte=p.scene.cursor_suspended();r.reordered=true;r.backup_copied=true;
 r.inbox_registered=true;r.yielded=true;r.callback={std::uint32_t(p.scene.script_index),0x1B0/4,p.scene.dpsx_offset(0x1B0)};return r.status;
}
}
