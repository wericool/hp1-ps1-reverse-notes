#include "harry_idle_context.h"
#include <algorithm>
#include <cstring>
#include <fstream>

namespace hp1native {
struct HarryIdleContextAccess {
    static bool ready(const HarryIdleContextProfile& p){return p.ready_;}
    static std::uint32_t model(const HarryIdleContextProfile& p){return p.model_;}
    static std::uint32_t command(const HarryIdleContextProfile& p){return p.command_;}
    static std::uint32_t idle(const HarryIdleContextProfile& p){return p.idle_;}
    static std::uint32_t variation(const HarryIdleContextProfile& p){return p.variation_;}
    static std::uint32_t stop(const HarryIdleContextProfile& p){return p.stop_;}
    static const HarryIdleTableProfile& table(const HarryIdleContextProfile& p){return p.table_producer_;}
};
namespace {
using Status=HarryAnimationCommandStatus;
std::uint64_t hash(const std::uint8_t* b,std::size_t n){std::uint64_t h=14695981039346656037ULL;for(std::size_t i=0;i<n;++i)h=(h^b[i])*1099511628211ULL;return h;}
std::int32_t signed_bits(std::uint32_t b){std::int32_t v;std::memcpy(&v,&b,4);return v;}
Status fail(Status s,std::string& e,const char* message){e=message;return s;}
bool source(const CastleHubLevelRecords& l){
    if(l.actors.size()!=120||l.scripts.size()!=64)return false;
    const auto& s=l.scripts[11];const auto& a=l.actors[13];
    if(s.payload.offset!=0x709A4||s.payload.size!=22908||s.words.size()!=5727||s.payload.offset>l.dpsx.size()||s.payload.size>l.dpsx.size()-s.payload.offset)return false;
    if(hash(l.dpsx.data()+s.payload.offset,s.payload.size)!=0xF5BA7ADCF075B246ULL)return false;
    for(std::size_t i=0;i<s.words.size();++i){const auto* b=l.dpsx.data()+s.payload.offset+i*4;const auto w=std::uint32_t(b[0])|(std::uint32_t(b[1])<<8)|(std::uint32_t(b[2])<<16)|(std::uint32_t(b[3])<<24);if(w!=s.words[i])return false;}
    const std::vector<std::int32_t> parameters{8192,0,0,0,0,4096,4096,0,0,0,0};
    return a.script_index==11&&a.entry_byte_offset==0x2F04&&a.parameters==parameters;
}
bool valid_clip(const CastleHubLevelRecords& l,const ActorArchive& a,std::uint32_t model,std::uint32_t id,std::uint32_t header){
    if(model>=a.models.size()||id>=a.animations.size()||id>=l.animations.size())return false;
    const auto& c=a.animations[id];
    if(c.source.offset<a.dpsx.offset||c.source.offset-a.dpsx.offset!=header||l.animations[id].entire.offset!=header||!c.total_frames||c.total_frames>65535||c.group_count!=a.models[model].group_count||c.matrix_format||c.raw_header[4]||c.raw_header[11]==1||!c.sample_indices_valid)return false;
    for(const auto& d:c.additional_frame_table)if(d[0]||d[1])return false;
    return true;
}
Status admit(const HarryIdleContextProfile& p,const CastleHubLevelRecords& l,const ActorArchive& archive,const ActorInstance& actor,std::string& error){
    if(!HarryIdleContextAccess::ready(p)||!source(l))return fail(Status::UnqualifiedSource,error,"Harry command source/profile differs");
    if(actor.actor_id!=13||actor.entry.script_index!=11||actor.entry.word_offset!=0x2F04/4||actor.entry.dpsx_offset!=0x738A8||actor.locals.size()!=(l.actors[13].locals&65535)||actor.construction_pool!=ActorInstance::ConstructionPool::Normal||!actor.normal_defaults_initialized||actor.model_index!=6)return fail(Status::InvalidActor,error,"Harry13 owned normal actor/model differs");
    const auto model=HarryIdleContextAccess::model(p);
    if(model!=6||!valid_clip(l,archive,model,HarryIdleContextAccess::command(p),0x324E4)||archive.animations[HarryIdleContextAccess::command(p)].total_frames!=124||!archive.animations[HarryIdleContextAccess::command(p)].flags.empty()||!valid_clip(l,archive,model,HarryIdleContextAccess::idle(p),0x42314))return fail(Status::UnqualifiedSource,error,"Harry28/53 resources differ");
    if(!valid_clip(l,archive,model,HarryIdleContextAccess::variation(p),0x40D38)||archive.animations[HarryIdleContextAccess::variation(p)].total_frames!=91||!archive.animations[HarryIdleContextAccess::variation(p)].flags.empty())return fail(Status::UnqualifiedSource,error,"Harry52 variation resources differ");
    if(!valid_clip(l,archive,model,HarryIdleContextAccess::stop(p),0x34C18)||archive.animations[HarryIdleContextAccess::stop(p)].total_frames!=11||!archive.animations[HarryIdleContextAccess::stop(p)].flags.empty())return fail(Status::UnqualifiedSource,error,"Harry32 stop resources differ");
    return Status::Applied;
}
bool valid_table(const HarryIdleContextProfile& p,const HarryAnimationCommandState& s,const ActorInstance& a){return s.idle_table_bound&&s.table_owner==a.actor_id&&s.idle_table_clips[0]==HarryIdleContextAccess::variation(p)&&a.locals[26]==s.local26_storage_observation&&a.locals[28]==4096;}
bool valid_animation(const ActorArchive& archive,const ActorInstance& a,const PlayerTransitionState& s){
    if(s.current_clip>=archive.animations.size()||a.animation_index<0||std::uint32_t(a.animation_index)!=s.current_clip||a.animation_frame<0||std::uint32_t(a.animation_frame)!=s.current.frame||a.animation_rate!=s.current.rate_q12||bool(a.flags_9c&8)!=s.current.playing||s.current.frame>=archive.animations[s.current_clip].total_frames||s.current.fraction_q12>=4096)return false;
    return bool(a.flags_9c&0x10000)==(s.has_previous&&s.previous.playing)&&bool(a.flags_9c&0x20000)==s.fade_previous;
}
void sync_animation(ActorInstance& a,const PlayerTransitionState& s){a.animation_index=static_cast<std::int32_t>(s.current_clip);a.animation_frame=static_cast<std::int32_t>(s.current.frame);a.animation_rate=s.current.rate_q12;a.flags_9c=(a.flags_9c&~8u)|(s.current.playing?8u:0u);a.flags_9c=(a.flags_9c&~0x10000u)|((s.has_previous&&s.previous.playing)?0x10000u:0u);a.flags_9c=(a.flags_9c&~0x20000u)|(s.fade_previous?0x20000u:0u);}
}
bool prepare_harry_idle_context(const std::filesystem::path& exe,const CastleHubLevelRecords& l,const ActorArchive& a,HarryIdleContextProfile& out,std::string& error){
    error.clear();if(!source(l)){error="Harry source script/actual parameters differ";return false;}
    CastlePlayerBinding binding;if(!resolve_castle_player(l,a,binding,error))return false;
    std::ifstream f(exe,std::ios::binary|std::ios::ate);if(!f){error="Original Harry executable unavailable";return false;}const auto count=f.tellg();if(count!=0x69800){error="Original Harry executable size differs";return false;}
    std::vector<std::uint8_t> bytes(static_cast<std::size_t>(count));f.seekg(0);if(!f.read(reinterpret_cast<char*>(bytes.data()),count)||hash(bytes.data(),bytes.size())!=0x01AC5FBD8197D1C9ULL){error="Original Europe executable source guard differs";return false;}
    HarryIdleContextProfile next;next.model_=binding.model_id;
    auto resolve=[&](std::uint32_t header,std::uint32_t& id){for(std::uint32_t i=0;i<a.animations.size();++i)if(valid_clip(l,a,next.model_,i,header)){id=i;return true;}return false;};
    if(!resolve(0x324E4,next.command_)||!resolve(0x42314,next.idle_)||!resolve(0x3E640,next.surface_)||!resolve(0x3EBD0,next.surface_exit_)||!resolve(0x40D38,next.variation_)||!resolve(0x34C18,next.stop_)||a.animations[next.command_].total_frames!=124||!a.animations[next.command_].flags.empty()||a.animations[next.stop_].total_frames!=11||!a.animations[next.stop_].flags.empty()){error="Harry command/table/stop original clips are not admitted";return false;}
    for(unsigned i=0;i<4096;++i){const auto at=0x6C940-0xF800+i*2;const auto bits=std::uint16_t(bytes[at])|std::uint16_t(bytes[at+1])<<8;const auto low=std::uint16_t(bits);std::memcpy(&next.sine_[i],&low,2);}
    if(!prepare_harry_idle_table_producer(exe,l,next.table_producer_,error))return false;
    next.ready_=true;out=next;return true;
}
Status initialize_harry_idle_context_table(const HarryIdleContextProfile& p,const CastleHubLevelRecords& l,const ActorArchive& archive,bool admitted,ActorInstance& actor,HarryAnimationCommandState& state,HarryIdleContextState& context,NativeRandomState& random,std::string& error){
    error.clear();const auto status=admit(p,l,archive,actor,error);if(status!=Status::Applied)return status;
    if(!admitted)return fail(Status::NotAdmitted,error,"Harry344C typed table startup was not admitted");
    if(context.startup_index_qualified||state.idle_table_bound||state.clock_visited||state.iteration_visited||actor.locals[26]||actor.locals[28]||!std::equal(l.actors[13].parameters.begin(),l.actors[13].parameters.end(),actor.locals.begin()))return fail(Status::InvalidState,error,"Harry idle table current producer/lifetime differs");
    // Native finite startup owns one fresh inline seven-word allocation. The
    // shared producer also supports other own tables; this consumer remains
    // explicitly qualified for its one-entry first-map variation history.
    auto next=state;auto next_actor=actor;auto next_random=random;
    const HarryIdleTableCapacity capacity{true,actor.actor_id,1,7};
    if(!initialize_harry_idle_table_producer(HarryIdleContextAccess::table(p),l,admitted,capacity,
        next_actor,next.idle_table_source,next_random,error))return Status::InvalidState;
    if(next.idle_table_source.count!=1||next.idle_table_source.clips[0]!=HarryIdleContextAccess::variation(p))
        return fail(Status::UnqualifiedSource,error,"Harry finite idle consumer requires its one-entry variation table");
    next.idle_table_bound=true;next.table_owner=actor.actor_id;
    next.local26_storage_observation=actor.locals[26];next.idle_table_clips[0]=next.idle_table_source.clips[0];
    auto next_context=context;next_context.startup_index_qualified=true;
    next_context.table_owner=actor.actor_id;next_context.startup_rng_draw=next_random.draws;
    actor=std::move(next_actor);state=next;context=next_context;random=next_random;return Status::TableInitialized;
}
Status advance_harry_idle_context_clock(const HarryIdleContextProfile& p,const CastleHubLevelRecords& l,const ActorArchive& archive,bool admitted,std::uint64_t quantum,ActorInstance& actor,PlayerTransitionState& animation,HarryAnimationCommandState& state,PlayerTransitionTick& output,std::string& error){
    error.clear();const auto status=admit(p,l,archive,actor,error);if(status!=Status::Applied)return status;
    if(!admitted)return fail(Status::NotAdmitted,error,"Original3534C Harry clock visit not admitted");
    if(!valid_table(p,state,actor)||!valid_animation(archive,actor,animation)||(actor.flags_9c&0x4000u)||
       (animation.current_clip!=HarryIdleContextAccess::command(p)&&animation.current_clip!=HarryIdleContextAccess::idle(p)&&animation.current_clip!=HarryIdleContextAccess::variation(p)&&animation.current_clip!=HarryIdleContextAccess::stop(p)))return fail(Status::InvalidState,error,"Harry clock/table current state differs or unported primary layer is active");
    if(state.clock_visited&&quantum<=state.last_clock_quantum)return fail(Status::InvalidQuantum,error,"Harry clock repeated/out-of-order quantum");
    auto next=animation;PlayerTransitionTick tick;if(!tick_player_transition(archive,next,tick,error))return Status::InvalidState;
    auto next_actor=actor;sync_animation(next_actor,next);auto next_state=state;next_state.clock_visited=true;next_state.last_clock_quantum=quantum;
    actor=std::move(next_actor);animation=next;state=next_state;output=tick;return Status::ClockApplied;
}
Status apply_harry_idle_context(const HarryIdleContextProfile& p,const CastleHubLevelRecords& l,const ActorArchive& archive,std::uint64_t quantum,const HarryIdleContextObservations& observed,ActorInstance& actor,hp1_native::gameplay::Globals& globals,PlayerTransitionState& animation,HarryAnimationCommandState& state,HarryAnimation68Receipt& receipt,HarryIdleContextState& context,NativeRandomState& random,HarryAnimationCommandResult& output,std::string& error){
    error.clear();const auto& o=observed.idle;const auto status=admit(p,l,archive,actor,error);if(status!=Status::Applied)return status;
    if(!observed.current_locals_observed||!context.startup_index_qualified||context.table_owner!=13||actor.locals[27]!=0||random.draws<context.startup_rng_draw||
       (animation.current_clip==HarryIdleContextAccess::variation(p)&&context.local46_bound&&(context.local46_clip!=HarryIdleContextAccess::variation(p)||actor.locals[46]!=context.local46_storage_observation)))return fail(Status::UnknownObservations,error,"Harry current one-item index/local/RNG lifetime observations absent or differ");
    if(!o.admitted_idle_35fc)return fail(Status::NotAdmitted,error,"Harry current idle35FC visit not admitted");
    if(!o.current_globals_observed||!o.collision_observed||!o.pose_observed||!o.animation_observed)return fail(Status::UnknownObservations,error,"Harry current global/contact/pose/clock observations absent");
    if(!valid_table(p,state,actor)||!valid_animation(archive,actor,animation)||!state.clock_visited||state.last_clock_quantum!=quantum)return fail(Status::InvalidState,error,"Harry idle visit needs same-quantum original clock/table receipt");
    if(state.iteration_visited&&quantum<=state.last_iteration_quantum)return fail(Status::InvalidQuantum,error,"Harry idle repeated/out-of-order quantum");
    const auto& g=globals.values;if(actor.locals[12]!=4096)return fail(Status::UnsupportedRoute,error,"Harry is not in current grounded idle1000");
    if(g[31])return fail(Status::IdleLoopBreakRequired,error,"35FC requires genuine31 loop-break/11B8 re-entry beforeconsumer");
    if(actor.flags_9c&0x4000u)return fail(Status::UnsupportedIdleContext,error,"Harry original primary layer/forced idle4000 path is not admitted");
    if(g[63]||g[14]||g[6]||!g[12]||o.primary_floor_surface>15||o.primary_floor_surface==10||
       (animation.current_clip!=HarryIdleContextAccess::command(p)&&animation.current_clip!=HarryIdleContextAccess::idle(p)&&animation.current_clip!=HarryIdleContextAccess::variation(p)&&animation.current_clip!=HarryIdleContextAccess::stop(p)))return fail(Status::UnsupportedRoute,error,"Harry finite idle movement/surface/clip route differs");
    if(o.primary_floor_height<signed_bits(std::uint32_t(actor.pose.position[1])-409u))return fail(Status::UnsupportedRoute,error,"3618 airborne gap branch is not admitted");
    if(receipt.pending){
        if(!receipt.observed||!receipt.producer_precedes_visit||receipt.producer_actor_id!=63||!receipt.sequence||receipt.sequence<=state.last_command_sequence||receipt.producer_quantum>quantum||receipt.command.animation_index!=static_cast<std::int32_t>(HarryIdleContextAccess::command(p))||receipt.command.dpsx_offset!=0x324E4||receipt.command.total_frames!=124||receipt.command.source_store_byte!=0x310||g[68]!=receipt.command.animation_index)return fail(Status::InvalidCommand,error,"Actual typed actor63 global68 producer receipt differs");
    }else if(g[68])return fail(Status::InvalidCommand,error,"Nonzero global68 lacks an owned typed producer receipt");
    // Literal00940006 addresses globalHEX94 (decimal148), not decimal94.
    if(!receipt.pending&&g[148])return fail(Status::UnsupportedRoute,error,"37E8 global148 scripted animation override is not admitted");
    auto next_actor=actor;auto next_animation=animation;auto next_globals=globals;auto next_state=state;auto next_receipt=receipt;auto next_context=context;auto next_random=random;HarryAnimationCommandResult result;
    next_actor.pose.position[1]=o.primary_floor_height;next_globals.values[15]=0;next_globals.values[17]=0; //3658 floor snap + actual1128 zero-speed route
    if(receipt.pending){next_animation.current_clip=HarryIdleContextAccess::command(p);next_animation.current=PlayerAnimationClock{};next_globals.values[68]=0;next_receipt.pending=false;next_state.last_command_sequence=receipt.sequence;result.acknowledged=true;result.source_byte=0x37D8;}
    else if(!next_animation.current.playing){
        if(g[47]||g[87])return fail(Status::UnsupportedRoute,error,"Harry current animation override requires its source branch");
        if(!observed.modal_counter_observed)return fail(Status::UnknownObservations,error,"Harry source789AC modal counter is unobserved");
        //Original getter3DB90 short-circuits byte read when modalword!=0.
        if(!observed.modal_counter&&(!observed.world_text.initialized||!observed.world_text.known))return fail(Status::UnknownObservations,error,"Harry source7C0E8 text byte lacks freshboot/current writer provenance");
        const auto& current_clip=archive.animations[animation.current_clip];
        if(current_clip.source.offset<archive.dpsx.offset)
            return fail(Status::InvalidState,error,"Harry idle current clip source header precedes own scene");
        const ActorResourceReference current_reference{ActorResourceReference::Kind::Animation,
            animation.current_clip,current_clip.source.offset-archive.dpsx.offset};
        const HarryIdleTableCapacity table_capacity{true,actor.actor_id,state.idle_table_source.generation,7};
        std::uint32_t member_index=0;
        if(!find_harry_idle_table_member(HarryIdleContextAccess::table(p),l,table_capacity,
            state.idle_table_source,&current_reference,member_index,error))return Status::InvalidState;
        const bool member=member_index!=0;
        const bool idle_context=(std::uint32_t(g[2])&256u)||observed.modal_counter||observed.world_text.active||(actor.locals[16]&&member);
        result.replaced_completed_command=animation.current_clip==HarryIdleContextAccess::command(p);
        if(idle_context){
            //3954 equality path uses1ED blending; this finite service qualifies
            //3964 plain7D only and never guesses typed local40 identity.
            if(actor.locals[40]!=0)return fail(Status::UnsupportedIdleContext,error,"Harry nonzero local40 needs a typed source asset binding/1ED transition");
            std::uint32_t draw=0;if(!next_native_random15(next_random,draw))return fail(Status::InvalidState,error,"Native platform BD819 RNG receipt absent/exhausted");
            next_animation.current_clip=HarryIdleContextAccess::idle(p);next_animation.current=PlayerAnimationClock{};
            next_animation.current.rate_q12=static_cast<std::uint16_t>(3686u+draw%819u);
            next_actor.locals[40]=0;result.source_byte=0x396C;
        }else{
            const auto elapsed=signed_bits(std::uint32_t(g[43])-std::uint32_t(actor.locals[15]));
            if(elapsed>819200&&actor.locals[28]){
                HarryIdleTableSelection selected;
                if(!select_harry_idle_table_clip(HarryIdleContextAccess::table(p),l,table_capacity,
                    state.idle_table_source,std::uint32_t(actor.locals[27]),selected,error))return Status::InvalidState;
                if(selected.clip.index!=HarryIdleContextAccess::variation(p))
                    return fail(Status::UnsupportedVariation,error,"Harry finite idle animation consumer requires its qualified variation clip");
                next_actor.locals[15]=g[43];next_animation.current_clip=selected.clip.index;next_animation.current=PlayerAnimationClock{};
                // Actual1FB occurs after selection/play; its output is the NEXT
                // table index, separate from the clip just bound to local46.
                std::uint32_t next_index=0;
                if(!next_native_distinct_index_q12(std::uint32_t(actor.locals[28]),
                    std::uint32_t(actor.locals[27]),next_random,next_index))
                    return fail(Status::InvalidState,error,"Harry1FB native RNG unavailable/exhausted");
                next_actor.locals[27]=signed_bits(next_index);next_context.local46_bound=true;next_context.local46_clip=selected.clip.index;next_context.local46_storage_observation=actor.locals[46];result.source_byte=0x39DC;
            }else{next_animation.current_clip=HarryIdleContextAccess::idle(p);next_animation.current=PlayerAnimationClock{};result.source_byte=0x39FC;}
        }
    }else {result.source_byte=0x383C;}
    //3A00..3A38 before unknown17B0 input/audio/controller tail. This is a
    //source counter producer, not a guessed animation duration or a yield.
    next_globals.values[54]=0;
    if((std::uint32_t(g[8])&0x8000u)&&actor.locals[58]<=0)next_globals.values[54]=4096;
    next_globals.values[43]=signed_bits(std::uint32_t(g[43])+4096u);result.next_source_boundary=0x3A3C;
    sync_animation(next_actor,next_animation);next_state.iteration_visited=true;next_state.last_iteration_quantum=quantum;
    actor=std::move(next_actor);globals=next_globals;animation=next_animation;state=next_state;receipt=next_receipt;context=next_context;random=next_random;output=result;
    return result.acknowledged||result.replaced_completed_command?Status::Applied:Status::Retained;
}
bool initialize_harry_world_text(const HarryIdleContextProfile& p,bool admitted,HarryWorldTextState& state,std::string& error){
    error.clear();if(!HarryIdleContextAccess::ready(p)||!admitted){error="Original52F70 freshboot worldtext producer is not admitted";return false;}
    if(state.initialized){error="Worldtext freshboot producer cannot reset an existing lifetime";return false;}
    state={true,true,0};return true;
}
} // namespace hp1native
