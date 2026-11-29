#include "npc_palette_callback.h"
#include "npc_bank_discovery.h"
#include <fstream>
namespace hp1native { namespace {
bool fail(std::string& error,const char* why){error=why;return false;}
}
bool prepare_npc_palette_callback(const std::filesystem::path& path,const CastleHubLevelRecords& level,const ActorArchive& archive,NpcPaletteCallbackProfile& out,std::string& error){
    NpcAnimationRestartProfile prerequisite;
    if(!prepare_npc_animation_restart(path,level,archive,prerequisite,error))return false;
    std::ifstream wad(level.source,std::ios::binary);std::uint64_t hash=14695981039346656037ull,count=0;char byte=0;
    while(wad.get(byte)){hash=(hash^static_cast<unsigned char>(byte))*1099511628211ull;++count;}
    if(!wad.eof()||count!=14229504||hash!=0xa6dcf793bc729d8aull)return fail(error,"NPC callback immutable WAD fingerprint differs");
    NpcBankDiscovery bank;std::string why;
    if(discover_npc_bank(level,bank,why)!=NpcBankDiscoveryStatus::Ok)
        return fail(error,why.empty()?"NPC callback original model/script unavailable":why.c_str());
    if(bank.restart_clip_absent)return fail(error,"NPC callback second clip reference absent in this map");
    ActorArchive original;
    if(!load_actor_archive(level.source,original,error))return false;
    if(bank.model_index>=archive.models.size()||bank.model_index>=original.models.size()||
        bank.clip_index>=archive.animations.size()||bank.restart_clip_index>=archive.animations.size()||
        bank.clip_index>=original.animations.size()||bank.restart_clip_index>=original.animations.size())
        return fail(error,"NPC callback original model/script unavailable");
    if(archive.models.size()!=original.models.size()||archive.textures.size()!=original.textures.size())return fail(error,"NPC callback parsed resource counts differ");
    for(std::size_t m=0;m<original.models.size();++m){
        const auto& a=archive.models[m];const auto& b=original.models[m];
        if(a.raw_header!=b.raw_header||a.source.offset!=b.source.offset||a.source.bytes!=b.source.bytes||a.faces.size()!=b.faces.size())return fail(error,"NPC callback prepared model binding differs");
        for(std::size_t f=0;f<b.faces.size();++f)if(a.faces[f].texture!=b.faces[f].texture)return fail(error,"NPC callback prepared face indices differ");
    }
    for(std::size_t i=0;i<original.textures.size();++i)if(archive.textures[i].raw!=original.textures[i].raw)return fail(error,"NPC callback prepared TPSX originals differ");
    const std::size_t clip_ids[2]={bank.clip_index,bank.restart_clip_index};
    for(unsigned k=0;k<2;++k){const auto i=clip_ids[k];
        if(archive.animations[i].raw_header!=original.animations[i].raw_header||archive.animations[i].source.offset!=original.animations[i].source.offset||archive.animations[i].source.bytes!=original.animations[i].source.bytes)
            return fail(error,"NPC callback prepared clip headers differ");}
    if(archive.models[bank.model_index].faces.size()!=222||archive.models[bank.model_index].vertices.size()!=216)
        return fail(error,"NPC callback original model/script unavailable");
    NpcPaletteCallbackProfile result;result.ready_=true;result.bank_=bank;
    result.clip_headers_={{archive.animations[bank.clip_index].raw_header,archive.animations[bank.restart_clip_index].raw_header}};
    result.model_header_=archive.models[bank.model_index].raw_header;
    result.clip_spans_={{archive.animations[bank.clip_index].source,archive.animations[bank.restart_clip_index].source}};
    result.model_span_=archive.models[bank.model_index].source;
    for(const auto& texture:archive.textures)result.original_descriptors_.push_back(texture.raw);
    for(const auto& model:archive.models){std::vector<std::uint16_t> faces;for(const auto& face:model.faces)faces.push_back(face.texture);result.original_faces_.push_back(std::move(faces));}
    out=result;error.clear();return true;
}
bool plan_npc_palette_callback(const NpcPaletteCallbackProfile& profile,const ActorArchive& archive,const NpcFirstAnimationPlan& first,const NpcQuietLoopState& quiet,
    const NpcAnimationRestartState& restart,const ActorInstance& actor,const NativeNormalActorContext& normal,const hp1_native::gameplay::ActorState& script,const ActorInstance& root,
    const hp1_native::gameplay::ProgressState& progress,const ModelTextureOverlay& resources,const NpcPaletteCallbackObservation& observed,NpcPaletteCallbackPlan& out,std::string& error){
    namespace g=hp1_native::gameplay;
    const std::size_t model_id=profile.bank_.model_index;
    if(!profile.ready_||!first.ready||!first.prefix.ready||first.prefix.actor.triggers.size()!=8||first.script.local_count!=55||
        first.observation.pass.owner.owner!=normal.owner||first.observation.pass.actor_lifetime!=normal.lifetime||first.observation.random_returns[0]!=5758||
        !first.owns_native_random||first.rate!=4203||!first.frame_known||!first.fraction_known||first.fraction||first.source_yield!=0x1e28||first.source_next!=0x1b18||
        !quiet.initialized||quiet.visits!=49||quiet.last_quantum!=50||quiet.owner!=normal.owner||quiet.lifetime!=normal.lifetime||quiet.last_generation>=restart.last_generation||
        quiet.clock.frame!=50||quiet.clock.fraction_q12!=1147||quiet.clock.rate_q12!=4203||!quiet.clock.playing||!quiet.source114_known||!quiet.source130_known||quiet.source114||quiet.source130||
        !restart.ready||restart.last_quantum!=88||restart.follow_visits!=37||restart.owner!=normal.owner||restart.lifetime!=normal.lifetime)
        return fail(error,"NPC callback needs genuine owned q88 predecessor");
    if(!observed.admitted||!observed.no_intervening_writer||!observed.current_root_bound||!observed.current_resource_history||observed.quantum!=89||
        observed.owner.owner!=normal.owner||observed.owner.generation<=restart.last_generation||observed.lifetime!=normal.lifetime||
        !normal.allocated||!normal.allocation_identity||!normal.references_known||normal.actor_id!=6||!normal.constructor_null144_owned||normal.current_e0!=-1||
        root.actor_id!=13||root.pose.position!=std::array<std::int32_t,3>{{100477,517,8887}})
        return fail(error,"NPC callback current ownership/root/history differs");
    const auto& draws=restart.random_returns;
    const bool ordinary=draws[0]%0x3000>=0x1000,alternate=!ordinary&&draws[1]%0x3000<0x1000;
    const unsigned clip=alternate?unsigned(profile.bank_.restart_clip_index):unsigned(profile.bank_.clip_index),rate=ordinary?0xc00+(draws[1]&0x7ff):0x1000;
    const auto route=ordinary?NpcAnimationRestartState::Route::Ordinary12:alternate?NpcAnimationRestartState::Route::Alternate13:NpcAnimationRestartState::Route::Fallback12;
    if(restart.route!=route||restart.clip!=clip||restart.random_draws!=(ordinary||alternate?2u:4u)||!restart.clock.playing||restart.clock.rate_q12!=rate||
        restart.clock.frame!=37*rate/4096||restart.clock.fraction_q12!=37*rate%4096||profile.bank_.restart_clip_index>=archive.animations.size())
        return fail(error,"NPC callback clock/selection history differs");
    const auto& animation=archive.animations[clip];
    const unsigned slot=clip==unsigned(profile.bank_.clip_index)?0u:1u;
    {const std::size_t ids[2]={profile.bank_.clip_index,profile.bank_.restart_clip_index};
     for(unsigned i=0;i<2;++i)if(archive.animations[ids[i]].raw_header!=profile.clip_headers_[i]||archive.animations[ids[i]].source.offset!=profile.clip_spans_[i].offset||archive.animations[ids[i]].source.bytes!=profile.clip_spans_[i].bytes)
        return fail(error,"NPC callback immutable clips differ from prepared source");}
    if(animation.raw_header!=profile.clip_headers_[slot]||animation.total_frames!=51||animation.group_count!=21||animation.raw_header[3]!=1||animation.raw_header[4]||animation.matrix_format||
        !animation.flags.empty()||!animation.additional_frame_table.empty()||animation.source.offset<archive.dpsx.offset||
        animation.source.offset-archive.dpsx.offset!=(slot?profile.bank_.restart_clip_dpsx_offset:profile.bank_.clip_dpsx_offset))return fail(error,"NPC callback clip binding differs");
    if(actor.actor_id!=6||actor.pose.position!=std::array<std::int32_t,3>{{21131,5641,41248}}||actor.pose.angles_q12[1]!=14512128||actor.model_index!=std::int32_t(model_id)||
        actor.animation_context_present||actor.animation_index!=int(clip)||actor.animation_rate!=rate||actor.animation_frame!=int(restart.clock.frame)||actor.wait||
        actor.flags_9c!=0x12a||actor.flags_a0!=0x10084||script.flags!=0x12a||script.flags_a0!=0x10084||script.wait||script.stack_size||
        script.cursor!=0x1b18/4||script.local_count!=55||actor.locals.size()!=55||actor.triggers.size()!=8||actor.waypoints.first!=20||actor.waypoints.current!=20||actor.waypoints.last!=22)
        return fail(error,"NPC callback actor/body binding differs");
    for(unsigned i=0;i<55;++i)if(script.locals[i]!=first.script.locals[i]||script.local_kind[i]!=first.script.local_kind[i]||script.local_script[i]!=first.script.local_script[i]||actor.locals[i]!=script.locals[i])
        return fail(error,"NPC callback typed locals differ");
    for(unsigned i=0;i<8;++i){auto expected=first.prefix.actor.triggers[i];if(i==5)expected[1]=3;
        if(actor.triggers[i]!=expected||((i==0||i==1||i==7)&&expected[0]))return fail(error,"NPC callback inbox history differs");}
    if(script.locals[14]!=0x1000)return fail(error,"NPC callback local14 source route differs");
    bool bit1=false,bit256=false;
    if(!progress.ready||progress.scalars[64]!=0||progress.scalars[65]!=1||!g::progress_bit(progress,1,bit1)||bit1||!g::progress_bit(progress,256,bit256)||bit256)
        return fail(error,"NPC callback progress route differs");
    if(!validate_model_texture_overlay(resources,observed.resource_owner,observed.resource_lifetime,error))return false;
    if(resources.face_textures.size()!=archive.models.size()||model_id>=resources.face_textures.size()||resources.face_textures[model_id].size()!=222||resources.temporary_base!=2182)
        return fail(error,"NPC callback model/texture pool differs");
    if(archive.models[model_id].raw_header!=profile.model_header_||archive.models[model_id].source.offset!=profile.model_span_.offset||archive.models[model_id].source.bytes!=profile.model_span_.bytes||
        archive.textures.size()!=resources.temporary_base||archive.textures.size()!=profile.original_descriptors_.size()||archive.models.size()!=profile.original_faces_.size())return fail(error,"NPC callback archive resource binding differs");
    for(unsigned i=0;i<resources.temporary_base;++i)if(resources.descriptors[i]!=profile.original_descriptors_[i]||archive.textures[i].raw!=profile.original_descriptors_[i])return fail(error,"NPC callback original descriptor binding differs");
    ModelTextureOverlay baseline;
    if(!plan_model_texture_restore(resources,observed.resource_owner,observed.resource_lifetime,baseline,error))return false;
    for(std::size_t m=0;m<archive.models.size();++m){
        if(baseline.face_textures[m].size()!=archive.models[m].faces.size()||baseline.face_textures[m]!=profile.original_faces_[m])return fail(error,"NPC callback model face membership differs");
        for(std::size_t f=0;f<baseline.face_textures[m].size();++f)if(archive.models[m].faces[f].texture!=profile.original_faces_[m][f])return fail(error,"NPC callback restored face source binding differs");
    }
    NpcPaletteCallbackPlan result;result.actor=actor;result.normal=normal;result.script=script;result.resources=resources;
    auto clock=restart.clock;PlayerAnimationTick tick;
    if(!tick_player_animation(animation,clock,tick,error))return false;
    if(tick.finished||tick.trigger_flags||!clock.playing)return fail(error,"NPC callback clock crossed unsupported event");
    const unsigned faces[3]={137,135,131},targets[3]={2078,2079,2080};
    for(unsigned i=0;i<3;++i){ModelTextureOverlay next;
        if(!plan_model_texture_remap(result.resources,observed.resource_owner,observed.resource_lifetime,unsigned(model_id),faces[i]*4096,targets[i],next,error))return false;
        result.resources=std::move(next);result.receipt.journal_counts[i]=result.resources.journal_count;
    }
    result.actor.animation_frame=int(clock.frame);--result.actor.triggers[5][1];result.normal.current_e0=-1;
    //BC B2 consumes genuine saved1B18. Body far path yields1E28/next1B18:
    //active native stack remains empty; inactive popped scratch is not serialized.
    result.receipt.ready=true;result.receipt.quantum=89;result.receipt.generation=observed.owner.generation;
    result.receipt.owner=normal.owner;result.receipt.lifetime=normal.lifetime;result.receipt.clock=clock;
    result.receipt.source114_known=result.receipt.source130_known=true;
    //D8 is inherited unchanged; no raw-zero knownness is invented.
    out=std::move(result);error.clear();return true;
}
}
