#include "npc_quiet_loop.h"
#include "npc_bank_discovery.h"
namespace hp1native { namespace {
bool fail(std::string& error,const char* why){error=why;return false;}
}
bool prepare_npc_quiet_loop(const std::filesystem::path& path,const CastleHubLevelRecords& level,const ActorArchive& archive,NpcQuietLoopProfile& out,std::string& error){
    NpcFirstAnimationProfile prerequisite;
    if(!prepare_npc_first_animation(path,level,archive,prerequisite,error))return false;
    NpcBankDiscovery bank;std::string why;
    if(discover_npc_bank(level,bank,why)!=NpcBankDiscoveryStatus::Ok)
        return fail(error,why.empty()?"NPC quiet loop requires qualified no-delta/no-morph first clip":why.c_str());
    if(bank.clip_index>=archive.animations.size())return fail(error,"NPC quiet loop first clip binding unavailable");
    const auto& clip=archive.animations[bank.clip_index];
    if(clip.raw_header[3]!=1||clip.raw_header[4]||clip.total_frames!=51||clip.group_count!=21||
        !clip.additional_frame_table.empty()||!clip.flags.empty())return fail(error,"NPC quiet loop requires qualified no-delta/no-morph first clip");
    NpcQuietLoopProfile result;result.bank_=bank;result.ready_=true;out=result;error.clear();return true;
}
bool plan_npc_quiet_loop(const NpcQuietLoopProfile& profile,const ActorArchive& archive,const NpcFirstAnimationPlan& first,
    const ActorInstance& actor,const NativeNormalActorContext& normal,const hp1_native::gameplay::ActorState& script,const ActorInstance& root,
    const hp1_native::gameplay::ProgressState& progress,const NpcQuietLoopState& current,const NpcQuietLoopObservation& observed,NpcQuietLoopPlan& out,std::string& error){
    namespace g=hp1_native::gameplay;
    if(!profile.ready_||profile.bank_.clip_index>=archive.animations.size()||!first.ready||!first.owns_native_random||first.rate!=4203||
        !first.frame_known||!first.fraction_known||first.fraction||first.source_yield!=0x1e28||first.source_next!=0x1b18||first.observation.random_returns[0]!=5758)
        return fail(error,"NPC quiet loop requires owned actual first animation receipt");
    if(!observed.admitted||!observed.no_intervening_writer||!observed.current_root_bound||observed.quantum<2||observed.quantum>50||
        observed.owner.owner!=normal.owner||!observed.owner.generation||observed.lifetime!=normal.lifetime||!normal.allocated||
        !normal.references_known||normal.current_e0!=-1||!normal.constructor_null144_owned||normal.actor_id!=6||actor.actor_id!=6||
        !normal.allocation_identity||root.actor_id!=13||root.pose.position!=std::array<std::int32_t,3>{{100477,517,8887}})
        return fail(error,"NPC quiet loop current ownership/root/quiet sequence unavailable");
    if(actor.pose.position!=std::array<std::int32_t,3>{{21131,5641,41248}}||actor.pose.angles_q12[1]!=14512128||
        actor.model_index!=std::int32_t(profile.bank_.model_index)||actor.animation_index!=std::int32_t(profile.bank_.clip_index)||actor.animation_context_present||actor.animation_rate!=4203||
        actor.flags_9c!=0x12a||actor.flags_a0!=0x10084||actor.wait||script.flags!=0x12a||script.flags_a0!=0x10084||
        script.wait||script.cursor!=0x1b18/4||script.stack_size||script.local_count!=55||actor.locals.size()!=55||actor.triggers.size()!=8||
        actor.waypoints.first!=20||actor.waypoints.current!=20||actor.waypoints.last!=22)
        return fail(error,"NPC quiet loop requires current genuine first-loop state");
    bool bit256=false,bit1=false;
    if(!progress.ready||progress.scalars[64]!=0||progress.scalars[65]!=1||!g::progress_bit(progress,256,bit256)||bit256||
        !g::progress_bit(progress,1,bit1)||bit1)return fail(error,"NPC quiet loop current progress route differs");
    for(unsigned i=0;i<55;++i)if(script.locals[i]!=first.script.locals[i]||script.local_kind[i]!=first.script.local_kind[i]||
        script.local_script[i]!=first.script.local_script[i]||actor.locals[i]!=script.locals[i])return fail(error,"NPC quiet loop local history differs");
    auto state=current;
    if(!state.initialized){
        if(observed.quantum!=2||actor.animation_frame!=0||state.clock.frame||state.clock.fraction_q12||state.visits||state.last_quantum!=1)
            return fail(error,"NPC quiet loop cannot infer lost clock history");
        state.initialized=true;state.owner=normal.owner;state.lifetime=normal.lifetime;state.clock.rate_q12=4203;
        state.last_generation=first.observation.pass.owner.generation;
        state.source130_known=true; //constructor34978 lowhalf0, no intervening writer admitted above
    }
    if(state.last_quantum+1!=observed.quantum||state.visits!=observed.quantum-2||state.owner!=normal.owner||state.lifetime!=normal.lifetime||
        observed.owner.generation<=state.last_generation||normal.owner!=first.observation.pass.owner.owner||normal.lifetime!=first.observation.pass.actor_lifetime||
        state.clock.frame!=static_cast<unsigned>(actor.animation_frame)||state.clock.rate_q12!=4203||!state.clock.playing)
        return fail(error,"NPC quiet loop sequential current clock required");
    const auto accumulated=state.visits*4203;
    if(state.clock.frame!=accumulated/4096||state.clock.fraction_q12!=accumulated%4096)
        return fail(error,"NPC quiet loop clock fraction lacks source sequence history");
    for(unsigned i=0;i<8;++i){
        const auto& actual=actor.triggers[i];const auto& expected=first.prefix.actor.triggers[i];
        if(actual[0]!=expected[0]||actual[2]!=expected[2]||actual[3]!=expected[3]||
            actual[1]!=(i==5?90u-static_cast<unsigned>(state.visits):expected[1]))return fail(error,"NPC quiet loop inbox history differs");
        if((i==0||i==1||i==7)&&actual[0])return fail(error,"NPC quiet loop cannot omit active unrelated trigger");
    }
    PlayerAnimationTick tick;
    if(!tick_player_animation(archive.animations[profile.bank_.clip_index],state.clock,tick,error))return false;
    if(tick.finished||tick.trigger_flags||!state.clock.playing)return fail(error,"NPC quiet loop animation end needs next source resume");
    NpcQuietLoopPlan result;result.actor=actor;result.normal=normal;result.script=script;
    result.actor.animation_frame=static_cast<std::int32_t>(state.clock.frame);
    --result.actor.triggers[5][1]; //358BC type16 quiet countdown; no callback/rearm draw
    //36EC4 clears yield then the literal body returns genuine1E28→1B18.
    result.script.flags=result.actor.flags_9c=0x12a;result.script.cursor=0x1b18/4;
    result.normal.current_e0=-1; //actual normal ASL return tail35E2C, no reference allocation
    state.source114_known=state.source130_known=true;state.source114=state.source130=0;
    ++state.visits;state.last_quantum=observed.quantum;state.last_generation=observed.owner.generation;result.state=state;
    out=std::move(result);error.clear();return true;
}
}
