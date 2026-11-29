#include "selector_target_empty_follow.h"
#include <algorithm>
#include <cstring>
#include <fstream>
#include <new>
namespace hp1native {
struct SelectorTargetEmptyFollowAccess {
 static bool ready(const SelectorTargetEmptyFollowProfile& p){return p.ready_;}
 static std::uint64_t angles(const SelectorTargetEmptyFollowProfile& p){return p.angle_hash_;}
 static const ActorSelectorDistanceProfile& distance(const SelectorTargetEmptyFollowProfile& p){return p.distance_;}
 static const SelectorTargetSceneSite& scene(const SelectorTargetEmptyFollowProfile& p){return p.scene_;}
 static std::int32_t route_first(const SelectorTargetEmptyFollowProfile& p){return p.route_first_;}
 static std::int32_t route_last(const SelectorTargetEmptyFollowProfile& p){return p.route_last_;}
};
namespace {
using S=SelectorTargetEmptyFollowStatus;
std::uint64_t hash(const std::uint8_t* b,std::size_t n){std::uint64_t h=14695981039346656037ull;while(n--)h=(h^*b++)*1099511628211ull;return h;}
std::uint64_t angles_hash(const SourceAngleTable& t){std::uint64_t h=14695981039346656037ull;for(auto v:t.values){const auto u=std::uint16_t(v);h=(h^std::uint8_t(u))*1099511628211ull;h=(h^std::uint8_t(u>>8))*1099511628211ull;}return h;}
std::uint32_t raw(const std::uint8_t* b,unsigned n=4){std::uint32_t v=0;for(unsigned i=0;i<n;++i)v|=std::uint32_t(b[i])<<(8*i);return v;}
std::int32_t signed32(std::uint32_t v){return std::int32_t(v<=0x7fffffffu?std::int64_t(v):std::int64_t(v)-0x100000000ll);}
bool token(NpcFloorDomainOwnerToken a,NpcFloorDomainOwnerToken b){return a.owner&&a.generation&&a.owner==b.owner&&a.generation==b.generation;}
S fail(S s,std::string& e,const char* message){e=message;return s;}
// The scene bank and its entering actor come from the SHARED accessor. Two more
// things are now READ from THIS map instead of being demanded:
//   * the "all four parameters are zero" assertion is GONE (scene data; satisfied
//     by only 3 of the 14 scene-carrying maps, exactly as r62 removed in startup);
//   * the fixed 156..158 route, the literal 36-byte records and the literal
//     waypoint157 value/pad/pose are GONE, replaced by THIS actor's own first..last
//     chain validated for the measured chain form (selector_target_route.h).
// The whole-DPSX fingerprint and the map actor/script counts below are NOT part of
// that decision and stay EXACT, so they remain a NAMED residual in the receipt.
bool source(const CastleHubLevelRecords& l,const SelectorTargetSceneSite& scene,std::int32_t& first,std::int32_t& last){
 if(!scene.program_ready||scene.entry_actors!=1||l.dpsx.size()!=873380||hash(l.dpsx.data(),l.dpsx.size())!=0xf3882643fc118e1dull||l.actors.size()!=120||l.scripts.size()!=64||!l.max_actors)return false;
 const auto& s=l.scripts[scene.script_index];if(s.payload.offset!=scene.payload_offset||s.payload.size!=scene.payload_size||s.words.size()!=scene.payload_size/4)return false;
 for(unsigned i=0;i<s.words.size();++i)if(s.words[i]!=raw(l.dpsx.data()+s.payload.offset+4*i))return false;
 const auto& a=l.actors[scene.actor_index];if(a.script_index!=scene.script_index||a.entry_byte_offset!=scene.entry_byte||a.entry_offset!=scene.entry_dpsx_offset()||a.parameters.size()!=4||a.locals!=7||a.triggers!=1)return false;
 first=a.first_waypoint_index;last=a.last_waypoint_index;
 std::string route_reason;
 if(!discover_selector_target_route(l,first,last,route_reason))return false;
 for(std::int32_t i=first;i<=last;++i){const auto& w=l.waypoints[std::size_t(i)];
  for(unsigned j=0;j<3;++j)if(w.pose.position[j]!=signed32(raw(w.raw.data()+16+4*j))||w.pose.rotation[j]!=raw(w.raw.data()+8+2*j,2))return false;}
 return true;
}
bool pool(const NpcFloorDomainPoolObservation& p,const SelectorTargetEmptyFollowObservations& o,const ActorInstance& a,const ActorInstance& root,std::uint32_t capacity){
 if(!p.complete||!token(p.snapshot_token,p.current_owner_token)||!token(o.owner_token,p.current_owner_token)||p.normal_actors.empty()||p.normal_actors.size()>capacity)return false;
 for(unsigned i=0;i<p.normal_actors.size();++i){const auto& n=p.normal_actors[i];if(n.actor_id<0||!n.normal_member_observed||!n.flags_observed)return false;for(unsigned j=0;j<i;++j)if(n.actor_id==p.normal_actors[j].actor_id)return false;}
 auto id=p.normal_head_actor_id;std::int32_t previous=-1;std::size_t count=0;bool self=false,player=false;
 while(id!=-1){auto it=std::find_if(p.normal_actors.begin(),p.normal_actors.end(),[&](const auto& n){return n.actor_id==id;});if(it==p.normal_actors.end()||++count>p.normal_actors.size()||it->previous_actor_id!=previous)return false;
  if(id==a.actor_id||id==root.actor_id){const auto& actor=id==a.actor_id?a:root;if(!it->position_observed||!it->model_observed||it->position!=actor.pose.position||it->flags_9c!=actor.flags_9c||it->flags_a0!=actor.flags_a0||it->model_index!=actor.model_index||it->previous_actor_id!=actor.previous_actor_id||it->next_actor_id!=actor.next_actor_id)return false;if(id==a.actor_id)self=true;else player=true;}
  previous=id;id=it->next_actor_id;
 }
 return count==p.normal_actors.size()&&self&&player;
}
}
bool prepare_selector_target_empty_follow(const std::filesystem::path& executable,const CastleHubLevelRecords& level,SelectorTargetEmptyFollowProfile& out,std::string& error){
 error.clear();
 SelectorTargetSceneSite scene;
 {const auto status=discover_selector_target_scene(level,scene,error);
  if(status!=SelectorTargetSceneStatus::ProgramPresent)return false;
  if(scene.entry_actors!=1){error="Original selector target scene entry actor is ambiguous in this map";return false;}}
 std::int32_t first=0,last=0;
 if(!source(level,scene,first,last)){error="Original full DPSX/script26/waypoint route source differs";return false;}
 std::ifstream f(executable,std::ios::binary|std::ios::ate);if(!f||f.tellg()!=432128){error="Original empty follow executable extent/open differs";return false;}
 std::vector<std::uint8_t> bytes(432128);f.seekg(0);if(!f.read(reinterpret_cast<char*>(bytes.data()),std::streamsize(bytes.size()))||hash(bytes.data(),bytes.size())!=0x01ac5fbd8197d1c9ull){error="Original full GAM fingerprint differs";return false;}
 SourceAngleTable angles;SelectorTargetEmptyFollowProfile p;if(!load_source_angle_table(executable,angles,error)||!prepare_actor_selector_distance(executable,p.distance_,error))return false;p.angle_hash_=angles_hash(angles);p.scene_=scene;p.route_first_=first;p.route_last_=last;p.ready_=true;out=p;return true;
}
static bool validate_terminal158_phase(const SelectorTargetEmptyFollowProfile& p,const CastleHubLevelRecords& l,
 bool admitted,std::uint64_t quantum,const ActorInstance& a,const SelectorTargetStartupState& prefix,
 const SelectorTargetMessageState& message,const SelectorTargetMessageReturnStack& stack,const ActorInstance& root,
 const SelectorTargetEmptyFollowObservations& o,const NpcFloorDomainPoolObservation& domain,
 std::uint32_t required_scene,std::string& error){
 auto refuse=[&](const char* e){error=e;return false;};
 const auto& scene=SelectorTargetEmptyFollowAccess::scene(p);
 std::int32_t first=0,last=0;
 if(!SelectorTargetEmptyFollowAccess::ready(p)||!source(l,scene,first,last)||
    first!=SelectorTargetEmptyFollowAccess::route_first(p)||last!=SelectorTargetEmptyFollowAccess::route_last(p))
  return refuse("Terminal384 full source unqualified");
 if(!admitted)return refuse("Terminal384 source update not admitted");
 if(a.actor_id!=std::int32_t(scene.actor_index)||a.entry.script_index!=scene.script_index||a.entry.word_offset!=scene.entry_byte/4||a.entry.dpsx_offset!=scene.entry_dpsx_offset()||
    a.construction_pool!=ActorInstance::ConstructionPool::Normal||!a.normal_defaults_initialized||a.locals.size()!=7||
    a.model_index!=-1||a.animation_index!=-1||root.actor_id!=13||root.construction_pool!=ActorInstance::ConstructionPool::Normal||
    !root.normal_defaults_initialized)return refuse("Terminal384 actual actor/root identity differs");
 if(!prefix.prefix_applied||!prefix.metadata_known||prefix.metadata_dpsx_offset!=scene.metadata_dpsx_offset()||prefix.source_byte!=0x384||
    !message.callback_active||!message.yielded||!message.consumed_enqueue_sequence||a.wait||a.flags_9c!=0x142||
    a.trigger_count_raw!=1||a.triggers.size()!=1||a.triggers[0]!=std::array<std::uint32_t,4>{{8,0x44d000,scene.dpsx_offset(0x1b0),0}}||
    a.locals[1]||a.locals[2]||a.locals[4]!=8192||a.locals[5]!=2048||a.locals[6])return refuse("Terminal384 yielded caller state differs");
 if(!quantum||quantum<=message.last_quantum||quantum<prefix.dispatch_quantum||o.quantum!=quantum)
    return refuse("Terminal384 fresh quantum required");
 if(!stack.source_observed||stack.depth!=1||stack.frames[0].script_index!=scene.script_index||stack.frames[0].word_offset!=0x450/4||
    stack.frames[0].dpsx_offset!=scene.dpsx_offset(0x450))return refuse("Terminal384 actual saved450 stack required");
 if(!o.request_identity||!o.admitted_update_observed||o.admitted_actor_id!=63||!o.root_binding_observed||o.root_actor_id!=13||
    !o.root_pose_observed||!o.waypoint_links_observed||!o.backup_observed||!o.shared137_observed||!o.global148_observed||
    o.current_waypoints.first!=a.waypoints.first||o.current_waypoints.last!=a.waypoints.last||
    o.current_waypoints.current!=a.waypoints.current||o.current_backup.angles_q12!=a.backup_pose.angles_q12||
    o.current_backup.position!=a.backup_pose.position)return refuse("Terminal384 current owned observations required");
 if(!pool(domain,o,a,root,l.max_actors))return refuse("Terminal384 fresh complete domain differs");
 if(o.shared137!=required_scene)return refuse("Terminal384 observed scene differs from this qualified branch");
 if(required_scene==0&&!o.global12_observed)return refuse("Terminal scene0 owned G12 observation required");
 if(a.waypoints.first!=first||a.waypoints.last!=last||a.waypoints.current!=last||
    l.waypoints[std::size_t(last)].next_index!=-1||
    l.waypoints[std::size_t(last)].pose.rotation[1]!=0||l.waypoints[std::size_t(last)].pose.position!=TerrainPosition{{100349,512,12950}})
    return refuse("Terminal384 actual last-waypoint binding differs");
 error.clear();return true;
}
bool validate_selector_target_terminal158_resume(const SelectorTargetEmptyFollowProfile& p,const CastleHubLevelRecords& l,
 bool admitted,std::uint64_t quantum,const ActorInstance& a,const SelectorTargetStartupState& prefix,
 const SelectorTargetMessageState& message,const SelectorTargetMessageReturnStack& stack,const ActorInstance& root,
 const SelectorTargetEmptyFollowObservations& o,const NpcFloorDomainPoolObservation& domain,std::string& error){
 return validate_terminal158_phase(p,l,admitted,quantum,a,prefix,message,stack,root,o,domain,8192,error);
}
bool validate_selector_target_terminal158_scene0_exit(const SelectorTargetEmptyFollowProfile& p,const CastleHubLevelRecords& l,
 bool admitted,std::uint64_t quantum,const ActorInstance& a,const SelectorTargetStartupState& prefix,
 const SelectorTargetMessageState& message,const SelectorTargetMessageReturnStack& stack,const ActorInstance& root,
 const SelectorTargetEmptyFollowObservations& o,const NpcFloorDomainPoolObservation& domain,std::string& error){
 return validate_terminal158_phase(p,l,admitted,quantum,a,prefix,message,stack,root,o,domain,0,error);
}
bool plan_selector_target_terminal158_main_wait(const SelectorTargetEmptyFollowProfile& p,const CastleHubLevelRecords& l,
 bool admitted,std::uint64_t quantum,const ActorInstance& a,const SelectorTargetStartupState& prefix,
 const SelectorTargetMessageState& message,const SelectorTargetMessageReturnStack& stack,const ActorInstance& root,
 const SelectorTargetEmptyFollowObservations& o,const NpcFloorDomainPoolObservation& domain,
 const hp1_native::gameplay::Globals& globals,SelectorTargetEmptyFollowPlan& output,std::string& error){
 auto refuse=[&](const char* e){error=e;return false;};
 const auto& scene=SelectorTargetEmptyFollowAccess::scene(p);
 std::int32_t first=0,last=0;
 if(!SelectorTargetEmptyFollowAccess::ready(p)||!source(l,scene,first,last)||
    first!=SelectorTargetEmptyFollowAccess::route_first(p)||last!=SelectorTargetEmptyFollowAccess::route_last(p)||
    !admitted)return refuse("Main450 source/update unqualified");
 if(a.actor_id!=std::int32_t(scene.actor_index)||a.entry.script_index!=scene.script_index||a.entry.word_offset!=scene.entry_byte/4||a.entry.dpsx_offset!=scene.entry_dpsx_offset()||
    a.construction_pool!=ActorInstance::ConstructionPool::Normal||!a.normal_defaults_initialized||a.locals.size()!=7||
    a.model_index!=-1||a.animation_index!=-1||a.wait||a.flags_9c!=0x102||root.actor_id!=13||
    !root.normal_defaults_initialized||root.construction_pool!=ActorInstance::ConstructionPool::Normal||
    a.trigger_count_raw!=1||a.triggers.size()!=1||a.triggers[0]!=std::array<std::uint32_t,4>{{8,0x44d000,scene.dpsx_offset(0x1b0),0}})
    return refuse("Main450 actual completed actor/root/inbox state differs");
 if(!prefix.prefix_applied||!prefix.metadata_known||prefix.metadata_dpsx_offset!=scene.metadata_dpsx_offset()||prefix.source_byte!=0x450||
    message.callback_active||!message.yielded||!message.consumed_enqueue_sequence||!stack.source_observed||stack.depth)
    return refuse("Main450 genuine callback completion and empty active return stack required");
 if(!quantum||quantum<=message.last_quantum||quantum<prefix.dispatch_quantum||o.quantum!=quantum||!o.request_identity||
    !o.admitted_update_observed||o.admitted_actor_id!=63||!o.root_binding_observed||o.root_actor_id!=13||
    !pool(domain,o,a,root,l.max_actors))return refuse("Main450 fresh owned admission/domain required");
 try{
  SelectorTargetEmptyFollowPlan next;next.actor_after=a;next.prefix_after=prefix;next.message_after=message;
  next.return_stack_after=stack;next.globals_after=globals;next.actor_after.flags_9c|=2u;
  next.message_after.last_quantum=quantum;next.message_after.yielded=true;
  auto& r=next.receipt;r.owner_token=o.owner_token;r.quantum=quantum;r.request_identity=o.request_identity;
  r.actor_id=63;r.root_actor_id=13;r.current_waypoint=a.waypoints.current;
  r.source_begin=r.source_yield=r.source_resume=0x450;
  r.begin_entry=r.yield_entry=r.resume_entry={std::uint32_t(scene.script_index),0x450/4,scene.dpsx_offset(0x450)};r.yielded=true;
  output=std::move(next);error.clear();return true;
 }catch(const std::bad_alloc&){return refuse("Main450 transaction storage allocation failed");}
}
S plan_selector_target_empty_follow(const SelectorTargetEmptyFollowProfile& p,const CastleHubLevelRecords& l,const SourceAngleTable& angles,bool admitted,std::uint64_t quantum,const ActorInstance& a,const SelectorTargetStartupState& prefix,const SelectorTargetMessageState& message,const SelectorTargetMessageReturnStack& stack,const ActorInstance& root,const SelectorTargetEmptyFollowObservations& o,const NpcFloorDomainPoolObservation& domain,const hp1_native::gameplay::Globals& globals,SelectorTargetEmptyFollowPlan& out,std::string& error){
 error.clear();const auto& scene=SelectorTargetEmptyFollowAccess::scene(p);std::int32_t first=0,last=0;
 if(!SelectorTargetEmptyFollowAccess::ready(p)||!source(l,scene,first,last)||
    first!=SelectorTargetEmptyFollowAccess::route_first(p)||last!=SelectorTargetEmptyFollowAccess::route_last(p)||
    !angles.ready||angles_hash(angles)!=SelectorTargetEmptyFollowAccess::angles(p))return fail(S::InvalidSource,error,"Qualified full source and unchanged original angle table required");
 if(!admitted)return S::NotAdmitted;
 if(a.actor_id!=std::int32_t(scene.actor_index)||a.entry.script_index!=scene.script_index||a.entry.word_offset!=scene.entry_byte/4||a.entry.dpsx_offset!=scene.entry_dpsx_offset()||a.construction_pool!=ActorInstance::ConstructionPool::Normal||!a.normal_defaults_initialized||a.locals.size()!=7||a.model_index!=-1||a.animation_index!=-1||root.actor_id!=13||root.construction_pool!=ActorInstance::ConstructionPool::Normal||!root.normal_defaults_initialized)return fail(S::InvalidActor,error,"Actual normal actor63/root13 required");
 if(!prefix.prefix_applied||!prefix.metadata_known||prefix.metadata_dpsx_offset!=scene.metadata_dpsx_offset()||prefix.source_byte!=0x268||!message.callback_active||!message.yielded||!message.consumed_enqueue_sequence||a.wait||a.flags_9c!=0x142||a.trigger_count_raw!=1||a.triggers.size()!=1||a.triggers[0]!=std::array<std::uint32_t,4>{{8,0x44d000,scene.dpsx_offset(0x1b0),0}}||a.locals[1]||a.locals[2]||a.locals[4]!=8192||a.locals[5]!=(a.waypoints.current==last?2048:6144)||a.locals[6])return fail(S::InvalidState,error,"Genuine empty post324 yielded268/current local route and no pending callback required");
 if(!quantum||quantum<=message.last_quantum||quantum<prefix.dispatch_quantum||o.quantum!=quantum)return fail(S::InvalidQuantum,error,"Fresh actual source quantum required");
 if(!stack.source_observed||stack.depth!=1||stack.frames[0].script_index!=scene.script_index||stack.frames[0].word_offset!=0x450/4||stack.frames[0].dpsx_offset!=scene.dpsx_offset(0x450))return fail(S::InvalidReturnStack,error,"Actual typed saved450 depth1 required");
 if(!o.request_identity||!o.admitted_update_observed||o.admitted_actor_id!=63||!o.root_binding_observed||o.root_actor_id!=13||!o.root_pose_observed||!o.waypoint_links_observed||!o.backup_observed||!o.shared137_observed||!o.global5_observed||!o.global6_observed||!o.global10_observed||!o.global12_observed||!o.global148_observed||o.current_waypoints.first!=a.waypoints.first||o.current_waypoints.last!=a.waypoints.last||o.current_waypoints.current!=a.waypoints.current||o.current_backup.angles_q12!=a.backup_pose.angles_q12||o.current_backup.position!=a.backup_pose.position)return fail(S::UnknownObservations,error,"Current admission/root/waypoint/backup/scene and globals observations required");
 if(!pool(domain,o,a,root,l.max_actors))return fail(S::InvalidDomain,error,"Complete current owned normal links/root13/query63 fields required");
 if(o.shared137!=8192)return fail(S::UnsupportedSceneChange,error,"Scene counter-change seek/contact branch unsupported");
 if(a.waypoints.first!=first||a.waypoints.last!=last||a.waypoints.current==first||a.waypoints.current>last)
  return fail(S::UnsupportedWaypoint,error,"Only a non-first current waypoint far follow is qualified");
 const auto& waypoint=l.waypoints[a.waypoints.current].pose.position;std::int32_t angle=0,metric=0;
 const auto dx=signed32(std::uint32_t(waypoint[0])-std::uint32_t(root.pose.position[0])),dz=signed32(std::uint32_t(waypoint[2])-std::uint32_t(root.pose.position[2]));
 if(!source_atan2(angles,dx,dz,angle)||!actor_selector_distance(SelectorTargetEmptyFollowAccess::distance(p),root.pose.position,waypoint,metric))return fail(S::UnsupportedMath,error,"Source bearing or metric domain refused");
 if(metric<10)return fail(S::UnsupportedNearWaypoint,error,"Near waypoint requires its actual helper/selector or last-waypoint provider");
 try{SelectorTargetEmptyFollowPlan r;r.actor_after=a;r.prefix_after=prefix;r.message_after=message;r.return_stack_after=stack;r.globals_after=globals;
  r.actor_after.pose=root.pose;r.actor_after.flags_9c=(a.flags_9c&~2u)|2u;
  r.globals_after.values[5]=signed32((std::uint32_t(angle)&0xfffu)<<12);r.globals_after.values[148]=0;r.globals_after.values[6]=a.locals[5];
  r.prefix_after.source_byte=0x268;r.message_after.last_quantum=quantum;r.message_after.yielded=true;
  auto& receipt=r.receipt;receipt.owner_token=o.owner_token;receipt.quantum=quantum;receipt.request_identity=o.request_identity;receipt.actor_id=63;receipt.root_actor_id=13;receipt.current_waypoint=a.waypoints.current;receipt.source_begin=receipt.source_resume=0x268;receipt.source_yield=0x374;
  receipt.begin_entry=receipt.resume_entry={std::uint32_t(scene.script_index),0x268/4,scene.dpsx_offset(0x268)};receipt.yield_entry={std::uint32_t(scene.script_index),0x374/4,scene.dpsx_offset(0x374)};receipt.horizontal_metric=metric;receipt.bearing_q12=r.globals_after.values[5];receipt.copied_root_pose=receipt.yielded=true;out=std::move(r);return S::Yielded;
 }catch(const std::bad_alloc&){return fail(S::AllocationFailure,error,"Empty follow plan storage allocation failed");}
}
} // namespace hp1native
