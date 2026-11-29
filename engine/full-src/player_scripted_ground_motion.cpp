#include "player_scripted_ground_motion.h"
#include "actor_message_handlers.h"
#include <algorithm>
#include <cstring>
#include <fstream>
namespace hp1native {
struct PlayerScriptedGroundAccess {
    static bool finite(const PlayerScriptedGroundProfile& p){return p.finite_caller_;}
    static std::int32_t actor(const PlayerScriptedGroundProfile& p){return p.actor_id_;}
    static const ActorScriptEntry& entry(const PlayerScriptedGroundProfile& p){return p.entry_;}
    static std::uint64_t source(const PlayerScriptedGroundProfile& p){return p.source_hash_;}
    static const auto& headers(const PlayerScriptedGroundProfile& p){return p.current_headers_;}
    static const auto& clips(const PlayerScriptedGroundProfile& p){return p.current_clips_;}
    static std::uint32_t coefficient(const PlayerScriptedGroundProfile& p){return p.coefficient_compare_;}
    static std::uint32_t cap(const PlayerScriptedGroundProfile& p){return p.cap_compare_;}
};
namespace {
std::uint64_t hash(const std::uint8_t* b, std::size_t n) {
    std::uint64_t h=14695981039346656037ULL;
    for(std::size_t i=0;i<n;++i) { h^=b[i]; h*=1099511628211ULL; }
    return h;
}
std::uint64_t table_hash(const PlayerPoseTables& t) {
    std::uint64_t h=14695981039346656037ULL;
    for(const auto v:t.sine) {
        const auto b=std::uint16_t(v);
        h^=b&255; h*=1099511628211ULL;
        h^=b>>8; h*=1099511628211ULL;
    }
    return h;
}
std::int32_t bits(std::uint32_t b) { std::int32_t v; std::memcpy(&v,&b,4); return v; }
std::int32_t add(std::int32_t a,std::int32_t b) { return bits(std::uint32_t(a)+std::uint32_t(b)); }
std::int32_t mul(std::int32_t a,std::int32_t b) {
    const auto p=std::int64_t(a)*b;
    return bits(std::uint32_t(p/4096-(p<0&&p%4096!=0?1:0)));
}
std::int32_t difference(std::uint32_t a,std::uint32_t b) {
    const auto v=(a-b)&0xffffff;
    return v>0x7ff000?std::int32_t(v)-0x1000000:std::int32_t(v);
}
std::uint32_t magnitude(std::int32_t v) { return std::uint32_t(v<0?-v:v); }
bool refusal(std::string& e,const char* message) { e=message; return false; }
std::uint32_t word(const std::uint8_t* b){return std::uint32_t(b[0])|(std::uint32_t(b[1])<<8)|(std::uint32_t(b[2])<<16)|(std::uint32_t(b[3])<<24);}
bool actor_source(const CastleHubLevelRecords& l,const HarryMessageServiceSite& site){
    const auto& a=l.actors[static_cast<std::size_t>(site.actor_id)];
    return a.raw.size()>=44&&a.offset<=l.dpsx.size()&&a.raw.size()<=l.dpsx.size()-a.offset&&
        std::equal(a.raw.begin(),a.raw.end(),l.dpsx.begin()+a.offset)&&
        word(a.raw.data()+24)==site.entry.dpsx_offset&&word(a.raw.data()+36)==108&&word(a.raw.data()+40)==35;
}
bool clip_source(const CastleHubLevelRecords& l,std::uint32_t id,std::uint32_t header){
    if(id>=l.animations.size())return false;
    const auto& c=l.animations[id];
    return c.entire.offset==header&&header<=l.dpsx.size()&&c.entire.size<=l.dpsx.size()-header&&
        c.entire.size>=48&&word(l.dpsx.data()+header+8)==c.total_frames;
}
}
bool load_player_scripted_ground_profile(const std::filesystem::path& path,
    const CastleHubLevelRecords& l,PlayerScriptedGroundProfile& output,std::string& e) {
    HarryMessageServiceSite site;
    if(discover_harry_message_service(l,site,e)!=HarryMessageServicePresence::Present)return false;
    const auto& s=l.scripts[site.entry.script_index];
    if(!actor_source(l,site))
        return refusal(e,"Scripted Harry own raw actor source differs");
    constexpr std::array<unsigned,5> operands{0x3a90,0x3bb0,0x3c90,0x3ce0,0x3d20};
    for(const auto at:operands)if(s.words[at/4-1]!=0xb1)
        return refusal(e,"Scripted Harry own scalar reference opcode differs");
    std::uint64_t scalar=14695981039346656037ULL;
    for(unsigned at=0x3a44;at<0x3da8;++at){
        const bool operand=std::any_of(operands.begin(),operands.end(),[at](unsigned p){return at>=p&&at<p+4;});
        scalar=(scalar^(operand?0:l.dpsx[s.payload.offset+at]))*1099511628211ULL;
    }
    if(scalar!=0x6a65b177f7642f10ULL||hash(l.dpsx.data()+s.payload.offset+0x1128,0x8c)!=0xa3a7965585f39307ULL)
        return refusal(e,"Scripted Harry own scalar/projection source differs");
    std::ifstream f(path,std::ios::binary|std::ios::ate);
    if(!f) return refusal(e,"Scripted Harry original executable unavailable");
    const auto n=f.tellg();
    if(n<=0||n>0x180000) return refusal(e,"Scripted Harry executable extent differs");
    std::vector<std::uint8_t> b(static_cast<std::size_t>(n));
    f.seekg(0); f.read(reinterpret_cast<char*>(b.data()),n);
    if(!f||hash(b.data(),b.size())!=0x01ac5fbd8197d1c9ULL)
        return refusal(e,"Scripted Harry complete executable differs");
    PlayerScriptedGroundProfile p;p.actor_id_=site.actor_id;p.entry_=site.entry;
    p.source_hash_=hash(l.dpsx.data(),l.dpsx.size());
    constexpr std::array<unsigned,2> current_operands{0x3818,0x43d4};
    for(unsigned i=0;i<2;++i){const auto at=current_operands[i];
        if(s.words[at/4-1]!=0xb1)return refusal(e,"Scripted Harry current assignment source differs");
        p.current_headers_[i]=s.words[at/4];bool found=false;
        for(std::size_t j=0;j<l.animations.size();++j)if(l.animations[j].entire.offset==p.current_headers_[i]){
            if(found||!clip_source(l,static_cast<std::uint32_t>(j),p.current_headers_[i]))return refusal(e,"Scripted Harry current own clip provenance differs");
            found=true;p.current_clips_[i]=static_cast<std::uint32_t>(j);
        }
        if(!found)return refusal(e,"Scripted Harry current own clip absent");
    }
    if(s.words[0x43e0/4]!=0xb1||s.words[0x43e4/4]!=p.current_headers_[1])
        return refusal(e,"Scripted Harry moving assignment/comparison differ");
    p.coefficient_compare_=s.words[0x3a90/4];p.cap_compare_=s.words[0x3bb0/4];
    // This scalar source can be prepared for each own bank. The current actual
    // scripted caller still requires its independently recovered first-map path.
    p.finite_caller_=l.actors.size()==120&&l.scripts.size()==64&&site.actor_id==13&&
        site.entry.script_index==11&&s.payload.offset==0x709a4&&
        hash(l.dpsx.data()+s.payload.offset,s.payload.size)==0xf5ba7adcf075b246ULL;
    p.ready_=true;output=p;e.clear();return true;
}
static bool tick_scripted_motion(const PlayerScriptedGroundProfile& p,
    std::uint32_t actor,std::uint32_t script,std::uint32_t idle,std::uint32_t moving,bool clip_cap,
    const PlayerPoseTables& t,const PlayerScriptedGroundCallerObservations& o,
    const PlayerGroundCommand& c,const PlayerGroundState& before,PlayerGroundTick& output,std::string& e) {
    if(!p.ready()) return refusal(e,"Unqualified scripted motion profile");
    if(o.actor_id!=actor||o.script_id!=script||o.local12!=8192||
       !((o.source_offset==0x3a44&&o.local11==4096&&o.current_animation_header==idle)||
         (o.source_offset==0x3a5c&&o.local11==8192&&o.current_animation_header==moving)))
        return refusal(e,"Scripted motion caller state differs");
    if(!o.globals_known||!o.pose_known||!o.animation_known||!o.primary_floor_known||
       !o.primary_surface_known||!o.wall_known||o.primary_owner_actor!=actor||
       !o.primary_generation||o.primary_generation!=o.consumed_primary_generation)
        return refusal(e,"Scripted motion source observations incomplete or stale");
    if(o.position!=before.position||o.yaw_q12!=before.yaw_q12||o.speed!=before.speed||
       o.floor_height!=before.ground_height||o.surface!=before.ground_surface||
       o.global5!=std::int32_t(c.input.heading_q12)||o.global6!=c.input.strength_q12||
       o.global12!=c.global12||bool(o.global10)!=c.global10||bool(o.global148)!=c.global148||
       bool(o.global63)!=c.global63)
        return refusal(e,"Scripted motion command/owned observation mismatch");
    if(o.global10||o.global148||o.global63||c.animation_reference_3a910||c.global12==0||
       (before.ground_surface&15)==10)
        return refusal(e,"Scripted motion override or special route unsupported");
    const bool resumed_zero=c.input.strength_q12==0&&o.source_offset==0x3a5c;
    if((c.input.strength_q12!=6144&&c.input.strength_q12!=2048&&c.input.strength_q12!=988&&!resumed_zero)||
       c.input.heading_q12>0xffffff||before.yaw_q12>0xffffff||before.speed<0||before.speed>271||
       table_hash(t)!=0x52c6c7da4062244dULL)
        return refusal(e,"Scripted motion input/table domain differs");
    if(before.ground_height<add(before.position[1],-409))
        return refusal(e,"Scripted motion airborne continuation unsupported");
    const auto wall=std::uint32_t(std::int32_t(o.wall_angle)*4096);
    const bool cap=clip_cap||(o.wall_angle!=-1&&magnitude(difference(0x800000-wall,before.yaw_q12))<0x100000)||
                   magnitude(difference(before.yaw_q12,c.input.heading_q12))>0x400000;
    if(c.source_wall_speed_cap!=cap) return refusal(e,"Scripted motion source cap observation differs");
    PlayerGroundTick out; out.state=before; out.strength_q12=c.input.strength_q12;
    out.target_speed=mul(out.strength_q12,181);
    out.state.speed=before.speed<out.target_speed?std::min(before.speed+16,out.target_speed):
                                               std::max(before.speed-16,out.target_speed);
    if(cap) { out.state.speed=std::min(out.state.speed,43); out.strength_q12=std::min(out.strength_q12,988); }
    if(!out.state.speed&&!resumed_zero) return refusal(e,"Scripted motion idle continuation unsupported");
    if(!out.state.speed) out.disposition=PlayerGroundDisposition::IdleTransition;
    out.state.position[1]=before.ground_height;
    out.turn_step_q12=0x100000;
    if(out.state.speed>43) out.turn_step_q12-=std::uint32_t(mul(out.state.speed-43,0xedcfe7));
    // Source3D34/3D38 skips15D when raw G6 is zero. The speed cap still
    // applies above, but it never reseeds a zero command or turns the actor.
    if(out.strength_q12!=0) {
        auto delta=std::int32_t(c.input.heading_q12)-std::int32_t(before.yaw_q12);
        //15D/3A4AC then3A4C4 are two sequential source adjustments.
        //At +800000 both execute, restoring the positive direction.
        if(delta>0x7ff000) delta-=0x1000000;
        if(delta<-0x7ff000) delta+=0x1000000;
        const auto applied=std::min(magnitude(delta),out.turn_step_q12);
        out.state.yaw_q12=(delta>0?before.yaw_q12+applied:before.yaw_q12-applied)&0xffffff;
    } else out.turn_step_q12=0;
    const auto index=(out.state.yaw_q12>>12)&0xfff;
    const auto sx=t.sine[index],cz=t.sine[(index+1024)&0xfff];
    if(sx<-4096||sx>4096||cz<-4096||cz>4096) return refusal(e,"Scripted motion sine sample differs");
    out.state.velocity_x=mul(sx,out.state.speed); out.state.velocity_z=mul(cz,out.state.speed);
    out.state.position[0]=add(before.position[0],out.state.velocity_x);
    out.state.position[2]=add(before.position[2],out.state.velocity_z);
    output=out; e.clear(); return true;
}
bool tick_player_scripted_ground_motion(const PlayerScriptedGroundProfile& p,
    const PlayerPoseTables& t,const PlayerScriptedGroundCallerObservations& o,
    const PlayerGroundCommand& c,const PlayerGroundState& before,PlayerGroundTick& output,std::string& e){
    if(!p.ready())return refusal(e,"Unqualified scripted motion profile");
    if(!PlayerScriptedGroundAccess::finite(p))return refusal(e,"Own Harry scalar source qualified; scripted caller continuation unadmitted");
    return tick_scripted_motion(p,13,11,0x42314,0x44e14,false,t,o,c,before,output,e);
}
bool tick_player_owned_scripted_ground_motion(const PlayerScriptedGroundProfile& p,
    const CastleHubLevelRecords& l,const PlayerPoseTables& t,const PlayerScriptedGroundCallerObservations& o,
    const PlayerGroundCommand& c,const PlayerGroundState& before,PlayerGroundTick& output,std::string& e){
    using A=PlayerScriptedGroundAccess;HarryMessageServiceSite site;
    if(!p.ready()||hash(l.dpsx.data(),l.dpsx.size())!=A::source(p)||
       discover_harry_message_service(l,site,e)!=HarryMessageServicePresence::Present||
       site.actor_id!=A::actor(p)||site.entry.script_index!=A::entry(p).script_index||
       site.entry.word_offset!=A::entry(p).word_offset||site.entry.dpsx_offset!=A::entry(p).dpsx_offset||!actor_source(l,site))
        return refusal(e,"Owned scripted motion current source/site/profile differs");
    for(unsigned i=0;i<2;++i)if(!clip_source(l,A::clips(p)[i],A::headers(p)[i]))
        return refusal(e,"Owned scripted motion current clip provenance differs");
    if(o.current_animation_header==A::coefficient(p))return refusal(e,"Owned scripted motion special coefficient branch unsupported");
    return tick_scripted_motion(p,static_cast<std::uint32_t>(site.actor_id),site.entry.script_index,
        A::headers(p)[0],A::headers(p)[1],o.current_animation_header==A::cap(p),t,o,c,before,output,e);
}
} // namespace hp1native
