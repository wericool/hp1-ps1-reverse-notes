#include "npc_first_resume.h"
#include "npc_bank_discovery.h"
#include <limits>
namespace hp1native { namespace {
bool fail(std::string& error,const char* message){error=message;return false;}
// The resume source is located from THIS map's OWN callback80 NPC bank and from
// the selected NPC instance's OWN waypoint chain, both addressed by word/record
// INDEX. The removed items were the accepted scene's DATA: the whole-DPSX extent
// 873380 and FNV-1a 0xf3882643fc118e1d, the literal script6 payload extent
// 0x6c804/7732/1933, and the literal waypoint table offset 804012. The chain
// semantics (reciprocal previous, adjacent next, terminal zero, own DPSX bytes)
// stay EXACT, and every program-internal byte offset stays a literal because it
// is the original program's shape, not a scene value. Absence refuses BY NAME.
bool source(const CastleHubLevelRecords& level,NpcBankDiscovery& bank,std::size_t& actor_index,std::string& why){
    why.clear();
    if(discover_npc_bank(level,bank,why)!=NpcBankDiscoveryStatus::Ok)return false;
    if(!npc_program_actor_index(level,bank,actor_index)){why="NPC program actor absent";return false;}
    const auto& map=level.actors[actor_index];
    if(map.first_waypoint_index<0||map.last_waypoint_index<map.first_waypoint_index){why="NPC first waypoint absent";return false;}
    if(std::size_t(map.last_waypoint_index)>=level.waypoints.size()){why="NPC waypoint chain extent differs";return false;}
    const auto& script=level.scripts[bank.script_index];
    if(!npc_bank_detail::words_equal_dpsx(level,script,why))return false;
    for(std::int32_t i=map.first_waypoint_index;i<=map.last_waypoint_index;++i){const auto& w=level.waypoints[std::size_t(i)];
        if(w.offset!=level.waypoint_offset+std::uint32_t(i)*36u||w.offset>level.dpsx.size()||
            w.raw.size()>level.dpsx.size()-w.offset){why="NPC waypoint provenance differs";return false;}
        for(std::size_t j=0;j<w.raw.size();++j)if(w.raw[j]!=level.dpsx[w.offset+j]){why="NPC waypoint provenance differs";return false;}
        std::uint32_t next=0,previous=0;for(unsigned j=0;j<4;++j){next|=std::uint32_t(w.raw[j])<<(j*8);previous|=std::uint32_t(w.raw[j+4])<<(j*8);}
        if(w.next_raw!=next||w.previous_raw!=previous||previous){why="NPC waypoint link differs";return false;}
        if(next!=(i==map.last_waypoint_index?0u:std::uint32_t(i+1))){why="NPC waypoint link differs";return false;}
        if(w.next_index!=(i==map.last_waypoint_index?-1:std::int32_t(i+1))||
            w.previous_index!=(i==map.first_waypoint_index?-1:std::int32_t(i-1))){why="NPC waypoint link differs";return false;}
    }
    return true;
}
}
bool prepare_npc_first_resume(const std::filesystem::path& path,const CastleHubLevelRecords& level,NpcFirstResumeProfile& out,std::string& error){
    NpcFirstQueryProfile original;NpcBankDiscovery bank;std::size_t actor_index=0;std::string why;
    if(!source(level,bank,actor_index,why)||!prepare_npc_first_query(path,level,original,error))
        return fail(error,why.empty()?"NPC resume requires original executable/script/waypoint source":why.c_str());
    NpcFirstResumeProfile result;result.ready_=true;out=result;error.clear();return true;
}
bool plan_npc_first_resume(const NpcFirstResumeProfile& profile,const CastleHubLevelRecords& level,const NpcFirstWaitPlan& wait,
    const ActorInstance& actor,const NativeNormalActorContext& normal,const hp1_native::gameplay::ActorState& script,
    const NpcFirstResumeObservation& observed,NpcFirstResumePlan& out,std::string& error){
    namespace g=hp1_native::gameplay;
    NpcBankDiscovery bank;std::size_t npc_actor=0;std::string why;
    if(!profile.ready_||!source(level,bank,npc_actor,why)||!wait.ready||!wait.prefix.ready||!normal.lifetime||
        wait.prefix.observation.actor_lifetime!=normal.lifetime||wait.prefix.observation.owner.owner!=normal.owner||
        wait.after_owner.owner!=normal.owner||!wait.after_owner.generation)
        return fail(error,"NPC resume original profile and actual first-wait lifetime required");
    if(!observed.actual_pass_admitted||!observed.owner.owner||observed.owner.generation<wait.after_owner.generation||
        !normal.allocated||normal.actor_id!=std::int32_t(npc_actor)||normal.owner!=observed.owner.owner||normal.lifetime!=observed.actor_lifetime||
        !normal.allocation_identity||wait.quantum==std::numeric_limits<std::uint64_t>::max()||observed.quantum!=wait.quantum+1)
        return fail(error,"NPC resume requires owned next actual actor pass");
    if(!observed.random_observed||(observed.random_provenance!=NpcStartupRandomProvenance::ObservedPlatformService&&
        observed.random_provenance!=NpcStartupRandomProvenance::NativePlatformPolicy)||
        (observed.random_provenance==NpcStartupRandomProvenance::NativePlatformPolicy&&observed.random_return>32767))
        return fail(error,"NPC resume requires one qualified registration random return");
    // The implemented instance is the one npc_bank_discovery selected for THIS
    // map (lowest-index actor entering the program entry); its model, waypoint
    // chain and bank payload are read from the map. The program-internal offsets
    // below stay literal.
    const auto& map=level.actors[npc_actor];const auto npc_id=std::int32_t(npc_actor);
    if(actor.actor_id!=npc_id||!actor.normal_defaults_initialized||actor.construction_pool!=ActorInstance::ConstructionPool::Normal||
        actor.triggers.size()!=8||actor.triggers!=wait.prefix.actor.triggers||actor.flags_9c!=0x22||actor.flags_a0!=4||actor.wait||
        actor.model_index!=std::int32_t(bank.model_index)||actor.locals.size()!=55||actor.locals[3]!=4096||actor.locals[33]!=0||
        actor.waypoints.first!=map.first_waypoint_index||actor.waypoints.current!=map.first_waypoint_index||
        actor.waypoints.last!=map.last_waypoint_index||
        actor.pose.position!=wait.script.position_q12||actor.pose.angles_q12!=wait.prefix.actor.backup_pose.angles_q12||
        actor.pose.position_padding!=wait.prefix.actor.pose.position_padding||script.position_q12!=actor.pose.position||
        script.cursor!=0x1a68/4||script.local_count!=55||script.stack_size||
        script.flags!=0x22||script.flags_a0!=4||script.wait||script.debug_name_offset!=0x78)
        return fail(error,"NPC resume requires unchanged genuine first-wait source actor");
    for(unsigned i=0;i<55;++i)if(actor.locals[i]!=script.locals[i]||script.locals[i]!=wait.script.locals[i]||
        script.local_kind[i]!=wait.script.local_kind[i]||script.local_script[i]!=wait.script.local_script[i])
        return fail(error,"NPC resume current typed local history differs");
    NpcFirstResumePlan result;result.actor=actor;result.script=script;result.observation=observed;
    const auto base=level.scripts[bank.script_index].payload.offset;
    result.actor.raw_b0=4096;result.actor.raw_b4=12288;
    result.actor.triggers[2]={{0x40,0,base+0x1368,0x1000}};
    result.actor.triggers[3]={{0x40,1,base+0x1398,0x2000}};
    result.actor.triggers[4]={{8,0x515000,base+0x86c,0}};
    const auto signed_draw=std::int32_t(observed.random_return<=0x7fffffffu?std::int64_t(observed.random_return):std::int64_t(observed.random_return)-4294967296LL);
    result.actor.triggers[5]={{0x10,std::uint32_t(signed_draw%90+2),base+0x80,0}};
    result.actor.triggers[6]={{8,0x516000,base+0x904,0}};
    result.actor.flags_9c=result.script.flags=0x120;
    result.registration_draws=1;result.waypoint_count=std::uint32_t(map.last_waypoint_index-map.first_waypoint_index+1);
    result.actor.locals[33]=result.script.locals[33]=3*4096;
    result.script.local_kind[33]=g::ValueKind::Integer;result.script.local_script[33]=0;
    result.script.stack[0]=0x1ad0/4;result.script.stack_kind[0]=g::ValueKind::ScriptReturn;result.script.stack_script[0]=6;
    result.script.stack_size=1;result.script.cursor=0xfcc/4;
    result.source_next=0xfcc;result.source_return=0x1ad0;result.ready=true;
    out=std::move(result);error.clear();return true;
}
bool plan_npc_first_resume_native_random(const NpcFirstResumeProfile& profile,const CastleHubLevelRecords& level,const NpcFirstWaitPlan& wait,
    const ActorInstance& actor,const NativeNormalActorContext& normal,const hp1_native::gameplay::ActorState& script,
    const NpcFirstResumeObservation& observed,const NativeRandomState& random,NpcFirstResumePlan& out,std::string& error){
    auto copied_random=random;auto observation=observed;std::uint32_t draw=0;
    if(!next_native_random15(copied_random,draw))return fail(error,"NPC resume native random owner is not ready or exhausted");
    observation.random_observed=true;observation.random_provenance=NpcStartupRandomProvenance::NativePlatformPolicy;observation.random_return=draw;
    NpcFirstResumePlan result;
    if(!plan_npc_first_resume(profile,level,wait,actor,normal,script,observation,result,error))return false;
    result.owns_native_random=true;result.random_before=random;result.random_after=copied_random;
    out=std::move(result);return true;
}
}
