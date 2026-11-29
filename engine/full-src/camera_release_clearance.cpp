#include "camera_release_clearance.h"
#include <algorithm>
#include <cstring>
#include <fstream>
#include <stdexcept>
#include <unordered_map>

namespace hp1native { namespace {
using Status=CameraReleaseClearanceStatus;
std::int32_t sbits(std::uint32_t v) {std::int32_t s;std::memcpy(&s,&v,4);return s;}
std::int32_t add(std::int32_t a,std::int32_t b) {return sbits(std::uint32_t(a)+std::uint32_t(b));}
std::int32_t sub(std::int32_t a,std::int32_t b) {return sbits(std::uint32_t(a)-std::uint32_t(b));}
std::int32_t asr(std::int64_t v,unsigned shift) {
    const auto scale=std::int64_t{1}<<shift;
    return sbits(std::uint32_t(v/scale-((v<0&&v%scale)?1:0)));
}
std::int32_t mulq(std::int32_t a,std::int32_t b) {return asr(std::int64_t(a)*b,12);}
std::int32_t wrap_delta(std::int32_t a,std::int32_t b) {
    auto d=(std::uint32_t(a)-std::uint32_t(b))&0xffffffu;
    if(d>0x7ff000u)d+=0xff000000u;
    return sbits(d);
}
std::uint64_t fnv(const std::uint8_t* p,std::size_t n) {
    std::uint64_t h=14695981039346656037ull;
    while(n--)h=(h^*p++)*1099511628211ull;
    return h;
}
std::uint32_t word(const std::vector<std::uint8_t>& b,std::size_t at) {
    if(at>b.size()||b.size()-at<4)throw std::runtime_error("Camera release source extent");
    return std::uint32_t(b[at])|(std::uint32_t(b[at+1])<<8)|
        (std::uint32_t(b[at+2])<<16)|(std::uint32_t(b[at+3])<<24);
}
Status fail(Status s,std::string& error,const char* text) {error=text;return s;}
bool same_entry(const ActorScriptEntry& a,const ActorScriptEntry& b) {
    return a.script_index==b.script_index&&a.word_offset==b.word_offset&&a.dpsx_offset==b.dpsx_offset;
}
bool same_pose(const ActorInstancePose& a,const ActorInstancePose& b) {
    return a.position==b.position&&a.angles_q12==b.angles_q12&&
        a.rotation_padding==b.rotation_padding&&a.position_padding==b.position_padding&&
        a.rotation_padding_known==b.rotation_padding_known;
}
Status validate(const CameraReleaseClearanceProfile& p,const CameraReleaseWorld& world,
    const ActorInstance& camera,std::string& error) {
    if(!p.qualified()||fnv(reinterpret_cast<const std::uint8_t*>(p.sine.data()),8192)!=0x52C6C7DA4062244Dull)
        return fail(Status::InvalidProfile,error,"Camera release profile/sine integrity invalid");
    if(camera.actor_id<0||!camera.normal_defaults_initialized||
       camera.construction_pool!=ActorInstance::ConstructionPool::Normal||
       !same_entry(camera.entry,p.camera_entry)||!(camera.flags_9c&0x08000000)||camera.locals.size()<=9)
        return fail(Status::InvalidCamera,error,"Qualified bound own ordinary Camera instance required");
    if(camera.flags_9c&0x00300000)
        return fail(Status::UnsupportedPhysicsFlags,error,"Camera early-floor/ceiling flags outside finite domain");
    if(camera.collision.radius<0||camera.collision.radius>4096)
        return fail(Status::InvalidContext,error,"Camera collision radius outside native query domain");
    if(!world.terrain||!world.angles||!world.angles->ready||!world.level||!world.normal_actors||
       !world.normal_pool_complete||world.normal_head<0||world.normal_actors->empty())
        return fail(Status::IncompleteNormalList,error,"Complete normal pool and terrain context required");
    if(!p.matches_source(*world.level)||!world.terrain->matches_source(*world.level))
        return fail(Status::InvalidSource,error,"Camera clearance profile/terrain current source generation differs");
    if(fnv(reinterpret_cast<const std::uint8_t*>(world.angles->values.data()),2050)!=0xA4A5A87D4BBA6CEDull)
        return fail(Status::InvalidSource,error,"Camera clearance original angle table differs");
    const auto& actors=*world.normal_actors;
    if(actors.size()>std::size_t(world.level->max_actors)||world.level->max_actors==0)
        return fail(Status::IncompleteNormalList,error,"Normal pool source capacity differs");
    std::unordered_map<std::int32_t,std::size_t> indices;
    for(std::size_t i=0;i<actors.size();++i) {
        const auto& a=actors[i];
        if(a.actor_id<0||!a.normal_defaults_initialized||
           a.construction_pool!=ActorInstance::ConstructionPool::Normal||!indices.emplace(a.actor_id,i).second)
            return fail(Status::IncompleteNormalList,error,"Normal pool actor identity/defaults invalid");
    }
    auto id=world.normal_head,previous=-1;
    std::size_t visits=0;bool found_camera=false;
    while(id!=-1) {
        const auto it=indices.find(id);
        if(it==indices.end()||++visits>actors.size())
            return fail(Status::IncompleteNormalList,error,"Normal pool link/cycle invalid");
        const auto& actor=actors[it->second];
        if(actor.previous_actor_id!=previous)
            return fail(Status::IncompleteNormalList,error,"Normal pool reciprocal links differ");
        if(id==camera.actor_id) {
            found_camera=true;
            if(!same_entry(actor.entry,camera.entry)||actor.flags_9c!=camera.flags_9c||
               actor.flags_a0!=camera.flags_a0||!same_pose(actor.pose,camera.pose)||
               !same_pose(actor.previous_pose,camera.previous_pose)||
               actor.collision.radius!=camera.collision.radius||
               actor.collision.vertical_offset!=camera.collision.vertical_offset||
               actor.collision.height!=camera.collision.height)
                return fail(Status::InvalidCamera,error,"Camera snapshot is stale relative to normal pool");
        }
        previous=id;id=actor.next_actor_id;
    }
    if(visits!=actors.size()||!found_camera)
        return fail(Status::IncompleteNormalList,error,"Normal pool is disconnected or camera absent");
    return Status::Ok;
}
Status dynamic_admission(const CameraReleaseWorld& world,const ActorInstance& camera,
    CameraReleaseQuery query,const TerrainPosition& position,std::string& error) {
    if((query==CameraReleaseQuery::FloorC0&&(camera.flags_9c&0x400))||
       (query==CameraReleaseQuery::Wall1B6&&(camera.flags_9c&0x200)))return Status::Ok;
    // Exact first candidate gates43ADC..43B6C /44B1C..44BAC. Cases passing
    // these gates require unported dynamic geometry and are never skipped.
    for(const auto& a:*world.normal_actors) {
        if(a.actor_id==camera.actor_id||!(a.flags_a0&0x20)||(!a.scale[0]&&!a.scale[2]))continue;
        const auto dx=sub(position[0],a.pose.position[0]),dz=sub(position[2],a.pose.position[2]);
        if(std::uint32_t(dx)+0x1000u>=0x2001u||dz>4096||dz<-4096)continue;
        if(a.model_index<0||std::size_t(a.model_index)>=world.level->models.size())
            return fail(Status::InvalidContext,error,"Eligible dynamic actor lacks original model");
        const auto& header=world.level->models[std::size_t(a.model_index)].raw_header;
        const auto u16=[&](unsigned at) {return unsigned(header[at])|(unsigned(header[at+1])<<8);};
        if(u16(0x5C)+u16(0x5E)+u16(0x60)==0)continue;
        return fail(Status::UnsupportedDynamicCandidate,error,"Original query requires dynamic actor collision");
    }
    return Status::Ok;
}
std::array<std::int32_t,3> direction(const CameraReleaseClearanceProfile& p,const ActorInstancePose& pose) {
    const auto sine=[&](std::int32_t n) {return std::int32_t(p.sine[std::uint32_t(n)&4095u]);};
    const auto pitch=asr(sbits(0u-std::uint32_t(pose.angles_q12[0])),12);
    const auto yaw=asr(pose.angles_q12[1],12);
    const auto horizontal=sine(add(pitch,1024));
    return {{mulq(sine(yaw),horizontal),sine(pitch),mulq(sine(add(yaw,1024)),horizontal)}};
}
} //namespace

bool CameraReleaseClearanceProfile::matches_source(const CastleHubLevelRecords& level) const {
    if(!qualified()||fnv(level.dpsx.data(),level.dpsx.size())!=source_digest_)return false;
    CameraProgramSite current;std::string error;
    return discover_camera_program_site(level,current,error)==CameraProgramPresence::Present &&
        current.identity==CameraProgramIdentity::Camera &&
        same_entry(current.entry,source_site_.entry) && same_entry(camera_entry,current.entry) &&
        current.payload==source_site_.payload && current.metadata_dpsx==source_site_.metadata_dpsx;
}

bool prepare_camera_release_clearance(const std::filesystem::path& path,
    const CastleHubLevelRecords& level,CameraReleaseClearanceProfile& output,std::string& error) {
    error.clear();
    try {
        std::ifstream input(path,std::ios::binary|std::ios::ate);
        if(!input||input.tellg()!=432128)throw std::runtime_error("Camera release original executable size/open");
        std::vector<std::uint8_t> exe(432128);input.seekg(0);
        if(!input.read(reinterpret_cast<char*>(exe.data()),std::streamsize(exe.size()))||
           std::memcmp(exe.data(),"PS-X EXE",8))throw std::runtime_error("Camera release executable read/header");
        struct Body {std::uint32_t pc,bytes;std::uint64_t hash;};
        const Body bodies[]={
            {0x36EC4,0xE0,0x773E3904C3B67BD6ull},{0x3B624,0x68,0xFB98A3AC19BCCD45ull},
            {0x39934,0xEC,0x009550D20377E525ull},{0x42CC8,0x808,0xCF3F77E46FB6E5D3ull},
            {0x434D0,0x5A8,0x7240356D88E0D850ull},{0x443A8,0x710,0x40334792BA1D8A00ull},
            {0x44068,0x340,0x749AC548C1600CCCull},{0x43A78,0x130,0xB7031D37D8774311ull},
            {0x44AB8,0x108,0xAB53987069E7676Eull},{0x3D884,0xDC,0x64ADD181A21DD987ull},
            {0x3CD2C,0x24,0x62A56324DF5E4DBCull},{0x3CD78,0x18,0x877CD8F16E6286ACull},
            {0x37B04,0x30,0x67369F7955660D2Full},{0x40E44,0x38,0xF8FD7EBD2AEF4D57ull},
            {0x55E04,0x3C,0x55743F97E3585D11ull}};
        for(const auto& b:bodies) {
            const auto at=b.pc-0x10000+0x800;
            if(at>exe.size()||b.bytes>exe.size()-at||fnv(exe.data()+at,b.bytes)!=b.hash)
                throw std::runtime_error("Original camera clearance handler changed");
        }
        const std::pair<std::uint32_t,std::uint32_t> dispatch[]={
            {0x6B198,0x3B658},{0x6B19C,0x3B624},{0x6B2D8,0x39934},{0x6B6B0,0x399C4},
            {0x6B6E8,0x40E44},{0x6B50C,0x3F8DC},{0x6B124,0x3ECF0},{0x6B2C4,0x3ED54}};
        for(const auto& d:dispatch)
            if(word(exe,d.first-0x10000+0x800)!=d.second)
                throw std::runtime_error("Original camera clearance dispatch changed");
        CameraProgramSite site;
        const auto presence=discover_camera_program_site(level,site,error);
        if(presence!=CameraProgramPresence::Present)
            throw std::runtime_error(presence==CameraProgramPresence::Absent?
                "Camera clearance program absent":error);
        if(site.identity!=CameraProgramIdentity::Camera)
            throw std::runtime_error("Camera clearance unsupported camera variant");
        const auto& script=level.scripts.at(site.entry.script_index);
        if(fnv(level.dpsx.data()+site.payload+0x978,0x110)!=0x12468E2DDDF7E060ull ||
           fnv(level.dpsx.data()+site.payload+0x1100,0x178)!=0x252D8EFDC041EE49ull ||
           script.words[0x978/4]!=0x71 || script.words[0xA84/4]!=0xB2)
            throw std::runtime_error("Camera clearance own helper/caller differs");
        if(fnv(exe.data()+0x6FE14-0x10000+0x800,2050)!=0xA4A5A87D4BBA6CEDull)
            throw std::runtime_error("Camera clearance original angle table changed");
        CameraReleaseClearanceProfile p;p.camera_entry=site.entry;
        p.source_site_=std::move(site);
        p.source_digest_=fnv(level.dpsx.data(),level.dpsx.size());
        p.source_qualified_=true;
        for(unsigned i=0;i<4096;++i) {
            const auto at=0x6C940-0x10000+0x800+i*2;
            const auto bits=std::uint16_t(std::uint16_t(exe[at])|(std::uint16_t(exe[at+1])<<8));
            std::memcpy(&p.sine[i],&bits,2);
            if(p.sine[i]<-4096||p.sine[i]>4096)throw std::runtime_error("Camera release sine range");
        }
        if(fnv(reinterpret_cast<const std::uint8_t*>(p.sine.data()),8192)!=0x52C6C7DA4062244Dull)
            throw std::runtime_error("Camera release original sine table changed");
        p.ready=true;output=p;return true;
    } catch(const std::exception& e) {error=e.what();return false;}
}

CameraReleaseClearanceStatus query_camera_release_contacts(const CameraReleaseClearanceProfile& p,
    const CameraReleaseWorld& world,const ActorInstance& camera,CameraReleaseQuery query,
    const CameraReleaseQueryState& input,CameraReleaseQueryState& output,
    CameraReleaseQueryEvidence& evidence,std::string& error) {
    error.clear();
    auto status=validate(p,world,camera,error);if(status!=Status::Ok)return status;
    if(query!=CameraReleaseQuery::FloorC0&&query!=CameraReleaseQuery::Wall1B6)
        return fail(Status::InvalidContext,error,"Unknown camera release query");
    status=dynamic_admission(world,camera,query,input.pose.position,error);
    if(status!=Status::Ok)return status;
    auto out=input;CameraReleaseQueryEvidence proof;proof.query=query;
    proof.original_handler=query==CameraReleaseQuery::FloorC0?0x39934:0x399C4;
    proof.dynamic_gates_checked=true;
    TerrainError te;
    if(query==CameraReleaseQuery::FloorC0) {
        TerrainVerticalContacts contacts;
        const auto flags=camera.flags_9c&~0x40000u; // source3995C/39960
        const TerrainVerticalQuery q{out.pose.position,flags,1024};
        if(query_terrain_vertical(*world.terrain,q,contacts,&te)!=TerrainStatus::Ok)
            return fail(Status::TerrainRefusal,error,"Original static C0 terrain query refused");
        TerrainContact chosen;
        if(contacts.floor_below_probe.found)chosen=contacts.floor_below_probe;
        else if(contacts.floor_above_probe.found)chosen=contacts.floor_above_probe;
        if(chosen.found) {
            out.collision.floor_height_known=true;
            out.collision.floor_height=chosen.height;out.collision.floor_surface=chosen.surface;
            out.collision.floor_piece=static_cast<std::int16_t>(chosen.piece);
            out.collision.floor_face=static_cast<std::int16_t>(chosen.face);
            out.collision.flags=std::uint16_t((out.collision.flags&~2u)|1u);
        } else if(!(camera.flags_a0&0x100))out.collision.floor_surface=14;
        // 432C4 checks the exact raw signed byte, also after selection.
        if(out.collision.floor_surface==14) {
            out.collision.floor_height_known=true;
            out.collision.floor_height=-65536;
            out.collision.flags=std::uint16_t(out.collision.flags&~3u);
        }
        out.collision.floor_auxiliary_surface=chosen.found?chosen.surface:14;
        out.collision.floor_auxiliary_height=chosen.found&&chosen.surface!=14?chosen.height:-65536;
        // Every surviving dynamic candidate already refused before this query.
        out.collision.floor_dynamic_auxiliary_height=-65536;
        out.collision.floor_dynamic_auxiliary_surface=14;
        proof.tested_pieces=contacts.tested_pieces;proof.tested_faces=contacts.tested_faces;
    } else {
        TerrainWallContacts contacts;
        const TerrainWallQuery q{camera.previous_pose.position,out.pose.position,camera.collision.radius,
            camera.collision.vertical_offset,camera.flags_9c,camera.flags_a0};
        if(query_terrain_walls(*world.terrain,q,contacts,&te)!=TerrainStatus::Ok)
            return fail(Status::TerrainRefusal,error,"Original static1B6 terrain query refused");
        proof.wall_contacts=static_cast<std::uint32_t>(contacts.contacts.size());
        out.collision.wall_angle_known=true;
        if(!contacts.contacts.empty()) {
            std::int32_t angle=0;
            if(!source_atan2(*world.angles,contacts.correction_sum[0],contacts.correction_sum[2],angle))
                return fail(Status::ArithmeticFailure,error,"Original wall angle refused");
            out.collision.wall_angle=static_cast<std::int16_t>(-angle);
            const auto dominant=contacts.dominant_contact;
            if(dominant<0||std::size_t(dominant)>=contacts.contacts.size())
                return fail(Status::TerrainRefusal,error,"Native wall material selection invalid");
            out.collision.wall_material=contacts.contacts[std::size_t(dominant)].surface;
            out.collision.flags=std::uint16_t(out.collision.flags|4u);
            for(unsigned axis: {0u,2u})out.pose.position[axis]=add(out.pose.position[axis],contacts.average_correction[axis]);
        } else {out.collision.wall_angle=-1;out.collision.wall_material=14;}
        proof.tested_pieces=contacts.tested_pieces;proof.tested_faces=contacts.tested_faces;
    }
    proof.static_query_executed=true;output=out;evidence=proof;return Status::Ok;
}

CameraReleaseClearanceStatus run_camera_release_clearance(const CameraReleaseClearanceProfile& p,
    const CameraReleaseWorld& world,const ActorInstance& camera,
    const std::array<std::int32_t,256>& globals,const CameraReleaseCollisionState& collision,
    CameraReleaseClearanceResult& output,std::string& error) {
    error.clear();auto status=validate(p,world,camera,error);if(status!=Status::Ok)return status;
    if(globals[21]<0||globals[21]>65536)
        return fail(Status::InvalidContext,error,"Camera distance outside finite clearance domain");
    CameraReleaseClearanceResult out;out.camera_actor_id=camera.actor_id;out.input_pose=camera.pose;
    out.restored_pose=camera.pose;out.backup_pose={camera.pose.angles_q12,camera.pose.position};
    out.input_globals={{globals[21],globals[56],globals[25],globals[57]}};
    const auto dir=direction(p,camera.pose);
    const TerrainPosition focus{{globals[56],globals[25],globals[57]}};
    const auto limit=sub(globals[21],1024);
    CameraReleaseQueryState state{camera.pose,collision};std::int32_t distance=0;
    for(;;) {
        if(out.sample_count>=max_camera_release_samples)
            return fail(Status::IterationLimit,error,"Finite camera clearance watchdog");
        auto& sample=out.samples[out.sample_count++];sample.distance=distance;
        for(unsigned axis=0;axis<3;++axis)state.pose.position[axis]=sub(focus[axis],mulq(dir[axis],distance));
        sample.candidate=state.pose;CameraReleaseQueryEvidence proof;
        CameraReleaseQueryState updated;
        status=query_camera_release_contacts(p,world,camera,CameraReleaseQuery::FloorC0,state,updated,proof,error);
        if(status!=Status::Ok)return status;
        state=updated;++out.floor_queries;sample.floor_surface=state.collision.floor_surface;
        if((state.collision.floor_surface&15u)==14u) {distance=sub(distance,409);break;} //9E4..9F0
        status=query_camera_release_contacts(p,world,camera,CameraReleaseQuery::Wall1B6,state,updated,proof,error);
        if(status!=Status::Ok)return status;
        state=updated;++out.wall_queries;sample.wall_query_executed=true;
        sample.wall_angle=state.collision.wall_angle;
        if(state.collision.wall_angle!=-1) {
            const auto opposed=sub(0x800000,std::int32_t(state.collision.wall_angle)*4096);
            auto delta=wrap_delta(opposed,sbits(std::uint32_t(state.pose.angles_q12[1])&0xffffffu));
            if(delta<0)delta=sbits(0u-std::uint32_t(delta));
            if(delta>0x600000) {sample.stopped_by_wall=true;break;}
        }
        distance=std::min(add(distance,409),limit);
        if(distance>=limit)break;
    }
    out.local9_after=distance;out.global21_after=add(distance,1024);
    out.collision_after=state.collision;out.pose_restored=true;out.completed=true;
    output=out;return Status::Ok;
}
} //namespace hp1native
