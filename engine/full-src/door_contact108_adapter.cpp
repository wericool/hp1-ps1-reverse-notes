#include "door_contact108_adapter.h"
#include "door_program_site.h"
#include <fstream>
#include <cstring>
namespace hp1native {
struct DoorContact108AdapterAccess {static bool ready(const DoorContact108AdapterProfile& p){return p.ready_;}static int model(const DoorContact108AdapterProfile& p){return p.model_index_;}static const DoorProgramSite& site(const DoorContact108AdapterProfile& p){return p.site_;}};
namespace {
std::uint64_t hash(const std::uint8_t* p,std::size_t n){std::uint64_t h=14695981039346656037ULL;while(n--)h=(h^*p++)*1099511628211ULL;return h;}
unsigned value(const NativeActorCollisionSnapshot& s,unsigned a,unsigned n){unsigned v=0;for(unsigned i=0;i<n;++i)v|=unsigned(s.bytes[a+i])<<(8*i);return v;}
bool known(const NativeActorCollisionSnapshot& s,unsigned a,unsigned n){const auto mask=((std::uint64_t{1}<<n)-1)<<a;return (s.known_bytes&mask)==mask;}
bool same(NpcFloorDomainOwnerToken a,NpcFloorDomainOwnerToken b){return a.owner&&a.generation&&a.owner==b.owner&&a.generation==b.generation;}
std::int32_t signed32(unsigned x){std::int32_t result;std::memcpy(&result,&x,4);return result;}
void write(NativeActorFloorContactResult& r,unsigned a,unsigned n,unsigned v){for(unsigned i=0;i<n;++i)r.collision_after.bytes[a+i]=std::uint8_t(v>>(8*i));const auto mask=((std::uint64_t{1}<<n)-1)<<a;r.written_bytes|=mask;r.collision_after.known_bytes|=mask;}
NativeActorContactsStatus fail(NativeActorContactsStatus s,std::string& e,const char* text){e=text;return s;}
}
bool prepare_door_contact108_adapter(const std::filesystem::path& exe,const CastleHubLevelRecords& l,DoorContact108AdapterProfile& out,std::string& error){
 error.clear();try{
  std::ifstream f(exe,std::ios::binary|std::ios::ate);if(!f||f.tellg()!=0x69800){error="Door108 immutable source extent";return false;}
  std::vector<std::uint8_t> b(0x69800);f.seekg(0);if(!f.read(reinterpret_cast<char*>(b.data()),std::streamsize(b.size()))||hash(b.data(),b.size())!=0x01AC5FBD8197D1C9ULL){error="Door108 immutable source changed";return false;}
  // r71: the literal 0xC0 source sites belong to the SHARED child program and are
  // pinned at their own offsets by the single accessor; the resource id and the
  // source record come from THIS map's own bytes instead of T1L1M001's script49.
  DoorProgramSite site;std::string reason;
  if(discover_door_program_site(l,site,reason)!=DoorProgramSiteStatus::Present){error=reason.empty()?"Door108 source program absent":reason;return false;}
  ActorResourceReference model;if(resolve_actor_resource_reference(l,ActorResourceReference::Kind::Model,site.resource_dpsx[0],model)!=ActorInstantiationStatus::Ok){error="Door108 actual model reference absent";return false;}
  DoorContact108AdapterProfile p;p.model_index_=int(model.index);p.site_=site;p.ready_=true;out=p;return true;
 }catch(const std::exception& e){error=e.what();return false;}
}
NativeActorContactsStatus query_door_contact108_adapter(const DoorContact108AdapterProfile& profile,const NpcFloorDomainProfile& domain,const TerrainCollision& terrain,const ActorInstance& actor,const hp1_native::gameplay::ActorState& asl,const DoorContact108QueryObservation& o,const NpcFloorDomainPoolObservation& pool,const NativeActorCollisionSnapshot& old,NativeActorFloorContactResult& out,std::string& error){
 using S=NativeActorContactsStatus;error.clear();
 const auto& site=DoorContact108AdapterAccess::site(profile);
 // r71 measured correction: the observation's source_byte is the guest's OWN
 // source address (in T1L1M001 the old module compared against the literal
 // 0x8FE10 = script49 payload 0x8EE00 + 0x1010, and against word 0x1010/4 for the
 // cursor and the typed return).  Both are derived here from THIS map's own child
 // record: the dpsx address for the comparison and the word offset for the cursor.
 constexpr std::uint32_t s1010=DoorProgramSite::child_site_1010;
 constexpr std::uint32_t s1030=DoorProgramSite::child_site_1030;
 constexpr std::uint32_t s1050=DoorProgramSite::child_site_1050;
 constexpr std::uint32_t s1694w=DoorProgramSite::child_site_1694/4;
 if(!DoorContact108AdapterAccess::ready(profile))return fail(S::UnqualifiedSource,error,"Door108 qualified source profile required");
 if((actor.flags_9c&~0x40000u)!=0x108||actor.flags_a0||actor.model_index!=DoorContact108AdapterAccess::model(profile)||actor.parent_actor_id!=static_cast<std::int32_t>(site.carrier_actor)||actor.entry.script_index!=site.child_script||actor.entry.word_offset!=DoorProgramSite::child_entry_byte/4||actor.entry.dpsx_offset!=site.child_entry_dpsx||!actor.normal_defaults_initialized||actor.construction_pool!=ActorInstance::ConstructionPool::Normal)
  return fail(S::UnsupportedQuery,error,"Door108 actual current child/model/class required");
 if(!o.query_admitted||!o.current_owned_boundary_observed||!o.query_identity||o.child_actor_id!=actor.actor_id||
  (o.source_byte!=s1010&&o.source_byte!=s1030&&o.source_byte!=s1050)||asl.cursor!=o.source_byte/4||asl.position_q12!=actor.pose.position||asl.flags!=actor.flags_9c||asl.flags_a0!=actor.flags_a0||asl.wait||actor.wait||asl.stack_size!=1||asl.stack_kind[0]!=hp1_native::gameplay::ValueKind::ScriptReturn||asl.stack_script[0]!=site.child_script||asl.stack[0]!=static_cast<std::int32_t>(s1694w)||old.actor_id!=actor.actor_id||!same(old.owner_token,pool.current_owner_token))
  return fail(S::InvalidCurrentObservation,error,"Door108 current owned typed ASL query boundary required");
 if(!known(old,6,2)||value(old,6,2)!=actor.collision.flags)
  return fail(S::UnqualifiedOldCollision,error,"Door108 current source-known collision flags required");
 if(o.source_byte==s1010){if(value(old,6,2)!=0)return fail(S::UnqualifiedOldCollision,error,"Door108 first C0 requires actual constructor flags0");}
 else if(!o.previous_collision_commit_observed||o.previous_query_source_byte!=(o.source_byte==s1030?s1010:s1030)||!known(old,4,1)||old.bytes[4]!=14)
  return fail(S::InvalidCurrentObservation,error,"Door108 conditional C0 requires preceding committed surface14");
 auto effective=pool;bool found=false;
 for(auto& member:effective.normal_actors)if(member.actor_id==actor.actor_id){
  if(!member.flags_observed||member.flags_9c!=actor.flags_9c||member.flags_a0!=actor.flags_a0||!member.position_observed||member.position!=actor.pose.position||!member.model_observed||member.model_index!=actor.model_index)
   return fail(S::InvalidCurrentObservation,error,"Door108 current query member differs from owned pool");
  member.flags_9c&=~0x40000u;found=true;
 }
 if(!found)return fail(S::InvalidCurrentObservation,error,"Door108 current query member absent");
 NpcFloorDomainQueryObservation query;query.owner_token=old.owner_token;query.actor_id=actor.actor_id;query.probe_observed=query.flags_observed=true;query.probe=actor.pose.position;query.flags_9c=actor.flags_9c&~0x40000u;query.flags_a0=actor.flags_a0;
 NativeActorFloorContactResult r;r.actor_id=actor.actor_id;r.owner_token=old.owner_token;r.probe=actor.pose.position;r.original_flags_9c=actor.flags_9c;r.query_flags_9c=query.flags_9c;r.flags_a0=actor.flags_a0;r.collision_after=old;
 const auto admitted=admit_npc_floor_domain(domain,effective,query,r.dynamic_domain,error);
 if(admitted==NpcFloorDomainStatus::DynamicGeometryRequired)return S::DynamicGeometryRequired;
 if(admitted!=NpcFloorDomainStatus::NoDynamicCandidates||!r.dynamic_domain.complete_empty)return S::DynamicDomainRefusal;
 if(query_terrain_vertical(terrain,{query.probe,query.flags_9c,1024},r.static_contacts)!=TerrainStatus::Ok)return fail(S::TerrainRefusal,error,"Door108 original terrain query refused");
 const auto& chosen=r.static_contacts.floor_below_probe.found?r.static_contacts.floor_below_probe:r.static_contacts.floor_above_probe;
 unsigned flags=value(old,6,2);
 if(chosen.found){write(r,0,4,unsigned(chosen.height));write(r,4,1,chosen.surface);flags=(flags&~2u)|1u;write(r,12,2,chosen.piece);write(r,14,2,chosen.face);}else write(r,4,1,14);
 if(std::int8_t(r.collision_after.bytes[4])==14){write(r,0,4,unsigned(-65536));flags&=~3u;}
 write(r,6,2,flags);const bool floor=chosen.found&&std::int8_t(chosen.surface)!=14;
 write(r,20,4,floor?unsigned(chosen.height):unsigned(-65536));write(r,28,1,floor?chosen.surface:14);write(r,24,4,unsigned(-65536));write(r,29,1,14);
 const auto& c=r.collision_after;r.floor_height=signed32(value(c,0,4));r.floor_surface=c.bytes[4];r.collision_flags=std::uint16_t(flags);r.floor_piece=std::int16_t(value(c,12,2));r.floor_face=std::int16_t(value(c,14,2));r.floor_piece_known=known(c,12,2);r.floor_face_known=known(c,14,2);r.static_auxiliary_height=signed32(value(c,20,4));r.static_auxiliary_surface=c.bytes[28];r.dynamic_auxiliary_height=signed32(value(c,24,4));r.dynamic_auxiliary_surface=c.bytes[29];out=std::move(r);return S::Ok;
}
}
