#include "npc_first_animation.h"
#include "npc_bank_discovery.h"
namespace hp1native { namespace {
bool fail(std::string& error,const char* message){error=message;return false;}
// The first clip and the multigroup model are the ones THIS map's own NPC bank
// references (B1 operands 0x17F4/0x17C0), resolved and provenance-checked by
// npc_bank_discovery.h. The accepted scene's absolute 0x28818/0x2458 and the
// literal model3/clip12 indices are gone; the 51-frame/21-group shape is the
// NPC clip's own identity, measured on every NPC-carrying map.
bool clip_source(const CastleHubLevelRecords& level,const ActorArchive& archive,const NpcBankDiscovery& bank){
    const std::size_t model_index=bank.model_index,clip_index=bank.clip_index;
    if(model_index>=level.models.size()||clip_index>=level.animations.size())return false;
    if(model_index>=archive.models.size()||clip_index>=archive.animations.size())return false;
    const auto& original=level.animations[clip_index];const auto& clip=archive.animations[clip_index];
    const auto model_offset=bank.model_dpsx_offset,clip_offset=bank.clip_dpsx_offset;
    if(model_offset>level.dpsx.size()||104>level.dpsx.size()-model_offset)return false;
    if(clip_offset>level.dpsx.size()||48>level.dpsx.size()-clip_offset)return false;
    if(original.entire.offset!=clip_offset||original.total_frames!=51||clip.total_frames!=51||
        clip.source.offset<archive.dpsx.offset||clip.source.offset-archive.dpsx.offset!=clip_offset||clip.raw_header[4]||
        archive.models[model_index].source.offset<archive.dpsx.offset||
        archive.models[model_index].source.offset-archive.dpsx.offset!=model_offset)return false;
    for(unsigned i=0;i<48;++i)if(original.raw_header[i]!=level.dpsx[clip_offset+i])return false;
    for(unsigned i=0;i<104;++i)if(archive.models[model_index].raw_header[i]!=level.dpsx[model_offset+i])return false;
    for(unsigned i=0;i<12;++i){std::uint32_t raw=0;for(unsigned j=0;j<4;++j)raw|=std::uint32_t(original.raw_header[i*4+j])<<(j*8);
        if(clip.raw_header[i]!=raw)return false;}
    return true;
}
}
bool prepare_npc_first_animation(const std::filesystem::path& path,const CastleHubLevelRecords& level,const ActorArchive& archive,NpcFirstAnimationProfile& out,std::string& error){
    NpcFirstAnimationProfile result;
    NpcBankDiscovery bank;std::string why;
    if(discover_npc_bank(level,bank,why)!=NpcBankDiscoveryStatus::Ok)
        return fail(error,why.empty()?"NPC first animation original clip/source differs":why.c_str());
    if(!clip_source(level,archive,bank))return fail(error,"NPC first animation original clip/source differs");
    // The resume prerequisite keeps its own named refusal; it must not be
    // masked by this module's generic message.
    if(!prepare_npc_first_resume(path,level,result.resume_,error))return false;
    result.bank_=bank;result.ready_=true;out=result;error.clear();return true;
}
bool plan_npc_first_animation(const NpcFirstAnimationProfile& profile,const CastleHubLevelRecords& level,const ActorArchive& archive,const NpcFirstWaitPlan& wait,
    const ActorInstance& actor,const NativeNormalActorContext& normal,const hp1_native::gameplay::ActorState& script,
    const ActorInstance& root,const NativeNormalActorContext& root_normal,const hp1_native::gameplay::ProgressState& progress,
    const NpcFirstAnimationObservation& observed,NpcFirstAnimationPlan& out,std::string& error){
    namespace g=hp1_native::gameplay;
    if(!profile.ready_||!clip_source(level,archive,profile.bank_))return fail(error,"NPC first animation qualified profile required");
    if(!observed.no_intervening_animation_writer||!normal.constructor_null138_owned||!normal.constructor_null144_owned||
        actor.animation_index!=-1||actor.animation_context_present||actor.animation_rate!=4096)
        return fail(error,"NPC first animation requires current source-owned constructor base/context absence");
    if(!observed.current_root_bound||root.actor_id!=13||root_normal.actor_id!=13||!root_normal.allocated||
        !root_normal.lifetime||!root_normal.allocation_identity||root_normal.owner!=observed.pass.owner.owner||
        root.construction_pool!=ActorInstance::ConstructionPool::Normal||!root.normal_defaults_initialized)
        return fail(error,"NPC first animation requires owned actual current root13");
    bool bit256=false,bit1=false;
    if(!progress.ready||progress.scalars[64]!=0||progress.scalars[65]!=1||
        !g::progress_bit(progress,256,bit256)||bit256||!g::progress_bit(progress,1,bit1)||bit1)
        return fail(error,"NPC first animation current progress selects unsupported path");
    NpcFirstAnimationPlan result;auto pass=observed.pass;pass.random_return=observed.random_returns[0];
    if(!plan_npc_first_resume(profile.resume_,level,wait,actor,normal,script,pass,result.prefix,error))return false;
    if(pass.random_provenance==NpcStartupRandomProvenance::NativePlatformPolicy)
        for(auto draw:observed.random_returns)if(draw>32767)return fail(error,"NPC first animation native random return outside qualified range");
    //4534C receives root as a0 and NPC as a1; signed shifts make order significant.
    result.root_metric=g::squared_distance_q12(root.pose.position,actor.pose.position);
    if(result.root_metric<=actor.locals[30])return fail(error,"NPC first animation actual root is within talk radius");
    result.actor=result.prefix.actor;result.script=result.prefix.script;result.progress=progress;result.observation=observed;
    //The actual3000 branch clears bit256; it does not request a new allocation.
    if(!g::set_progress_bit(result.progress,256,false))return fail(error,"NPC first animation progress bit clear refused");
    result.actor.flags_9c=result.script.flags=0x12a;result.actor.flags_a0=result.script.flags_a0=0x10084;
    result.actor.animation_index=std::int32_t(profile.bank_.clip_index);result.actor.animation_frame=0;
    result.rate=std::uint16_t(0xc00+(observed.random_returns[2]&0x7ffu));result.actor.animation_rate=result.rate;
    result.base_after={ActorAnimationLayerReference::Kind::ArchiveClip,std::uint32_t(profile.bank_.clip_index),profile.bank_.clip_dpsx_offset};
    result.frame_known=result.fraction_known=result.context_absence_preserved=true;
    //Source previous20→last22 then next22→first20 has no final pose change. The
    //waypoint index itself is this actor's own map placement data; the accepted
    //scene's literal20 is not assumed here.
    result.actor.waypoints.current=result.prefix.actor.waypoints.current;result.script.stack_size=0;result.script.cursor=0x1b18/4;
    result.random_draws=3;result.source_yield=0x1e28;result.source_next=0x1b18;result.ready=true;
    out=std::move(result);error.clear();return true;
}
bool plan_npc_first_animation_native_random(const NpcFirstAnimationProfile& profile,const CastleHubLevelRecords& level,const ActorArchive& archive,const NpcFirstWaitPlan& wait,
    const ActorInstance& actor,const NativeNormalActorContext& normal,const hp1_native::gameplay::ActorState& script,
    const ActorInstance& root,const NativeNormalActorContext& root_normal,const hp1_native::gameplay::ProgressState& progress,
    const NpcFirstAnimationObservation& observed,const NativeRandomState& random,NpcFirstAnimationPlan& out,std::string& error){
    auto copy=random;auto observation=observed;
    for(auto& draw:observation.random_returns)if(!next_native_random15(copy,draw))return fail(error,"NPC first animation native RNG unavailable or exhausted");
    observation.pass.random_observed=true;observation.pass.random_provenance=NpcStartupRandomProvenance::NativePlatformPolicy;
    NpcFirstAnimationPlan result;
    if(!plan_npc_first_animation(profile,level,archive,wait,actor,normal,script,root,root_normal,progress,observation,result,error))return false;
    result.owns_native_random=true;result.random_before=random;result.random_after=copy;out=std::move(result);return true;
}
}
