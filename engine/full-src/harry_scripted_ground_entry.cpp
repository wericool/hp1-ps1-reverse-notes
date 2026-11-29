#include "harry_scripted_ground_entry.h"
#include "actor_message_handlers.h"
#include "castle_player.h"
#include <algorithm>
#include <cstring>
#include <fstream>

namespace hp1native {
struct HarryScriptedGroundEntryAccess {
    static std::int32_t actor(const HarryScriptedGroundEntryProfile& p){return p.actor_id_;}
    static const ActorScriptEntry& entry(const HarryScriptedGroundEntryProfile& p){return p.entry_;}
    static std::uint32_t model(const HarryScriptedGroundEntryProfile& p){return p.model_;}
    static std::uint32_t held(const HarryScriptedGroundEntryProfile& p){return p.prefix_headers_[1];}
    static bool finite(const HarryScriptedGroundEntryProfile& p){return p.finite_caller_;}
    static std::uint64_t source_hash(const HarryScriptedGroundEntryProfile& p){return p.source_hash_;}
    static bool ready(const HarryScriptedGroundEntryProfile& p){return p.ready_;}
    static std::uint32_t idle(const HarryScriptedGroundEntryProfile& p){return p.idle_clip_;}
};
namespace {
using S=HarryAnimationCommandStatus;
std::uint64_t hash(const std::uint8_t* b,std::size_t n){std::uint64_t h=14695981039346656037ULL;for(std::size_t i=0;i<n;++i)h=(h^b[i])*1099511628211ULL;return h;}
std::uint32_t word(const std::uint8_t* b){return std::uint32_t(b[0])|(std::uint32_t(b[1])<<8)|(std::uint32_t(b[2])<<16)|(std::uint32_t(b[3])<<24);}
std::int32_t signed_bits(std::uint32_t b){std::int32_t v;std::memcpy(&v,&b,4);return v;}
S fail(S s,std::string& e,const char* m){e=m;return s;}
bool same(NpcFloorDomainOwnerToken a,NpcFloorDomainOwnerToken b){return a.owner&&a.generation&&a.owner==b.owner&&a.generation==b.generation;}
bool source(const CastleHubLevelRecords& l){
    if(l.actors.size()!=120||l.scripts.size()!=64)return false;
    const auto& s=l.scripts[11];const auto& a=l.actors[13];
    if(s.payload.offset!=0x709A4||s.payload.size!=22908||s.words.size()!=5727||s.payload.offset>l.dpsx.size()||s.payload.size>l.dpsx.size()-s.payload.offset||hash(l.dpsx.data()+s.payload.offset,s.payload.size)!=0xF5BA7ADCF075B246ULL)return false;
    for(std::size_t i=0;i<s.words.size();++i)if(word(l.dpsx.data()+s.payload.offset+i*4)!=s.words[i])return false;
    const std::vector<std::int32_t> params{8192,0,0,0,0,4096,4096,0,0,0,0};
    return a.script_index==11&&a.entry_byte_offset==0x2F04&&a.parameters==params;
}
bool resource(const CastleHubLevelRecords& l,const ActorArchive& a,std::uint32_t id,std::uint32_t offset){
    if(a.models.size()<=6||id>=a.animations.size()||id>=l.animations.size())return false;
    const auto& c=a.animations[id];
    if(c.source.offset<a.dpsx.offset||c.source.offset-a.dpsx.offset!=offset||l.animations[id].entire.offset!=offset||c.group_count!=a.models[6].group_count||!c.total_frames||c.total_frames>65535||c.matrix_format||c.raw_header[4]||c.raw_header[11]==1||!c.sample_indices_valid)return false;
    for(const auto& d:c.additional_frame_table)if(d[0]||d[1])return false;
    return true;
}
bool owned_prefix_source(const CastleHubLevelRecords& l,HarryMessageServiceSite& site,std::string& error){
    if(discover_harry_message_service(l,site,error)!=HarryMessageServicePresence::Present)return false;
    const auto& a=l.actors[static_cast<std::size_t>(site.actor_id)];
    if(a.raw.size()<44||a.offset>l.dpsx.size()||a.raw.size()>l.dpsx.size()-a.offset||
       !std::equal(a.raw.begin(),a.raw.end(),l.dpsx.begin()+a.offset)||
       word(a.raw.data()+24)!=site.entry.dpsx_offset||word(a.raw.data()+36)!=108||word(a.raw.data()+40)!=35)
        return false;
    const auto& bank=l.scripts[site.entry.script_index];
    for(const unsigned at:{0x3634u,0x3678u})if(bank.words[at/4-1]!=0xb1)return false;
    std::uint64_t h=14695981039346656037ULL;
    for(unsigned at=0x35fc;at<0x3698;++at){
        const bool operand=(at>=0x3634&&at<0x3638)||(at>=0x3678&&at<0x367c);
        h=(h^(operand?0:l.dpsx[bank.payload.offset+at]))*1099511628211ULL;
    }
    return h==0x016b9559c1b15b45ULL;
}
bool own_clip(const CastleHubLevelRecords& l,const ActorArchive& archive,std::uint32_t model,
              std::uint32_t header,std::uint32_t& id){
    if(model>=archive.models.size())return false;
    bool found=false;
    for(std::size_t i=0;i<l.animations.size();++i)if(l.animations[i].entire.offset==header){
        if(found||i>=archive.animations.size())return false;
        const auto& raw=l.animations[i];const auto& clip=archive.animations[i];
        if(header>l.dpsx.size()||raw.entire.size>l.dpsx.size()-header||raw.raw_header.size()<48||
           raw.entire.size<48||raw.raw_header.size()>raw.entire.size||!std::equal(raw.raw_header.begin(),raw.raw_header.end(),l.dpsx.begin()+header)||
           clip.source.offset<archive.dpsx.offset||clip.source.offset-archive.dpsx.offset!=header||
           clip.total_frames!=word(l.dpsx.data()+header+8)||!clip.total_frames||
           clip.group_count!=archive.models[model].group_count)return false;
        id=static_cast<std::uint32_t>(i);found=true;
    }
    return found;
}
bool animation_matches(const ActorArchive& a,const ActorInstance& actor,const PlayerTransitionState& s){
    return s.current_clip<a.animations.size()&&actor.animation_index>=0&&std::uint32_t(actor.animation_index)==s.current_clip&&actor.animation_frame>=0&&std::uint32_t(actor.animation_frame)==s.current.frame&&s.current.frame<a.animations[s.current_clip].total_frames&&s.current.fraction_q12<4096&&actor.animation_rate==s.current.rate_q12&&bool(actor.flags_9c&8)==s.current.playing&&bool(actor.flags_9c&0x10000)==(s.has_previous&&s.previous.playing)&&bool(actor.flags_9c&0x20000)==s.fade_previous;
}
}
bool prepare_harry_scripted_ground_entry(const std::filesystem::path& exe,const CastleHubLevelRecords& l,const ActorArchive& a,HarryScriptedGroundEntryProfile& out,std::string& error){
    error.clear();HarryMessageServiceSite site;
    if(!owned_prefix_source(l,site,error)){error="Harry ground prefix own source/site differs";return false;}
    std::ifstream f(exe,std::ios::binary|std::ios::ate);if(!f||f.tellg()!=0x69800){error="Original Harry executable unavailable/different";return false;}
    std::vector<std::uint8_t> bytes(0x69800);f.seekg(0);if(!f.read(reinterpret_cast<char*>(bytes.data()),bytes.size())||hash(bytes.data(),bytes.size())!=0x01AC5FBD8197D1C9ULL){error="Original Europe scriptedground source guard differs";return false;}
    CastlePlayerBinding binding;
    if(!resolve_castle_player(l,a,binding,error)||binding.actor_id!=std::uint32_t(site.actor_id)||
       binding.script_id!=site.entry.script_index){error="Harry ground prefix own model binding differs";return false;}
    HarryScriptedGroundEntryProfile next;next.actor_id_=site.actor_id;next.entry_=site.entry;
    next.model_=binding.model_id;next.source_hash_=hash(l.dpsx.data(),l.dpsx.size());
    const auto& words=l.scripts[site.entry.script_index].words;
    for(unsigned i=0;i<2;++i){next.prefix_headers_[i]=words[(i?0x3678:0x3634)/4];std::uint32_t id=0;
        if(!own_clip(l,a,next.model_,next.prefix_headers_[i],id)){error="Harry ground prefix own referenced clip differs";return false;}}
    if(words[0x3814/4]!=0xb1||!own_clip(l,a,next.model_,words[0x3818/4],next.idle_clip_)){
        error="Harry ground prefix own idle clip differs";return false;}
    // These are genuine finite selector-caller receipts, not own prefix reads.
    next.finite_caller_=source(l);
    if(next.finite_caller_&&(next.idle_clip_!=53||!resource(l,a,53,0x42314)||
       !resource(l,a,28,0x324E4)||a.animations[28].total_frames!=124||
       !resource(l,a,52,0x40D38)||a.animations[52].total_frames!=91)){
        error="Harry actual53/28/typedtable52 resources differ";return false;}
    next.ready_=true;out=next;return true;
}
S apply_harry_owned_ground_prefix(const HarryScriptedGroundEntryProfile& p,
    const CastleHubLevelRecords& l,const ActorArchive& archive,std::uint64_t quantum,
    const HarryScriptedGroundEntryObservations& o,const NativeActorCollisionSnapshot& raw,
    ActorInstance& actor,const hp1_native::gameplay::Globals& globals,
    const PlayerTransitionState& animation,HarryAnimationCommandState& state,
    HarryScriptedGroundEntryResult& output,std::string& error){
    using A=HarryScriptedGroundEntryAccess;HarryMessageServiceSite site;
    if(!A::ready(p)||hash(l.dpsx.data(),l.dpsx.size())!=A::source_hash(p)||
       !owned_prefix_source(l,site,error)||site.actor_id!=A::actor(p)||
       site.entry.script_index!=A::entry(p).script_index||site.entry.word_offset!=A::entry(p).word_offset||
       site.entry.dpsx_offset!=A::entry(p).dpsx_offset)
        return fail(S::UnqualifiedSource,error,"Harry own prefix current source/site/profile differs");
    CastlePlayerBinding binding;
    if(!resolve_castle_player(l,archive,binding,error)||binding.model_id!=A::model(p))
        return fail(S::UnqualifiedSource,error,"Harry own prefix current model source differs");
    if(actor.actor_id!=site.actor_id||actor.entry.script_index!=site.entry.script_index||
       actor.entry.word_offset!=site.entry.word_offset||actor.entry.dpsx_offset!=site.entry.dpsx_offset||
       actor.locals.size()!=site.local_count||actor.model_index!=std::int32_t(A::model(p))||
       actor.construction_pool!=ActorInstance::ConstructionPool::Normal||!actor.normal_defaults_initialized)
        return fail(S::InvalidActor,error,"Harry own prefix current normal actor differs");
    if(!o.source_idle_35fc_admitted)return fail(S::NotAdmitted,error,"Actual own Harry35FC visit unadmitted");
    if(!o.current_globals_observed||!o.current_locals_observed||!o.pose_observed||!o.animation_observed)
        return fail(S::UnknownObservations,error,"Harry own prefix current observations incomplete");
    if(!state.clock_visited||state.last_clock_quantum!=quantum||
       (state.iteration_visited&&quantum<=state.last_iteration_quantum))
        return fail(S::InvalidQuantum,error,"Harry own prefix actual clock/visit quantum differs");
    if(!animation_matches(archive,actor,animation))
        return fail(S::InvalidState,error,"Harry own prefix current animation clock aliases differ");
    const auto& clip=archive.animations[animation.current_clip];
    if(clip.source.offset<archive.dpsx.offset||clip.source.offset-archive.dpsx.offset>UINT32_MAX)
        return fail(S::InvalidState,error,"Harry own prefix current header range differs");
    const auto header=std::uint32_t(clip.source.offset-archive.dpsx.offset);std::uint32_t id=0;
    if(!own_clip(l,archive,A::model(p),header,id)||id!=animation.current_clip)
        return fail(S::InvalidState,error,"Harry own prefix current clip provenance differs");
    const auto& g=globals.values;
    if(actor.locals[12]!=4096||g[31])
        return fail(S::IdleLoopBreakRequired,error,"Harry own prefix idle mode/G31 requires actual dispatcher");
    if(actor.wait||(actor.flags_9c&0x4012u))
        return fail(S::UnsupportedRoute,error,"Harry own prefix scheduler/update route differs");
    const auto& b=actor.collision_context;const auto& floor=o.primary;
    if(b.kind!=ActorCollisionContextBinding::Kind::OwnPrimaryCollision||b.owner_actor_id!=actor.actor_id||
       !b.generation||floor.actor_id!=actor.actor_id||floor.binding_generation!=b.generation||
       !same(floor.owner_token,o.current_owner)||raw.actor_id!=actor.actor_id||!same(raw.owner_token,o.current_owner)||
       !floor.floor_known||!actor.collision.floor_height_known||floor.floor_height!=actor.collision.floor_height||
       (raw.known_bytes&15)!=15||word(raw.bytes.data())!=std::uint32_t(floor.floor_height))
        return fail(S::UnknownObservations,error,"Harry own prefix current E4 floor owner/alias differs");
    if(floor.floor_height<signed_bits(std::uint32_t(actor.pose.position[1])-409u))
        return fail(S::UnsupportedRoute,error,"Harry own prefix airborne animation continuation unsupported");
    const bool moving=g[6]>=409&&header!=A::held(p);
    if(moving&&(g[5]<0||std::uint32_t(g[5])>0xffffff))
        return fail(S::UnsupportedRoute,error,"Harry own prefix movement yaw domain differs");
    auto next=actor;auto next_state=state;HarryScriptedGroundEntryResult result;
    next.pose.position[1]=floor.floor_height;result.floor_y_snapped=true;
    if(moving){next.pose.angles_q12[1]=std::uint32_t(g[5]);next.locals[12]=8192;
        result.source_yaw_store=0x3688;result.source_mode_store=0x3690;result.next_source_boundary=0x3a44;}
    else result.next_source_boundary=0x3698;
    next_state.iteration_visited=true;next_state.last_iteration_quantum=quantum;
    actor=std::move(next);state=next_state;output=result;error.clear();return S::Applied;
}
S apply_harry_scripted_ground_entry(const HarryScriptedGroundEntryProfile& p,const CastleHubLevelRecords& l,const ActorArchive& archive,std::uint64_t quantum,const HarryScriptedGroundEntryObservations& o,const NativeActorCollisionSnapshot& raw,ActorInstance& actor,const hp1_native::gameplay::Globals& globals,const PlayerTransitionState& animation,HarryAnimationCommandState& state,const HarryIdleContextState& context,const HarryAnimation68Receipt& receipt,HarryScriptedGroundEntryResult& output,std::string& error){
    error.clear();
    if(!HarryScriptedGroundEntryAccess::ready(p)||hash(l.dpsx.data(),l.dpsx.size())!=HarryScriptedGroundEntryAccess::source_hash(p))
        return fail(S::UnqualifiedSource,error,"Harry ground prefix current owned source/profile differs");
    if(!HarryScriptedGroundEntryAccess::finite(p))return fail(S::NotAdmitted,error,"Own Harry ground prefix qualified; actual scripted caller continuation unadmitted");
    HarryMessageServiceSite site;if(!owned_prefix_source(l,site,error))return fail(S::UnqualifiedSource,error,"Harry ground prefix current owned site differs");
    if(!source(l)||!resource(l,archive,53,0x42314)||!resource(l,archive,28,0x324E4)||!resource(l,archive,52,0x40D38))return fail(S::UnqualifiedSource,error,"Harry scriptedground source/profile/resources differ");
    if(actor.actor_id!=13||actor.entry.script_index!=11||actor.entry.word_offset!=0x2F04/4||actor.entry.dpsx_offset!=0x738A8||actor.locals.size()!=(l.actors[13].locals&65535)||actor.construction_pool!=ActorInstance::ConstructionPool::Normal||!actor.normal_defaults_initialized||actor.model_index!=6)return fail(S::InvalidActor,error,"Harry13 owned normal actor/model differs");
    if(!o.source_idle_35fc_admitted)return fail(S::NotAdmitted,error,"Actual Harry35FC entry was not admitted");
    if(!o.current_globals_observed||!o.current_locals_observed||!o.pose_observed||!o.animation_observed)return fail(S::UnknownObservations,error,"Harry scriptedground current globals/locals/pose/clock are unobserved");
    if(!state.idle_table_bound||state.table_owner!=13||state.idle_table_clips[0]!=52||actor.locals[26]!=state.local26_storage_observation||actor.locals[28]!=4096||actor.locals[27]!=0||!context.startup_index_qualified||context.table_owner!=13||!animation_matches(archive,actor,animation)||animation.current_clip!=HarryScriptedGroundEntryAccess::idle(p)||!state.clock_visited||state.last_clock_quantum!=quantum)return fail(S::InvalidState,error,"Harry current53/table/index/samequantum sourceclock differs");
    if(state.iteration_visited&&quantum<=state.last_iteration_quantum)return fail(S::InvalidQuantum,error,"Harry scriptedground body repeated/outoforder quantum");
    const auto& g=globals.values;
    if(actor.locals[12]!=4096||g[31])return fail(S::IdleLoopBreakRequired,error,"Harry current idle1000/g31 gate requires its real source entry");
    if(!g[12]||(g[6]!=6144&&g[6]!=2048)||g[5]<0||std::uint32_t(g[5])>0xFFFFFFu||g[14]||g[63]||actor.wait||(actor.flags_9c&0x4012u))return fail(S::UnsupportedRoute,error,"Harry qualified scriptedstrength heading/lock/primary/scheduler route differs");
    //Typed actual consumed command provenance remains intact; zero68 storage
    //alone does not fabricate the prior command28 acknowledgement.
    if(receipt.pending||!receipt.observed||!receipt.producer_precedes_visit||receipt.producer_actor_id!=63||!receipt.sequence||state.last_command_sequence!=receipt.sequence||receipt.producer_quantum>quantum||receipt.command.animation_index!=28||receipt.command.dpsx_offset!=0x324E4||receipt.command.total_frames!=124||receipt.command.source_store_byte!=0x310||g[68])return fail(S::InvalidCommand,error,"Harry scriptedground lacks genuine cleared actor63 command68 provenance");
    const auto& b=actor.collision_context;const auto& floor=o.primary;
    if(b.kind!=ActorCollisionContextBinding::Kind::OwnPrimaryCollision||b.owner_actor_id!=13||!b.generation||floor.actor_id!=13||floor.binding_generation!=b.generation||!same(floor.owner_token,o.current_owner)||raw.actor_id!=13||!same(raw.owner_token,o.current_owner)||!floor.floor_known||!actor.collision.floor_height_known||floor.floor_height!=actor.collision.floor_height||(raw.known_bytes&15)!=15||word(raw.bytes.data())!=std::uint32_t(floor.floor_height))return fail(S::UnknownObservations,error,"Harry actualE4 primaryfloor/rawalias/currentowner observation differs");
    //Field30 table76810 ->3CD2C, source3CD34 LBU4(E4), AND15/Q12.
    //Byte1C is static auxiliary surface and can diverge from primary.
    if(!o.primary_surface_observed||(raw.known_bytes&(std::uint64_t{1}<<4))==0||o.primary_surface>15||(raw.bytes[4]&15)!=o.primary_surface)return fail(S::UnknownObservations,error,"Harry current primary field30 surface is unknown/different");
    if(o.primary_surface==10)return fail(S::UnsupportedRoute,error,"Harry special surfaceA requires its separate source route");
    if(floor.floor_height<signed_bits(std::uint32_t(actor.pose.position[1])-409u))return fail(S::UnsupportedRoute,error,"Harry3618 airborne floor gap branch is not admitted");
    auto next=actor;auto next_state=state;
    //3658/365C field2F through actualE4 ->Y;3670 current53 !=34274;
    //3688 raw24bit sourceG5->Yaw;3690 mode2000;3694 signedjump3A44.
    next.pose.position[1]=floor.floor_height;next.pose.angles_q12[1]=std::uint32_t(g[5]);next.locals[12]=8192;
    next_state.iteration_visited=true;next_state.last_iteration_quantum=quantum;
    HarryScriptedGroundEntryResult result;result.floor_y_snapped=true;result.source_yaw_store=0x3688;result.source_mode_store=0x3690;result.next_source_boundary=0x3A44;
    actor=std::move(next);state=next_state;output=result;return S::Applied;
}
}
