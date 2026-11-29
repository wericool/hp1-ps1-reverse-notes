#include "npc_first_query.h"
#include "npc_bank_discovery.h"
#include <fstream>

namespace hp1native { namespace {
namespace g=hp1_native::gameplay;
bool fail(std::string& error,const char* text){error=text;return false;}
// The NPC program is located from THIS map's own callback80 program shape and
// its own model/clip B1 references. The T1L1M001 placement anchors that used to
// live here (actor6 pose/rotation, waypoints[20] pose, models[3].header.offset,
// first_waypoint_index==20 and the eight-value parameter template) were that one
// scene's DATA. They are gone: every one of them is either read from the map or
// replaced by a structural property measured on all 14 NPC-carrying maps. No
// constant was widened into an accepted list and no value is fabricated.
bool source(const CastleHubLevelRecords& level,NpcBankDiscovery& bank,std::size_t& actor_index,std::string& why){
    why.clear();
    if(discover_npc_bank(level,bank,why)!=NpcBankDiscoveryStatus::Ok)return false;
    if(!npc_program_actor_index(level,bank,actor_index)){why="NPC program actor absent";return false;}
    const auto& map=level.actors[actor_index];
    // 23 parameters is the program entry's own block size, measured on every
    // actor entering 0x15E4 in all 14 NPC-carrying maps.
    if(map.parameters.size()!=23){why="NPC parameter block differs";return false;}
    if(map.script_index!=bank.script_index||map.entry_byte_offset!=npc_program_entry_offset){why="NPC program entry differs";return false;}
    if(map.first_waypoint_index<0||std::size_t(map.first_waypoint_index)>=level.waypoints.size()){why="NPC first waypoint absent";return false;}
    const auto& words=level.scripts[bank.script_index].words;
    for(unsigned i=0;i<11;++i){
        const std::size_t site=0x17F0+i*12,operand=(site+4)/4,command=(site+8)/4;
        if(site/4>=words.size()||operand>=words.size()||command>=words.size()){why="NPC scene reference site unavailable";return false;}
        if((words[site/4]&0xFFFFu)!=0xB1u||(words[command]&0xFFFFu)!=0x41u){why="NPC scene reference command shape differs";return false;}
    }
    return true;
}
bool owner(NpcFloorDomainOwnerToken a,NpcFloorDomainOwnerToken b){return a.owner&&a.generation&&a.owner==b.owner&&a.generation==b.generation;}
}
bool prepare_npc_first_query(const std::filesystem::path& path,const CastleHubLevelRecords& level,NpcFirstQueryProfile& out,std::string& error){
    NpcBankDiscovery bank;std::size_t actor_index=0;std::string why;
    if(!source(level,bank,actor_index,why))return fail(error,why.empty()?"NPC fresh prefix original script/model/map differs":why.c_str());
    std::ifstream in(path,std::ios::binary);if(!in)return fail(error,"NPC prefix original executable unavailable");
    std::uint64_t h=14695981039346656037ull,n=0;char byte=0;while(in.get(byte)){h=(h^static_cast<unsigned char>(byte))*1099511628211ull;++n;}
    if(!in.eof()||n!=432128||h!=0x01ac5fbd8197d1c9ull)return fail(error,"NPC prefix original executable fingerprint differs");
    NpcFirstQueryProfile p;p.ready_=true;p.bank_=bank;p.actor_index_=actor_index;out=p;error.clear();return true;
}
bool plan_npc_first_query(const NpcFirstQueryProfile& profile,const CastleHubLevelRecords& level,const ActorInstance& actor,const NativeNormalActorContext& normal,
    const g::ActorState& script,const g::ProgressState& progress,const g::ProgressAllocation& allocation,
    const NpcFirstQueryObservation& observed,const NativeActorCollisionSnapshot& raw,NpcFirstQueryPlan& out,std::string& error){
    NpcBankDiscovery bank;std::size_t npc_actor=0;std::string why;
    if(!profile.ready_||!source(level,bank,npc_actor,why)||bank.script_index!=profile.bank_.script_index||
       npc_actor!=profile.actor_index_)return fail(error,"NPC fresh prefix original profile required");
    const auto npc_id=std::int32_t(npc_actor);
    if(!observed.actual_pass_admitted||!observed.allocation_acknowledged||!observed.actor_lifetime||!owner(observed.owner,raw.owner_token)||
        normal.actor_id!=npc_id||!normal.allocated||normal.owner!=observed.owner.owner||normal.lifetime!=observed.actor_lifetime||!normal.allocation_identity||
        observed.scalar_before!=64||observed.scalar_after!=66||observed.bit_before!=256||observed.bit_after!=257||
        observed.allocation_ids!=std::array<std::int32_t,3>{{64,256,65}})
        return fail(error,"NPC prefix requires owned actual pass and original allocation acknowledgments");
    if(actor.actor_id!=npc_id||raw.actor_id!=npc_id||!actor.normal_defaults_initialized||actor.construction_pool!=ActorInstance::ConstructionPool::Normal||
        actor.collision_context.kind!=ActorCollisionContextBinding::Kind::OwnPrimaryCollision||actor.collision_context.owner_actor_id!=npc_id||
        !actor.collision_context.generation||actor.flags_9c||actor.flags_a0||actor.wait||actor.model_index!=-1||
        actor.locals.size()!=55||actor.triggers.size()!=8||script.local_count!=55||script.cursor!=npc_program_entry_offset/4||
        script.stack_size||script.wait||script.flags||script.flags_a0)
        return fail(error,"NPC prefix requires original fresh normal actor and empty source entry");
    const auto& map=level.actors[npc_actor];
    const auto first_waypoint=std::size_t(map.first_waypoint_index);
    if(actor.waypoints.first!=map.first_waypoint_index||actor.waypoints.current!=map.first_waypoint_index)
        return fail(error,"NPC fresh map waypoint entry differs");
    if(actor.pose.position!=map.pose.position)return fail(error,"NPC fresh map pose differs");
    for(unsigned i=0;i<3;++i)if(actor.pose.angles_q12[i]!=std::int32_t(std::int16_t(map.pose.rotation[i]))*4096)
        return fail(error,"NPC fresh map angles differ");
    g::ActorState original;
    if(!g::initialize_actor_locals(original,map.locals&65535,map.parameters.data(),map.parameters.size()))return fail(error,"NPC original local constructor unavailable");
    original.locals[24]=64*4096;original.locals[25]=256*4096;original.locals[27]=65*4096;
    for(unsigned i=0;i<55;++i)if(script.local_kind[i]!=g::ValueKind::Integer||script.local_script[i]||
        script.locals[i]!=original.locals[i]||actor.locals[i]!=script.locals[i])return fail(error,"NPC current local history differs from fresh prefix");
    if(!progress.ready||!allocation.ready||allocation.current_scalar<66||allocation.previous_scalar!=allocation.current_scalar||
        allocation.current_bit<257||allocation.previous_bit!=allocation.current_bit||progress.scalars[64]||progress.scalars[65])
        return fail(error,"NPC allocation payload or current cursor ownership differs");
    auto current_progress=progress;
    g::Context context;context.progress=&current_progress;context.actor_id=npc_id;
    const auto& s=level.scripts[bank.script_index];const g::ScriptView view{s.words.data(),s.words.size(),s.payload.offset};
    if(g::evaluate_npc_progress_gate(view,script,context).gate!=g::NpcProgressGate::Admitted)
        return fail(error,"NPC current progress gate does not admit fresh source path");
    if((raw.known_bytes&(std::uint64_t{3}<<6))!=(std::uint64_t{3}<<6)||raw.bytes[6]||raw.bytes[7]||actor.collision.flags||
        actor.collision.floor_height_known)return fail(error,"NPC fresh constructor collision history differs");
    NpcFirstQueryPlan result;result.ready=true;result.observation=observed;result.actor=actor;result.script=script;result.collision=raw;
    result.metadata_script=std::uint32_t(bank.script_index);
    result.metadata_byte=0x78;result.script.debug_name_offset=0x78;result.source_d3={{0,0x4cc,0}};result.source_122=0x1eb;
    result.shared_dirty=true;result.actor.flags_a0=result.script.flags_a0=0x10004;result.actor.model_index=std::int32_t(bank.model_index);
    result.actor.collision.height=1638;
    for(unsigned i=0;i<4;++i)result.collision.bytes[16+i]=std::uint8_t(1638u>>(i*8));
    result.collision.known_bytes|=std::uint64_t{15}<<16;
    // The eleven scene references are the B1 operands of THIS map's bank; the
    // local each one is stored in is the operand of the following 0x41 command.
    // Both are read here instead of using the accepted scene's absolute list.
    result.scene_cache[0]={0x17bc,bank.model_dpsx_offset};
    std::int64_t previous_local=-1;
    for(unsigned i=0;i<11;++i){
        const std::size_t site=0x17F0+i*12,operand=(site+4)/4,command=(site+8)/4;
        if(site/4>=s.words.size()||operand>=s.words.size()||command>=s.words.size()||
            (s.words[site/4]&0xFFFFu)!=0xB1u||(s.words[command]&0xFFFFu)!=0x41u)
            return fail(error,"NPC scene reference command shape differs");
        const std::int32_t local=std::int32_t(s.words[command]>>16);
        if(local<=previous_local||std::size_t(local)>=actor.locals.size())
            return fail(error,"NPC scene reference local index differs");
        previous_local=local;
        const std::uint32_t value=s.words[operand];
        result.actor.locals[std::size_t(local)]=result.script.locals[std::size_t(local)]=std::int32_t(value);
        result.script.local_kind[std::size_t(local)]=g::ValueKind::SceneReference;result.script.local_script[std::size_t(local)]=0;
        result.scene_cache[i+1]={std::uint32_t(site),value};
    }
    result.actor.locals[42]=result.script.locals[42]=0;
    result.actor.backup_pose.angles_q12=actor.pose.angles_q12;result.actor.backup_pose.position=actor.pose.position;
    const auto& waypoint=level.waypoints[first_waypoint].pose;
    result.actor.pose.position=waypoint.position;for(unsigned i=0;i<3;++i)result.actor.pose.angles_q12[i]=std::int32_t(std::int16_t(waypoint.rotation[i]))*4096;
    result.actor.pose.position_padding=waypoint.position_padding;result.script.position_q12=waypoint.position;
    result.script.cursor=0x18d4/4;result.next_source_byte=0x18d4;
    out=std::move(result);error.clear();return true;
}
}
