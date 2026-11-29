#include "npc_animation_restart.h"
#include "npc_bank_discovery.h"
namespace hp1native { namespace {
bool fail(std::string& error,const char* why){error=why;return false;}
unsigned draws_for(const std::array<std::uint32_t,4>& draws){
    return draws[0]%0x3000>=0x1000||draws[1]%0x3000<0x1000?2:4;
}
// Both restart clips are the ones THIS map's own NPC bank references (B1
// operands 0x17F4/0x1800), resolved and provenance-checked by
// npc_bank_discovery.h. A map whose second operand is a literal zero has typed
// absence, not a clip that may be guessed.
bool clips_valid(const ActorArchive& archive,const NpcBankDiscovery& bank){
    if(bank.restart_clip_absent)return false;
    if(bank.clip_index>=archive.animations.size()||bank.restart_clip_index>=archive.animations.size())return false;
    const std::size_t ids[2]={bank.clip_index,bank.restart_clip_index};
    const std::uint32_t offsets[2]={bank.clip_dpsx_offset,bank.restart_clip_dpsx_offset};
    for(unsigned k=0;k<2;++k){const auto& clip=archive.animations[ids[k]];
        if(clip.total_frames!=51||clip.group_count!=21||clip.raw_header[3]!=1||clip.raw_header[4]||
            !clip.additional_frame_table.empty()||!clip.flags.empty()||clip.matrix_format)return false;
        if(clip.source.offset<archive.dpsx.offset||clip.source.offset-archive.dpsx.offset!=offsets[k])return false;
    }
    return true;
}
}
bool prepare_npc_animation_restart(const std::filesystem::path& path,const CastleHubLevelRecords& level,const ActorArchive& archive,NpcAnimationRestartProfile& out,std::string& error){
    NpcQuietLoopProfile prerequisite;
    if(!prepare_npc_quiet_loop(path,level,archive,prerequisite,error))return false;
    NpcBankDiscovery bank;std::string why;
    if(discover_npc_bank(level,bank,why)!=NpcBankDiscoveryStatus::Ok)
        return fail(error,why.empty()?"NPC restart requires owned original second clip":why.c_str());
    if(bank.restart_clip_absent)return fail(error,"NPC restart second clip reference absent in this map");
    if(!clips_valid(archive,bank)||bank.restart_clip_index>=level.animations.size())
        return fail(error,"NPC restart requires owned original second clip");
    const auto offset=bank.restart_clip_dpsx_offset;
    if(offset>level.dpsx.size()||48>level.dpsx.size()-offset)return fail(error,"NPC restart second clip binding unavailable");
    const auto& raw=level.animations[bank.restart_clip_index].raw_header;
    NpcAnimationRestartProfile result;
    for(unsigned i=0;i<48;++i)if(raw[i]!=level.dpsx[offset+i])return fail(error,"NPC restart second clip byte binding differs");
    for(unsigned i=0;i<12;++i){std::uint32_t word=0;for(unsigned j=0;j<4;++j)word|=std::uint32_t(raw[i*4+j])<<(j*8);
        if(word!=archive.animations[bank.restart_clip_index].raw_header[i])return fail(error,"NPC restart archive second clip differs");
        result.clip13_header_[i]=word;}
    result.bank_=bank;result.ready_=true;out=result;error.clear();return true;
}
bool plan_npc_animation_restart(const NpcAnimationRestartProfile& profile,const ActorArchive& archive,const NpcFirstAnimationPlan& first,const NpcQuietLoopState& quiet,
    const ActorInstance& actor,const NativeNormalActorContext& normal,const hp1_native::gameplay::ActorState& script,const ActorInstance& root,const hp1_native::gameplay::ProgressState& progress,
    const NpcAnimationRestartState& current,const NpcAnimationRestartObservation& observed,const std::array<std::uint32_t,4>& returns,NpcAnimationRestartPlan& out,std::string& error){
    namespace g=hp1_native::gameplay;
    const auto first_clip_id=std::uint32_t(profile.bank_.clip_index), second_clip_id=std::uint32_t(profile.bank_.restart_clip_index);
    if(!profile.ready_||!clips_valid(archive,profile.bank_)||archive.animations[profile.bank_.restart_clip_index].raw_header!=profile.clip13_header_||!first.ready||
        !quiet.initialized||quiet.visits!=49||quiet.last_quantum!=50||quiet.clock.frame!=50||quiet.clock.fraction_q12!=1147||quiet.clock.rate_q12!=4203||
        !quiet.source114_known||!quiet.source130_known||quiet.source114||quiet.source130)
        return fail(error,"NPC restart requires qualified last genuine q50 receipt");
    const auto previous_generation=current.ready?current.last_generation:quiet.last_generation;
    if(!observed.admitted||!observed.no_intervening_writer||!observed.current_root_bound||observed.quantum<51||observed.quantum>88||
        observed.owner.owner!=normal.owner||observed.owner.generation<=previous_generation||observed.lifetime!=normal.lifetime||
        normal.owner!=quiet.owner||normal.lifetime!=quiet.lifetime||!normal.allocated||!normal.allocation_identity||!normal.references_known||
        normal.current_e0!=-1||!normal.constructor_null144_owned||normal.actor_id!=6||actor.actor_id!=6||root.actor_id!=13||
        root.pose.position!=std::array<std::int32_t,3>{{100477,517,8887}})
        return fail(error,"NPC restart current actor/root ownership differs");
    if(actor.pose.position!=std::array<std::int32_t,3>{{21131,5641,41248}}||actor.pose.angles_q12[1]!=14512128||actor.model_index!=std::int32_t(profile.bank_.model_index)||actor.animation_context_present||
        actor.flags_9c!=0x12a||actor.flags_a0!=0x10084||actor.wait||script.flags!=0x12a||script.flags_a0!=0x10084||script.wait||script.stack_size||
        script.cursor!=0x1b18/4||script.local_count!=55||actor.locals.size()!=55||actor.triggers.size()!=8||
        actor.waypoints.first!=20||actor.waypoints.current!=20||actor.waypoints.last!=22)
        return fail(error,"NPC restart genuine body state differs");
    bool bit256=false,bit1=false;
    if(!progress.ready||progress.scalars[64]!=0||progress.scalars[65]!=1||!g::progress_bit(progress,256,bit256)||bit256||
        !g::progress_bit(progress,1,bit1)||bit1)return fail(error,"NPC restart progress route differs");
    for(unsigned i=0;i<55;++i)if(script.locals[i]!=first.script.locals[i]||script.local_kind[i]!=first.script.local_kind[i]||
        script.local_script[i]!=first.script.local_script[i]||actor.locals[i]!=script.locals[i])return fail(error,"NPC restart locals differ");
    if(script.locals[14]!=0x1000)return fail(error,"NPC restart alternative flag class unsupported");
    for(unsigned i=0;i<8;++i){auto expected=first.prefix.actor.triggers[i];if(i==5)expected[1]=92-static_cast<unsigned>(observed.quantum);
        if(actor.triggers[i]!=expected||((i==0||i==1||i==7)&&expected[0]))return fail(error,"NPC restart inbox history differs");}
    NpcAnimationRestartState state=current;
    if(!state.ready){
        if(!observed.random_observed||(observed.random_provenance!=NpcStartupRandomProvenance::NativePlatformPolicy&&
            observed.random_provenance!=NpcStartupRandomProvenance::ObservedPlatformService))
            return fail(error,"NPC restart requires observed platform returns");
        if(observed.random_provenance==NpcStartupRandomProvenance::NativePlatformPolicy)
            for(unsigned i=0;i<draws_for(returns);++i)if(returns[i]>32767)return fail(error,"NPC restart native return outside qualified range");
        if(observed.quantum!=51||actor.animation_index!=std::int32_t(profile.bank_.clip_index)||actor.animation_frame!=50||actor.animation_rate!=4203)
            return fail(error,"NPC restart cannot infer lost initial clock");
        auto ending=quiet.clock;PlayerAnimationTick tick;
        if(!tick_player_animation(archive.animations[profile.bank_.clip_index],ending,tick,error))return false;
        if(!tick.finished||ending.playing||ending.frame!=50||ending.fraction_q12!=1254||tick.trigger_flags)
            return fail(error,"NPC restart source end-clock differs");
        state=NpcAnimationRestartState{};state.ready=true;state.owner=normal.owner;state.lifetime=normal.lifetime;
        state.random_returns=returns;state.random_draws=draws_for(returns);state.clock=PlayerAnimationClock{};
        if(returns[0]%0x3000>=0x1000){state.route=NpcAnimationRestartState::Route::Ordinary12;state.clock.rate_q12=std::uint16_t(0xc00+(returns[1]&0x7ff));}
        else if(returns[1]%0x3000<0x1000){state.route=NpcAnimationRestartState::Route::Alternate13;state.clip=second_clip_id;}
        else state.route=NpcAnimationRestartState::Route::Fallback12;
    }else{
        if(observed.quantum!=state.last_quantum+1||state.follow_visits!=observed.quantum-52||state.owner!=normal.owner||state.lifetime!=normal.lifetime||
            (state.clip!=first_clip_id&&state.clip!=second_clip_id)||actor.animation_index!=static_cast<int>(state.clip)||actor.animation_frame!=static_cast<int>(state.clock.frame)||
            actor.animation_rate!=state.clock.rate_q12||!state.clock.playing||state.random_draws!=draws_for(state.random_returns))
            return fail(error,"NPC restarted clock history differs");
        const auto expected_clip=state.random_returns[0]%0x3000<0x1000&&state.random_returns[1]%0x3000<0x1000?second_clip_id:first_clip_id;
        const auto expected_rate=state.random_returns[0]%0x3000>=0x1000?0xc00+(state.random_returns[1]&0x7ff):0x1000u;
        const auto expected_route=state.random_returns[0]%0x3000>=0x1000?NpcAnimationRestartState::Route::Ordinary12:
            expected_clip==second_clip_id?NpcAnimationRestartState::Route::Alternate13:NpcAnimationRestartState::Route::Fallback12;
        const auto accumulated=state.follow_visits*expected_rate;
        if(state.route!=expected_route||state.clip!=expected_clip||state.clock.rate_q12!=expected_rate||state.clock.frame!=accumulated/4096||state.clock.fraction_q12!=accumulated%4096)
            return fail(error,"NPC restarted clock lacks source sequence provenance");
        PlayerAnimationTick tick;
        if(!tick_player_animation(archive.animations[state.clip],state.clock,tick,error))return false;
        if(tick.finished||tick.trigger_flags||!state.clock.playing)return fail(error,"NPC restarted span reached unsupported clip end");
        ++state.follow_visits;
    }
    NpcAnimationRestartPlan result;result.actor=actor;result.normal=normal;result.script=script;
    result.actor.animation_index=static_cast<int>(state.clip);result.actor.animation_frame=static_cast<int>(state.clock.frame);result.actor.animation_rate=state.clock.rate_q12;
    --result.actor.triggers[5][1];result.normal.current_e0=-1;
    state.last_quantum=observed.quantum;state.last_generation=observed.owner.generation;result.state=state;
    out=std::move(result);error.clear();return true;
}
bool plan_npc_animation_restart_native_random(const NpcAnimationRestartProfile& profile,const ActorArchive& archive,const NpcFirstAnimationPlan& first,const NpcQuietLoopState& quiet,
    const ActorInstance& actor,const NativeNormalActorContext& normal,const hp1_native::gameplay::ActorState& script,const ActorInstance& root,const hp1_native::gameplay::ProgressState& progress,
    const NpcAnimationRestartState& current,const NpcAnimationRestartObservation& observed,const NativeRandomState& random,NpcAnimationRestartPlan& out,std::string& error){
    auto copy=random;std::array<std::uint32_t,4> returns{};
    if(!current.ready){
        if(!next_native_random15(copy,returns[0])||!next_native_random15(copy,returns[1]))return fail(error,"NPC restart native random unavailable");
        if(draws_for(returns)==4)for(unsigned i=2;i<4;++i)if(!next_native_random15(copy,returns[i]))return fail(error,"NPC restart fallback random unavailable");
    }
    auto observation=observed;
    if(!current.ready){observation.random_observed=true;observation.random_provenance=NpcStartupRandomProvenance::NativePlatformPolicy;}
    NpcAnimationRestartPlan result;
    if(!plan_npc_animation_restart(profile,archive,first,quiet,actor,normal,script,root,progress,current,observation,returns,result,error))return false;
    if(!current.ready){result.state.owns_native_random=true;result.state.random_before=random;result.state.random_after=copy;}
    out=std::move(result);return true;
}
}
