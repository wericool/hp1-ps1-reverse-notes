#include "harry_scripted_ground_controller.h"
#include <limits>

namespace hp1native {
struct HarryScriptedGroundControllerAccess {
    static bool ready(const HarryScriptedGroundControllerProfile& p){return p.ready_;}
    static bool finite(const HarryScriptedGroundControllerProfile& p){return p.finite_caller_;}
    static std::uint64_t source_hash(const HarryScriptedGroundControllerProfile& p){return p.source_hash_;}
    static const PlayerScriptedGroundProfile& motion(const HarryScriptedGroundControllerProfile& p){return p.motion_;}
    static const PlayerGroundAnimationProfile& animation(const HarryScriptedGroundControllerProfile& p){return p.animation_;}
    static const ActorAnimationContextProfile& context(const HarryScriptedGroundControllerProfile& p){return p.context_;}
};
namespace {
bool refuse(std::string& error,const char* message){error=message;return false;}
std::uint64_t hash(const std::uint8_t* p,std::size_t n){std::uint64_t h=14695981039346656037ULL;while(n--)h=(h^*p++)*1099511628211ULL;return h;}
std::uint32_t word(const std::uint8_t* b){return std::uint32_t(b[0])|(std::uint32_t(b[1])<<8)|(std::uint32_t(b[2])<<16)|(std::uint32_t(b[3])<<24);}
bool source(const CastleHubLevelRecords& l){
    if(l.actors.size()!=120||l.scripts.size()!=64)return false;
    const auto& s=l.scripts[11];
    if(s.payload.offset!=0x709A4||s.payload.size!=22908||s.words.size()!=5727||
        s.payload.offset>l.dpsx.size()||s.payload.size>l.dpsx.size()-s.payload.offset)return false;
    std::uint64_t h=14695981039346656037ULL;
    for(std::size_t i=0;i<s.payload.size;++i)h=(h^l.dpsx[s.payload.offset+i])*1099511628211ULL;
    if(h!=0xF5BA7ADCF075B246ULL)return false;
    for(std::size_t i=0;i<s.words.size();++i)if(word(l.dpsx.data()+s.payload.offset+i*4)!=s.words[i])return false;
    return true;
}
bool null(const ActorAnimationLayerReference& r){return r.kind==ActorAnimationLayerReference::Kind::Null&&!r.archive_clip&&!r.source_header;}
}
bool prepare_harry_scripted_ground_controller(const std::filesystem::path& exe,
    const CastleHubLevelRecords& l,const ActorArchive& archive,const CastlePlayerBinding& binding,
    HarryScriptedGroundControllerProfile& out,std::string& error){
    HarryScriptedGroundControllerProfile next;
    if(!load_player_scripted_ground_profile(exe,l,next.motion_,error)||
        !resolve_player_ground_animations(l,archive,binding,next.animation_,error)||
        !prepare_actor_animation_context(exe,next.context_,error))return false;
    const auto& a=next.animation_;
    // The resolver qualifies actual own B1 resources, model groups and formats.
    // Keep the recovered clock/remapping domain separate from map-local IDs.
    if(a.moving_frames!=30||a.secondary_frames!=18)
        return refuse(error,"Harry scripted controller own animation frame domain unsupported");
    next.source_hash_=hash(l.dpsx.data(),l.dpsx.size());
    // Own preparation does not admit the unrecovered foreign-map continuation.
    // The existing actual plan still requires the complete original data gate.
    next.finite_caller_=source(l)&&a.model==6&&a.idle_clip==53&&a.idle_header==0x42314&&
        a.moving_header==0x44e14&&a.moving_secondary_header==0x43954;
    next.ready_=true;out=next;error.clear();return true;
}
bool plan_harry_scripted_ground_controller(const HarryScriptedGroundControllerProfile& profile,
    const CastleHubLevelRecords& level,const ActorArchive& archive,const PlayerPoseTables& tables,
    std::uint64_t quantum,const HarryScriptedGroundControllerObservations& observed,
    const NativeActorCollisionSnapshot& raw,const ActorInstance& actor,
    const hp1_native::gameplay::Globals& globals,const PlayerGroundState& ground,
    const PlayerTransitionState& animation,const OwnedActorAnimationContext& context,
    const ActorAnimationContextHostCapacity& capacity,std::uint64_t sequence,
    const HarryScriptedGroundControllerState& state,HarryScriptedGroundControllerPlan& output,std::string& error){
    using Access=HarryScriptedGroundControllerAccess;
    if(!Access::ready(profile)||hash(level.dpsx.data(),level.dpsx.size())!=Access::source_hash(profile))
        return refuse(error,"Harry scripted controller current owned source/profile differs");
    if(!Access::finite(profile))return refuse(error,"Own Harry controller resources qualified; actual scripted caller continuation unadmitted");
    if(!source(level))return refuse(error,"Harry scripted controller source is unqualified");
    if(!observed.admitted_update||!observed.resume_prefix_observed||!observed.clock_observed||
        observed.clock_quantum!=quantum||(state.visited&&quantum<=state.last_quantum))
        return refuse(error,"Harry scripted controller actual update/clock/resume quantum differs");
    const bool first=!state.visited&&state.next_source==0x3A44;
    if((!first&&(!state.visited||state.next_source!=0x3A5C))||
        observed.motion.source_offset!=state.next_source||actor.actor_id!=13||actor.entry.script_index!=11||
        actor.entry.word_offset!=0x2F04/4||actor.entry.dpsx_offset!=0x738A8||actor.model_index!=6||
        !actor.normal_defaults_initialized||actor.construction_pool!=ActorInstance::ConstructionPool::Normal||
        actor.locals.size()!=std::size_t(level.actors[13].locals&65535)||actor.locals.size()<=78||
        actor.locals[12]!=8192||actor.locals[11]!=(first?4096:8192)||actor.wait||
        (actor.flags_9c&0x24012u)||animation.fade_previous)
        return refuse(error,"Harry scripted controller current source cursor/actor/mode differs");
    if(!observed.context_owner.observed||observed.context_owner.current.actor_id!=13)
        return refuse(error,"Harry scripted controller primary animation owner differs");
    if(!observed.local68_observed||observed.local68_owner!=13||observed.local68_source_store!=0x2F24||
        observed.local68_resource_offset!=0||observed.local68_storage!=actor.locals[68])
        return refuse(error,"Harry scripted controller local68 resource-base reference unobserved/different");
    if(!observed.local74_observed||observed.local74_owner!=13||observed.local74_source_store!=0x2F6C||
        observed.local74_resource_offset!=0||observed.local74_storage!=actor.locals[74])
        return refuse(error,"Harry scripted controller local74 resource-base reference unobserved/different");
    if(!observed.local78_observed||observed.local78_owner!=13||observed.local78_source_store!=0x2F9C||
        observed.local78_resource_offset!=0x3E640||observed.local78_storage!=actor.locals[78])
        return refuse(error,"Harry scripted controller local78 surface reference unobserved/different");
    if(animation.current_clip>=archive.animations.size()||actor.animation_index<0||
        std::uint32_t(actor.animation_index)!=animation.current_clip||actor.animation_frame<0||
        std::uint32_t(actor.animation_frame)!=animation.current.frame||
        actor.animation_rate!=animation.current.rate_q12||
        bool(actor.flags_9c&8)!=animation.current.playing||
        bool(actor.flags_9c&0x10000)!=(animation.has_previous&&animation.previous.playing))
        return refuse(error,"Harry scripted controller actor/current clock aliases differ");
    const auto& clip=archive.animations[animation.current_clip];
    if(clip.source.offset<archive.dpsx.offset||clip.source.offset-archive.dpsx.offset!=observed.motion.current_animation_header||
        observed.motion.local11!=std::uint32_t(actor.locals[11])||observed.motion.local12!=std::uint32_t(actor.locals[12])||
        actor.pose.position!=ground.position||std::uint32_t(actor.pose.angles_q12[1])!=ground.yaw_q12)
        return refuse(error,"Harry scripted controller owned pose/header/locals differ");
    const auto& primary=observed.primary;
    const auto required=std::uint64_t{31}|(std::uint64_t{3}<<36);
    if(!primary.floor_known||primary.actor_id!=13||primary.binding_generation!=actor.collision_context.generation||
        actor.collision_context.kind!=ActorCollisionContextBinding::Kind::OwnPrimaryCollision||
        actor.collision_context.owner_actor_id!=13||!primary.binding_generation||raw.actor_id!=13||
        !raw.owner_token.owner||raw.owner_token.owner!=primary.owner_token.owner||
        raw.owner_token.generation!=primary.owner_token.generation||
        observed.motion.primary_generation!=raw.owner_token.generation||(raw.known_bytes&required)!=required||
        !actor.collision.floor_height_known||actor.collision.floor_height!=primary.floor_height||
        word(raw.bytes.data())!=std::uint32_t(primary.floor_height)||ground.ground_height!=primary.floor_height||
        (raw.bytes[4]&15)!=ground.ground_surface||!actor.collision.wall_angle_known||
        actor.collision.wall_angle!=observed.motion.wall_angle||
        (std::uint32_t(raw.bytes[36])|(std::uint32_t(raw.bytes[37])<<8))!=std::uint16_t(observed.motion.wall_angle))
        return refuse(error,"Harry scripted controller current owned floor/wall aliases differ");
    if(observed.motion.wall_angle!=-1)
        return refuse(error,"Harry scripted controller wall interaction branch is not recovered");
    const auto& g=globals.values;
    if(observed.motion.global5!=g[5]||observed.motion.global6!=g[6]||observed.motion.global12!=g[12]||
        observed.motion.global10!=g[10]||observed.motion.global148!=g[148]||observed.motion.global63!=g[63]||
        observed.motion.speed!=g[14]||ground.speed!=g[14]||g[31]||g[94]||g[89]||
        (std::uint32_t(g[87])&0x04000000u)||(std::uint32_t(g[8])&0x8000u)||
        sequence==std::numeric_limits<std::uint64_t>::max())
        return refuse(error,"Harry scripted controller override/tail/current globals differ");
    HarryScriptedGroundControllerPlan plan;plan.actor_after=actor;plan.globals_after=globals;
    plan.animation_after=animation;plan.context_after=context;plan.capacity_after=capacity;
    plan.context_sequence_after=sequence;
    PlayerGroundCommand command;command.input={g[6],std::uint32_t(g[5])};command.global12=g[12];
    command.global10=g[10]!=0;command.global148=g[148]!=0;command.global63=g[63]!=0;
    command.local0=actor.locals[0];
    if(!evaluate_player_ground_wall_speed_cap(observed.motion.wall_angle,ground.yaw_q12,command.input.heading_q12,
        false,command.source_wall_speed_cap)||!tick_player_scripted_ground_motion(Access::motion(profile),tables,
            observed.motion,command,ground,plan.motion,error))return false;
    ActorAnimationContextCallReceipt call;call.observed=call.admitted=true;call.owner=observed.context_owner.current;
    ActorAnimationLayerReference primary_layer;ActorAnimationContextResult context_result;
    if(plan.motion.state.speed!=0){
    call.kind=ActorAnimationContextCallKind::ReadPrimary8C;call.source_address=0x3D74C;call.sequence=++plan.context_sequence_after;
    const auto read=read_actor_primary_animation_context(Access::context(profile),call,observed.context_owner,archive,
        plan.capacity_after,plan.context_after,primary_layer,context_result,error);
    if(read!=ActorAnimationContextStatus::Applied&&read!=ActorAnimationContextStatus::Retained)return false;
    if(!null(primary_layer))return refuse(error,"Harry scripted controller primary layer override unsupported");
    plan.context_calls.push_back(context_result);
    }else if(plan.context_after.allocation!=ActorAnimationContextAllocation::OwnedPresent||!null(plan.context_after.primary))
        return refuse(error,"Harry stop bounded known-null primary ownership required");
    PlayerGroundAnimationContext a;a.state=8192;a.previous_state=first?4096:8192;
    a.parameter0=actor.locals[0];a.terrain_surface=ground.ground_surface;a.speed=plan.motion.state.speed;
    a.actor_flags=actor.flags_9c;a.global12=g[12];a.global10=g[10];a.global44=g[44];a.global94=g[94];
    a.global63=g[63];a.global31=g[31];a.global47=g[47];a.global87=g[87];
    if(!update_player_ground_animation(archive,Access::animation(profile),a,plan.animation_after,plan.animation_result,error))return false;
    if(plan.animation_result.status!=PlayerGroundAnimationStatus::Applied&&
        plan.animation_result.status!=PlayerGroundAnimationStatus::Retained)
        return refuse(error,"Harry scripted controller animation route unsupported");
    if(plan.context_sequence_after==std::numeric_limits<std::uint64_t>::max())
        return refuse(error,"Harry scripted controller context call sequence exhausted");
    call.sequence=++plan.context_sequence_after;
    if(plan.animation_result.secondary_cleared){
        call.kind=ActorAnimationContextCallKind::ClearSecondary1D8;call.source_address=0x41714;
        ActorAnimationContextFlagsObservation flags;flags.observed=true;flags.owner=call.owner;flags.flags_9c=actor.flags_9c;
        if(clear_actor_secondary_animation_context(Access::context(profile),call,observed.context_owner,flags,
            plan.capacity_after,plan.context_after,plan.actor_after.flags_9c,context_result,error)!=ActorAnimationContextStatus::Applied)return false;
        plan.context_calls.push_back(context_result);
    }else if(plan.animation_result.stop_transition_started){
        call.kind=ActorAnimationContextCallKind::SecondaryWriter1ED;call.source_address=0x4183C;call.context_ensure_observed=true;
        if(mark_actor_secondary_animation_writer_unknown(Access::context(profile),call,observed.context_owner,
            plan.capacity_after,plan.context_after,context_result,error)!=ActorAnimationContextStatus::Applied)return false;
        plan.context_calls.push_back(context_result);
        plan.stop_idle_entry=true;
    }else if(plan.animation_result.secondary_retimed){
        // Actual4428 field1D ->442C localHEX2E (decimal46), after any
        // restart and before1D5/rate update. The helper retains this phase.
        plan.actor_after.locals[46]=std::int32_t(plan.animation_after.current.frame*4096u+
            plan.animation_after.current.fraction_q12);
        call.kind=ActorAnimationContextCallKind::SecondaryWriter1D5;call.source_address=0x41540;call.context_ensure_observed=true;
        if(mark_actor_secondary_animation_writer_unknown(Access::context(profile),call,observed.context_owner,
            plan.capacity_after,plan.context_after,context_result,error)!=ActorAnimationContextStatus::Applied)return false;
        plan.context_calls.push_back(context_result);
    }else return refuse(error,"Harry scripted controller expected moving secondary writer absent");
    if(first)plan.globals_after.values[43]=0;
    if(!plan.stop_idle_entry)plan.globals_after.values[54]=0; // Stop reaches this writer inside35FC later.
    if(!plan.stop_idle_entry)plan.actor_after.locals[18]=0; // Stop3D30 skips417C/4180.
    plan.globals_after.values[6]=plan.motion.strength_q12;plan.globals_after.values[14]=plan.motion.state.speed;
    if(!plan.stop_idle_entry){
        plan.globals_after.values[15]=plan.motion.state.velocity_x;plan.globals_after.values[17]=plan.motion.state.velocity_z;
    }
    plan.actor_after.pose.position=plan.motion.state.position;
    plan.actor_after.pose.angles_q12[1]=std::int32_t(plan.motion.state.yaw_q12);
    plan.actor_after.locals[11]=plan.animation_result.previous_state;plan.actor_after.locals[12]=plan.animation_result.state;
    if(plan.stop_idle_entry){
        //45C8→5974→35EC→35F8/11B8, exact12D0..12EC entry writers.
        plan.actor_after.locals[11]=plan.actor_after.locals[12];
        plan.globals_after.values[14]=0;plan.globals_after.values[43]=0;
        plan.actor_after.locals[15]=0;
    }
    plan.actor_after.animation_index=std::int32_t(plan.animation_after.current_clip);
    plan.actor_after.animation_frame=std::int32_t(plan.animation_after.current.frame);
    plan.actor_after.animation_rate=plan.animation_after.current.rate_q12;
    plan.actor_after.animation_context_present=plan.context_after.allocation==ActorAnimationContextAllocation::OwnedPresent;
    plan.actor_after.flags_9c=(plan.actor_after.flags_9c&~0x30008u)|(plan.animation_after.current.playing?8u:0u)|
        (plan.animation_after.has_previous&&plan.animation_after.previous.playing?0x10000u:0u)|
        (plan.animation_after.fade_previous?0x20000u:0u)|(plan.stop_idle_entry?0u:2u);
    plan.state_after={true,quantum,plan.stop_idle_entry?0x35FCu:0x3A5Cu};
    plan.yield_source=plan.stop_idle_entry?0u:0x45C4u;
    output=std::move(plan);error.clear();return true;
}
}
