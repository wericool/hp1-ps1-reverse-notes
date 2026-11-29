#include "npc_visible_startup.h"
#include "npc_bank_discovery.h"
#include <cstring>
#include <fstream>
#include <stdexcept>

namespace hp1native { namespace {
using Status=NpcVisibleStartupStatus;
namespace g=hp1_native::gameplay;
std::uint64_t fnv(const std::uint8_t* p,std::size_t n) {
    std::uint64_t h=14695981039346656037ull;while(n--)h=(h^*p++)*1099511628211ull;return h;
}
std::uint32_t word(const std::vector<std::uint8_t>& b,std::size_t i) {
    if(i>b.size()||b.size()-i<4)throw std::runtime_error("NPC startup source extent");
    return std::uint32_t(b[i])|(std::uint32_t(b[i+1])<<8)|(std::uint32_t(b[i+2])<<16)|(std::uint32_t(b[i+3])<<24);
}
// The NPC program bank is discovered from the map's OWN callback80 program
// shape (thirteen exact words, three local-index operands read from the map),
// never from absolute script6/offset/hash constants. Absence or ambiguity
// refuses by name.
bool script(const CastleHubLevelRecords& l,NpcBankDiscovery& bank,std::string& why) {
    return discover_npc_bank(l,bank,why)==NpcBankDiscoveryStatus::Ok;
}
Status fail(Status s,std::string& error,const char* text) {error=text;return s;}
bool same_pose(const ActorInstancePose& p,const LevelSourcePose& s) {
    if(p.position!=s.position)return false;
    for(unsigned i=0;i<3;++i)if(p.angles_q12[i]!=std::int32_t(std::int16_t(s.rotation[i]))*4096)return false;
    return true;
}
bool integer(const g::ActorState& a,unsigned i) {return i<a.local_count&&a.local_kind[i]==g::ValueKind::Integer;}
} // namespace
bool prepare_npc_visible_startup(const std::filesystem::path& path,const CastleHubLevelRecords& level,
    NpcVisibleStartupProfile& output,std::string& error) {
    error.clear();try {
        NpcBankDiscovery bank;std::string why;
        if(!script(level,bank,why))throw std::runtime_error(why.empty()?"NPC bank callback80 program shape absent":why);
        std::ifstream f(path,std::ios::binary|std::ios::ate);
        if(!f||f.tellg()!=432128)throw std::runtime_error("NPC executable extent");
        std::vector<std::uint8_t> b(432128);f.seekg(0);
        if(!f.read(reinterpret_cast<char*>(b.data()),std::streamsize(b.size()))||std::memcmp(b.data(),"PS-X EXE",8))throw std::runtime_error("NPC executable header/read");
        struct Body {unsigned pc,size;std::uint64_t hash;};
        const Body bodies[]={
            {0x3AF9C,0x30,0x7F521F1BCC7E1D7Dull},{0x398D8,0x4C,0x182BDEAB82A3DD39ull},
            {0x3C604,0x14,0xF5339A5F411D20A1ull},
            {0x3B328,0x130,0x31E536789459C3A4ull},{0x5D1D8,0xC,0x2505EF0D716C8902ull},
            {0x3BF78,0x78,0xB2EB758EDD75ADFEull},{0x37858,0x1C,0x367568D752CD9FD4ull},
            {0x384A4,0x60,0x3910DA96134F1E40ull},{0x3EDB8,0xB0,0xBE48D7CB3C292639ull},
            {0x1F8B8,0x2C,0xC2927F991AC0C75Aull}};
        for(const auto& x:bodies)if(fnv(b.data()+x.pc-0x10000+0x800,x.size)!=x.hash)throw std::runtime_error("NPC original consumer changed");
        output={true};return true;
    }catch(const std::exception& e){error=e.what();return false;}
}
Status plan_npc_visible_startup(const NpcVisibleStartupProfile& profile,const CastleHubLevelRecords& level,
    const ActorInstance& actor,const g::ActorState& locals,const g::ProgressState& progress,
    const NpcVisibleStartupContext& context,NpcVisibleStartupPlan& output,std::string& error) {
    error.clear();
    if(!profile.ready)return fail(Status::InvalidProfile,error,"NPC startup profile absent");
    NpcBankDiscovery bank;std::string why;
    if(!script(level,bank,why))return fail(Status::InvalidSource,error,"NPC original script changed");
    std::size_t bank_actor=0;
    if(!npc_program_actor_index(level,bank,bank_actor))return fail(Status::InvalidSource,error,"NPC program actor absent");
    if(actor.actor_id<0||std::size_t(actor.actor_id)>=level.actors.size()||!actor.normal_defaults_initialized||
       actor.construction_pool!=ActorInstance::ConstructionPool::Normal)
        return fail(Status::InvalidActor,error,"Original normal map NPC required");
    const auto& map=level.actors[std::size_t(actor.actor_id)];
    const auto& source_script=level.scripts[bank.script_index];
    if(map.script_index!=bank.script_index||map.entry_byte_offset!=npc_program_entry_offset||
       actor.entry.script_index!=bank.script_index||actor.entry.word_offset!=npc_program_entry_offset/4||
       actor.entry.dpsx_offset!=source_script.payload.offset+npc_program_entry_offset)
        return fail(Status::InvalidActor,error,"Original NPC program startup entry required");
    const g::ScriptView view{source_script.words.data(),source_script.words.size(),source_script.payload.offset};
    auto observed_progress=progress;
    g::Context gc;gc.actor_id=actor.actor_id;gc.progress=&observed_progress;
    const auto gate=g::evaluate_npc_progress_gate(view,locals,gc);
    NpcVisibleStartupPlan plan;plan.actor_id=actor.actor_id;plan.progress_gate=gate.gate;
    if(gate.progress_id>=0)plan.progress_id=std::uint32_t(gate.progress_id);
    plan.blocking_source_byte=std::uint32_t(gate.source_byte);
    if(gate.gate==g::NpcProgressGate::WaitingForBit||gate.gate==g::NpcProgressGate::StoppedByBit) {
        output=plan;return gate.gate==g::NpcProgressGate::WaitingForBit?Status::WaitingForProgress:Status::StoppedByProgress;
    }
    if(gate.gate!=g::NpcProgressGate::Admitted)return fail(Status::InvalidContext,error,"NPC progress gate unavailable");
    if(!context.update_admitted||!context.first_zero_wait_resumed)return fail(Status::NotRunnable,error,"Actual NPC first zero-wait resume required");
    for(unsigned i: {3u,13u,15u,24u,25u,30u})if(!integer(locals,i))return fail(Status::InvalidContext,error,"NPC startup integer checkpoint required");
    if(std::size_t(actor.actor_id)!=bank_actor||locals.locals[13]!=0x3000||locals.locals[3]!=0x1000||locals.locals[30]!=0x1000||
       (std::uint32_t(locals.locals[15])&0x1000)||map.first_waypoint_index<0||actor.animation_context_present||
       actor.animation_frame!=0||(actor.flags_9c&8)||!same_pose(actor.pose,map.pose)||
       !actor.stream_selector_fields_known||actor.selector_field_160!=0||actor.stream_field_15c!=0)
        return fail(Status::UnsupportedStartup,error,"Only fresh NPC first ordinary animation is recovered");
    const auto scalar=locals.locals[24]/4096,bit=locals.locals[25]/4096;
    bool saved_path=false;
    if(locals.locals[24]<0||locals.locals[24]%4096||locals.locals[25]<0||locals.locals[25]%4096||
       std::size_t(scalar)>=progress.scalars.size()||progress.scalars[std::size_t(scalar)]!=0||
       !g::progress_bit(progress,bit,saved_path)||saved_path)
        return fail(Status::UnsupportedStartup,error,"Saved NPC path replay is outside fresh startup");
    plan.floor_query_flags_9c=actor.flags_9c&~0x40080u; //54 then C0 temporary40000 clear
    plan.floor_query_flags_a0=(actor.flags_a0|0x10004u)&~0x20u; //2F then54 then82
    if(!context.floor.observed||!context.floor.query_flags_observed||!context.floor.complete_dynamic_domain_observed||
       context.floor.query_flags_9c!=plan.floor_query_flags_9c||context.floor.query_flags_a0!=plan.floor_query_flags_a0||
       context.floor.handler!=0x39934||context.floor.source_site!=0x18D4||
       std::size_t(map.first_waypoint_index)>=level.waypoints.size()||
       !same_pose(context.floor.probe,level.waypoints[std::size_t(map.first_waypoint_index)].pose))
        return fail(Status::MissingFloorObservation,error,"Actual F6 first-waypoint C0 floor observation required");
    plan.pose=actor.pose;plan.pose.position[1]=context.floor.floor_height;
    // F6 writes +40;70 restores only XYZ/angles, so waypoint padding persists.
    plan.pose.position_padding=level.waypoints[std::size_t(map.first_waypoint_index)].pose.position_padding;
    if(!context.player_position_observed)return fail(Status::InvalidContext,error,"Actual player position required");
    if(g::squared_distance_q12(context.player_position,plan.pose.position)<locals.locals[30])
        return fail(Status::PlayerInTalkRange,error,"First NPC talk branch requires separate execution");
    const auto& rng=context.random;
    if(!rng.observed||(rng.provenance!=NpcStartupRandomProvenance::ObservedPlatformService&&
       rng.provenance!=NpcStartupRandomProvenance::NativePlatformPolicy)||
       rng.handler!=0x3B328||rng.bios_wrapper!=0x5D1D8||rng.source_sites!=std::array<std::uint32_t,2>{{0x3D8,0x498}})
        return fail(Status::MissingRandomObservation,error,"Two platform rand observations required; seed policy explicit");
    // literal17BC B1/<model> and17F0 B1/<first clip>;03C0->0488->048C. Both
    // references are READ from this map's own bank by npc_bank_discovery.
    const auto model_offset=bank.model_dpsx_offset,clip_offset=bank.clip_dpsx_offset;
    plan.model=std::uint32_t(bank.model_index);plan.clip=std::uint32_t(bank.clip_index);
    if(level.animations[bank.clip_index].total_frames==0)
        return fail(Status::InvalidSource,error,"NPC model/first animation reference unavailable");
    if(model_offset>level.dpsx.size()||104>level.dpsx.size()-model_offset||
       std::memcmp(level.models[bank.model_index].raw_header.data(),level.dpsx.data()+model_offset,104)||
       word(level.dpsx,model_offset+0x54)<=1)
        return fail(Status::InvalidSource,error,"Original NPC multigroup model header differs");
    plan.model_dpsx_offset=model_offset;plan.clip_dpsx_offset=clip_offset;
    plan.model_bound=plan.first_animation_selected=true;plan.frame=0;plan.fraction=0;
    plan.selector_field_160_known=true;plan.selector_field_160_after=0;
    plan.random_calls=2;plan.first_random_remainder=rng.raw_returns[0]%0x3000u;
    plan.random_provenance=rng.provenance;
    plan.rate_q12=std::uint16_t(0xC00+(rng.raw_returns[1]&0x7FFu));
    plan.flags_9c_after=(actor.flags_9c&~0x8080u)|0x20u|8u; //54,22C,2A,7D
    plan.flags_a0_after=plan.floor_query_flags_a0; //2F1 restored before first loop
    plan.renderer_eligible=!(plan.flags_9c_after&0x01000084u); // nonzero groups proved above
    output=plan;return Status::Ok;
}
}
