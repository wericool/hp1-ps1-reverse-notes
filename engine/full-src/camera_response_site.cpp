#include "camera_message_response.h"
#include <cstring>
namespace hp1native { namespace {
std::int32_t signed_word(std::uint32_t bits) {std::int32_t value;std::memcpy(&value,&bits,4);return value;}
}
CameraResponsePresence discover_camera_response_site(const CastleHubLevelRecords& level,
    CameraResponseSite& output,std::string& error) {
    using P=CameraResponsePresence;error.clear();
    const auto fail=[&](P status,const char* reason){error=reason;return status;};
    CameraResponseSite site;
    const auto presence=discover_camera_program_site(level,site.camera,error);
    if(presence!=CameraProgramPresence::Present) {
        if(presence==CameraProgramPresence::Absent)return fail(P::Absent,"camera3000 program absent");
        if(presence==CameraProgramPresence::Ambiguous)return P::Ambiguous;
        return presence==CameraProgramPresence::InvalidLevel?P::InvalidLevel:P::UnsupportedProgram;
    }
    if(site.camera.identity!=CameraProgramIdentity::Camera)
        return fail(P::UnsupportedVariant,"camera3000 unsupported camera variant");
    const auto harry=discover_harry_message_service(level,site.player,error);
    if(harry!=HarryMessageServicePresence::Present) {
        if(harry==HarryMessageServicePresence::Absent)
            return fail(P::UnsupportedCreator,"camera3000 unsupported non-Harry creator/player");
        return harry==HarryMessageServicePresence::Ambiguous?P::Ambiguous:
            harry==HarryMessageServicePresence::InvalidLevel?P::InvalidLevel:P::UnsupportedProgram;
    }
    CastleCameraServiceProfile creator;
    if(!prepare_harry_camera_creation(level,creator,error))return P::UnsupportedCreator;
    if(creator.root_actor_id!=site.player.actor_id||
       creator.root_entry.dpsx_offset!=site.player.entry.dpsx_offset||
       creator.camera_entry.dpsx_offset!=site.camera.entry.dpsx_offset)
        return fail(P::UnsupportedCreator,"camera3000 own Harry creator/player differs");
    site.creator=creator.camera_spawn;
    const auto& bank=level.scripts[site.camera.entry.script_index];
    // Both original signed offsets use P+8 (1480), not end1484 or record24.
    const auto base=std::int64_t(site.camera.payload)+0x1480;
    if(bank.words[0x1478/4]!=0x0C||bank.words[0x1480/4]!=3)
        return fail(P::UnsupportedProgram,"camera3000 own registration differs");
    const auto record=base+std::int64_t(signed_word(bank.words[0x147C/4]))*4;
    if(record!=std::int64_t(site.camera.payload)+0x24)
        return fail(P::UnsupportedProgram,"camera3000 own record offset differs");
    if(bank.words[0x24/4]!=8||bank.words[0x28/4]!=0x3000)
        return fail(P::UnsupportedProgram,"camera3000 own message record differs");
    const auto callback=base+std::int64_t(signed_word(bank.words[0x2C/4]))*4;
    if(callback!=std::int64_t(site.camera.payload)+0x1278)
        return fail(P::UnsupportedProgram,"camera3000 own callback offset differs");
    const auto resolve=[&](std::uint32_t offset,ActorScriptEntry& entry) {
        return resolve_actor_script_entry(level,offset,entry)==ActorInstantiationStatus::Ok;
    };
    site.registration.slot=bank.words[0x1480/4];site.registration.message=bank.words[0x28/4];
    if(!resolve(site.camera.payload+0x1478,site.registration.create_site)||
       !resolve(std::uint32_t(callback),site.registration.callback)||
       !resolve(std::uint32_t(record),site.record)||
       !resolve(site.camera.payload+0x1444,site.category_site)||
       !resolve(site.camera.payload+0x1298,site.broadcast_site)||
       !resolve(level.scripts[site.player.entry.script_index].payload.offset+
                creator.player_bind_word*4,site.player_bind_site))
        return fail(P::InvalidLevel,"camera3000 own typed source ownership differs");
    if(bank.words[0x1440/4]!=0x00020044||bank.words[0x1444/4]!=0x001A0040)
        return fail(P::UnsupportedProgram,"camera3000 own category producer differs");
    site.category=bank.words[0x1440/4]>>16;
    output=std::move(site);return P::Present;
}
} //namespace hp1native

