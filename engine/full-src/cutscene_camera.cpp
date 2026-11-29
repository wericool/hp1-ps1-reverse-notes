#include "cutscene_camera.h"
#include <algorithm>
#include <fstream>
#include <limits>
#include <stdexcept>

namespace hp1native {
namespace {
std::uint32_t u32(const std::uint8_t* p) {
    return std::uint32_t(p[0])|(std::uint32_t(p[1])<<8)|(std::uint32_t(p[2])<<16)|(std::uint32_t(p[3])<<24);
}
std::int32_t s32(std::uint32_t value) {
    return value<=0x7fffffffu?static_cast<std::int32_t>(value):-1-static_cast<std::int32_t>(0xffffffffu-value);
}
std::int32_t add(std::int32_t a,std::int32_t b) {return s32(std::uint32_t(a)+std::uint32_t(b));}
std::int32_t sub(std::int32_t a,std::int32_t b) {return s32(std::uint32_t(a)-std::uint32_t(b));}
std::int64_t floor_shift(std::int64_t value,unsigned bits) {
    const std::int64_t divisor=std::int64_t(1)<<bits;
    return value/divisor-((value<0&&value%divisor)?1:0);
}
std::int32_t qmul(std::int32_t a,std::int32_t b) {
    return s32(static_cast<std::uint32_t>(floor_shift(std::int64_t(a)*b,12)));
}
std::int32_t angle_delta(std::int32_t target,std::int32_t start) {
    const auto bits=(std::uint32_t(target)-std::uint32_t(start))&0xffffffu;
    return s32(bits>0x7ff000u?bits-0x1000000u:bits);
}
std::uint64_t fingerprint(const std::uint8_t* p,std::size_t size) {
    std::uint64_t h=14695981039346656037ull;
    for(std::size_t i=0;i<size;++i) {h^=p[i];h*=1099511628211ull;}
    return h;
}
bool same_entry(const ActorScriptEntry& a,const ActorScriptEntry& b) {
    return a.script_index==b.script_index&&a.word_offset==b.word_offset&&a.dpsx_offset==b.dpsx_offset;
}
IntroCameraStatus fail(IntroCameraStatus s,std::string& error,const char* text) {error=text;return s;}
bool usable(const CastleIntroCameraProfile& p) {
    return p.ready&&p.child_entry.script_index==44&&p.child_entry.word_offset==0x11f0/4&&
        p.child_entry.dpsx_offset==0x8dc8c&&p.camera_entry.script_index==53&&p.camera_entry.word_offset==0x13d0/4&&
        p.camera_entry.dpsx_offset==0x92cd0&&
        p.first_waypoint==56&&p.next_waypoint==57&&p.last_waypoint==60&&
        p.duration_raw==0x7000&&p.frame_duration_q12==210*4096&&p.phase_step==304&&p.path_group_count==2&&
        p.start_position==std::array<std::int32_t,3>{94483,1939,8663}&&
        p.position_delta==std::array<std::int32_t,3>{5841,118,5159}&&
        p.start_angles_q12==std::array<std::int32_t,3>{4060*4096,405*4096,0}&&
        p.angle_delta_q12==std::array<std::int32_t,3>{-14*4096,-387*4096,0};
}
bool child_valid(const CastleIntroCameraProfile& p,const ActorInstance& child) {
    return child.actor_id>=0&&same_entry(child.entry,p.child_entry)&&child.normal_defaults_initialized&&
        child.locals.size()==46&&child.locals[0]==0x10000&&
        child.waypoints.first==p.first_waypoint&&child.waypoints.last==p.last_waypoint;
}
bool camera_valid(const CastleIntroCameraProfile& p,const ActorInstance& camera,const CameraServiceBindings& b) {
    return b.root_actor_id>=0&&b.camera_actor_id>=0&&b.root_actor_id!=b.camera_actor_id&&
        camera.actor_id==b.camera_actor_id&&same_entry(camera.entry,p.camera_entry)&&
        camera.normal_defaults_initialized&&(camera.flags_9c&0x08000000u)!=0;
}
bool other_supported(const IntroCameraOtherPlayer& o) {
    // OriginalF58: null ->return, A4==16 ->return. With A4!=16 the first
    // capturedX/Z comparisons are true and the original yaw-adjust path runs.
    return o.observed&&(o.actor_id==-1||(o.actor_id>=0&&o.mask_a4==16));
}
bool same_service(const IntroCameraPreludeService& a,const IntroCameraPreludeService& b) {
    return a.opcode==b.opcode&&a.source_byte==b.source_byte&&a.original_handler==b.original_handler&&
        a.target_actor_id==b.target_actor_id&&a.mask==b.mask&&a.message==b.message;
}
bool count_path_groups(const CastleHubLevelRecords& level,std::int32_t& groups) {
    // Exact first-path1A8 traversal. Positive values and negative flagged10000
    // waypoints remain in the current group; unflagged negative records finish
    // it.74 advances, wrapping the last node to first; DF/E0 preserve the caller.
    unsigned current=56,steps=0;groups=0;
    do {
        ++groups;
        for(;;) {
            if(current<56||current>60||++steps>16)return false;
            const auto& wp=level.waypoints[current];const auto flags=u32(wp.raw.data()+28);
            if(flags>=0x3E8000u||(flags&0x2000u))return false; //not this qualified path
            if(!(wp.value>0||(flags&0x10000u)))break;
            if(wp.next_index<0)return false; //source validation branch outside this data
            current=static_cast<unsigned>(wp.next_index);
        }
        const auto next=level.waypoints[current].next_index;
        current=next<0?56u:static_cast<unsigned>(next);
    }while(current!=56&&groups<5);
    return current==56&&groups==2;
}
struct CodeSlice {std::uint32_t pc,size;std::uint64_t fingerprint;};
constexpr CodeSlice source_slices[]={
    {0x36F30,0x48,0x737634D43C96470Cull},{0x37B04,0x30,0x67369F7955660D2Full},
    {0x3B858,0x3C,0x0B068F84251D4583ull},{0x3E1C8,0x64,0xCD0377CFBA6C25F0ull},
    {0x55E04,0x58,0xAB8EF2B67512472Eull},{0x3DDA0,0x44,0xE439E399F0FEDA8Eull},
    {0x37AC0,0x20,0xE3F90D6304BB7768ull},{0x3CB98,0xF0,0x1720D925132B6B10ull},
    {0x3D600,0x14,0x910595BC21D6A4A8ull},{0x3D704,0x14,0x2A0004929BB645ECull},
    {0x3C7B8,0x10,0xD2B37CCE8ACFA6FDull},{0x3C604,0x14,0xF5339A5F411D20A1ull},
    {0x41A24,0xA4,0x5DBD58A9508C065Cull},{0x41AC8,0xF4,0x4EA1CD37C8882103ull},
    {0x41C90,0xFC,0xF0BC1A2CB4AF486Eull},
    {0x3C560,0x6C,0x97E0EBDC97B37DBAull},{0x3C8DC,0x14,0x613C497FE9904096ull},
    {0x3A5DC,0x2C,0x07E1D53928AD7CDEull},{0x39A78,0x18,0x5CF2EEB8E57ADCA1ull}
};
struct CodeWord {std::uint32_t pc,word;};
constexpr CodeWord dispatch_words[]={
    {0x6B90C,0x3E7D4},{0x6B104,0x55E04},{0x6B108,0x3E1C8},
    {0x6B11C,0x3B858},{0x6B6E4,0x40E0C},{0x6B770,0x41AC8},
    {0x6B7A8,0x41C90},{0x6B76C,0x41A24},{0x6B438,0x37AC0},
    {0x7695C,0x3D600},{0x76974,0x3D704},{0x769B8,0x3D98C},
    {0x76490,0x3C59C},{0x76494,0x3C5A4},{0x76498,0x3C5AC},
    {0x7649C,0x3C5B4},{0x764A0,0x3C5BC},{0x764A4,0x3C5C4}
};
}

bool prepare_castle_intro_camera(const std::filesystem::path& path,const CastleHubLevelRecords& level,
    CastleIntroCameraProfile& out,std::string& error) {
    error.clear();
    try {
        std::ifstream file(path,std::ios::binary|std::ios::ate);
        if(!file||file.tellg()!=432128) throw std::runtime_error("Original EU executable size/open");
        std::vector<std::uint8_t> bytes(432128);file.seekg(0);
        if(!file.read(reinterpret_cast<char*>(bytes.data()),static_cast<std::streamsize>(bytes.size())))
            throw std::runtime_error("Original EU executable read");
        const char magic[]="PS-X EXE";
        if(!std::equal(magic,magic+8,bytes.begin())||u32(bytes.data()+0x18)!=0x10000)
            throw std::runtime_error("Original EU executable header");
        for(const auto& s:source_slices) {
            const auto offset=2048u+s.pc-0x10000u;
            if(offset>bytes.size()||s.size>bytes.size()-offset||fingerprint(bytes.data()+offset,s.size)!=s.fingerprint)
                throw std::runtime_error("Original camera/ASL source slice changed");
        }
        for(const auto& s:dispatch_words) {
            const auto offset=2048u+s.pc-0x10000u;
            if(offset>bytes.size()||bytes.size()-offset<4||u32(bytes.data()+offset)!=s.word)
                throw std::runtime_error("Original camera/ASL dispatcher changed");
        }
        if(level.scripts.size()!=64||level.waypoints.size()!=293||level.actors.size()!=120)
            throw std::runtime_error("Unsupported native scene");
        const auto& script=level.scripts[44];
        if(script.payload.offset!=0x8ca9c||script.payload.size!=0x17ac||script.words.size()!=0x17ac/4||
           script.payload.offset>level.dpsx.size()||script.payload.size>level.dpsx.size()-script.payload.offset||
           fingerprint(level.dpsx.data()+script.payload.offset,script.payload.size)!=0xe9d4b0d2db1ef518ull)
            throw std::runtime_error("Original script44 extent/bytes changed");
        for(std::size_t i=0;i<script.words.size();++i)
            if(script.words[i]!=u32(level.dpsx.data()+script.payload.offset+i*4))
                throw std::runtime_error("Original script44 parsed words changed");
        std::array<std::uint8_t,180> wpbytes{};
        for(unsigned i=0;i<5;++i) {
            const auto& wp=level.waypoints[56+i];
            if(wp.offset!=0xc4c8c+36*i||wp.next_index!=(i==4?-1:std::int32_t(57+i))||
                wp.previous_index!=(i?std::int32_t(55+i):-1))
                throw std::runtime_error("Original intro waypoint chain changed");
            std::copy(wp.raw.begin(),wp.raw.end(),wpbytes.begin()+36*i);
            if(wp.value!=s32(u32(wp.raw.data()+32))) throw std::runtime_error("Original waypoint duration changed");
            for(unsigned n=0;n<3;++n) {
                const auto raw=std::uint16_t(wp.raw[8+2*n])|(std::uint16_t(wp.raw[9+2*n])<<8);
                if(wp.pose.rotation[n]!=raw||wp.pose.position[n]!=s32(u32(wp.raw.data()+16+4*n)))
                    throw std::runtime_error("Original waypoint parsed pose changed");
            }
        }
        if(fingerprint(wpbytes.data(),wpbytes.size())!=0x94fac45e53a11f6full)
            throw std::runtime_error("Original intro waypoint data changed");
        CastleIntroCameraProfile p;
        if(resolve_actor_script_entry(level,0x8dc8c,p.child_entry)!=ActorInstantiationStatus::Ok||
           resolve_actor_script_entry(level,0x92cd0,p.camera_entry)!=ActorInstantiationStatus::Ok)
            throw std::runtime_error("Original child/camera source entry changed");
        p.duration_raw=level.waypoints[56].value;
        p.frame_duration_q12=s32(std::uint32_t(qmul(p.duration_raw,0x1e000))&0xfffff000u);
        if(p.frame_duration_q12<=0) throw std::runtime_error("Unsupported nonpositive first duration");
        // Original4C SLL8/DIV/SLL4.304, not a high precision65536/210 step.
        p.phase_step=s32(std::uint32_t(0x01000000/p.frame_duration_q12)<<4);
        if(!count_path_groups(level,p.path_group_count))throw std::runtime_error("Original first path groups differ");
        for(unsigned n=0;n<3;++n) {
            p.start_position[n]=level.waypoints[56].pose.position[n];
            p.position_delta[n]=sub(level.waypoints[57].pose.position[n],p.start_position[n]);
            p.start_angles_q12[n]=std::int32_t(level.waypoints[56].pose.rotation[n])*4096;
            p.angle_delta_q12[n]=angle_delta(std::int32_t(level.waypoints[57].pose.rotation[n])*4096,p.start_angles_q12[n]);
        }
        p.ready=true;
        if(!usable(p)) throw std::runtime_error("First source segment differs");
        out=p;return true;
    } catch(const std::exception& e) {error=e.what();return false;}
}

IntroCameraStatus plan_castle_intro_camera_prelude(const CastleIntroCameraProfile& p,
    const ActorInstance& child,const ActorInstance& camera,const CameraServiceBindings& b,
    const IntroCameraPreludeContext& context,IntroCameraPreludePlan& out,std::string& error) {
    error.clear();
    if(!usable(p)) return fail(IntroCameraStatus::InvalidProfile,error,"Intro source profile");
    if(!child_valid(p,child)||child.waypoints.current!=56||child.actor_id==camera.actor_id)
        return fail(IntroCameraStatus::InvalidChild,error,"Actual script44 first child/path/parameter");
    if(!camera_valid(p,camera,b)) return fail(IntroCameraStatus::MissingCameraBinding,error,"Actual Camera C6 binding");
    if(!context.globals_ready||!context.controller_floor_known||!child.collision.floor_height_known||
       child.collision.floor_height!=context.controller_floor||!context.other_player.observed)
        return fail(IntroCameraStatus::MissingPreludeContext,error,"Actual globals/controller floor/OtherPlayer observation");
    if(!other_supported(context.other_player))
        return fail(IntroCameraStatus::UnsupportedPlayerAdjustment,error,"SourceF58 OtherPlayer adjustment outside first subset");
    IntroCameraPreludePlan plan;plan.child_actor_id=child.actor_id;plan.root_actor_id=b.root_actor_id;
    plan.camera_actor_id=b.camera_actor_id;plan.controller_floor=context.controller_floor;
    plan.modal_lock_counter=context.modal_lock_counter+1u;plan.other_player=context.other_player;
    plan.services[0]={0x1E6,0x1208,0x41AC8,-1,64,0x44E000};
    plan.services[1]={0x1F4,0x1328,0x41C90,-1,0,0xA59000};plan.service_count=2;
    if(context.globals[43]==0) {
        plan.services[2]={0x1E5,0xC30,0x41A24,b.root_actor_id,0,0x2000};plan.service_count=3;
    }
    // Final values of original scalar writes; the repeated g6=0 is idempotent.
    plan.global_writes={{{0x1B8,39,p.path_group_count*4096},{0x1278,13,add(context.globals[13],4096)},
        {0x12AC,12,add(context.globals[12],4096)},
        {0x12E8,59,0},{0x12F0,63,0},{0xC38,6,0},{0xC40,38,0},
        {0x6F0,18,p.start_position[0]},{0x6F0,19,p.start_position[1]},{0x6F0,20,p.start_position[2]}}};
    plan.global_write_count=10;plan.ready=true;out=plan;return IntroCameraStatus::Ok;
}

IntroCameraStatus begin_castle_intro_camera(const CastleIntroCameraProfile& p,
    const ActorInstance& child,const ActorInstance& camera,const CameraServiceBindings& b,
    const IntroCameraPreludePlan& plan,const IntroCameraPreludeApplied& applied,
    CastleIntroCameraState& out,std::string& error) {
    error.clear();
    if(!usable(p)) return fail(IntroCameraStatus::InvalidProfile,error,"Intro source profile");
    if(!child_valid(p,child)||child.waypoints.current!=57||child.actor_id!=plan.child_actor_id)
        return fail(IntroCameraStatus::InvalidChild,error,"Actual child after9C0");
    if(!camera_valid(p,camera,b)||plan.camera_actor_id!=b.camera_actor_id||plan.root_actor_id!=b.root_actor_id)
        return fail(IntroCameraStatus::MissingCameraBinding,error,"Actual Camera C6 binding changed");
    if(!plan.ready||plan.service_count<2||plan.service_count>3||plan.global_write_count!=10||
       plan.counter_q12!=4096||plan.controller_mask_a4!=0x200000||plan.prepared_waypoint!=57||
       !other_supported(plan.other_player))
        return fail(IntroCameraStatus::ChangedPrelude,error,"Source prelude plan changed");
    const IntroCameraPreludeService expected[]={{0x1E6,0x1208,0x41AC8,-1,64,0x44E000},
        {0x1F4,0x1328,0x41C90,-1,0,0xA59000},{0x1E5,0xC30,0x41A24,b.root_actor_id,0,0x2000}};
    if(plan.service_count!=(applied.globals[43]==0?3u:2u))
        return fail(IntroCameraStatus::ChangedPrelude,error,"Original conditional root service changed");
    if(applied.service_count!=plan.service_count)
        return fail(IntroCameraStatus::PendingPrelude,error,"Source native services not all applied");
    for(unsigned i=0;i<plan.service_count;++i) {
        if(!same_service(plan.services[i],expected[i]))
            return fail(IntroCameraStatus::ChangedPrelude,error,"Source service request changed");
        if(!applied.services[i].applied||!same_service(applied.services[i].request,plan.services[i]))
            return fail(IntroCameraStatus::PendingPrelude,error,"Actual native service result missing/changed");
    }
    if(applied.child_actor_id!=child.actor_id||applied.controller_floor!=plan.controller_floor||
       child.pose.position[1]!=plan.controller_floor||applied.counter_q12!=4096||
       applied.controller_mask_a4!=0x200000||!applied.actor_property_dirty||
       applied.modal_lock_counter!=plan.modal_lock_counter)
        return fail(IntroCameraStatus::PendingPrelude,error,"Actual native prelude writes missing");
    const unsigned indices[]={39,13,12,59,63,6,38,18,19,20};
    const unsigned sources[]={0x1B8,0x1278,0x12AC,0x12E8,0x12F0,0xC38,0xC40,0x6F0,0x6F0,0x6F0};
    const std::int32_t values[]={p.path_group_count*4096,plan.global_writes[1].value,plan.global_writes[2].value,0,0,0,0,
        p.start_position[0],p.start_position[1],p.start_position[2]};
    for(unsigned i=0;i<plan.global_write_count;++i) {
        if(plan.global_writes[i].global_index!=indices[i]||plan.global_writes[i].source_byte!=sources[i]||
           plan.global_writes[i].value!=values[i])
            return fail(IntroCameraStatus::ChangedPrelude,error,"Source global write changed");
        if(applied.globals[indices[i]]!=plan.global_writes[i].value)
            return fail(IntroCameraStatus::PendingPrelude,error,"Actual source global value missing");
    }
    CastleIntroCameraState state;state.ready=true;state.child_actor_id=child.actor_id;
    state.camera_actor_id=b.camera_actor_id;state.other_player=plan.other_player;
    out=state;return IntroCameraStatus::Ok;
}

IntroCameraStatus tick_castle_intro_camera(const CastleIntroCameraProfile& p,
    const ActorInstance& camera,const CameraServiceBindings& b,const IntroCameraTickContext& context,
    CastleIntroCameraState& state,IntroCameraPoseAction& out,std::string& error) {
    error.clear();
    if(!usable(p)) return fail(IntroCameraStatus::InvalidProfile,error,"Intro source profile");
    if(!state.ready||state.child_actor_id<0||state.completed_samples>215||
       state.phase!=state.completed_samples*std::uint32_t(p.phase_step))
        return fail(IntroCameraStatus::InvalidState,error,"First source segment controller state");
    if(!camera_valid(p,camera,b)||state.camera_actor_id!=b.camera_actor_id)
        return fail(IntroCameraStatus::MissingCameraBinding,error,"Camera source binding changed");
    if(context.counter_q12!=4096)
        return fail(IntroCameraStatus::UnsupportedCounterChange,error,"Original path-seek counter changed");
    if(!other_supported(context.other_player)||context.other_player.actor_id!=state.other_player.actor_id)
        return fail(IntroCameraStatus::UnsupportedPlayerAdjustment,error,"Actual OtherPlayer sourceF58 branch changed");
    IntroCameraPoseAction action;action.child_actor_id=state.child_actor_id;action.camera_actor_id=state.camera_actor_id;
    action.sample=state.completed_samples+1;action.phase=state.phase+std::uint32_t(p.phase_step);
    if(action.phase>=0x10000u) {
        action.status=IntroCameraStatus::NextSegmentBoundary;action.next_waypoint=57;
        state.at_next_segment=true;out=action;return action.status;
    }
    if(state.at_next_segment) return fail(IntroCameraStatus::InvalidState,error,"Past next source segment boundary");
    for(unsigned n=0;n<3;++n) {
        action.position[n]=add(p.start_position[n],static_cast<std::int32_t>(floor_shift(qmul(p.position_delta[n],static_cast<std::int32_t>(action.phase)),4)));
        action.angles_q12[n]=add(p.start_angles_q12[n],static_cast<std::int32_t>(floor_shift(qmul(p.angle_delta_q12[n],static_cast<std::int32_t>(action.phase)),4)));
    }
    action.position[1]=add(action.position[1],context.vertical_offset);action.pose_valid=true;
    ++state.completed_samples;state.phase=action.phase;out=action;return IntroCameraStatus::Ok;
}
} //namespace hp1native
