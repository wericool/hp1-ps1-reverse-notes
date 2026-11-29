#include "npc_timer_visit.h"
#include "npc_bank_discovery.h"
namespace hp1native { namespace {
bool fail(std::string& error,const char* why){error=why;return false;}
bool fail(std::string& error,const std::string& why){error=why;return false;}
const char* kind_name(NpcFollowVisitKind kind) noexcept {
    switch(kind){
    case NpcFollowVisitKind::OrdinaryVisit:return "ordinary_visit";
    case NpcFollowVisitKind::CallbackOnlyVisit:return "callback_only_visit";
    case NpcFollowVisitKind::RearmBoundaryPending:return "rearm_boundary_pending";
    case NpcFollowVisitKind::AnimationEndBoundaryPending:return "animation_end_boundary_pending";
    }
    return "unknown";
}
// The visit chain's model and two clips are THIS map's own NPC assets, found
// through npc_bank_discovery.h. A map whose second clip operand is a literal
// zero has typed absence and cannot run the restart/visit chain.
bool visits_valid(const ActorArchive& archive,const NpcBankDiscovery& bank){
    if(bank.restart_clip_absent)return false;
    if(bank.model_index>=archive.models.size()||bank.clip_index>=archive.animations.size()||bank.restart_clip_index>=archive.animations.size())return false;
    if(archive.models[bank.model_index].faces.size()!=222)return false;
    const std::size_t ids[2]={bank.clip_index,bank.restart_clip_index};
    const std::uint32_t offsets[2]={bank.clip_dpsx_offset,bank.restart_clip_dpsx_offset};
    for(unsigned k=0;k<2;++k){const auto& clip=archive.animations[ids[k]];
        if(clip.total_frames!=51||clip.group_count!=21||clip.raw_header[3]!=1||clip.raw_header[4]||
            !clip.additional_frame_table.empty()||!clip.flags.empty()||clip.matrix_format)return false;
        if(clip.source.offset<archive.dpsx.offset||clip.source.offset-archive.dpsx.offset!=offsets[k])return false;}
    return true;
}
}
bool prepare_npc_timer_visit(const std::filesystem::path& path,const CastleHubLevelRecords& level,const ActorArchive& archive,NpcTimerVisitProfile& out,std::string& error){
    NpcTimerRearmProfile prerequisite;
    if(!prepare_npc_timer_rearm(path,level,archive,prerequisite,error))return false;
    NpcBankDiscovery bank;std::string why;
    if(discover_npc_bank(level,bank,why)!=NpcBankDiscoveryStatus::Ok)
        return fail(error,why.empty()?"NPC visit original program unavailable":why.c_str());
    if(bank.restart_clip_absent||bank.model_index>=archive.models.size()||bank.clip_index>=archive.animations.size()||
        bank.restart_clip_index>=archive.animations.size())
        return fail(error,"NPC visit original model/clip binding unavailable");
    NpcTimerVisitProfile result;result.bank_=bank;
    for(unsigned i=0;i<16;++i)result.callback80_[i]=bank.callback80[i];
    result.ready_=true;out=result;error.clear();return true;
}
bool plan_npc_timer_visit(const NpcTimerVisitProfile& profile,const ActorArchive& archive,const NpcFirstAnimationPlan& first,const NpcQuietLoopState& quiet,
    const NpcAnimationRestartState& restart,const NpcTimerRearmReceipt& rearm,const std::uint64_t previous_quantum,const std::uint32_t previous_key,const PlayerAnimationClock& previous_clock,const ActorInstance& actor,const NativeNormalActorContext& normal,
    const hp1_native::gameplay::ActorState& script,const ActorInstance& root,const hp1_native::gameplay::ProgressState& progress,
    const ModelTextureOverlay& resources,const NpcTimerRearmObservation& observed,NpcTimerVisitPlan& out,std::string& error){
    namespace g=hp1_native::gameplay;
    const std::size_t model_id=profile.bank_.model_index;
    if(!profile.ready_||!visits_valid(archive,profile.bank_)||!first.ready||!first.prefix.ready||first.script.local_count!=55||
        !quiet.initialized||quiet.visits!=49||quiet.last_quantum!=50||!quiet.source114_known||!quiet.source130_known||quiet.source114||quiet.source130||
        !restart.ready||restart.last_quantum!=88||restart.follow_visits!=37||!restart.clock.playing||!restart.owns_native_random)
        return fail(error,"NPC visit needs genuine owned q88 predecessor history");
    // rearm.ready already establishes that the q90 rearm committed. The timer
    // itself is the original signed remainder+2 and is legitimately 0 when
    // int32(raw)%90 == -2 (e.g. raw 0xFFFFFFFE): the original then lets q91
    // decrement 0 to 0xFFFFFFFF and continues. A "nonzero timer" test would
    // refuse that genuine fixture, so it must not be part of this guard.
    if(!rearm.ready||rearm.quantum!=90||!rearm.clock.playing||!rearm.source114_known||!rearm.source130_known||
        rearm.journal_counts[0]!=1||rearm.journal_counts[1]!=3||rearm.journal_counts[2]!=4)
        return fail(error,"NPC visit needs genuine owned q90 rearm receipt");
    // The q90 clock must be exactly one original base3534C tick after q88.
    auto q89_clock=restart.clock;PlayerAnimationTick q89_tick;
    if(!tick_player_animation(archive.animations[restart.clip],q89_clock,q89_tick,error))return false;
    auto q90_clock=q89_clock;PlayerAnimationTick q90_tick;
    if(!tick_player_animation(archive.animations[restart.clip],q90_clock,q90_tick,error))return false;
    if(q89_tick.finished||q89_tick.trigger_flags||q90_tick.finished||q90_tick.trigger_flags||
        q90_clock.frame!=rearm.clock.frame||q90_clock.fraction_q12!=rearm.clock.fraction_q12||q90_clock.rate_q12!=rearm.clock.rate_q12)
        return fail(error,"NPC visit predecessor clock lacks source sequence provenance");
    if(!observed.admitted)return fail(error,"NPC visit not admitted");
    if(!observed.no_intervening_writer)return fail(error,"NPC visit intervening writer");
    if(!observed.current_root_bound)return fail(error,"NPC visit root binding");
    if(!observed.current_resource_history)return fail(error,"NPC visit resource history");
    // The following visits form their own chain: the first one is the quantum
    // after the q90 rearm, and every later one is the quantum after the last
    // committed visit. Binding each one to rearm.quantum+1 would freeze the run
    // at the second visit.
    if(!previous_quantum||observed.quantum!=previous_quantum+1)
        return fail(error,"NPC visit quantum sequence observed="+std::to_string(observed.quantum)+" expected_previous+1="+std::to_string(previous_quantum+1));
    if(observed.owner.owner!=normal.owner)return fail(error,"NPC visit owner identity");
    if(observed.owner.generation<=rearm.generation)return fail(error,"NPC visit owner generation");
    if(observed.lifetime!=normal.lifetime)return fail(error,"NPC visit owner lifetime");
    if(observed.resource_owner!=resources.owner)return fail(error,"NPC visit resource owner");
    if(observed.resource_lifetime!=resources.lifetime)return fail(error,"NPC visit resource lifetime");
    if(!normal.allocated)return fail(error,"NPC visit normal not allocated");
    if(!normal.allocation_identity)return fail(error,"NPC visit normal allocation identity");
    if(!normal.references_known)return fail(error,"NPC visit normal references unknown");
    if(normal.actor_id!=6)return fail(error,"NPC visit normal actor id");
    if(!normal.constructor_null144_owned)return fail(error,"NPC visit normal 144 not owned");
    if(normal.current_e0!=-1)return fail(error,"NPC visit normal e0");
    if(root.actor_id!=13)return fail(error,"NPC visit root actor id");
    if(root.pose.position!=std::array<std::int32_t,3>{{100477,517,8887}})return fail(error,"NPC visit root pose");
    if(actor.actor_id!=6||actor.pose.position!=std::array<std::int32_t,3>{{21131,5641,41248}}||
        actor.pose.angles_q12[1]!=14512128||actor.model_index!=std::int32_t(model_id)||actor.animation_context_present||
 actor.animation_index!=static_cast<int>(restart.clip)||actor.animation_frame!=static_cast<int>(previous_clock.frame)||
 actor.animation_rate!=previous_clock.rate_q12||!previous_clock.playing||actor.wait||actor.flags_9c!=0x12a||actor.flags_a0!=0x10084||
        script.flags!=0x12a||script.flags_a0!=0x10084||script.wait||script.stack_size||
        script.cursor!=0x1b18/4||script.local_count!=55||actor.locals.size()!=55||actor.triggers.size()!=8||
        actor.waypoints.first!=20||actor.waypoints.current!=20||actor.waypoints.last!=22)
        return fail(error,"NPC visit actor/body binding differs");
    for(unsigned i=0;i<55;++i)if(script.locals[i]!=first.script.locals[i]||script.local_kind[i]!=first.script.local_kind[i]||
        script.local_script[i]!=first.script.local_script[i]||actor.locals[i]!=script.locals[i])
        return fail(error,"NPC visit typed locals differ");
    if(script.locals[14]!=0x1000)return fail(error,"NPC visit local14 source route differs");
    // Slot5 is the original type10 record; the visit writes only word+4, which
    // must currently hold the rearmed timer. Words 0/2/3 keep the values frozen
    // in the original first-visit prefix. Word 2 is a Script6 pointer the native
    // runtime stores rebased by the scene base, so it is compared against the
    // native frozen value and never against the source packet's own spelling.
    for(unsigned i=0;i<8;++i){
        if(i!=5&&actor.triggers[i]!=first.prefix.actor.triggers[i])return fail(error,"NPC visit inbox history differs");
        if((i==0||i==1||i==7)&&first.prefix.actor.triggers[i][0])return fail(error,"NPC visit inbox history differs");}
    // Word+4 currently holds the key stored by the PRECEDING committed visit
     // (the rearm timer for the first following visit, then that visit's key).
     {const auto& slot5=first.prefix.actor.triggers[5];const auto& live=actor.triggers[5];
     if(live[0]!=slot5[0]||live[2]!=slot5[2]||live[3]!=slot5[3]||live[1]!=previous_key)
        return fail(error,"NPC visit slot5 record differs");}
    bool bit1=false,bit256=false;
    if(!progress.ready||progress.scalars[64]!=0||progress.scalars[65]!=1||!g::progress_bit(progress,1,bit1)||bit1||
        !g::progress_bit(progress,256,bit256)||bit256)return fail(error,"NPC visit progress route differs");
    if(!validate_model_texture_overlay(resources,observed.resource_owner,observed.resource_lifetime,error))return false;
    if(resources.journal_count)return fail(error,"NPC visit expects the genuine 34E64 frame restore");
    if(resources.face_textures.size()!=archive.models.size()||model_id>=resources.face_textures.size()||
        resources.face_textures[model_id].size()!=222||resources.temporary_base!=2182||
        archive.textures.size()!=resources.temporary_base)
        return fail(error,"NPC visit model/texture pool differs");
    for(std::size_t m=0;m<archive.models.size();++m)
        if(resources.face_textures[m].size()!=archive.models[m].faces.size())return fail(error,"NPC visit model face membership differs");

    NpcTimerVisitPlan result;result.actor=actor;result.normal=normal;result.script=script;result.resources=resources;
    result.boundary=rearm;result.boundary.quantum=observed.quantum;result.boundary.generation=observed.owner.generation;
    // Tick from the PRECEDING committed visit's clock, never from the q90
    // rearm: the original advances the clip clock on every following visit, and
    // re-ticking the rearm clock would freeze the animation after one frame and
    // so never reach the clip's final-frame boundary at all.
    auto clock=previous_clock;PlayerAnimationTick tick;
    if(!tick_player_animation(archive.animations[restart.clip],clock,tick,error))return false;
    // The clock breaks at the final frame while the original retains the
    // remaining fractional amount, so a finished tick can carry fraction>4095.
    const std::uint32_t key_before=previous_key;
    const std::uint32_t key_after=key_before-1u;
    const bool animation_end=tick.finished||!clock.playing;
    const bool callback_only=!animation_end&&key_after==2u;
    const bool rearm_boundary=!animation_end&&key_after<2u;
    auto& receipt=result.receipt;
    receipt.quantum=observed.quantum;receipt.generation=observed.owner.generation;
    receipt.owner=normal.owner;receipt.lifetime=normal.lifetime;
    receipt.key_before=key_before;receipt.key_after=key_after;receipt.clock=clock;
    if(animation_end||rearm_boundary){
        // Unowned platform seam: the source reached 35AD8 / the body 5D1D8 draw
        // before any new value. Record the boundary, publish nothing.
        receipt.ready=true;receipt.executed=false;
        receipt.kind=animation_end?NpcFollowVisitKind::AnimationEndBoundaryPending:NpcFollowVisitKind::RearmBoundaryPending;
        receipt.source114_known=receipt.source130_known=false;
        out=std::move(result);error.clear();return true;
    }
    result.actor.animation_frame=int(clock.frame);
    result.actor.triggers[5][1]=key_after;
    for(unsigned w=0;w<4;++w)if(w!=1&&result.actor.triggers[5][w]!=actor.triggers[5][w])
        return fail(error,"NPC visit changed an unowned slot5 word");
    if(callback_only){
        // Original 36EC4 clears yield2, then the SAME three 42270 operations run,
        // with no rearm and no external platform return.
        const unsigned faces[3]={137,135,131},targets[3]={2078,2079,2080};
        for(unsigned i=0;i<3;++i){ModelTextureOverlay next;
            if(!plan_model_texture_remap(result.resources,observed.resource_owner,observed.resource_lifetime,unsigned(model_id),faces[i]*4096,targets[i],next,error))return false;
            result.resources=std::move(next);result.receipt.journal_counts[i]=result.resources.journal_count;}
        receipt.kind=NpcFollowVisitKind::CallbackOnlyVisit;
    }else receipt.kind=NpcFollowVisitKind::OrdinaryVisit;
    result.normal.current_e0=-1;
    receipt.ready=true;receipt.executed=true;receipt.source114_known=receipt.source130_known=true;
    out=std::move(result);error.clear();return true;
}
const char* npc_follow_visit_kind_name(NpcFollowVisitKind kind) noexcept {return kind_name(kind);}
}
