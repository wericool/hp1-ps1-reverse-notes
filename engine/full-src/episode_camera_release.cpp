#include "castle_episode.h"
#include <stdexcept>

namespace hp1native {
bool dispatch_castle_episode_camera_message(const CastleHubLevelRecords& level,
    const TerrainCollision& terrain,const SourceAngleTable& angles,
    hp1_native::gameplay::Globals& globals,std::uint64_t quantum,
    CastleEpisode& episode,std::string& error) {
    error.clear();
    try {
        auto* camera=find_native_actor(episode.registry,episode.camera_bindings.camera_actor_id);
        const auto* player=find_native_actor(episode.registry,episode.camera_bindings.player_actor_id);
        if(!camera||!player)throw std::runtime_error("Owned camera/player bindings missing");
        const auto admitted=validate_camera_release_bindings(episode.camera_message_profile,level,
            episode.camera_bindings,*camera,*player,error);
        if(admitted!=CameraMessageResponseStatus::Ok)return false;
        const auto& site=episode.camera_message_profile.source_site();
        if(camera->triggers[site.registration.slot][3]==0)return true;
        ActorEventEnvironment environment;
        if(!build_castle_episode_event_environment(episode,environment,error))return false;
        CameraReleaseResponseContext context;
        context.level=&level;context.bindings=episode.camera_bindings;context.player=player;
        context.clearance=&episode.camera_clearance_profile;context.events=&episode.event_profile;
        context.event_environment=&environment;
        context.world.terrain=&terrain;context.world.angles=&angles;context.world.level=&level;
        context.world.normal_actors=&episode.registry.actors;
        context.world.normal_head=episode.registry.head_actor_id;context.world.normal_pool_complete=true;
        CameraMessageResponseResult result;
        const auto status=dispatch_camera_release_message(episode.camera_message_profile,context,
            *camera,globals,episode.camera_collision,result,error);
        if(status==CameraMessageResponseStatus::DispatchBlocked){error.clear();return true;}
        if(status!=CameraMessageResponseStatus::Ok)return false;
        episode.event_results.push_back(result.broadcast_result);
        episode.events.push_back({static_cast<std::int32_t>(quantum),static_cast<std::int32_t>(site.registration.callback.script_index),0x1278,-1,camera->actor_id,0x3000});
        episode.events.push_back({static_cast<std::int32_t>(quantum),static_cast<std::int32_t>(site.broadcast_site.script_index),0x1298,0x1E6,camera->actor_id,-1});
        episode.camera_release_result=std::move(result);
        episode.camera_release_completed=episode.camera_release_result.callback_completed;
        episode.camera_release_quantum=quantum;return true;
    }catch(const std::exception& ex){error=ex.what();return false;}
}
} //namespace hp1native
