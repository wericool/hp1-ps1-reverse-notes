#include "camera_message_response.h"
#include <algorithm>
#include <cstring>
#include <fstream>
#include <stdexcept>
#include <type_traits>

namespace hp1native { namespace {
using Status=CameraMessageResponseStatus;
std::uint32_t read32(const std::uint8_t* p) noexcept {
    return std::uint32_t(p[0])|(std::uint32_t(p[1])<<8)|(std::uint32_t(p[2])<<16)|(std::uint32_t(p[3])<<24);
}
std::int32_t sbits(std::uint32_t value) noexcept {std::int32_t out;std::memcpy(&out,&value,4);return out;}
std::int32_t add(std::int32_t a,std::int32_t b) noexcept {return sbits(std::uint32_t(a)+std::uint32_t(b));}
std::int32_t sub(std::int32_t a,std::int32_t b) noexcept {return sbits(std::uint32_t(a)-std::uint32_t(b));}
std::int32_t asr(std::int64_t value,unsigned shift) noexcept {
    const auto scale=std::int64_t{1}<<shift;
    return sbits(std::uint32_t(value/scale-((value<0&&value%scale)?1:0)));
}
std::int32_t multiply(std::int32_t a,std::int32_t b) noexcept {return asr(std::int64_t(a)*b,12);}
std::uint64_t hash(const std::uint8_t* p,std::size_t n) noexcept {
    std::uint64_t h=14695981039346656037ULL;for(std::size_t i=0;i<n;++i)h=(h^p[i])*1099511628211ULL;return h;
}
bool same_entry(const ActorScriptEntry& a,const ActorScriptEntry& b) noexcept {
    return a.script_index==b.script_index&&a.word_offset==b.word_offset&&a.dpsx_offset==b.dpsx_offset;
}
bool camera_valid(const CameraMessageResponseProfile& p,const ActorInstance& a) noexcept {
    return a.actor_id>=0&&same_entry(a.entry,p.source_site().camera.entry)&&
        a.locals.size()==15&&a.trigger_count_raw==6&&a.triggers.size()==6&&
        a.normal_defaults_initialized&&a.construction_pool==ActorInstance::ConstructionPool::Normal;
}
Status fail(Status s,std::string& error,const char* reason) {error=reason;return s;}
Status admit(const CameraMessageResponseProfile& p,const CastleHubLevelRecords& level,
    const ActorInstance& camera,std::string& error) {
    if(!p.qualified())return fail(Status::InvalidProfile,error,"camera3000 profile not qualified");
    std::uint64_t sine_hash=14695981039346656037ULL;
    for(const auto sample:p.sine) {
        const auto bits=std::uint16_t(sample);
        sine_hash=(sine_hash^std::uint8_t(bits))*1099511628211ULL;
        sine_hash=(sine_hash^std::uint8_t(bits>>8))*1099511628211ULL;
    }
    if(sine_hash!=0x52C6C7DA4062244DULL)
        return fail(Status::InvalidProfile,error,"camera3000 sine table differs from qualified source");
    if(!p.matches_source(level))return fail(Status::UnsupportedSource,error,"camera3000 own current source differs");
    if(!camera_valid(p,camera))return fail(Status::InvalidActor,error,"actual constructed own Camera entry/storage required");
    return Status::Ok;
}
bool same_pose(const ActorInstancePose& a,const ActorInstancePose& b) noexcept {
    return a.position==b.position&&a.angles_q12==b.angles_q12&&a.rotation_padding==b.rotation_padding&&
        a.position_padding==b.position_padding&&a.rotation_padding_known==b.rotation_padding_known;
}
// Admit the original snapshot before replacing it with owned post1100 work.
// These are all fields consumed by the finite callback, clearance/dynamic gates,
// and broadcast list. A matching ID alone must not hide stale caller state.
bool same_snapshot(const ActorInstance& a,const ActorInstance& b) noexcept {
    const auto& x=a.collision;const auto& y=b.collision;
    return a.actor_id==b.actor_id&&a.parent_actor_id==b.parent_actor_id&&
        a.previous_actor_id==b.previous_actor_id&&a.next_actor_id==b.next_actor_id&&
        a.entry.script_index==b.entry.script_index&&a.entry.word_offset==b.entry.word_offset&&
        a.entry.dpsx_offset==b.entry.dpsx_offset&&same_pose(a.pose,b.pose)&&same_pose(a.previous_pose,b.previous_pose)&&
        a.backup_pose.angles_q12==b.backup_pose.angles_q12&&a.backup_pose.position==b.backup_pose.position&&
        a.locals==b.locals&&a.triggers==b.triggers&&a.flags_9c==b.flags_9c&&a.flags_a0==b.flags_a0&&
        a.wait==b.wait&&a.trigger_count_raw==b.trigger_count_raw&&a.scale==b.scale&&a.model_index==b.model_index&&
        a.construction_pool==b.construction_pool&&a.normal_defaults_initialized==b.normal_defaults_initialized&&
        x.flags==y.flags&&x.floor_piece==y.floor_piece&&x.height==y.height&&x.vertical_offset==y.vertical_offset&&
        x.radius==y.radius&&x.wall_material==y.wall_material&&x.floor_height_known==y.floor_height_known&&
        x.wall_angle_known==y.wall_angle_known&&x.floor_height==y.floor_height&&x.wall_angle==y.wall_angle;
}
std::array<std::int32_t,3> direction(const CameraMessageResponseProfile& p,const ActorInstancePose& pose) noexcept {
    const auto sine=[&](std::int32_t n){return std::int32_t(p.sine[std::uint32_t(n)&4095]);};
    const auto pitch=asr(sbits(0u-std::uint32_t(pose.angles_q12[0])),12);
    const auto yaw=asr(pose.angles_q12[1],12),horizontal=sine(add(pitch,1024));
    return {{multiply(sine(yaw),horizontal),sine(pitch),multiply(sine(add(yaw,1024)),horizontal)}};
}
} //namespace

bool CameraMessageResponseProfile::matches_source(const CastleHubLevelRecords& level) const {
    if(!qualified()||hash(level.dpsx.data(),level.dpsx.size())!=source_digest_)return false;
    CameraResponseSite current;std::string error;
    return discover_camera_response_site(level,current,error)==CameraResponsePresence::Present &&
        same_entry(current.camera.entry,site_.camera.entry)&&
        same_entry(current.player.entry,site_.player.entry)&&current.player.actor_id==site_.player.actor_id&&
        same_entry(current.registration.create_site,site_.registration.create_site)&&
        same_entry(current.registration.callback,site_.registration.callback)&&
        same_entry(current.player_bind_site,site_.player_bind_site);
}

Status validate_camera_release_bindings(const CameraMessageResponseProfile& p,
    const CastleHubLevelRecords& level,const CameraServiceBindings& bindings,
    const ActorInstance& camera,const ActorInstance& player,std::string& error) {
    error.clear();const auto admitted=admit(p,level,camera,error);if(admitted!=Status::Ok)return admitted;
    const auto& site=p.source_site();
    if(&camera==&player||bindings.camera_actor_id!=camera.actor_id||bindings.player_actor_id!=player.actor_id||
       player.actor_id!=site.player.actor_id||!same_entry(player.entry,site.player.entry)||
       !player.normal_defaults_initialized||player.construction_pool!=ActorInstance::ConstructionPool::Normal||
       player.locals.size()!=site.player.local_count||player.triggers.size()!=site.player.inbox_count||
       player.trigger_count_raw!=site.player.inbox_count)
        return fail(Status::InvalidBindings,error,"actual own bound78A28 Camera and78A30 Harry required");
    const auto& c=bindings.camera_write;const auto& h=bindings.player_write;
    using Producer=CameraServiceBindings::CameraWrite::Producer;
    if(c.producer!=Producer::C6||h.producer!=Producer::C7||!c.sequence||!h.sequence||
       c.actor_id!=camera.actor_id||h.actor_id!=player.actor_id||
       !c.owner||c.owner!=h.owner||!c.generation||!h.generation||
       site.camera.c6_sites.size()!=1||!same_entry(c.source,site.camera.c6_sites.front())||
       !same_entry(h.source,site.player_bind_site))
        return fail(Status::InvalidBindings,error,"actual current own C6/C7 binding receipts required");
    return Status::Ok;
}

bool prepare_camera_message_response(const std::filesystem::path& path,const CastleHubLevelRecords& level,
    CameraMessageResponseProfile& output,std::string& error) {
    error.clear();
    try {
        CameraResponseSite site;
        if(discover_camera_response_site(level,site,error)!=CameraResponsePresence::Present)
            throw std::runtime_error(error);
        std::ifstream input(path,std::ios::binary|std::ios::ate);
        if(!input||input.tellg()!=432128)throw std::runtime_error("camera3000 original open/size");
        std::vector<std::uint8_t> bytes(432128);input.seekg(0);
        if(!input.read(reinterpret_cast<char*>(bytes.data()),std::streamsize(bytes.size()))||
           std::memcmp(bytes.data(),"PS-X EXE",8)||read32(bytes.data()+0x18)!=0x10000||read32(bytes.data()+0x1C)!=0x69000)
            throw std::runtime_error("camera3000 original read/header");
        struct Body {std::uint32_t at,size;std::uint64_t expected;};
        const Body bodies[]={
            {0x3D884,0xDC,0x64ADD181A21DD987ULL},{0x3DF44,0x2C,0x08496164FB2D0678ULL},
            {0x55E04,0x3C,0x55743F97E3585D11ULL},{0x3B8B4,0x178,0xDD10295764442F11ULL},
            {0x6C940,0x2000,0x52C6C7DA4062244DULL}
        };
        for(const auto& b:bodies)if(hash(bytes.data()+0x800+b.at-0x10000,b.size)!=b.expected)
            throw std::runtime_error("camera3000 original body/trig differs");
        const std::pair<std::uint32_t,std::uint32_t> guards[]={
            {0x6B87C,0x3DF44},{0x6B82C,0x3B8B4},{0x769A8,0x3D884},
            {0x769AC,0x3D8D8},{0x769B0,0x3D904},{0x6B770,0x41AC8},
            {0x76754,0x3C93C},{0x76758,0x3C94C},{0x7675C,0x3C95C},{0x76764,0x3C988}
        };
        for(const auto& g:guards)if(read32(bytes.data()+0x800+g.first-0x10000)!=g.second)
            throw std::runtime_error("camera3000 original dispatch differs");
        CameraMessageResponseProfile next;
        for(std::size_t i=0;i<next.sine.size();++i) {
            const auto* raw=bytes.data()+0x800+0x6C940-0x10000+i*2;
            const auto bits=std::uint16_t(raw[0])|(std::uint16_t(raw[1])<<8);
            std::memcpy(&next.sine[i],&bits,2);
        }
        next.site_=std::move(site);next.source_digest_=hash(level.dpsx.data(),level.dpsx.size());
        next.source_qualified_=true;next.ready=true;output=std::move(next);return true;
    }catch(const std::exception& e){error=e.what();return false;}
}

Status register_camera_release_message(const CameraMessageResponseProfile& p,
    const CastleHubLevelRecords& level,ActorInstance& camera,ActorEventRecipient& output,std::string& error) {
    error.clear();const auto status=admit(p,level,camera,error);if(status!=Status::Ok)return status;
    const auto& site=p.source_site();const auto slot=site.registration.slot;
    if(camera.triggers[slot]!=std::array<std::uint32_t,4>{})
        return fail(Status::AlreadyRegistered,error,"live camera3000 registration cannot be reset");
    camera.triggers[slot]={8,site.registration.message,site.registration.callback.dpsx_offset,0};camera.flags_9c|=0x100;
    output={&camera,site.category,true};return Status::Ok;
}

Status dispatch_camera_release_message(const CameraMessageResponseProfile& p,
    const CameraReleaseResponseContext& context,ActorInstance& camera,hp1_native::gameplay::Globals& globals,
    CameraReleaseCollisionState& collision,CameraMessageResponseResult& output,std::string& error) {
    error.clear();
    if(!context.level)return fail(Status::InvalidContext,error,"camera3000 level context missing");
    const auto admitted=admit(p,*context.level,camera,error);if(admitted!=Status::Ok)return admitted;
    if(!context.player)return fail(Status::InvalidBindings,error,"actual current player missing");
    const auto bound=validate_camera_release_bindings(p,*context.level,context.bindings,camera,*context.player,error);
    if(bound!=Status::Ok)return bound;
    const auto& site=p.source_site();const auto slot=site.registration.slot;
    const auto& pending=camera.triggers[slot];
    if(!(camera.flags_9c&0x08000000)||!(camera.flags_9c&0x100)||pending[0]!=8||pending[1]!=0x3000||pending[2]!=site.registration.callback.dpsx_offset)
        return fail(Status::NotRegistered,error,"actual camera3000 callback not registered/bound");
    if(camera.wait||(camera.flags_9c&0x40))return fail(Status::DispatchBlocked,error,"original wait/hold callback gate");
    if(!pending[3])return fail(Status::NoPending,error,"no actual queued camera3000");
    if(pending[3]!=1)return fail(Status::ConcurrentPendingUnsupported,error,"multiple camera3000 callbacks require full ordered scheduler");
    for(std::size_t i=0;i<camera.triggers.size();++i)
        if(i!=slot&&camera.triggers[i][0]==8&&camera.triggers[i][3])
            return fail(Status::ConcurrentPendingUnsupported,error,"other camera callback already pending");
    if(!context.events||!context.event_environment)
        return fail(Status::InvalidContext,error,"real broadcast event service/context required");
    const auto recipient=std::find_if(context.event_environment->recipients.begin(),context.event_environment->recipients.end(),
        [&](const auto& r){return r.actor==&camera;});
    if(recipient==context.event_environment->recipients.end()||!recipient->category_mask_known||recipient->category_mask_a4!=2)
        return fail(Status::InvalidContext,error,"actual camera startupA4=2 metadata required");
    const auto actual_player=std::find_if(context.event_environment->recipients.begin(),context.event_environment->recipients.end(),
        [&](const auto& r){return r.actor==context.player;});
    if(actual_player==context.event_environment->recipients.end()||
       context.player->construction_pool!=ActorInstance::ConstructionPool::Normal||!context.player->normal_defaults_initialized)
        return fail(Status::InvalidBindings,error,"actual78A30 player must belong to admitted normal event list");
    try {
        auto next=camera;auto g=globals.values;auto next_collision=collision;CameraMessageResponseResult result;
        g[24]=sbits(std::uint32_t(context.player->pose.angles_q12[1])&0xFFFFFF); //1278 opcode20/player field5
        const auto flags=std::uint32_t(g[3]);
        if(!(flags&0x01000000))g[21]=0xC00;
        if(!(flags&0x02000000))g[22]=0x666;
        if(!(flags&0x00800000))g[27]=0xCCC;
        if(!(flags&0x00400000))g[23]=0;
        if(!(flags&0x00008000)){g[56]=context.player->pose.position[0];g[57]=context.player->pose.position[2];}
        if(!(flags&0x00010000))g[25]=add(context.player->pose.position[1],g[22]);
        g[51]=0;g[52]=0;g[28]=0;next.locals[12]=0;next.locals[8]=0;
        g[2]=sbits(flags|(std::uint32_t(g[2])&0x200));
        if(!g[13])next.pose.angles_q12={{g[23],g[24],0}};
        result.post1100_globals=g;result.post1100_pose=next.pose;
        if(!(std::uint32_t(g[2])&1u)) {
            if(!context.clearance||!context.world.normal_actors||!context.world.normal_pool_complete||
               context.world.level!=context.level||context.world.normal_head!=context.event_environment->normal_head)
                return fail(Status::InvalidContext,error,"actual978 clearance provider/world missing");
            const auto& original_pool=*context.world.normal_actors;
            std::size_t normal_count=0;
            for(const auto& r:context.event_environment->recipients) {
                if(!r.actor)return fail(Status::InvalidContext,error,"null actual event actor");
                if(r.actor->construction_pool!=ActorInstance::ConstructionPool::Normal)continue;
                ++normal_count;
                const auto count=std::count_if(original_pool.begin(),original_pool.end(),
                    [&](const auto& a){return a.actor_id==r.actor->actor_id;});
                const auto at=std::find_if(original_pool.begin(),original_pool.end(),
                    [&](const auto& a){return a.actor_id==r.actor->actor_id;});
                if(count!=1||!same_snapshot(*at,*r.actor))
                    return fail(Status::InvalidContext,error,"978 original pool/event snapshots differ");
            }
            if(normal_count!=original_pool.size())
                return fail(Status::InvalidContext,error,"complete actual camera/player normal snapshots required");
            const auto& ac=camera.collision;
            if(ac.flags!=collision.flags||ac.floor_piece!=collision.floor_piece||ac.wall_material!=collision.wall_material||
               ac.floor_height_known!=collision.floor_height_known||ac.wall_angle_known!=collision.wall_angle_known||
               ac.floor_height!=collision.floor_height||ac.wall_angle!=collision.wall_angle)
                return fail(Status::InvalidContext,error,"978 input collision snapshot differs from camera");
            // Work on the source temporary camera context. The other normal
            // actors are copied unchanged; eligibility is still fully tested.
            auto pool=*context.world.normal_actors;
            auto item=std::find_if(pool.begin(),pool.end(),[&](const auto& a){return a.actor_id==next.actor_id;});
            if(item==pool.end())return fail(Status::InvalidContext,error,"camera absent from complete978 normal pool");
            *item=next;auto world=context.world;world.normal_actors=&pool;
            result.clearance_status=run_camera_release_clearance(*context.clearance,world,next,g,next_collision,result.clearance,error);
            if(result.clearance_status!=CameraReleaseClearanceStatus::Ok)
                return Status::ClearanceRefused;
            const auto& c=result.clearance;
            const std::array<std::int32_t,4> expected{{g[21],g[56],g[25],g[57]}};
            if(!c.completed||!c.pose_restored||c.camera_actor_id!=next.actor_id||
               !same_pose(c.input_pose,next.pose)||!same_pose(c.restored_pose,next.pose)||c.input_globals!=expected)
                return fail(Status::InvalidContext,error,"978 result context/pose restoration differs");
            result.clearance_executed=true;next.backup_pose=c.backup_pose;
            next.locals[9]=c.local9_after;g[21]=c.global21_after;next_collision=c.collision_after;
            next.collision.flags=c.collision_after.flags;next.collision.floor_piece=c.collision_after.floor_piece;
            next.collision.floor_height=c.collision_after.floor_height;next.collision.floor_height_known=c.collision_after.floor_height_known;
            next.collision.wall_angle=c.collision_after.wall_angle;next.collision.wall_angle_known=c.collision_after.wall_angle_known;
            next.collision.wall_material=c.collision_after.wall_material;
        }
        if(!(std::uint32_t(g[2])&0x40000)) {
            const auto dir=direction(p,next.pose);
            const auto distance=sub(g[21],0x400);
            g[18]=sub(g[56],multiply(dir[0],distance));g[19]=sub(g[25],multiply(dir[1],distance));
            g[20]=sub(g[57],multiply(dir[2],distance)); //g51 was explicitly cleared by1100
        }
        if(!g[13]) {next.pose.position={{g[18],g[19],g[20]}};next.locals[10]=0;next.locals[11]=0;result.position_applied=true;}
        g[28]=0x1000;result.broadcast={0x1E6,-1,0x80000,0x3000};
        const auto queued=enqueue_actor_event(*context.events,result.broadcast,*context.event_environment,result.broadcast_result,error);
        if(queued!=ActorEventStatus::Ok)return Status::BroadcastRefused;
        // Original cameraA4=2 cannot receive its own80000 broadcast. All
        // validation/allocation happens before the queue call. Commit cannot
        // throw; no callback is executed by the queue service.
        static_assert(std::is_nothrow_move_assignable<ActorInstance>::value,"atomic camera commit");
        static_assert(std::is_nothrow_copy_assignable<CameraMessageResponseResult>::value,"atomic result commit");
        next.triggers[slot][3]=0;result.pending_consumed=1;result.callback_completed=true;
        camera=std::move(next);globals.values=g;collision=next_collision;output=result;return Status::Ok;
    }catch(const std::bad_alloc&){return fail(Status::AllocationFailure,error,"camera3000 owned work allocation failed");}
    catch(const std::exception& e){error=e.what();return Status::InvalidContext;}
}
} //namespace hp1native
