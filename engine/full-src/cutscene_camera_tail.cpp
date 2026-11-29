#include "cutscene_camera_tail.h"
#include <algorithm>
#include <cstring>
#include <fstream>
#include <stdexcept>

namespace hp1native { namespace {
std::int32_t s32(std::uint32_t v) {std::int32_t r;std::memcpy(&r,&v,4);return r;}
std::int32_t add(std::int32_t a,std::int32_t b) {return s32(std::uint32_t(a)+std::uint32_t(b));}
std::int32_t sub(std::int32_t a,std::int32_t b) {return s32(std::uint32_t(a)-std::uint32_t(b));}
std::int64_t asr(std::int64_t v,unsigned n) {const auto d=std::int64_t(1)<<n;return v/d-((v<0&&v%d)?1:0);}
std::int32_t qmul(std::int32_t a,std::int32_t b) {return s32(std::uint32_t(asr(std::int64_t(a)*b,12)));}
std::int32_t angle_delta(std::int32_t b,std::int32_t a) {
    const auto v=(std::uint32_t(b)-std::uint32_t(a))&0xFFFFFF;
    return s32(v>0x7FF000?v-0x1000000:v);
}
std::uint32_t word(const std::uint8_t* p) {return std::uint32_t(p[0])|(std::uint32_t(p[1])<<8)|
    (std::uint32_t(p[2])<<16)|(std::uint32_t(p[3])<<24);}
std::uint64_t fnv(const std::uint8_t* p,std::size_t n) {std::uint64_t h=14695981039346656037ull;while(n--)h=(h^*p++)*1099511628211ull;return h;}
bool usable(const CastleIntroCameraTailProfile& p) {
    if(!p.ready||p.groups_q12!=8192||p.second_phase_step!=544)return false;
    const std::int32_t durations[]={210*4096,-55*4096,120*4096,-79*4096,-37*4096};
    const std::array<std::int32_t,3> pos[]={{94483,1939,8663},{100324,2057,13822},{100486,975,6875},
        {101625,974,8341},{101169,1439,12554}};
    const std::array<std::int32_t,3> angles[]={{4060*4096,405*4096,0},{4046*4096,18*4096,0},
        {3943*4096,4074*4096,0},{3943*4096,3781*4096,0},{4042*4096,3870*4096,0}};
    for(unsigned i=0;i<5;++i)if(p.waypoints[i].duration_frames_q12!=durations[i]||p.waypoints[i].position!=pos[i]||
        p.waypoints[i].angles_q12!=angles[i]||p.waypoints[i].flags!=(i==3?0x10000u:0u))return false;
    return true;
}
IntroTailStatus fail(IntroTailStatus status,std::string& error,const char* text){error=text;return status;}
bool valid_state(const CastleIntroCameraTailState& s) {
    const bool whole_pause=s.pause_remaining_q12%4096==0;
    switch(s.stage) {
    case IntroTailStage::Prepare57:return s.waypoint==57&&s.counter_q12==4096&&s.phase==65664&&s.pause_remaining_q12==0;
    case IntroTailStage::Pause57:return s.waypoint==57&&s.counter_q12==4096&&s.phase==65664&&whole_pause&&s.pause_remaining_q12>=-55*4096&&s.pause_remaining_q12<=0;
    case IntroTailStage::Enter58:return s.waypoint==57&&s.counter_q12==8192&&s.phase==65664&&s.pause_remaining_q12==0;
    case IntroTailStage::Move58:return s.waypoint==59&&s.counter_q12==8192&&s.phase>=544&&s.phase<=65280&&s.phase%544==0&&s.pause_remaining_q12==0;
    case IntroTailStage::Pause59:return s.waypoint==59&&s.counter_q12==8192&&s.phase==65824&&whole_pause&&s.pause_remaining_q12>=-79*4096&&s.pause_remaining_q12<=0;
    case IntroTailStage::Pause60:return s.waypoint==60&&s.counter_q12==8192&&s.phase==65824&&whole_pause&&s.pause_remaining_q12>=-37*4096&&s.pause_remaining_q12<=0;
    case IntroTailStage::Resume1620:case IntroTailStage::Resume1638:case IntroTailStage::Resume1650:
    case IntroTailStage::Resume1784:case IntroTailStage::Done:
        return s.waypoint==60&&s.counter_q12==0&&s.pause_remaining_q12==0&&s.phase==65824;
    default:return false;
    }
}
void effect(IntroTailPlan& p,IntroTailEffectKind kind,std::uint32_t source,unsigned index,std::int32_t value) {
    if(p.effect_count==p.effects.size())throw std::runtime_error("Finite intro effect capacity");
    auto& e=p.effects[p.effect_count++];e.kind=kind;e.source_byte=source;e.index=index;e.value=value;
}
void event(IntroTailPlan& p,std::uint32_t source,std::uint16_t op,std::int32_t target,std::uint32_t message) {
    effect(p,IntroTailEffectKind::Enqueue,source,0,0);p.effects[p.effect_count-1].event={op,target,0,message};
}
void globals_prepare(IntroTailPlan& p,const IntroTailContext& c) {
    if(c.globals[43]==0) {event(p,0xC30,0x1E5,p.next_state.root_actor_id,0x2000);
        effect(p,IntroTailEffectKind::GlobalWrite,0xC38,6,0);}
    effect(p,IntroTailEffectKind::GlobalWrite,0xC40,38,0);
}
void pose(IntroTailPlan& p,const CastleIntroCameraTailProfile& profile,const IntroTailContext& c,unsigned wp,bool moving,bool write_globals) {
    auto& a=p.base_camera;a.pose_valid=true;a.child_actor_id=p.next_state.child_actor_id;a.camera_actor_id=p.next_state.camera_actor_id;
    a.next_waypoint=p.next_state.waypoint;a.phase=p.next_state.phase;a.sample=++p.next_state.base_pose_count;
    a.position=write_globals?profile.waypoints[wp-56].position:
        std::array<std::int32_t,3>{c.globals[18],c.globals[19],c.globals[20]};
    a.angles_q12=profile.waypoints[wp-56].angles_q12;
    if(moving)for(unsigned i=0;i<3;++i) {
        a.position[i]=add(a.position[i],std::int32_t(asr(qmul(sub(profile.waypoints[3].position[i],a.position[i]),std::int32_t(a.phase)),4)));
        a.angles_q12[i]=add(a.angles_q12[i],std::int32_t(asr(qmul(angle_delta(profile.waypoints[3].angles_q12[i],a.angles_q12[i]),std::int32_t(a.phase)),4)));
    }
    const unsigned sources[]={moving?0x78Cu:0x704u,moving?0x7ACu:0x70Cu,moving?0x7CCu:0x714u};
    if(write_globals)for(unsigned i=0;i<3;++i)effect(p,IntroTailEffectKind::GlobalWrite,sources[i],18+i,a.position[i]);
    a.position[1]=add(a.position[1],c.globals[26]);
    effect(p,IntroTailEffectKind::BaseCameraPose,0xE28,0,0);
}
void yield(IntroTailPlan& p,const IntroTailContext& c,std::uint32_t at,bool wait) {
    if(wait)effect(p,IntroTailEffectKind::WaitZero,at,0,0);
    effect(p,IntroTailEffectKind::ControllerFlagsWrite,at,0,s32(c.controller_flags_9c|2));
}
void end_start(IntroTailPlan& p,const IntroTailContext& c) {
    effect(p,IntroTailEffectKind::CounterWrite,0x15B0,0,0);p.next_state.counter_q12=0;
    event(p,0x15E4,0x1F4,-1,0xA5A000);
    effect(p,IntroTailEffectKind::GlobalWrite,0x15EC,39,0);effect(p,IntroTailEffectKind::GlobalWrite,0x15F4,38,0);
    effect(p,IntroTailEffectKind::OtherPlayerClear,0x15FC,0,0);
    effect(p,IntroTailEffectKind::GlobalWrite,0x1604,106,add(c.globals[106],4096));
    yield(p,c,0x161C,true);p.next_state.stage=IntroTailStage::Resume1620;
}
void release_plan(IntroTailPlan& p,const IntroTailContext& c) {
    effect(p,IntroTailEffectKind::ModalLockWrite,0x1664,0,s32(c.modal_lock_counter?c.modal_lock_counter-1:0));
    effect(p,IntroTailEffectKind::GlobalWrite,0x166C,13,sub(c.globals[13],4096));
    event(p,0x1778,0x1E5,p.next_state.camera_actor_id,0x3000);
    yield(p,c,0x1780,true);p.next_state.stage=IntroTailStage::Resume1784;
}
} //namespace

bool prepare_castle_intro_camera_tail(const std::filesystem::path& path,const CastleHubLevelRecords& level,
    CastleIntroCameraTailProfile& out,std::string& error) {
    error.clear();
    try {
        CastleIntroCameraProfile first;
        if(!prepare_castle_intro_camera(path,level,first,error))return false;
        std::ifstream input(path,std::ios::binary|std::ios::ate);
        if(!input||input.tellg()!=432128)throw std::runtime_error("Tail original executable open/size");
        std::vector<std::uint8_t> bytes(432128);input.seekg(0);
        if(!input.read(reinterpret_cast<char*>(bytes.data()),std::streamsize(bytes.size())))throw std::runtime_error("Tail original executable read");
        struct Body {std::uint32_t pc,size;std::uint64_t hash;};
        const Body bodies[]={{0x3EB74,0x58,0x0A4D024E3669E0B9ull},{0x37AE0,0x24,0x7C03A514D2827C2Cull},
            {0x3B7F8,0x2C,0xB5C6D7A2036055E7ull},{0x3E79C,0x14,0xE0F6617879408E38ull},
            {0x3EFA8,0x20,0x551A3587D79CC11Cull},{0x3D9A0,0x14,0xA75F2BFD854429ACull},
            {0x3CE88,0x14,0x417392E8512CE698ull}};
        for(const auto& b:bodies)if(fnv(bytes.data()+b.pc-0x10000+0x800,b.size)!=b.hash)
            throw std::runtime_error("Original tail leaf changed");
        CastleIntroCameraTailProfile p;
        for(unsigned i=0;i<5;++i) {
            const auto& wp=level.waypoints[i+56];auto& w=p.waypoints[i];w.position=wp.pose.position;
            for(unsigned n=0;n<3;++n)w.angles_q12[n]=std::int32_t(wp.pose.rotation[n])*4096;
            w.flags=word(wp.raw.data()+28);w.duration_frames_q12=s32(std::uint32_t(qmul(wp.value,0x1E000))&0xFFFFF000);
        }
        p.second_phase_step=s32(std::uint32_t(0x1000000/p.waypoints[2].duration_frames_q12)<<4);
        p.ready=true;if(!usable(p))throw std::runtime_error("Exact five-waypoint finite path changed");
        out=p;return true;
    } catch(const std::exception& e){error=e.what();return false;}
}
IntroTailStatus begin_castle_intro_camera_tail(const CastleIntroCameraTailProfile& p,const CastleIntroCameraState& first,
    const ActorInstance& child,const ActorInstance& camera,const CameraServiceBindings& b,
    CastleIntroCameraTailState& out,std::string& error) {
    error.clear();if(!usable(p))return fail(IntroTailStatus::InvalidProfile,error,"Tail source profile");
    if(!first.ready||!first.at_next_segment||first.completed_samples!=215||first.phase!=65360)
        return fail(IntroTailStatus::InvalidState,error,"Exact first-segment boundary required");
    if(child.actor_id<0||child.actor_id!=first.child_actor_id||child.actor_id==camera.actor_id||child.locals.size()!=46||child.locals[0]!=0x10000||
       child.entry.script_index!=44||child.entry.word_offset!=0x11F0/4||child.waypoints.first!=56||
       child.waypoints.last!=60||child.waypoints.current!=57||!child.normal_defaults_initialized||
       camera.actor_id!=first.camera_actor_id||camera.actor_id!=b.camera_actor_id||b.root_actor_id<0||
       camera.entry.script_index!=53||camera.entry.word_offset!=0x13D0/4||(camera.flags_9c&0x08000000)==0)
        return fail(IntroTailStatus::InvalidActor,error,"Actual child/path/Camera/root bindings required");
    CastleIntroCameraTailState s;s.ready=true;s.child_actor_id=child.actor_id;s.camera_actor_id=camera.actor_id;
    s.root_actor_id=b.root_actor_id;s.base_pose_count=215;s.phase=65664;out=s;return IntroTailStatus::Ok;
}
IntroTailStatus plan_castle_intro_camera_tail(const CastleIntroCameraTailProfile& profile,
    const CastleIntroCameraTailState& current,const CameraServiceBindings& b,const IntroTailContext& c,
    IntroTailPlan& out,std::string& error) {
    error.clear();if(!usable(profile))return fail(IntroTailStatus::InvalidProfile,error,"Tail source profile");
    if(!current.ready||!valid_state(current)||current.child_actor_id<0||current.camera_actor_id!=b.camera_actor_id||current.root_actor_id!=b.root_actor_id)
        return fail(IntroTailStatus::InvalidState,error,"Tail controller/bindings changed");
    if(current.stage==IntroTailStage::Done)return fail(IntroTailStatus::Finished,error,"Child44 B3 already planned");
    if(!c.globals_observed||!c.counter_observed||!c.input_observed||!c.other_player.observed)
        return fail(IntroTailStatus::MissingObservation,error,"Actual global/counter/input/OtherPlayer observations required");
    if(!c.scheduler_runnable||(c.controller_flags_9c&0x12)!=0||c.dispatch==0||c.dispatch<=current.last_dispatch)
        return fail(IntroTailStatus::NotRunnable,error,"Distinct admitted actor dispatch required after yield/wait");
    if(c.counter_q12!=current.counter_q12||
       (current.counter_q12&&c.globals[39]!=profile.groups_q12))
        return fail(IntroTailStatus::UnsupportedCounterChange,error,"Finite source counter/path changed");
    if(c.other_player.actor_id!=-1&&(c.other_player.actor_id<0||c.other_player.mask_a4!=16))
        return fail(IntroTailStatus::UnsupportedPlayerAdjustment,error,"Original F58 player adjustment outside subset");
    try {
        IntroTailPlan p;p.next_state=current;p.next_state.last_dispatch=c.dispatch;auto& s=p.next_state;
        bool do_pose=false,linear=false,write_pose_globals=false;unsigned pose_wp=57;bool reached_pause_zero=false;
        switch(current.stage) {
        case IntroTailStage::Prepare57:
            globals_prepare(p,c);s.pause_remaining_q12=profile.waypoints[1].duration_frames_q12;
            s.stage=IntroTailStage::Pause57;do_pose=write_pose_globals=true;break;
        case IntroTailStage::Pause57:
            if(s.pause_remaining_q12<0) {
                s.pause_remaining_q12=add(s.pause_remaining_q12,4096);
                if(s.pause_remaining_q12==0) {effect(p,IntroTailEffectKind::GlobalWrite,0x14B8,38,c.counter_q12);reached_pause_zero=true;}
            }else reached_pause_zero=c.globals[38]==c.counter_q12;
            do_pose=true;break;
        case IntroTailStage::Enter58:
            effect(p,IntroTailEffectKind::WaypointWrite,0x1330,0,56);
            effect(p,IntroTailEffectKind::WaypointWrite,0x13F4,0,57);effect(p,IntroTailEffectKind::WaypointWrite,0x13FC,0,58);
            globals_prepare(p,c);effect(p,IntroTailEffectKind::WaypointWrite,0x9C4,0,59);
            // B8C first evaluates6F0 at phase0;1428 then advances and AC4
            // evaluates it again before the same dispatch's D60 emission.
            for(unsigned i=0;i<3;++i)effect(p,IntroTailEffectKind::GlobalWrite,0x78C+0x20*i,18+i,profile.waypoints[2].position[i]);
            s.waypoint=59;s.phase=544;s.stage=IntroTailStage::Move58;pose_wp=58;linear=do_pose=write_pose_globals=true;break;
        case IntroTailStage::Move58:
            s.phase+=544;
            if(s.phase>=65536) {globals_prepare(p,c);s.pause_remaining_q12=profile.waypoints[3].duration_frames_q12;
                s.stage=IntroTailStage::Pause59;pose_wp=59;}
            else {pose_wp=58;linear=true;}do_pose=write_pose_globals=true;break;
        case IntroTailStage::Pause59:
            if(s.pause_remaining_q12<0)s.pause_remaining_q12=add(s.pause_remaining_q12,4096);
            if(s.pause_remaining_q12==0) {
                effect(p,IntroTailEffectKind::WaypointWrite,0x14A8,0,60);s.waypoint=60;globals_prepare(p,c);
                s.pause_remaining_q12=profile.waypoints[4].duration_frames_q12;s.stage=IntroTailStage::Pause60;pose_wp=60;
                write_pose_globals=true;
            } else pose_wp=59;do_pose=true;break;
        case IntroTailStage::Pause60:
            if(s.pause_remaining_q12<0) {
                s.pause_remaining_q12=add(s.pause_remaining_q12,4096);
                if(s.pause_remaining_q12==0) {effect(p,IntroTailEffectKind::GlobalWrite,0x14B8,38,c.counter_q12);reached_pause_zero=true;}
            }else reached_pause_zero=c.globals[38]==c.counter_q12;
            pose_wp=60;do_pose=true;break;
        case IntroTailStage::Resume1620:
            if(c.globals[13]==4096){yield(p,c,0x1634,true);s.stage=IntroTailStage::Resume1638;}
            else release_plan(p,c);
            break;
        case IntroTailStage::Resume1638:
            if(c.globals[13]==4096){yield(p,c,0x164C,true);s.stage=IntroTailStage::Resume1650;}
            else release_plan(p,c);
            break;
        case IntroTailStage::Resume1650:release_plan(p,c);break;
        case IntroTailStage::Resume1784:
            effect(p,IntroTailEffectKind::GlobalWrite,0x179C,12,sub(c.globals[12],4096));
            effect(p,IntroTailEffectKind::GlobalWrite,0x17A4,106,sub(c.globals[106],4096));
            effect(p,IntroTailEffectKind::ControllerFlagsWrite,0x17A8,0,s32(c.controller_flags_9c|6));
            s.stage=IntroTailStage::Done;break;
        default:return fail(IntroTailStatus::InvalidState,error,"Unknown finite tail stage");
        }
        if(do_pose) {
            pose(p,profile,c,pose_wp,linear,write_pose_globals);
            if(reached_pause_zero&&(c.input_field65&0xF009)==0) {
                if(c.counter_q12==profile.groups_q12)end_start(p,c);
                else {effect(p,IntroTailEffectKind::CounterWrite,0x15C0,0,add(c.counter_q12,4096));
                    s.counter_q12=add(c.counter_q12,4096);s.stage=IntroTailStage::Enter58;yield(p,c,0x15C4,false);}
            }else yield(p,c,0x15C4,false);
        }
        p.ready=true;out=p;return IntroTailStatus::Ok;
    } catch(const std::exception& e){error=e.what();return IntroTailStatus::InvalidState;}
}
} //namespace hp1native
