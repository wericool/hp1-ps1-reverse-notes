#include "door_controller_loop.h"
#include "door_program_site.h"
#include <algorithm>
#include <fstream>
#include <stdexcept>
namespace hp1native {
struct DoorControllerLoopAccess {
 static bool ready(const DoorControllerLoopProfile& p){return p.ready_;}
 static int model(const DoorControllerLoopProfile& p){return p.model_;}
 static int animation(const DoorControllerLoopProfile& p){return p.animation_;}static const DoorProgramSite& site(const DoorControllerLoopProfile& p){return p.site_;}
};
namespace {
namespace g=hp1_native::gameplay;
using S=DoorControllerLoopStatus;
// r71/r72: the twelve the child bank names, from THIS map, never T1L1M001.
std::array<std::int32_t,12> site_parameters(const DoorProgramSite& s){std::array<std::int32_t,12> p{};for(std::size_t i=0;i<3;++i)p[i]=static_cast<std::int32_t>(s.resource_dpsx[i]);std::copy(s.carrier_parameters.begin(),s.carrier_parameters.end(),p.begin()+3);return p;}
std::uint64_t hash(const std::uint8_t* p,std::size_t n){std::uint64_t h=14695981039346656037ULL;for(std::size_t i=0;i<n;++i)h=(h^p[i])*1099511628211ULL;return h;}
std::uint32_t rd(const std::uint8_t* p){return std::uint32_t(p[0])|(std::uint32_t(p[1])<<8)|(std::uint32_t(p[2])<<16)|(std::uint32_t(p[3])<<24);}
bool equal_token(const NpcFloorDomainOwnerToken& a,const NpcFloorDomainOwnerToken& b){return a.owner&&a.generation&&a.owner==b.owner&&a.generation==b.generation;}
S fail(S s,std::string& error,const char* text){error=text;return s;}
// r71/r72 SOURCE, map-derived.  The whole-record FNV-1a 0x672FD54ABD31E02B is
// DELETED (measured: it holds in exactly ONE of the 21 Door-carrying maps, so it
// was that map's data, not a rule).  The second animation is this map's bank
// operand 12 and its header words are pinned exactly; the shared child program is
// pinned by the accessor.
bool source(const CastleHubLevelRecords& l,const DoorProgramSite& site){
 if(site.bank_script>=l.scripts.size())return false;
 const auto& s=l.scripts[site.bank_script];if(s.payload.offset!=site.bank_payload)return false;
 ActorResourceReference ref;if(resolve_actor_resource_reference(l,ActorResourceReference::Kind::Animation,site.resource_dpsx[2],ref)!=ActorInstantiationStatus::Ok||ref.index>=l.animations.size())return false;
 const auto& a=l.animations[ref.index];if(a.trigger_count!=2||a.total_frames!=59||a.has_position_deltas||a.triggers.size!=8||a.triggers.offset>l.dpsx.size()||8>l.dpsx.size()-a.triggers.offset)return false;
 return rd(a.raw_header.data())==2&&rd(a.raw_header.data()+8)==59&&rd(a.raw_header.data()+12)==1&&rd(a.raw_header.data()+16)==0&&rd(l.dpsx.data()+a.triggers.offset)==0x0002001E&&rd(l.dpsx.data()+a.triggers.offset+4)==0x00080003;
}
bool local_state(const ActorInstance& a,const g::ActorState& s,const DoorControllerLoopObservation& o,const std::array<std::int32_t,12>& params){
 if(a.locals.size()!=28||s.local_count!=28)return false;
 for(std::size_t i=0;i<28;++i){
  if(a.locals[i]!=s.locals[i]||o.current_locals[i]!=a.locals[i]||s.local_kind[i]!=g::ValueKind::Integer)return false;
  std::int32_t expected=0;if(i<12)expected=params[i];if(i==24)expected=4096;
  constexpr std::array<std::int32_t,7> produced{{2,22528,43827,21709,41780,23756,44236}};
  if(i>=14&&i<=20)expected=produced[i-14];
  if(a.locals[i]!=expected)return false;
 }
 return true;
}
// r72: the 14 records compared here are the SAME accessor-derived records the
// startup prefix committed (original ASL 0x0C handler 0x3B8B4 applied to THIS
// map's own child record).  The r71 stage had a SECOND, invented copy of the
// callback rule here (child_payload + low16(displacement)), which is exactly why
// T1L1M001 regressed at this check; there is now one derivation only.
bool inbox(const ActorInstance& a,const DoorControllerLoopObservation& o,
 const std::array<DoorChildTrigger,14>& d14){
 if(a.trigger_count_raw!=14||a.triggers.size()!=14)return false;
 for(std::size_t i=0;i<14;++i){const auto& t=a.triggers[i];const auto& d=d14[i];
  if(t!=o.current_inboxes[i]||t[0]!=d.type||t[1]!=d.argument||t[2]!=d.callback_dpsx)return false;
  if(i==0){if(t[3]<4096||t[3]>0xF000||(t[3]&4095))return false;}
  else if(i==1){if(t[3])return false;}
  else if(i>=10){if(t[3]!=d.value)return false;}
 }
 return true;
}
bool pool_state(const NpcFloorDomainPoolObservation& pool,const DoorControllerLoopObservation& o,const ActorInstance& a,const NpcFloorDomainActorObservation*& root){
 if(!pool.complete||!equal_token(pool.snapshot_token,pool.current_owner_token)||!equal_token(o.owner_token,pool.current_owner_token)||pool.normal_actors.empty())return false;
 std::int32_t at=pool.normal_head_actor_id,previous=-1;std::size_t count=0;bool found=false;root=nullptr;
 while(at!=-1){if(++count>pool.normal_actors.size())return false;const NpcFloorDomainActorObservation* m=nullptr;
  for(const auto& x:pool.normal_actors)if(x.actor_id==at){if(m)return false;m=&x;}
  if(!m||!m->normal_member_observed||!m->flags_observed||m->previous_actor_id!=previous)return false;
  if(at==a.actor_id){if(!m->position_observed||!m->model_observed||m->position!=a.pose.position||m->flags_9c!=a.flags_9c||m->flags_a0!=a.flags_a0||m->model_index!=a.model_index||m->next_actor_id!=a.next_actor_id||m->previous_actor_id!=a.previous_actor_id)return false;found=true;}
  if(at==o.current_root_actor_id){if(!m->position_observed)return false;root=m;}
  previous=at;at=m->next_actor_id;
 }
 return count==pool.normal_actors.size()&&found&&root;
}
}
bool prepare_door_controller_loop(const std::filesystem::path& e,const CastleHubLevelRecords& l,DoorControllerLoopProfile& out,std::string& error){error.clear();try{
 DoorProgramSite site;std::string reason;if(discover_door_program_site(l,site,reason)!=DoorProgramSiteStatus::Present)throw std::runtime_error(reason.empty()?"Door loop program absent":reason);
 if(!source(l,site))throw std::runtime_error("Door loop source record differs from its own site");
 std::ifstream f(e,std::ios::binary|std::ios::ate);if(!f||f.tellg()!=0x69800)throw std::runtime_error("Door loop original extent");std::vector<std::uint8_t> b(0x69800);f.seekg(0);
 if(!f.read(reinterpret_cast<char*>(b.data()),std::streamsize(b.size()))||hash(b.data(),b.size())!=0x01AC5FBD8197D1C9ULL)throw std::runtime_error("Door loop original executable differs");
 ActorResourceReference m,a;if(resolve_actor_resource_reference(l,ActorResourceReference::Kind::Model,site.resource_dpsx[0],m)!=ActorInstantiationStatus::Ok||resolve_actor_resource_reference(l,ActorResourceReference::Kind::Animation,site.resource_dpsx[2],a)!=ActorInstantiationStatus::Ok)throw std::runtime_error("Door loop source resource binding absent");
 DoorControllerLoopProfile p;p.ready_=true;p.model_=int(m.index);p.animation_=int(a.index);p.site_=site;out=p;return true;
 }catch(const std::exception& x){error=x.what();return false;}}
S plan_door_controller_loop(const DoorControllerLoopProfile& p,const CastleHubLevelRecords& l,const ActorInstance& a,const g::ActorState& s,const DoorControllerLoopState& c,const DoorControllerLoopObservation& o,const NpcFloorDomainPoolObservation& pool,const g::Globals& globals,const g::ProgressState& progress,DoorControllerLoopPlan& out,std::string& error){
 error.clear();if(!DoorControllerLoopAccess::ready(p))return fail(S::InvalidProfile,error,"Door loop profile absent");
 const auto& site=DoorControllerLoopAccess::site(p);const auto params=site_parameters(site);
 if(!source(l,site))return fail(S::InvalidSource,error,"Door loop source record changed");
 std::array<DoorChildTrigger,DoorProgramSite::child_trigger_count> triggers{};
 std::string trigger_reason;
 if(!derive_door_child_triggers(l,site,triggers,trigger_reason))return fail(S::InvalidSource,error,trigger_reason.c_str());
 if(!o.update_admitted||!o.normal_membership_owned||!o.category_owned||!o.admission_mask_owned||!o.asl_owned||!o.locals_owned||!o.inboxes_owned||!o.globals_owned||!o.progress_owned||!o.root_binding_owned||!o.owner_token.owner||!o.owner_token.generation||!o.update_identity||!o.dispatch_quantum||o.update_identity<=c.last_update_identity||o.dispatch_quantum<=c.last_dispatch_quantum||o.child_actor_id!=a.actor_id||o.current_root_actor_id!=13||o.current_cursor_byte!=s.cursor*4||o.current_category!=0x10)return fail(S::InvalidObservation,error,"Door loop current admitted ownership missing/stale");
 if(o.current_admission_mask&&!(o.current_admission_mask&o.current_category))return fail(S::InvalidObservation,error,"Door loop source category admission mask excludes child");
 const bool first=s.cursor==0x16A8/4;if(!first&&s.cursor!=0x16F0/4)return fail(S::InvalidActor,error,"Door loop source cursor unsupported");
 if(a.actor_id!=121||a.parent_actor_id!=static_cast<std::int32_t>(site.carrier_actor)||a.entry.script_index!=site.child_script||a.entry.word_offset!=DoorProgramSite::child_entry_byte/4||a.entry.dpsx_offset!=site.child_entry_dpsx||a.construction_pool!=ActorInstance::ConstructionPool::Normal||!a.normal_defaults_initialized||a.opaque_extra_raw!=0x8000||a.collision_words_raw||a.model_index!=DoorControllerLoopAccess::model(p)||a.animation_index!=DoorControllerLoopAccess::animation(p)||a.animation_frame!=58||a.animation_rate!=4096||a.animation_context_present||a.pose.position!=std::array<std::int32_t,3>{{22528,5641,43008}}||a.pose.angles_q12!=std::array<std::int32_t,3>{{0,0xC00000,0}}||s.position_q12!=a.pose.position||a.flags_9c!=s.flags||a.flags_a0!=0x400000||s.flags_a0!=a.flags_a0||a.wait||s.wait||s.stack_size||!a.stream_selector_fields_known)return fail(S::InvalidActor,error,"Door loop actual owned actor/ASL differs");
 if(!c.owner_token.owner||!c.owner_token.generation||c.owner_token.owner!=o.owner_token.owner||c.owner_token.generation>o.owner_token.generation)return fail(S::InvalidObservation,error,"Door loop companion owner token differs/stale");
 if(!c.animation_fraction_known||!c.last_child_known||c.animation_fraction||c.last_child_actor_id!=-1)return fail(S::InvalidObservation,error,"Door loop fraction/typedDC no-child state absent");
 if(!local_state(a,s,o,params))return fail(S::InvalidActor,error,"Door loop exact params28/current locals differ");
 if(!inbox(a,o,triggers))return fail(S::InvalidInbox,error,"Door loop complete map-derived14 inbox records differ");
 const auto expected_flags=first?0x10Au:0x102u;if((a.flags_9c&~0x04000000u)!=expected_flags)return fail(S::InvalidActor,error,"Door loop current preupdate flags differ");
 const NpcFloorDomainActorObservation* root=nullptr;if(!pool_state(pool,o,a,root))return fail(S::InvalidPool,error,"Door loop complete reciprocal current normal/root snapshot absent");
 if(o.current_global2!=globals.values[2]||o.current_global4!=globals.values[4]||o.current_global121!=globals.values[121])return fail(S::InvalidObservation,error,"Door loop current globals differ");
 bool bit=false;if(!g::progress_bit(progress,1,bit)||!progress.ready)return fail(S::InvalidProgress,error,"Door loop current progression absent");
 if(o.current_progress_scalar0!=progress.scalars[0]||o.current_progress_bit1!=bit)return fail(S::InvalidObservation,error,"Door loop current scalar0/bit1 observation differs");
 // Source3534C clears114 and last-frame8 for this exact animation, producing
 // no type64 event. Evaluate all callback conditions before planning any write.
 if(a.triggers[0][3]==4096||(a.flags_9c&0x04000000u))return fail(S::CallbackDue,error,"Door loop genuine type32/type4 callback due; owned callback provider required");
 for(std::size_t i=2;i<10;++i)if(a.triggers[i][3])return fail(S::CallbackDue,error,"Door loop actual type8 pending callback due");
 if(bit||a.selector_field_160)return fail(S::NeedChildSpawn,error,"Door loop selector1000/bit1 requires qualified child50D9/typedDC branch");
 if(progress.scalars[0]!=0)return fail(S::UnsupportedBranch,error,"Door loop nonzero scalar0 top branch unqualified");
 // Exact current geometry is fixed and +/-333 cannot overflow. Source15F uses
 // inclusive boundaries. Even globals-gated near roots are outside this scope.
 const auto& rp=root->position;const bool inside=rp[0]>=21709-819&&rp[0]<=23756+819&&rp[2]>=41780-819&&rp[2]<=44236+819;
 if(inside)return fail(S::UnsupportedNearRoot,error,"Door loop current root inside source-expanded rectangle; contact path unqualified");
 try{DoorControllerLoopPlan next;next.actor_after=a;next.asl_after=s;next.companion_after=c;auto& r=next.receipt;
  r.owner_token=o.owner_token;r.child_actor_id=a.actor_id;r.root_actor_id=13;r.update_identity=o.update_identity;r.dispatch_quantum=o.dispatch_quantum;r.source_begin_byte=first?0x16A8:0x16F0;r.source_yield_byte=0x16F8;r.next_cursor_byte=0x16F0;
  r.preupdate_executed=true;r.animation_completed=first;r.eligible_trigger_phase=true;r.trigger32_before=a.triggers[0][3];r.trigger32_after=r.trigger32_before-4096;
  r.globals_skip_rectangle=globals.values[4]!=0||(std::uint32_t(globals.values[2])&0x100u)!=0;r.rectangle_tested=!r.globals_skip_rectangle;r.root_outside_rectangle=true;
  r.field81_null_write_requested=first;r.clear_e0_requested=r.clear_130_requested=true;r.yielded=true;
  next.actor_after.triggers[0][3]=r.trigger32_after;next.actor_after.flags_9c=0x102;next.actor_after.locals[21]=0;
  next.asl_after.flags=0x102;next.asl_after.cursor=0x16F0/4;next.asl_after.locals[21]=0;
  next.companion_after.owner_token=o.owner_token;next.companion_after.animation_events_known=true;next.companion_after.animation_fraction=next.companion_after.animation_events=0;next.companion_after.last_child_actor_id=-1;next.companion_after.last_update_identity=o.update_identity;next.companion_after.last_dispatch_quantum=o.dispatch_quantum;
  out=std::move(next);return S::Yielded;
 }catch(const std::exception&){return fail(S::AllocationFailure,error,"Door loop atomic plan allocation failed");}
}
}
