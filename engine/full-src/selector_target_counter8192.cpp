#include "selector_target_counter8192.h"
#include <fstream>

namespace hp1native {
struct SelectorTargetCounter8192Access {static bool ready(const SelectorTargetCounter8192Profile& p){return p.ready_;}
 static const SelectorTargetSceneSite& scene(const SelectorTargetCounter8192Profile& p){return p.scene_;}
 static std::int32_t route_first(const SelectorTargetCounter8192Profile& p){return p.route_first_;}
 static std::int32_t route_last(const SelectorTargetCounter8192Profile& p){return p.route_last_;}};
namespace {
using S=SelectorTargetCounter8192Status;
std::uint64_t fnv(const std::uint8_t* p,std::size_t n){std::uint64_t h=14695981039346656037ull;while(n--)h=(h^*p++)*1099511628211ull;return h;}
unsigned raw(const std::array<std::uint8_t,36>& b,unsigned a,unsigned n){unsigned v=0;for(unsigned i=0;i<n;++i)v|=unsigned(b[a+i])<<(8*i);return v;}
bool token(NpcFloorDomainOwnerToken a,NpcFloorDomainOwnerToken b){return a.owner&&a.generation&&a.owner==b.owner&&a.generation==b.generation;}
bool constructor_collision(const ActorInstance& a,const NativeActorCollisionSnapshot& old){
 if(a.collision.flags||a.collision.floor_piece!=-2||a.collision.height!=4096||a.collision.radius!=1024||a.collision.vertical_offset||a.collision.wall_material||a.collision.floor_height_known||a.collision.wall_angle_known)return false;
 const std::pair<unsigned,unsigned> writes[]={{6,0},{7,0},{12,0xfe},{13,0xff},{16,0},{17,0x10},{18,0},{19,0},{30,0},{38,0},{39,0},{40,0},{41,4},{42,0},{43,0}};
 for(const auto& b:writes)if((old.known_bytes&(std::uint64_t{1}<<b.first))&&old.bytes[b.first]!=b.second)return false;
 return true;
}
// The scene bank and its entering actor come from the SHARED accessor. Two more
// things are now read from THIS map instead of being demanded:
//   * the "all four parameters are zero" assertion is GONE (it is scene data,
//     satisfied by only 3 of the 14 scene-carrying maps - the same removal r62
//     made in selector_target_startup.cpp);
//   * the fixed 156..158 route and the literal waypoint156 field assertions are
//     GONE and replaced by THIS actor's own first..last chain, validated only for
//     the measured chain form (selector_target_route.h).
// The whole-map/bank fingerprints below are NOT part of that decision and stay
// EXACT, so they remain a NAMED residual in the stage receipt: a map whose bank,
// counts or animation differ still refuses BY NAME.
bool source(const CastleHubLevelRecords& l,const SelectorTargetSceneSite& scene,std::int32_t& first,std::int32_t& last){
 if(!scene.program_ready||scene.entry_actors!=1||l.actors.size()!=120||l.scripts.size()!=64||l.animations.size()<=28)return false;
 const auto& s=l.scripts[scene.script_index];if(s.payload.offset!=scene.payload_offset||s.payload.size!=scene.payload_size||s.words.size()!=scene.payload_size/4)return false;
 std::uint64_t h=14695981039346656037ull;for(auto w:s.words)for(unsigned i=0;i<4;++i)h=(h^((w>>(8*i))&255))*1099511628211ull;if(h!=0x689a41f103da655eull)return false;
 const auto& a=l.actors[scene.actor_index];if(a.script_index!=scene.script_index||a.entry_byte_offset!=scene.entry_byte||a.entry_offset!=scene.entry_dpsx_offset()||a.parameters.size()!=4||a.locals!=7||a.triggers!=1||a.flags||a.wait!=127)return false;
 first=a.first_waypoint_index;last=a.last_waypoint_index;
 std::string route_reason;
 if(!discover_selector_target_route(l,first,last,route_reason))return false;
 const auto& animation=l.animations[28];if(animation.entire.offset!=0x324e4||animation.total_frames!=124||fnv(animation.raw_header.data(),animation.raw_header.size())!=0x055205d93f331056ull||animation.entire.offset>l.dpsx.size()||animation.raw_header.size()>l.dpsx.size()-animation.entire.offset)return false;
 for(unsigned i=0;i<animation.raw_header.size();++i)if(animation.raw_header[i]!=l.dpsx[animation.entire.offset+i])return false;
 return true;
}
S fail(S status,std::string& error,const char* detail){error=detail;return status;}
}
bool prepare_selector_target_counter8192(const std::filesystem::path& executable,const CastleHubLevelRecords& level,SelectorTargetCounter8192Profile& out,std::string& error){
 error.clear();
 SelectorTargetSceneSite scene;
 {const auto status=discover_selector_target_scene(level,scene,error);
  if(status!=SelectorTargetSceneStatus::ProgramPresent)return false;
  if(scene.entry_actors!=1){error="Original selector target scene entry actor is ambiguous in this map";return false;}}
 std::int32_t first=0,last=0;
 if(!source(level,scene,first,last)){error="Original actor63 counter8192 source differs";return false;}
 // Qualifies all unchanged original dispatcher/leaf/atan/GTE-command source
 // bytes, not a runtime instruction interpreter.
 std::ifstream f(executable,std::ios::binary|std::ios::ate);if(!f||f.tellg()!=432128){error="Original counter8192 executable size/open";return false;}
 std::vector<std::uint8_t> b(432128);f.seekg(0);if(!f.read(reinterpret_cast<char*>(b.data()),std::streamsize(b.size()))||fnv(b.data(),b.size())!=0x01ac5fbd8197d1c9ull){error="Original counter8192 executable changed";return false;}
 SelectorTargetMessageContinuationProfile prior;if(!prepare_selector_target_message_continuation(executable,level,prior,error))return false;
 SelectorTargetCounter8192Profile p;p.ready_=true;p.scene_=scene;p.route_first_=first;p.route_last_=last;out=p;return true;
}
S plan_selector_target_counter8192(const SelectorTargetCounter8192Profile& profile,const CastleHubLevelRecords& level,const NativeActorContactsProfile& contacts,const NpcFloorDomainProfile& domain,const TerrainCollision& terrain,bool admitted,std::uint64_t quantum,const ActorInstance& a,const SelectorTargetStartupState& prefix,const SelectorTargetMessageState& message,const SelectorTargetMessageReturnStack& stack,const ActorInstance& root,const SelectorTargetCounter8192Observations& o,const NpcFloorDomainPoolObservation& pool,const NativeActorCollisionSnapshot& old,SelectorTargetCounter8192Result& out,std::string& error){
 error.clear();const auto& scene=SelectorTargetCounter8192Access::scene(profile);std::int32_t first=0,last=0;
 if(!SelectorTargetCounter8192Access::ready(profile)||!source(level,scene,first,last)||
    first!=SelectorTargetCounter8192Access::route_first(profile)||last!=SelectorTargetCounter8192Access::route_last(profile))
  return fail(S::UnqualifiedSource,error,"Qualified original counter8192 source required");
 if(!admitted)return S::NotAdmitted;
 if(a.actor_id!=std::int32_t(scene.actor_index)||a.entry.script_index!=scene.script_index||a.entry.word_offset!=scene.entry_byte/4||a.entry.dpsx_offset!=scene.entry_dpsx_offset()||a.construction_pool!=ActorInstance::ConstructionPool::Normal||!a.normal_defaults_initialized||a.locals.size()!=7||a.model_index!=-1||a.animation_index!=-1)return fail(S::InvalidActor,error,"Actual untouched normal actor63/current locals required");
 if(!prefix.prefix_applied||!prefix.metadata_known||prefix.metadata_dpsx_offset!=scene.metadata_dpsx_offset()||prefix.source_byte!=0x3e0||!message.callback_active||!message.yielded||!message.consumed_enqueue_sequence)return fail(S::InvalidState,error,"Actual active callback3E0 required");
 if(quantum<message.last_quantum||quantum<prefix.dispatch_quantum)return fail(S::InvalidQuantum,error,"Counter8192 dispatch quantum moved backwards");
 if(quantum==message.last_quantum)return S::AwaitingNextQuantum;
 if(a.wait||(a.flags_9c&~0x04000000u)!=0x142||(a.flags_a0&0x100)||a.triggers.size()!=1||a.trigger_count_raw!=1||a.triggers[0]!=std::array<std::uint32_t,4>{{8,0x44d000,scene.dpsx_offset(0x1b0),0}})return fail(S::InvalidState,error,"Exact active callback flags/wait/pending0 required");
 if(!stack.source_observed||stack.depth!=1||stack.frames[0].script_index!=scene.script_index||stack.frames[0].word_offset!=0x450/4||stack.frames[0].dpsx_offset!=scene.dpsx_offset(0x450))return fail(S::InvalidReturnStack,error,"Exact saved450 depth1 required");
 if(!o.waypoint_links_observed||!o.backup_observed||!o.shared137_known||!o.global12_known||!o.current_root_selector_observed||!o.current_root_pose_observed||!o.constructor_collision_observed||!o.no_intervening_collision_writers||o.observed_quantum!=quantum||!token(o.owner_token,pool.current_owner_token)||!token(o.owner_token,old.owner_token))return fail(S::UnknownObservations,error,"Actual current root/domain/constructor writer provenance required");
 if(o.shared137!=8192||a.locals[1]||a.locals[2]||a.locals[6]||a.waypoints.first!=first||a.waypoints.last!=last||a.waypoints.current!=first)return fail(S::UnsupportedRoute,error,"Observed8192 unchanged local1/2/6 and own first-waypoint chain required");
 if(!constructor_collision(a,old))return fail(S::UnknownObservations,error,"Current collision storage contradicts untouched normal constructor provenance");
 if(o.current_root_actor_id!=13||root.actor_id!=13||root.pose.position[0]!=100477||root.pose.position[2]!=8887)return fail(S::UnsupportedRoute,error,"Actual coincident-XZ current root13 route required");
 auto query_pool=pool;bool found=false,root_found=false;
 for(auto& m:query_pool.normal_actors){if(m.actor_id==13){if(!m.position_observed||m.position!=root.pose.position)return fail(S::InvalidCurrentDomain,error,"Current root pose differs from owner domain");root_found=true;}if(m.actor_id==63){if(!m.flags_observed||m.flags_9c!=a.flags_9c||m.flags_a0!=a.flags_a0||!m.position_observed||m.position!=a.pose.position)return fail(S::InvalidCurrentDomain,error,"Current actor63 observation differs");found=true;}}
 if(!found||!root_found)return fail(S::InvalidCurrentDomain,error,"Current root13/actor63 normal members required");
 SelectorTargetCounter8192Result r;r.quantum=quantum;r.actor_after=a;r.prefix_after=prefix;r.message_after=message;r.return_stack_after=stack;r.global12_after=o.global12+4096u;
 // Source24C/250 global increment and258 local4 precede F6 and mandatory C0.
 // They remain local plan values until the entire bounded route is qualified.
 auto& actor=r.actor_after;actor.locals[4]=8192;actor.flags_9c&=~0x04000002u;
 const auto& w=level.waypoints[std::size_t(first)].raw;
 for(unsigned i=0;i<3;++i){actor.pose.angles_q12[i]=std::int32_t(std::int16_t(raw(w,8+2*i,2)))*4096;actor.pose.position[i]=std::int32_t(raw(w,16+4*i,4));}actor.pose.position_padding=raw(w,28,4);
 for(auto& m:query_pool.normal_actors)if(m.actor_id==63){m.position=actor.pose.position;m.flags_9c=actor.flags_9c;}
 const auto c0=query_native_actor_floor_contacts(contacts,domain,terrain,actor,actor.pose.position,query_pool,old,r.collision,error);
 if(c0!=NativeActorContactsStatus::Ok){if(c0==NativeActorContactsStatus::DynamicGeometryRequired)error="Mandatory source260 C0 has eligible unsupported dynamic geometry";else if(error.empty())error="Mandatory source260 C0 provider refused";return S::CollisionRefusal;}
 r.mandatory_c0_byte=0x260;
 actor.collision.flags=r.collision.collision_flags;actor.collision.floor_piece=r.collision.floor_piece;actor.collision.floor_height=r.collision.floor_height;actor.collision.floor_height_known=true;
 // Original060 returns268: flags6000 shifted by2 -> local5=6144/local6=0.
 actor.locals[5]=6144;actor.locals[6]=0;
 // Exact298 F5 copies all eight root words and padding knownness. Its source
 // heading/metric are zero because this bound requires coincident current XZ.
 actor.pose=root.pose;r.global5_after=0;r.global148_after=0;r.global6_transient=6144;
 r.animation68={28,0x324e4,124,0x310};r.global6_after=0;
 // Source310 command dominates334 root-animation read in the immediate OR:
 // its value need not be guessed to prove first yield324 at original34C.
 actor.flags_9c|=2;actor.wait=0;r.prefix_after.source_byte=0x324;r.message_after.last_quantum=quantum;r.message_after.yielded=true;r.yielded=true;r.source_byte=0x324;out=std::move(r);return S::Yielded;
}
} // namespace hp1native


