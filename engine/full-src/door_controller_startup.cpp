#include "door_controller_startup.h"
#include "door_program_site.h"
#include <algorithm>
#include <fstream>
#include <cstring>
#include <cstdio>
#include <stdexcept>

namespace hp1native { namespace {
using Status=DoorControllerStartupStatus;
using ScriptState=hp1_native::gameplay::ActorState;
std::uint32_t read32(const std::uint8_t* p) {
    return std::uint32_t(p[0])|(std::uint32_t(p[1])<<8)|
        (std::uint32_t(p[2])<<16)|(std::uint32_t(p[3])<<24);
}
std::uint64_t hash(const std::uint8_t* p,std::size_t n) {
    std::uint64_t h=14695981039346656037ULL;
    for(std::size_t i=0;i<n;++i)h=(h^p[i])*1099511628211ULL;
    return h;
}
// r71/r72: the twelve the child's own bank names.  The three 0xB1 resource ids
// come from the map's bank operands, NOT from T1L1M001; the eight carrier
// parameters are the carrier record's OWN eight fields, which the D9 descriptor
// hands to the child as locals3..10.
std::array<std::int32_t,12> child_parameters(const DoorProgramSite& s) {
    std::array<std::int32_t,12> p{};
    for(std::size_t i=0;i<3;++i)p[i]=static_cast<std::int32_t>(s.resource_dpsx[i]);
    std::copy(s.carrier_parameters.begin(),s.carrier_parameters.end(),p.begin()+3);
    return p;
}
// r71/r72 SOURCE.  Every literal the r70 module compared T1L1M001 against now
// comes from the map's OWN bytes through the single door accessor:
//   scripts[49]      -> the map's own Door bank script
//   0x8EE00 / 0x1700 -> that bank record's own payload offset/size
//   FNV 0x672FD5...  -> DELETED.  Measured (analysis/native/door-family-r71/
//                       probe_pre.json): that whole-region hash holds in exactly
//                       ONE map (T1L1M001); it was that map's data, not a rule.
//   actors[4]        -> the map's own carrier record
//   parameters       -> the carrier's own parameters + the bank's own operands
// The bank program's own 35-word shape and the shared child program's windows are
// pinned EXACTLY by the accessor and refuse BY NAME otherwise.
bool source(const CastleHubLevelRecords& l,const DoorProgramSite& s) {
    if(s.bank_script>=l.scripts.size())return false;
    const auto& bank=l.scripts[s.bank_script];
    if(bank.payload.offset!=s.bank_payload)return false;
    if(s.bank_payload>l.dpsx.size())return false;
    if(bank.words.size()<DoorProgramSite::bank_program_bytes/4)return false;
    if(l.actors.size()<=s.carrier_actor)return false;
    const auto& carrier=l.actors[s.carrier_actor];
    // The carrier record enters the bank program at its own byte offset (the
    // measured 8 of all 117 carriers) - that is a RECORD property, never a child
    // program address.  Only the bank association and the parameter arity are
    // structural here; the accessor already pinned the record shape.
    return carrier.script_index==s.bank_script&&
        carrier.parameters.size()==s.carrier_parameters.size();
}
Status fail(Status status,std::string& e,const char* text) {e=text;return status;}
// r71/r72: the child start/contact poses are DERIVED from the map carrier record,
// not literal: the original constructor copies the record pose (LH<<12) and the
// CF/384 prefix rounds x/z, rotates yaw and steps y by 0x800.
// Measured copy of the original CF/384 rounding: (v+0x400) & ~0x7FF.
std::int32_t rounded_of(std::int32_t x){return static_cast<std::int32_t>((static_cast<std::uint32_t>(x)+0x400u)&0xFFFFF800u);}
bool child_poses(const CastleHubLevelRecords& l,const DoorProgramSite& site,
 std::array<std::int32_t,3>& start,std::array<std::int32_t,3>& contact){
 if(site.carrier_actor>=l.actors.size())return false;
 const auto& c=l.actors[site.carrier_actor];
 start=c.pose.position;start[0]=rounded_of(start[0]);start[2]=rounded_of(start[2]);
 // MEASURED against T1L1M001's own carrier record: the record pose IS the child
 // start pose {22528,4608,43008} (the constructor copies it unchanged), and the
 // old postcontact literal {{22528,6656,43008}} is that record pose with y stepped
 // by +0x800 -> 5632 then floored to 6656.
 contact=start;contact[1]=rounded_of(static_cast<std::int32_t>((static_cast<std::uint32_t>(start[1])+0x800u)));
 return true;}
bool actor_valid(const ActorInstance& a,const ScriptState& s,const DoorProgramSite& site,
    const std::array<std::int32_t,12>& parameters) {
    if(a.actor_id<120||a.parent_actor_id!=static_cast<std::int32_t>(site.carrier_actor)||
        a.entry.script_index!=site.child_script||
        a.entry.word_offset!=DoorProgramSite::child_entry_byte/4||
        a.entry.dpsx_offset!=site.child_entry_dpsx||
        a.construction_pool==ActorInstance::ConstructionPool::Special||!a.normal_defaults_initialized||
        a.opaque_extra_raw!=DoorProgramSite::child_extra_raw||
        a.trigger_count_raw!=DoorProgramSite::child_trigger_count||a.collision_words_raw||
        a.locals.size()!=DoorProgramSite::child_local_count||
        s.local_count!=DoorProgramSite::child_local_count||s.cursor!=DoorProgramSite::child_entry_byte/4||
        s.stack_size||a.wait||s.wait||a.flags_9c!=s.flags||a.flags_a0!=s.flags_a0||
        (s.flags&0x1F6)||a.model_index!=-1||a.animation_index!=-1||
        a.pose.position!=s.position_q12)return false;
    if(!std::equal(parameters.begin(),parameters.end(),a.locals.begin()))return false;
    for(std::size_t i=0;i<28;++i) {
        if(a.locals[i]!=s.locals[i]||s.local_kind[i]!=hp1_native::gameplay::ValueKind::Integer||
            (i>=12&&a.locals[i]!=0))return false;
    }
    return true;
}
// r72: the 14 register_trigger records of the map's OWN child record, derived
// ONCE by the accessor from the original ASL 0x0C handler's own instructions.
bool child_triggers(const CastleHubLevelRecords& l,const DoorProgramSite& site,
    std::array<DoorChildTrigger,DoorProgramSite::child_trigger_count>& out,std::string& why) {
    return derive_door_child_triggers(l,site,out,why);
}
} //namespace
bool prepare_door_controller_startup(const std::filesystem::path& path,
    const CastleHubLevelRecords& l,DoorControllerStartupProfile& out,std::string& error) {
    error.clear();
    try {
        DoorProgramSite site;std::string reason;
        if(discover_door_program_site(l,site,reason)!=DoorProgramSiteStatus::Present)
            throw std::runtime_error(reason.empty()?"Door program site absent":reason);
        if(!source(l,site))throw std::runtime_error("Door source record differs from its own site");
        std::ifstream f(path,std::ios::binary|std::ios::ate);
        if(!f||f.tellg()!=0x69800)throw std::runtime_error("Door original extent");
        std::vector<std::uint8_t> b(0x69800);f.seekg(0);
        if(!f.read(reinterpret_cast<char*>(b.data()),std::streamsize(b.size())))
            throw std::runtime_error("Door original read");
        if(!std::equal(b.begin(),b.begin()+8,"PS-X EXE"))throw std::runtime_error("Door original header");
        if(hash(b.data(),b.size())!=0x01AC5FBD8197D1C9ULL)
            throw std::runtime_error("Door original executable differs");
        const auto word=[&](std::uint32_t a){return read32(b.data()+0x800+a-0x10000);};
        // r72: the handler/dispatch/body table is the SAME evidence the accepted
        // r70 module pinned: 0x0C is EURO1.GAM 0x3B8B4 (dispatch word 0x6B82C),
        // 0x54 is the model binder, 0x41 the store local, 0x04 the load local,
        // 0x14 the zero branch, 0x44 the signed16 push, 0xCF the debug header,
        // 0x53 the signed-greater and 0x16 the jump.
        const std::pair<std::uint32_t,std::uint32_t> dispatch[]={
            {0x6B82C,0x3B8B4},{0x6B128,0x3EDB8},{0x6B900,0x3EC80},
            {0x6B80C,0x3E8F4},{0x6B84C,0x3F058},{0x6B90C,0x3E7D4},
            {0x6B314,0x3F10C},{0x6B124,0x3ECF0},{0x6B854,0x3EF94}};
        for(const auto& p:dispatch)if(word(p.first)!=p.second)
            throw std::runtime_error("Door original dispatch differs");
        struct Body {std::uint32_t address,extent;std::uint64_t checksum;};
        const Body bodies[]={
            {0x3B8B4,0x178,0xDD10295764442F11ULL},
            {0x3EDB8,0xB0,0xBE48D7CB3C292639ULL},
            {0x3EC80,0x24,0x1301D2320D9BA377ULL},
            {0x3E8F4,0x28,0x318DA0DC504E4C37ULL},
            {0x3F058,0x30,0x795784933462CED3ULL},
            {0x3E7D4,0x18,0x480618BF1BBD310FULL},
            {0x3F10C,0x28,0x318C27165D896F6DULL},
            {0x3ECF0,0x30,0x8942BBBAAB8F1A52ULL},
            {0x3EF94,0x14,0x28590F6296BFCB09ULL}};
        for(const auto& p:bodies)
            if(hash(b.data()+0x800+p.address-0x10000,p.extent)!=p.checksum)
                throw std::runtime_error("Door original handler differs");
        ActorResourceReference model;
        if(resolve_actor_resource_reference(l,ActorResourceReference::Kind::Model,
            site.resource_dpsx[0],model)!=ActorInstantiationStatus::Ok)
            throw std::runtime_error("Door typed model absent");
        // Retail54's type1 material case needs an additional pointed resource.
        // Actual Door model type is20, so that unowned dereference is excluded.
        const auto& m=l.models[model.index];
        if(read32(m.raw_header.data()+0x54)!=20||read32(m.raw_header.data()+0x5C)!=0||
            !std::equal(m.raw_header.begin(),m.raw_header.end(),l.dpsx.begin()+m.header.offset))
            throw std::runtime_error("Door actual model54 header differs");
        std::array<DoorChildTrigger,DoorProgramSite::child_trigger_count> triggers{};
        std::string trigger_reason;
        if(!child_triggers(l,site,triggers,trigger_reason))
            throw std::runtime_error(trigger_reason.empty()?"Door child trigger table unresolved":trigger_reason);
        DoorControllerStartupProfile result;
        result.ready=true;result.site=site;
        out=result;return true;
    }catch(const std::exception& e){error=e.what();return false;}
}
Status apply_door_controller_startup_prefix(const DoorControllerStartupProfile& p,
    const CastleHubLevelRecords& l,ActorInstance& a,ScriptState& s,
    const DoorControllerStartupObservation& o,DoorControllerStartupReceipt& out,std::string& error) {
    error.clear();
    if(!p.ready)return fail(Status::InvalidProfile,error,"Door source profile absent");
    if(!source(l,p.site))return fail(Status::InvalidSource,error,"Door source record changed");
    const auto parameters=child_parameters(p.site);
    if(!actor_valid(a,s,p.site,parameters))return fail(Status::InvalidActor,error,"Door actual fresh child checkpoint required");
    if(!o.update_admitted||!o.owned_live_child_observed||o.child_actor_id!=a.actor_id||
        !o.category_observed||o.category_mask_a4!=0)
        return fail(Status::InvalidObservation,error,"Door owned update and constructor category observation required");
    if(a.triggers.size()!=DoorProgramSite::child_trigger_count||!a.collision_extra_words.empty())
        return fail(Status::InvalidStorage,error,"Door exact trigger storage required");
    for(const auto& r:a.triggers)if(r!=std::array<std::uint32_t,4>{})
        return fail(Status::InvalidStorage,error,"Door live inbox cannot be overwritten");
    std::array<DoorChildTrigger,DoorProgramSite::child_trigger_count> triggers{};
    std::string trigger_reason;
    if(!child_triggers(l,p.site,triggers,trigger_reason))
        return fail(Status::InvalidSource,error,trigger_reason.c_str());
    // 15A4..15B0 compares signed local8 > 0x5000. Only the false branch
    // reaches 15CC/15D0 (local24=4096). The true path calls 1C4 and writes
    // local24=0; do not replace that unimplemented path with the false one.
    if(a.locals[8]>0x5000)
        return fail(Status::UnsupportedStartupBranch,error,
            "Door startup local8>0x5000 requires source15B4/1C4 branch");
    DoorControllerStartupReceipt receipt;receipt.child_actor_id=a.actor_id;
    receipt.dispatch_quantum=o.dispatch_quantum;
    if(resolve_actor_resource_reference(l,ActorResourceReference::Kind::Model,
        p.site.resource_dpsx[0],receipt.model)!=ActorInstantiationStatus::Ok)
        return fail(Status::InvalidSource,error,"Door model reference changed");
    const auto& m=l.models[receipt.model.index];
    if(read32(m.raw_header.data()+0x54)!=20||read32(m.raw_header.data()+0x5C)!=0||
        m.header.offset>l.dpsx.size()||m.raw_header.size()>l.dpsx.size()-m.header.offset||
        !std::equal(m.raw_header.begin(),m.raw_header.end(),l.dpsx.begin()+m.header.offset))
        return fail(Status::InvalidSource,error,"Door model54 source changed");
    try {
        auto changed=a;auto asl=s;
        // Source1590 CF -> debug text119; signed local8<=5000 takes15CC.
        asl.debug_name_offset=0x119;changed.locals[22]=asl.locals[22]=0;
        changed.locals[24]=asl.locals[24]=0x1000;
        changed.model_index=static_cast<std::int32_t>(receipt.model.index);
        changed.flags_a0&=~0x20u;changed.flags_9c&=~0x80u;
        // The 14 records come from the map's OWN child record through the single
        // accessor derivation (original ASL 0x0C handler 0x3B8B4).
        for(std::uint32_t slot=0;slot<DoorProgramSite::child_trigger_count;++slot) {
            const auto& t=triggers[slot];
            receipt.callbacks[slot]={p.site.child_script,t.callback_byte/4,t.callback_dpsx};
            if(t.type==8u){changed.flags_9c|=0x100;++receipt.registered_message_records;}
            changed.triggers[slot]={t.type,t.argument,t.callback_dpsx,t.pending};
            ++receipt.registered_records;
        }
        asl.flags=changed.flags_9c;asl.flags_a0=changed.flags_a0;asl.cursor=0x168C/4;
        receipt.model_bound=true;receipt.category_mask_a4_after=o.category_mask_a4;
        a=std::move(changed);s=asl;out=receipt;return Status::AppliedToBoundary;
    }catch(const std::bad_alloc&){return fail(Status::AllocationFailure,error,"Door native copy allocation failed");}
}
Status apply_door_controller_to_first_contact(const DoorControllerStartupProfile& p,
    const CastleHubLevelRecords& l,ActorInstance& a,ScriptState& s,
    const DoorControllerStartupObservation& o,const DoorControllerStartupReceipt& prior,
    DoorControllerContactBoundaryReceipt& out,std::string& error) {
    error.clear();
    if(!p.ready)return fail(Status::InvalidProfile,error,"Door source profile absent");
    if(!source(l,p.site))return fail(Status::InvalidSource,error,"Door source record changed");
    const auto parameters=child_parameters(p.site);
    std::array<std::int32_t,3> start_pose{},contact_pose{};
    if(!child_poses(l,p.site,start_pose,contact_pose))return fail(Status::InvalidSource,error,"Door child pose source absent");
    if(!o.update_admitted||!o.owned_live_child_observed||o.child_actor_id!=a.actor_id||
        !o.category_observed||o.category_mask_a4||o.dispatch_quantum!=prior.dispatch_quantum)
        return fail(Status::InvalidObservation,error,"Door continuing original startup quantum required");
    if(prior.child_actor_id!=a.actor_id||prior.source_boundary_byte!=0x168C||
        prior.registered_records!=DoorProgramSite::child_trigger_count||
        prior.registered_message_records!=8||
        !prior.model_bound||prior.category_written||prior.yielded||prior.category_mask_a4_after||
        a.actor_id<120||a.parent_actor_id!=static_cast<std::int32_t>(p.site.carrier_actor)||
        a.entry.script_index!=p.site.child_script||
        a.entry.word_offset!=DoorProgramSite::child_entry_byte/4||
        a.entry.dpsx_offset!=p.site.child_entry_dpsx||
        !a.normal_defaults_initialized||
        a.locals.size()!=DoorProgramSite::child_local_count||
        s.local_count!=DoorProgramSite::child_local_count||s.stack_size||s.cursor!=0x168C/4||
        a.flags_9c!=0x100||s.flags!=a.flags_9c||a.flags_a0!=s.flags_a0||a.wait||s.wait||
        a.animation_index!=-1||a.animation_context_present||
        a.pose.position!=s.position_q12||a.pose.position[0]!=start_pose[0]||
        a.pose.position[2]!=start_pose[2]||s.debug_name_offset!=0x119||
        a.locals[22]||a.locals[24]!=0x1000)
        return fail(Status::InvalidActor,error,"Door actual registered prefix boundary required");
    for(std::size_t i=0;i<28;++i)
        if(a.locals[i]!=s.locals[i]||s.local_kind[i]!=hp1_native::gameplay::ValueKind::Integer||
            (i<12&&a.locals[i]!=parameters[i])||(i>=12&&i!=24&&a.locals[i]!=0))
            return fail(Status::InvalidActor,error,"Door owned ASL prefix locals changed");
    ActorResourceReference model;
    if(resolve_actor_resource_reference(l,ActorResourceReference::Kind::Model,
        p.site.resource_dpsx[0],model)!=ActorInstantiationStatus::Ok||
        prior.model.kind!=model.kind||prior.model.dpsx_offset!=model.dpsx_offset||prior.model.index!=model.index||
        a.model_index!=static_cast<std::int32_t>(model.index))
        return fail(Status::InvalidActor,error,"Door source model binding changed");
    if(a.triggers.size()!=DoorProgramSite::child_trigger_count||
        a.trigger_count_raw!=DoorProgramSite::child_trigger_count)
        return fail(Status::InvalidStorage,error,"Door actual trigger storage differs");
    // r72: the SAME accessor-derived records the prefix committed, from THIS map's
    // own child record (the r70 form read script49's words and the 0x15EC base).
    std::array<DoorChildTrigger,DoorProgramSite::child_trigger_count> triggers{};
    std::string trigger_reason;
    if(!child_triggers(l,p.site,triggers,trigger_reason))
        return fail(Status::InvalidSource,error,trigger_reason.c_str());
    for(std::uint32_t i=0;i<DoorProgramSite::child_trigger_count;++i) {
        const auto& t=triggers[i];
        if(a.triggers[i]!=std::array<std::uint32_t,4>{{t.type,t.argument,t.callback_dpsx,t.pending}}||
            prior.callbacks[i].script_index!=p.site.child_script||
            prior.callbacks[i].word_offset!=t.callback_byte/4||
            prior.callbacks[i].dpsx_offset!=t.callback_dpsx)
            return fail(Status::InvalidStorage,error,"Door child inbox pending/order must be resolved before continuing");
    }
    DoorControllerContactBoundaryReceipt result;result.child_actor_id=a.actor_id;
    result.dispatch_quantum=o.dispatch_quantum;
    if(resolve_actor_resource_reference(l,ActorResourceReference::Kind::Animation,
        p.site.resource_dpsx[2],result.animation)!=ActorInstantiationStatus::Ok)
        return fail(Status::InvalidSource,error,"Door actual second animation absent");
    const auto& clip=l.animations[result.animation.index];
    if(clip.entire.offset>l.dpsx.size()||48>l.dpsx.size()-clip.entire.offset||
        !std::equal(clip.raw_header.begin(),clip.raw_header.end(),l.dpsx.begin()+clip.entire.offset)||
        read32(clip.raw_header.data()+8)!=59||read32(clip.raw_header.data()+0x10)!=0)
        return fail(Status::InvalidSource,error,"Door animation frame/trigger source differs");
    try {
        auto actor_after=a;auto asl=s;
        actor_after.animation_index=static_cast<std::int32_t>(result.animation.index);
        actor_after.animation_frame=58;actor_after.animation_rate=4096;actor_after.flags_9c|=8;
        const auto signed_bits=[](std::uint32_t x){std::int32_t v;std::memcpy(&v,&x,4);return v;};
        const auto rounded=[&](std::int32_t x){
            const auto bits=((static_cast<std::uint32_t>(x)<<1)+0x800u)&0xFFFFF000u;
            return signed_bits((bits>>1)|(bits&0x80000000u));
        };
        actor_after.pose.position[0]=rounded(actor_after.pose.position[0]);
        actor_after.pose.position[2]=rounded(actor_after.pose.position[2]);
        actor_after.pose.angles_q12[1]=signed_bits((static_cast<std::uint32_t>(actor_after.pose.angles_q12[1])+0x200000u)&0xC00000u);
        // DC0/DB0 have zero displacement;71 saves six fields before FB0800.
        actor_after.backup_pose={actor_after.pose.angles_q12,actor_after.pose.position};
        actor_after.pose.position[1]=signed_bits(static_cast<std::uint32_t>(actor_after.pose.position[1])+0x800u);
        asl.position_q12=actor_after.pose.position;asl.flags=actor_after.flags_9c;asl.cursor=0x1010/4;
        asl.stack[0]=0x1694/4;asl.stack_kind[0]=hp1_native::gameplay::ValueKind::ScriptReturn;
        asl.stack_script[0]=p.site.child_script;asl.stack_size=1;
        result.probe=actor_after.pose;result.query_flags_9c=actor_after.flags_9c&~0x40000u;
        result.query_flags_a0=actor_after.flags_a0;result.animation_frame=58;
        result.contact_site={p.site.child_script,0x1010/4,p.site.child_payload+0x1010};
        result.return_site={p.site.child_script,0x1694/4,p.site.child_payload+0x1694};
        a=std::move(actor_after);s=asl;out=result;return Status::AppliedToContactBoundary;
    }catch(const std::bad_alloc&){return fail(Status::AllocationFailure,error,"Door native copy allocation failed");}
}
} //namespace hp1native
