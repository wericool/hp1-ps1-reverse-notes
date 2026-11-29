#include "npc_timer_rearm.h"
#include "npc_bank_discovery.h"
namespace hp1native { namespace {
bool fail(std::string& error,const char* why){error=why;return false;}
// Original 35AE0..35B28: signed remainder with sign correction (truncation
// toward zero) against the hardcoded 90, then +2 in 32-bit two's complement.
// The divisor is a literal, not an actor argument, not local33 and not 3000.
std::uint32_t original_rearm_timer(std::uint32_t raw) noexcept {
    return static_cast<std::uint32_t>(static_cast<std::int32_t>(raw)%90)+2u;
}
NpcTimerNextBoundary next_boundary_for(std::uint32_t timer) noexcept {
    const std::uint32_t key=timer-1u;
    if(timer&&key<2u)return NpcTimerNextBoundary::RearmVisit;
    return key==2u?NpcTimerNextBoundary::CallbackOnlyVisit:NpcTimerNextBoundary::OrdinaryVisit;
}
}
bool prepare_npc_timer_rearm(const std::filesystem::path& path,const CastleHubLevelRecords& level,const ActorArchive& archive,NpcTimerRearmProfile& out,std::string& error){
    NpcPaletteCallbackProfile prerequisite;
    if(!prepare_npc_palette_callback(path,level,archive,prerequisite,error))return false;
    NpcBankDiscovery bank;std::string why;
    if(discover_npc_bank(level,bank,why)!=NpcBankDiscoveryStatus::Ok)
        return fail(error,why.empty()?"NPC rearm original program unavailable":why.c_str());
    if(bank.restart_clip_absent)return fail(error,"NPC rearm second clip reference absent in this map");
    NpcTimerRearmProfile result;result.bank_=bank;
    for(unsigned i=0;i<16;++i)result.callback80_[i]=bank.callback80[i];
    // Frozen identity: a coherently tampered archive must not be able to pass
    // this stage by changing model faces, descriptors or clip headers.
    if(bank.model_index>=archive.models.size()||bank.clip_index>=archive.animations.size()||
        bank.restart_clip_index>=archive.animations.size()||archive.models[bank.model_index].faces.size()!=222)
        return fail(error,"NPC rearm original model/clip binding unavailable");
    result.clip_headers_={{archive.animations[bank.clip_index].raw_header,archive.animations[bank.restart_clip_index].raw_header}};
    result.model_header_=archive.models[bank.model_index].raw_header;
    result.clip_spans_={{archive.animations[bank.clip_index].source,archive.animations[bank.restart_clip_index].source}};
    result.model_span_=archive.models[bank.model_index].source;
    for(const auto& texture:archive.textures)result.original_descriptors_.push_back(texture.raw);
    for(const auto& model:archive.models){
        std::vector<std::uint16_t> faces;faces.reserve(model.faces.size());
        for(const auto& face:model.faces)faces.push_back(face.texture);
        result.original_faces_.push_back(std::move(faces));}
    result.ready_=true;out=result;error.clear();return true;
}
bool plan_npc_timer_rearm(const NpcTimerRearmProfile& profile,const ActorArchive& archive,const NpcFirstAnimationPlan& first,const NpcQuietLoopState& quiet,
    const NpcAnimationRestartState& restart,const NpcPaletteCallbackReceipt& palette,const ActorInstance& actor,const NativeNormalActorContext& normal,
    const hp1_native::gameplay::ActorState& script,const ActorInstance& root,const hp1_native::gameplay::ProgressState& progress,
    const ModelTextureOverlay& resources,const NpcTimerRearmObservation& observed,std::uint32_t platform_return,NpcTimerRearmPlan& out,std::string& error){
    namespace g=hp1_native::gameplay;
    const std::size_t model_id=profile.bank_.model_index;
    if(!profile.ready_||!first.ready||!first.prefix.ready||first.script.local_count!=55||!quiet.initialized||quiet.visits!=49||quiet.last_quantum!=50||
        !quiet.source114_known||!quiet.source130_known||quiet.source114||quiet.source130||quiet.clock.frame!=50||quiet.clock.fraction_q12!=1147||
        !restart.ready||restart.last_quantum!=88||restart.follow_visits!=37||!restart.clock.playing||!restart.owns_native_random)
        return fail(error,"NPC rearm needs genuine owned q89 predecessor history");
    if(!palette.ready||palette.quantum!=89||!palette.clock.playing||!palette.source114_known||!palette.source130_known||
        palette.journal_counts[0]!=1||palette.journal_counts[1]!=3||palette.journal_counts[2]!=4)
        return fail(error,"NPC rearm needs genuine owned q89 palette receipt");
    // The q89 clock must be exactly one original base3534C tick after q88.
    auto expected_clock=restart.clock;PlayerAnimationTick q89_tick;
    if(!tick_player_animation(archive.animations[restart.clip],expected_clock,q89_tick,error))return false;
    if(q89_tick.finished||q89_tick.trigger_flags||expected_clock.frame!=palette.clock.frame||expected_clock.fraction_q12!=palette.clock.fraction_q12||
        expected_clock.rate_q12!=palette.clock.rate_q12||!expected_clock.playing)
        return fail(error,"NPC rearm predecessor clock lacks source sequence provenance");
    if(!observed.admitted||!observed.no_intervening_writer||!observed.current_root_bound||!observed.current_resource_history||observed.quantum!=90||
        observed.owner.owner!=normal.owner||observed.owner.generation<=palette.generation||observed.lifetime!=normal.lifetime||
        observed.resource_owner!=resources.owner||observed.resource_lifetime!=resources.lifetime)
        return fail(error,"NPC rearm current ownership/root/history differs");
    if(!normal.allocated||!normal.allocation_identity||!normal.references_known||normal.actor_id!=6||!normal.constructor_null144_owned||normal.current_e0!=-1||
        root.actor_id!=13||root.pose.position!=std::array<std::int32_t,3>{{100477,517,8887}})
        return fail(error,"NPC rearm normal/root binding differs");
    if(profile.bank_.restart_clip_index>=archive.animations.size()||profile.bank_.clip_index>=archive.animations.size())return fail(error,"NPC rearm clip binding unavailable");
    {const std::size_t ids[2]={profile.bank_.clip_index,profile.bank_.restart_clip_index};
     for(unsigned i=0;i<2;++i)if(archive.animations[ids[i]].raw_header!=profile.clip_headers_[i]||archive.animations[ids[i]].source.offset!=profile.clip_spans_[i].offset||
        archive.animations[ids[i]].source.bytes!=profile.clip_spans_[i].bytes)
        return fail(error,"NPC rearm clip binding differs from prepared source");}
    if(model_id>=archive.models.size()||archive.models[model_id].raw_header!=profile.model_header_||archive.models[model_id].source.offset!=profile.model_span_.offset||
        archive.models[model_id].source.bytes!=profile.model_span_.bytes||archive.models[model_id].faces.size()!=222)
        return fail(error,"NPC rearm model binding differs from prepared source");
    if(actor.actor_id!=6||actor.pose.position!=std::array<std::int32_t,3>{{21131,5641,41248}}||
        actor.pose.angles_q12[1]!=14512128||actor.model_index!=std::int32_t(model_id)||actor.animation_context_present||actor.animation_index!=static_cast<int>(restart.clip)||
        actor.animation_frame!=static_cast<int>(palette.clock.frame)||actor.animation_rate!=palette.clock.rate_q12||actor.wait||
        actor.flags_9c!=0x12a||actor.flags_a0!=0x10084||script.flags!=0x12a||script.flags_a0!=0x10084||script.wait||script.stack_size||
        script.cursor!=0x1b18/4||script.local_count!=55||actor.locals.size()!=55||actor.triggers.size()!=8||
        actor.waypoints.first!=20||actor.waypoints.current!=20||actor.waypoints.last!=22)
        return fail(error,"NPC rearm actor/body binding differs");
    for(unsigned i=0;i<55;++i)if(script.locals[i]!=first.script.locals[i]||script.local_kind[i]!=first.script.local_kind[i]||
        script.local_script[i]!=first.script.local_script[i]||actor.locals[i]!=script.locals[i])
        return fail(error,"NPC rearm typed locals differ");
    if(script.locals[14]!=0x1000)return fail(error,"NPC rearm local14 source route differs");
    // Slot5 is the original type10 record: 35AAC/35B28 write only word+4.
    for(unsigned i=0;i<8;++i){auto expected=first.prefix.actor.triggers[i];if(i==5)expected[1]=2u;
        if(actor.triggers[i]!=expected||((i==0||i==1||i==7)&&expected[0]))return fail(error,"NPC rearm inbox history differs");}
    bool bit1=false,bit256=false;
    if(!progress.ready||progress.scalars[64]!=0||progress.scalars[65]!=1||!g::progress_bit(progress,1,bit1)||bit1||
        !g::progress_bit(progress,256,bit256)||bit256)return fail(error,"NPC rearm progress route differs");
    if(!validate_model_texture_overlay(resources,observed.resource_owner,observed.resource_lifetime,error))return false;
    if(resources.journal_count)return fail(error,"NPC rearm expects the genuine 34E64 frame restore");
    if(resources.face_textures.size()!=archive.models.size()||model_id>=resources.face_textures.size()||resources.face_textures[model_id].size()!=222||
        resources.temporary_base!=2182||archive.textures.size()!=resources.temporary_base)
        return fail(error,"NPC rearm model/texture pool differs");
    for(std::size_t m=0;m<archive.models.size();++m)
        if(resources.face_textures[m].size()!=archive.models[m].faces.size()||resources.face_textures[m]!=profile.original_faces_[m]||
            archive.models[m].faces.size()!=profile.original_faces_[m].size())
            return fail(error,"NPC rearm model face membership differs");
    for(std::size_t m=0;m<archive.models.size();++m)
        for(std::size_t f=0;f<archive.models[m].faces.size();++f)
            if(archive.models[m].faces[f].texture!=profile.original_faces_[m][f])return fail(error,"NPC rearm model face source binding differs");
    if(archive.textures.size()!=profile.original_descriptors_.size())return fail(error,"NPC rearm descriptor count differs");
    for(unsigned i=0;i<resources.temporary_base;++i)
        if(resources.descriptors[i]!=profile.original_descriptors_[i]||archive.textures[i].raw!=profile.original_descriptors_[i])
            return fail(error,"NPC rearm descriptor binding differs");
    if(!observed.random_observed||(observed.random_provenance!=NpcStartupRandomProvenance::NativePlatformPolicy&&
        observed.random_provenance!=NpcStartupRandomProvenance::ObservedPlatformService))
        return fail(error,"NPC rearm requires an owned platform return for 5D1D8");
    if(observed.random_provenance==NpcStartupRandomProvenance::NativePlatformPolicy&&platform_return>32767)
        return fail(error,"NPC rearm native return outside qualified range");
    NpcTimerRearmPlan result;result.actor=actor;result.normal=normal;result.script=script;result.resources=resources;
    auto clock=palette.clock;PlayerAnimationTick tick;
    if(!tick_player_animation(archive.animations[restart.clip],clock,tick,error))return false;
    if(tick.finished||tick.trigger_flags||!clock.playing)return fail(error,"NPC rearm clock crossed unsupported event");
    result.actor.animation_frame=int(clock.frame);
    //35AAC unsigned decrement, then 35B28 writes the original signed remainder.
    const std::uint32_t decremented=actor.triggers[5][1]-1u;
    const std::uint32_t timer=original_rearm_timer(platform_return);
    result.actor.triggers[5][1]=timer;
    for(unsigned w=0;w<4;++w)if(w!=1&&result.actor.triggers[5][w]!=actor.triggers[5][w])
        return fail(error,"NPC rearm changed an unowned slot5 word");
    //35C54..35C84 ALWAYS dispatches callback80; a large timer does not cancel it.
    const unsigned faces[3]={137,135,131},targets[3]={2078,2079,2080};
    for(unsigned i=0;i<3;++i){ModelTextureOverlay next;
        if(!plan_model_texture_remap(result.resources,observed.resource_owner,observed.resource_lifetime,unsigned(model_id),faces[i]*4096,targets[i],next,error))return false;
        result.resources=std::move(next);result.receipt.journal_counts[i]=result.resources.journal_count;}
    //BC B2 consumes the typed 1B18 push; the body far path yields 1E28/next1B18.
    result.normal.current_e0=-1;
    auto& receipt=result.receipt;
    receipt.ready=true;receipt.quantum=90;receipt.generation=observed.owner.generation;
    receipt.owner=normal.owner;receipt.lifetime=normal.lifetime;receipt.clock=clock;
    receipt.raw_return=platform_return;receipt.signed_return=static_cast<std::uint32_t>(static_cast<std::int32_t>(platform_return));
    receipt.rearm_timer=timer;receipt.decremented_key=decremented;
    receipt.next_boundary=next_boundary_for(timer);
    receipt.source114_known=receipt.source130_known=true;
    receipt.random_draws_before=observed.random_before_draws;receipt.random_draws_after=observed.random_before_draws+1u;
    out=std::move(result);error.clear();return true;
}
bool plan_npc_timer_rearm_native_random(const NpcTimerRearmProfile& profile,const ActorArchive& archive,const NpcFirstAnimationPlan& first,const NpcQuietLoopState& quiet,
    const NpcAnimationRestartState& restart,const NpcPaletteCallbackReceipt& palette,const ActorInstance& actor,const NativeNormalActorContext& normal,
    const hp1_native::gameplay::ActorState& script,const ActorInstance& root,const hp1_native::gameplay::ProgressState& progress,
    const ModelTextureOverlay& resources,const NpcTimerRearmObservation& observed,const NativeRandomState& random,NpcTimerRearmPlan& out,std::string& error){
    auto copy=random;std::uint32_t platform_return=0;
    if(!next_native_random15(copy,platform_return))return fail(error,"NPC rearm native random unavailable");
    auto observation=observed;
    observation.random_observed=true;observation.random_provenance=NpcStartupRandomProvenance::NativePlatformPolicy;
    observation.random_before_draws=random.draws;
    NpcTimerRearmPlan result;
    if(!plan_npc_timer_rearm(profile,archive,first,quiet,restart,palette,actor,normal,script,root,progress,resources,observation,platform_return,result,error))return false;
    result.random_after=copy;out=std::move(result);return true;
}
}
