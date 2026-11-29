#pragma once
#include "actor_events.h"
#include "actor_message_handlers.h"
#include "camera_release_clearance.h"
#include "recovered_gameplay.h"

namespace hp1native {
// Finite own ordinary Camera type8/msg3000 callback1278..129C,1100/11FC/8C8/A88.
// No complete camera startup/FSM or fabricated Harry release is implied.
struct CameraResponseSite {
    CameraProgramSite camera;
    HarryMessageServiceSite player;
    ActorD9Descriptor creator;
    ActorMessageRegistration registration;
    ActorScriptEntry record,category_site,broadcast_site,player_bind_site;
    std::uint32_t category=0;
};
enum class CameraResponsePresence {
    Present,Absent,UnsupportedVariant,UnsupportedCreator,Ambiguous,InvalidLevel,UnsupportedProgram
};
CameraResponsePresence discover_camera_response_site(const CastleHubLevelRecords&,
    CameraResponseSite&,std::string& error);
class CameraMessageResponseProfile {
public:
    bool ready=false;
    std::array<std::int16_t,4096> sine{}; // exact6C940, directions96/97/98
    bool qualified() const noexcept {return ready&&source_qualified_;}
    const CameraResponseSite& source_site() const noexcept {return site_;}
    bool matches_source(const CastleHubLevelRecords&) const;
private:
    bool source_qualified_=false;
    std::uint64_t source_digest_=0;
    CameraResponseSite site_;
    friend bool prepare_camera_message_response(const std::filesystem::path&,
        const CastleHubLevelRecords&,CameraMessageResponseProfile&,std::string&);
};
enum class CameraMessageResponseStatus {
    Ok, InvalidProfile, UnsupportedSource, InvalidActor, InvalidBindings,
    InvalidStorage, AlreadyRegistered, NotRegistered, DispatchBlocked,
    NoPending, ConcurrentPendingUnsupported, InvalidContext,
    ClearanceRefused, BroadcastRefused, AllocationFailure, IoFailure
};
struct CameraReleaseResponseContext {
    const CastleHubLevelRecords* level=nullptr;
    CameraServiceBindings bindings;
    const ActorInstance* player=nullptr; // actual78A30, distinct root78A1C
    const CameraReleaseClearanceProfile* clearance=nullptr;
    CameraReleaseWorld world;
    const ActorEventServiceProfile* events=nullptr;
    const ActorEventEnvironment* event_environment=nullptr;
};
struct CameraMessageResponseResult {
    bool callback_completed=false, clearance_executed=false, position_applied=false;
    std::uint32_t callback_source_byte=0x1278, pending_consumed=0;
    std::array<std::int32_t,256> post1100_globals{};
    ActorInstancePose post1100_pose;
    CameraReleaseClearanceStatus clearance_status=CameraReleaseClearanceStatus::InvalidContext;
    CameraReleaseClearanceResult clearance;
    ActorEventRequest broadcast; // original1E6(mask80000,msg3000), no Harry target
    ActorEventResult broadcast_result;
};
bool prepare_camera_message_response(const std::filesystem::path& original_executable,
    const CastleHubLevelRecords&,CameraMessageResponseProfile&,std::string& error);

// Read-only admission before adapter inbox indexing, including current C6/C7.
CameraMessageResponseStatus validate_camera_release_bindings(
    const CameraMessageResponseProfile&,const CastleHubLevelRecords&,
    const CameraServiceBindings&,const ActorInstance& camera,
    const ActorInstance& player,std::string& error);

// Only the exact category1440/1444 and registration1478/header24 checkpoint.
// Does not assert earlier13D0..1440 camera startup/clearance has executed.
// Returns category2 metadata; never assigns Harry category80000.
CameraMessageResponseStatus register_camera_release_message(
    const CameraMessageResponseProfile&,const CastleHubLevelRecords&,
    ActorInstance&,ActorEventRecipient&,std::string& error);

// Requires one actual queued slot3 event and actual camera/player bindings.
// Calls the real finite978 service on owned post1100 working data; its complete
// normal pool is copied solely for the temporary source pose. No eligible
// dynamic collision or missing context is bypassed. Original1E6 must enqueue
// successfully through the real event service before callback/state commit.
// All refusals leave camera,globals,collision,inboxes and output unchanged.
// Multiple pending/simultaneous callbacks explicitly refuse rather than assume
// idempotency. g31 is never cleared here, no player movement/teleport is added.
// Actual1224 signed44 pushes1:978 is skipped only for g2&1, not g2&100.
// The caller supplies the actual previous-frame pose and collision dimensions
// (including source142C vertical offset); registration does not run startup.
CameraMessageResponseStatus dispatch_camera_release_message(
    const CameraMessageResponseProfile&,const CameraReleaseResponseContext&,
    ActorInstance& camera,hp1_native::gameplay::Globals&,
    CameraReleaseCollisionState&,CameraMessageResponseResult&,std::string& error);
} //namespace hp1native
