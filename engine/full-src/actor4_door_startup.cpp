#include "actor4_door_startup.h"
#include <algorithm>
#include <cstring>
#include <fstream>
#include <stdexcept>
namespace hp1native { namespace {
using ScriptState=hp1_native::gameplay::ActorState;
using Status=Actor4DoorStartupStatus;
// ---------------------------------------------------------------------------
// r70: THE DOOR BANK IS READ FROM THE MAP.
//
// What stood here before: actual_params (T1L1M001's eight parameters), prefix
// (T1L1M001's 35 bank words) and actual_record (T1L1M001's 64-byte map record),
// together with source() requiring l.actors[4] to BE that record.  That is the
// first map's own data promoted into a rule: the bank index is 4 only in
// T1L1M001, the carrier index 4 only there, and the eight parameters are the
// CARRIER's own record values, not a bank property.
//
// MEASURED over the 21 shipped maps carrying the bank
// (analysis/native/actor4-all-r70/probe_pre.json, bank_word_diff.py): every bank
// is exactly 35 words and 31 of them are IDENTICAL in all 21; exactly FOUR words
// are the map's own operands - 6, 9, 12 (the three 0xB1 resource DPSX ids) and 27
// (the 0xB1 child-entry DPSX id).  All 117 entering records enter at byte 8 with
// 11 locals.
//
// WHAT THE ORIGINAL DOES AT THE DOOR (from the original's bytes,
// analysis/native/actor4-all-r70/original_door_iteration_dump.txt):
//   0x36B5C  the MAP-ACTOR loop constructs ONE ACTOR PER RECORD - it loops the
//            map's own level+4 count (lhu 4(s3)) over 64-byte records, skips only
//            flags&0x400, and calls the constructor 0x346B0 for every other one;
//   0x346B0  copies each actor's script entry out of THAT RECORD's own fields;
//   0x35D5C/0x35E48/0x35E68  the PER-FRAME update walks the WHOLE actor list
//            (normal head 0x78A34/0x78B590, special head 0x78A3C, next pointer at
//            actor+0x0C) and calls the ASL interpreter 0x36EC4 on EACH actor;
//   0x36EC4  the interpreter reads actor+0x00 - that actor's OWN instruction
//            pointer - and stops on that actor's own flags (actor+0x9C & 0x12).
//   => the original ITERATES, but not over a "door carrier list": it iterates the
//      whole actor pool, and every record entering the bank is driven because
//      every record IS an actor.  There is NO selection field anywhere - not the
//      debug name, not the parameters, not the record index.
// This module reconstructs ONE finite original run, for the carrier record the
// map's OWN bytes identify first, which is the record the port already drove in
// T1L1M001 (record 4 is the first of that map's 11 carriers) - so T1L1M001 is
// bit-identical.  The other carriers are NAMED and COUNTED (site.carrier_count),
// never silently dropped, and never refused (refusing on multiplicity would be
// our invention: the original does not).  That single-instance scope is PORT
// POLICY and is labelled as such, not presented as recovered behaviour.
// ---------------------------------------------------------------------------
// Bank program shape.  31 of these 35 words are identical in ALL 21 Door banks;
// the four marked 0 are the map's own operands and are read, never pinned.
constexpr std::uint32_t door_bank_shape[35]={
    0x726F6F44u,0xCDCDCD00u,0x000000CFu,0x000000E2u,0xFFFFFFECu,
    0x000000B1u,0u,0x00080041u,
    0x000000B1u,0u,0x00090041u,
    0x000000B1u,0u,0x000A0041u,
    0x00080004u,0x00090004u,0x000A0004u,0x00000004u,
    0x00010004u,0x00020004u,0x00030004u,0x00040004u,
    0x00050004u,0x00060004u,0x00070004u,
    0x00000044u,0x000000B1u,0u,0x000000D9u,0x0000000Cu,
    0x0000001Cu,0x0000000Eu,0x00008000u,0x00000000u,0x000000B3u};
constexpr std::uint32_t door_bank_words=35;
constexpr std::uint32_t door_d9_word=0x70/4;          // bank word 28, invariant
constexpr std::uint32_t door_carrier_entry_byte=8;    // all 117 carriers
constexpr std::uint32_t door_carrier_locals=11;
constexpr std::uint32_t door_child_parameters=12;     // bank word 29, invariant
constexpr std::uint32_t door_child_locals=28;         // bank word 30, invariant
constexpr std::uint32_t door_child_triggers=14;       // bank word 31, invariant
constexpr std::uint32_t door_child_extra=0x8000;      // bank word 32, invariant
std::string bank_debug_name(const LevelScriptRecord& s){
    std::string name;
    if(s.words.empty())return name;
    for(std::size_t i=0;name.size()<32;++i){
        if(i>=s.words.size()*4)return std::string();
        const auto v=(s.words[i/4]>>((i%4)*8))&255u;
        if(v==0)return name;
        if(v<32||v>126)return std::string();
        name.push_back(char(v));
    }
    return std::string();
}
bool site_equal(const Actor4DoorBankSite& a,const Actor4DoorBankSite& b){
    return a.bank_script==b.bank_script&&a.bank_payload==b.bank_payload&&
        a.carrier_actor==b.carrier_actor&&a.carrier_count==b.carrier_count&&
        a.carrier_parameters==b.carrier_parameters&&a.resource_dpsx==b.resource_dpsx&&
        a.child_entry_dpsx==b.child_entry_dpsx&&a.child_script==b.child_script&&a.child_word==b.child_word;
}
Status fail(Status s,std::string& error,const char* msg){error=msg;return s;}
bool pose_equal(const ActorInstancePose& a,const ActorInstancePose& b){return a.angles_q12==b.angles_q12&&a.rotation_padding==b.rotation_padding&&a.rotation_padding_known==b.rotation_padding_known&&a.position==b.position&&a.position_padding==b.position_padding;}
bool actor_valid(const ActorInstance& a,const ScriptState& s,const Actor4DoorBankSite& site){
 return a.actor_id==static_cast<std::int32_t>(site.carrier_actor)&&a.entry.script_index==site.bank_script&&
 a.entry.word_offset==door_carrier_entry_byte/4&&a.entry.dpsx_offset==site.bank_payload+door_carrier_entry_byte&&
 a.construction_pool==ActorInstance::ConstructionPool::Normal&&a.normal_defaults_initialized&&
 a.locals.size()==door_carrier_locals&&s.local_count==door_carrier_locals&&s.stack_size==0&&s.wait==0&&s.position_q12==a.pose.position&&
 std::equal(site.carrier_parameters.begin(),site.carrier_parameters.end(),a.locals.begin())&&
 std::equal(site.carrier_parameters.begin(),site.carrier_parameters.end(),s.locals.begin());
}
bool request_valid(const Actor4DoorSpawnRequest& r,const Actor4DoorBankSite& site){
 const auto& d=r.descriptor;
 if(!r.request_identity||r.source_byte!=0x70||r.next_source_byte!=0x88||!r.parent.available||r.parent.actor_id!=static_cast<std::int32_t>(site.carrier_actor)||
 d.source_script_index!=site.bank_script||d.instruction_word!=door_d9_word||d.entry.script_index!=site.child_script||d.entry.word_offset!=site.child_word||d.entry.dpsx_offset!=site.child_entry_dpsx||d.parameter_count!=door_child_parameters||d.local_count!=door_child_locals||d.trigger_count_raw!=door_child_triggers||d.extra_raw!=door_child_extra||d.collision_words_raw||d.next_source_word!=0x88/4||d.parent_stack_values_consumed!=13||
 r.parameters[0]!=static_cast<std::int32_t>(site.resource_dpsx[0])||r.parameters[1]!=static_cast<std::int32_t>(site.resource_dpsx[1])||r.parameters[2]!=static_cast<std::int32_t>(site.resource_dpsx[2])||r.parameters[11]||!std::equal(site.carrier_parameters.begin(),site.carrier_parameters.end(),r.parameters.begin()+3))return false;
 for(unsigned i=0;i<3;++i)if(r.resources[i].dpsx_offset!=site.resource_dpsx[i]||r.resources[i].kind!=(i?ActorResourceReference::Kind::Animation:ActorResourceReference::Kind::Model))return false;
 return true;
}
std::uint32_t word(const std::vector<std::uint8_t>& b,std::uint32_t pc){auto q=0x800+pc-0x10000;if(q>b.size()||b.size()-q<4)throw std::runtime_error("Door original word extent");return std::uint32_t(b[q])|(std::uint32_t(b[q+1])<<8)|(std::uint32_t(b[q+2])<<16)|(std::uint32_t(b[q+3])<<24);}
} // namespace
Actor4DoorBankStatus resolve_actor4_door_bank(const CastleHubLevelRecords& l,Actor4DoorBankSite& out,std::string& reason){
    reason.clear();
    std::size_t found=0,banks=0;
    for(std::size_t i=0;i<l.scripts.size();++i)if(bank_debug_name(l.scripts[i])=="Door"){++banks;found=i;}
    if(banks==0){reason="Door bank absent from this map";return Actor4DoorBankStatus::BankAbsent;}
    if(banks>1){reason="Door bank ambiguous in this map";return Actor4DoorBankStatus::BankAmbiguous;}
    const auto& w=l.scripts[found].words;
    if(w.size()!=door_bank_words){reason="Door bank word count differs";return Actor4DoorBankStatus::BankShapeDiffers;}
    for(std::size_t i=0;i<door_bank_words;++i){
        if(i==6||i==9||i==12||i==27)continue;
        if(w[i]!=door_bank_shape[i]){reason="Door bank program shape differs";return Actor4DoorBankStatus::BankShapeDiffers;}
    }
    Actor4DoorBankSite site;
    site.bank_script=static_cast<std::uint32_t>(found);
    site.bank_payload=l.scripts[found].payload.offset;
    site.resource_dpsx={w[6],w[9],w[12]};
    site.child_entry_dpsx=w[27];
    std::uint32_t carriers=0;
    for(std::size_t i=0;i<l.actors.size();++i){
        const auto& a=l.actors[i];
        if(a.script_index!=found)continue;
        if(a.entry_byte_offset!=door_carrier_entry_byte||a.locals!=door_carrier_locals||a.parameters.size()!=site.carrier_parameters.size()){
            reason="Door carrier record shape differs";return Actor4DoorBankStatus::CarrierShapeDiffers;}
        if(carriers==0){
            site.carrier_actor=static_cast<std::uint32_t>(i);
            std::copy(a.parameters.begin(),a.parameters.end(),site.carrier_parameters.begin());
        }
        ++carriers;
    }
    if(carriers==0){reason="Door bank has no entering actor record";return Actor4DoorBankStatus::CarrierAbsent;}
    site.carrier_count=carriers;
    ActorScriptEntry entry;ActorInstantiationError error;
    if(resolve_actor_script_entry(l,site.child_entry_dpsx,entry,&error)!=ActorInstantiationStatus::Ok){
        reason=error.stage?error.stage:"Door child entry unresolved";return Actor4DoorBankStatus::ChildEntryUnresolved;}
    site.child_script=entry.script_index;site.child_word=entry.word_offset;
    out=site;return Actor4DoorBankStatus::Present;
}
bool prepare_actor4_door_startup(const std::filesystem::path& path,const CastleHubLevelRecords& l,Actor4DoorStartupProfile& out,std::string& error){
 error.clear();try{Actor4DoorBankSite site;
 if(resolve_actor4_door_bank(l,site,error)!=Actor4DoorBankStatus::Present)return false;
 std::ifstream f(path,std::ios::binary|std::ios::ate);if(!f)throw std::runtime_error("Door original open");auto n=f.tellg();if(n<0x800||n>4*1024*1024)throw std::runtime_error("Door original size");std::vector<std::uint8_t> b(static_cast<std::size_t>(n));f.seekg(0);if(!f.read(reinterpret_cast<char*>(b.data()),std::streamsize(b.size())))throw std::runtime_error("Door original read");
 const std::pair<std::uint32_t,std::uint32_t> pins[]={{0x3F10C,0x8C820000},{0x3F110,0x00000000},{0x3F114,0x24430004},{0x3F118,0xAC830000},{0x3F11C,0x8C430004},{0x3F120,0x24420008},{0x3F124,0xAC820000},{0x3F128,0x00431021},{0x3F12C,0x03E00008},{0x3F130,0xAC820020},{0x3E810,0x8C830000},{0x3E814,0x24020045},{0x3E818,0xAC62FFFC},{0x3E81C,0x8C850000},{0x3E820,0x3C030008},{0x3E824,0x8C63B528},{0x3E828,0x8CA20000},{0x3E82C,0x00000000},{0x3E830,0x00431021},{0x3E834,0xACA20000},{0x3E838,0x8C820000},{0x3E83C,0x8C830004},{0x3E840,0x8C450000},{0x3E844,0x24420004},{0x3E848,0xAC650000},{0x3E84C,0x24630004},{0x3E850,0xAC820000},{0x3E854,0x03E00008},{0x3E858,0xAC830004},{0x3EC80,0x8C830004},{0x3EC84,0x00052880},{0x3EC88,0x2462FFFC},{0x3EC8C,0xAC820004},{0x3EC90,0x8C820008},{0x3EC94,0x8C63FFFC},{0x3EC98,0x00A22821},{0x3EC9C,0x03E00008},{0x3ECA0,0xACA30000},{0x3E8F4,0x00052880},{0x3E8F8,0x8C820008},{0x3E8FC,0x8C830004},{0x3E900,0x00A22821},{0x3E904,0x8CA20000},{0x3E908,0x00000000},{0x3E90C,0xAC620000},{0x3E910,0x24630004},{0x3E914,0x03E00008},{0x3E918,0xAC830004},{0x3E7D4,0x8C820004},{0x3E7D8,0x00000000},{0x3E7DC,0xAC450000},{0x3E7E0,0x24420004},{0x3E7E4,0x03E00008},{0x3E7E8,0xAC820004},{0x3E79C,0x8C82009C},{0x3E7A0,0x00000000},{0x3E7A4,0x34420006},{0x3E7A8,0x03E00008},{0x3E7AC,0xAC82009C},{0x6B80C,0x0003E8F4},{0x6B81C,0x0003E8D4},{0x6B82C,0x0003B8B4},{0x6B840,0x0003EF34},{0x6B84C,0x0003F058},{0x6B854,0x0003EF94},{0x6B8A8,0x0003EFA8},{0x6B900,0x0003EC80},{0x6B90C,0x0003E7D4},{0x6B128,0x0003EDB8},{0x6B1CC,0x0003BF78},{0x6B200,0x0003B7F8},{0x6B29C,0x0003E810},{0x6B2A4,0x0003E79C},{0x6B314,0x0003F10C},{0x6B33C,0x0003E314},{0x6B4B4,0x0003B00C},{0x6B598,0x0003FF88}};
 for(const auto& pin:pins)if(word(b,pin.first)!=pin.second)throw std::runtime_error("Door original handler/dispatch mismatch");
 ActorInstantiationProfile ctor;ActorInstantiationError e;if(load_actor_instantiation_profile(path,ctor,&e)!=ActorInstantiationStatus::Ok)throw std::runtime_error("Door D9 constructor source mismatch");
 ActorD9Descriptor d;if(decode_actor_d9(l,site.bank_script,door_d9_word,site.child_entry_dpsx,d)!=ActorInstantiationStatus::Ok||d.entry.script_index!=site.child_script||d.entry.word_offset!=site.child_word||d.entry.dpsx_offset!=site.child_entry_dpsx||d.parameter_count!=door_child_parameters||d.local_count!=door_child_locals||d.trigger_count_raw!=door_child_triggers||d.extra_raw!=door_child_extra||d.collision_words_raw||d.next_source_word!=0x88/4)throw std::runtime_error("Actual Door D9 descriptor mismatch");
 Actor4DoorStartupProfile result;result.ready=true;result.site=site;out=result;return true;
 }catch(const std::exception& e){error=e.what();return false;}}
Status begin_actor4_door_startup(const Actor4DoorStartupProfile& profile,const CastleHubLevelRecords& l,const ActorInstance& a,ScriptState& s,const Actor4DoorStartupContext& c,Actor4DoorStartupState& state,Actor4DoorSpawnRequest& out,std::string& error){
 error.clear();if(!profile.ready)return fail(Status::InvalidProfile,error,"Door source profile missing");
 Actor4DoorBankSite site;if(resolve_actor4_door_bank(l,site,error)!=Actor4DoorBankStatus::Present)return Status::InvalidSource;
 if(!site_equal(site,profile.site))return fail(Status::InvalidSource,error,"Door source changed");
 if(state.phase==Actor4DoorStartupState::Phase::Stopped)return Status::AlreadyStopped;
 if(state.phase==Actor4DoorStartupState::Phase::AwaitingCommit)return Status::AwaitingCommit;
 if(!actor_valid(a,s,site)||s.cursor!=door_carrier_entry_byte/4||(s.flags&0x12)||a.flags_9c!=s.flags||a.flags_a0!=s.flags_a0)return fail(Status::InvalidActor,error,"Actual admitted actor4 startup checkpoint required");
 if(!c.update_admitted||!c.request_identity)return fail(Status::InvalidContext,error,"Door actual admission/quantum/request identity required");
 Actor4DoorSpawnRequest request;request.request_identity=c.request_identity;request.dispatch_quantum=c.dispatch_quantum;
 const std::uint32_t refs[]={site.resource_dpsx[0],site.resource_dpsx[1],site.resource_dpsx[2]};for(unsigned i=0;i<3;++i){if(resolve_actor_resource_reference(l,i?ActorResourceReference::Kind::Animation:ActorResourceReference::Kind::Model,refs[i],request.resources[i])!=ActorInstantiationStatus::Ok)return fail(Status::InvalidSource,error,"Door typed resource absent");request.parameters[i]=static_cast<std::int32_t>(refs[i]);}
 std::copy(site.carrier_parameters.begin(),site.carrier_parameters.end(),request.parameters.begin()+3);request.parameters[11]=0;
 if(decode_actor_d9(l,site.bank_script,door_d9_word,site.child_entry_dpsx,request.descriptor)!=ActorInstantiationStatus::Ok)return fail(Status::InvalidSource,error,"Door typed spawn decode failed");
 request.parent.available=true;request.parent.actor_id=a.actor_id;request.parent.next_actor_id=a.next_actor_id;request.parent.flags_a0=a.flags_a0;request.parent.pose=a.pose;request.parent.waypoints=a.waypoints;
 // CF Original bank word2 CF names script byte0. B1 operands retain map DPSX IDs.
 auto changed=s;changed.debug_name_offset=0;for(unsigned i=0;i<3;++i)changed.locals[8+i]=static_cast<std::int32_t>(refs[i]);changed.cursor=0x88/4;
 auto next=state;next.phase=Actor4DoorStartupState::Phase::AwaitingCommit;next.pending=request;
 out=request;state=next;s=changed;return Status::SpawnRequested;
}
Status acknowledge_actor4_door_spawn(const Actor4DoorStartupProfile& profile,const CastleHubLevelRecords& l,std::uint64_t identity,bool committed,ActorInstance& parent,const ActorInstance& child,ScriptState& s,Actor4DoorStartupState& state,std::string& error){
 error.clear();if(!profile.ready)return fail(Status::InvalidProfile,error,"Door source profile missing");
 Actor4DoorBankSite site;if(resolve_actor4_door_bank(l,site,error)!=Actor4DoorBankStatus::Present)return Status::InvalidSource;
 if(!site_equal(site,profile.site))return fail(Status::InvalidSource,error,"Door source changed");
 if(state.phase==Actor4DoorStartupState::Phase::Stopped)return Status::AlreadyStopped;
 if(state.phase!=Actor4DoorStartupState::Phase::AwaitingCommit||!committed||!identity||identity!=state.pending.request_identity)return fail(Status::InvalidCommit,error,"Matching actual Door allocation/link commit required");
 const auto& r=state.pending;
 if(!request_valid(r,site))return fail(Status::InvalidCommit,error,"Door pending request changed");
 if(!actor_valid(parent,s,site)||s.cursor!=0x88/4||(s.flags&0x12)||parent.flags_9c!=s.flags||parent.flags_a0!=s.flags_a0||s.debug_name_offset!=0||!pose_equal(parent.pose,r.parent.pose)||parent.flags_a0!=r.parent.flags_a0||parent.waypoints.first!=r.parent.waypoints.first||parent.waypoints.last!=r.parent.waypoints.last||parent.waypoints.current!=r.parent.waypoints.current)return fail(Status::InvalidCommit,error,"Door parent checkpoint changed before commit");
 for(unsigned i=0;i<3;++i)if(s.locals[8+i]!=r.parameters[i])return fail(Status::InvalidCommit,error,"Door resource local changed");
 const auto carrier=static_cast<std::int32_t>(site.carrier_actor);
 if(child.actor_id<0||child.actor_id==carrier||parent.next_actor_id!=child.actor_id||child.previous_actor_id!=carrier||child.next_actor_id!=r.parent.next_actor_id||child.parent_actor_id!=carrier||child.entry.script_index!=site.child_script||child.entry.word_offset!=site.child_word||child.entry.dpsx_offset!=site.child_entry_dpsx||child.locals.size()!=door_child_locals||!std::equal(r.parameters.begin(),r.parameters.end(),child.locals.begin())||!pose_equal(child.pose,r.parent.pose))return fail(Status::InvalidCommit,error,"Actual Door child/list/parameters do not match request");
 for(unsigned i=0;i<3;++i){parent.locals[8+i]=r.parameters[i];}parent.flags_9c=s.flags|6;s.flags=parent.flags_9c;s.cursor=0x8C/4;state.phase=Actor4DoorStartupState::Phase::Stopped;return Status::Stopped;
}
} // namespace hp1native
