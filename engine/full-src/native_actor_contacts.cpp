#include "native_actor_contacts.h"
#include <cstring>
#include <fstream>

namespace hp1native {
struct NativeActorContactsAccess {static bool ready(const NativeActorContactsProfile& p){return p.ready_;}};
namespace {
std::uint64_t fnv(const std::uint8_t* p,std::size_t n){std::uint64_t h=14695981039346656037ull;while(n--)h=(h^*p++)*1099511628211ull;return h;}
bool same(NpcFloorDomainOwnerToken a,NpcFloorDomainOwnerToken b){return a.owner&&a.generation&&a.owner==b.owner&&a.generation==b.generation;}
unsigned value(const NativeActorCollisionSnapshot& s,unsigned a,unsigned n){unsigned v=0;for(unsigned i=0;i<n;++i)v|=unsigned(s.bytes[a+i])<<(8*i);return v;}
bool known(const NativeActorCollisionSnapshot& s,unsigned a,unsigned n){const auto mask=((std::uint64_t{1}<<n)-1)<<a;return (s.known_bytes&mask)==mask;}
std::int32_t signed32(unsigned v){std::int32_t x;std::memcpy(&x,&v,4);return x;}
void write(NativeActorFloorContactResult& r,unsigned a,unsigned n,unsigned v){for(unsigned i=0;i<n;++i)r.collision_after.bytes[a+i]=std::uint8_t(v>>(8*i));const auto mask=((std::uint64_t{1}<<n)-1)<<a;r.written_bytes|=mask;r.collision_after.known_bytes|=mask;}
NativeActorContactsStatus fail(NativeActorContactsStatus s,std::string& e,const char* text){e=text;return s;}
}
bool prepare_native_actor_contacts(const std::filesystem::path& executable,NativeActorContactsProfile& out,std::string& error){
 error.clear();try{
  std::ifstream f(executable,std::ios::binary|std::ios::ate);if(!f||f.tellg()!=432128){error="Original normal C0 executable size/open";return false;}
  std::vector<std::uint8_t> b(432128);f.seekg(0);if(!f.read(reinterpret_cast<char*>(b.data()),std::streamsize(b.size()))||std::memcmp(b.data(),"PS-X EXE",8)){error="Original normal C0 executable read/header";return false;}
  if(fnv(b.data()+0x800+0x39934-0x10000,0x90)!=0x7d3da60702afb673ull||fnv(b.data()+0x800+0x42cc8-0x10000,0x808)!=0xcf3f77e46fb6e5d3ull||fnv(b.data()+0x800+0x3484c-0x10000,0xe8)!=0x48c37d47099e1e77ull){error="Original normal C0/constructor source changed";return false;}
  // Constructor collision words are checked individually; their stores do not
  // establish initialized floor surface/face, auxiliary fields or wall angle.
  for(const auto& p:{std::pair<unsigned,unsigned>{0x3485c,0xa60000ee},{0x34860,0xa462000c},{0x3486c,0xac440010},{0x34878,0xa4400026},{0x34884,0xac430028},{0x34890,0xa040001e},{0x34920,0xae0000c8},{0x34924,0xae0000cc}}){
   const auto off=0x800+p.first-0x10000;unsigned w=0;for(unsigned i=0;i<4;++i)w|=unsigned(b[off+i])<<(8*i);if(w!=p.second){error="Original normal constructor collision source changed";return false;}}
  NativeActorContactsProfile candidate;candidate.ready_=true;out=candidate;return true;
 }catch(const std::exception& ex){error=ex.what();return false;}
}
NativeActorContactsStatus query_native_actor_floor_contacts(const NativeActorContactsProfile& profile,const NpcFloorDomainProfile& domain_profile,const TerrainCollision& terrain,const ActorInstance& actor,const TerrainPosition& probe,const NpcFloorDomainPoolObservation& pool,const NativeActorCollisionSnapshot& old,NativeActorFloorContactResult& out,std::string& error){
 using S=NativeActorContactsStatus;error.clear();
 if(!NativeActorContactsAccess::ready(profile))return fail(S::UnqualifiedSource,error,"Qualified normal C0 source required");
 const auto source_flags=actor.flags_9c&~0x40000u;
 const bool normal_first=source_flags==0x140&&!(actor.flags_a0&0x100);
 const bool npc_first=source_flags==0&&actor.flags_a0==0x10004;
 if(!normal_first&&!npc_first)return fail(S::UnsupportedQuery,error,"Qualified normal140 or NPC0/A010004 first-query source class required");
 if(actor.actor_id<0||probe!=actor.pose.position||!same(old.owner_token,pool.current_owner_token)||old.actor_id!=actor.actor_id)return fail(S::InvalidCurrentObservation,error,"Current actor/probe/collision owner differs");
 if(!known(old,6,2)||value(old,6,2)!=0||actor.collision.flags!=0)return fail(S::UnqualifiedOldCollision,error,"Current source-known zero collision flags required");
 // The source wrapper temporarily clears40000 on the query member. Preserve the
 // actual owner observation and transform only this local query-call snapshot.
 auto effective=pool;bool member=false;
 for(auto& a:effective.normal_actors)if(a.actor_id==actor.actor_id){if(!a.flags_observed||a.flags_9c!=actor.flags_9c||a.flags_a0!=actor.flags_a0||!a.position_observed||a.position!=probe)return fail(S::InvalidCurrentObservation,error,"Current query member flags/position differ");a.flags_9c&=~0x40000u;member=true;}
 if(!member)return fail(S::InvalidCurrentObservation,error,"Current normal query member absent");
 NpcFloorDomainQueryObservation q;q.owner_token=old.owner_token;q.actor_id=actor.actor_id;q.probe_observed=q.flags_observed=true;q.probe=probe;q.flags_9c=actor.flags_9c&~0x40000u;q.flags_a0=actor.flags_a0;
 NativeActorFloorContactResult r;r.actor_id=actor.actor_id;r.owner_token=old.owner_token;r.probe=probe;r.original_flags_9c=actor.flags_9c;r.query_flags_9c=q.flags_9c;r.flags_a0=actor.flags_a0;r.collision_after=old;
 r.source_class=npc_first?NativeActorFloorSourceClass::NpcFirstZero:NativeActorFloorSourceClass::NormalFirst140;
 const auto admission=admit_npc_floor_domain(domain_profile,effective,q,r.dynamic_domain,error);
 if(admission==NpcFloorDomainStatus::DynamicGeometryRequired)return S::DynamicGeometryRequired;
 if(admission!=NpcFloorDomainStatus::NoDynamicCandidates||!r.dynamic_domain.complete_empty)return S::DynamicDomainRefusal;
 if(query_terrain_vertical(terrain,{probe,q.flags_9c,1024},r.static_contacts)!=TerrainStatus::Ok)return fail(S::TerrainRefusal,error,"Original static-terrain kernel refused");
 const auto& t=r.static_contacts;const auto& chosen=t.floor_below_probe.found?t.floor_below_probe:t.floor_above_probe;
 unsigned flags=value(old,6,2);
 if(chosen.found){write(r,0,4,unsigned(chosen.height));write(r,4,1,chosen.surface);flags=(flags&~2u)|1u;write(r,12,2,chosen.piece);write(r,14,2,chosen.face);}
 else write(r,4,1,14);
 if(std::int8_t(r.collision_after.bytes[4])==14){write(r,0,4,unsigned(-65536));flags&=~3u;}
 write(r,6,2,flags);
 const bool floor=chosen.found&&std::int8_t(chosen.surface)!=14;
 write(r,20,4,floor?unsigned(chosen.height):unsigned(-65536));write(r,28,1,floor?chosen.surface:14);
 write(r,24,4,unsigned(-65536));write(r,29,1,14);
 const auto& c=r.collision_after;r.floor_height=signed32(value(c,0,4));r.floor_surface=c.bytes[4];r.collision_flags=std::uint16_t(flags);r.floor_piece=std::int16_t(value(c,12,2));r.floor_face=std::int16_t(value(c,14,2));r.floor_piece_known=known(c,12,2);r.floor_face_known=known(c,14,2);
 r.static_auxiliary_height=signed32(value(c,20,4));r.static_auxiliary_surface=c.bytes[28];r.dynamic_auxiliary_height=signed32(value(c,24,4));r.dynamic_auxiliary_surface=c.bytes[29];out=std::move(r);return S::Ok;
}
} // namespace hp1native
