#pragma once
#include "actor_events.h"
#include "recovered_gameplay.h"

namespace hp1native {
// Finite actual Harry script11 callbacks only. No general ASL VM, full Harry
// initialization, camera response, message routing or OS input switch.
struct ActorMessageRegistration {
    std::uint32_t slot=0,message=0;
    ActorScriptEntry create_site,callback;
};
struct HarryMessageServiceSite {
    ActorScriptEntry entry;
    std::uint32_t payload=0,metadata_dpsx=0;
    std::int32_t actor_id=-1;
    std::uint32_t local_count=0,inbox_count=0;
    std::array<ActorMessageRegistration,2> registrations{};
};
enum class HarryMessageServicePresence { Present,Absent,Ambiguous,UnsupportedProgram,InvalidLevel };
HarryMessageServicePresence discover_harry_message_service(const CastleHubLevelRecords&,
    HarryMessageServiceSite&,std::string&);
class ActorMessageHandlersProfile {
    bool qualified_=false;
    HarryMessageServiceSite site_;
    friend bool prepare_actor_message_handlers(const std::filesystem::path&,
        const CastleHubLevelRecords&,ActorMessageHandlersProfile&,std::string&);
public:
    bool ready=false;
    bool qualified() const noexcept { return ready&&qualified_; }
    const HarryMessageServiceSite& source_site() const noexcept { return site_; }
};
enum class ActorMessageHandlerStatus {
    Ok, InvalidProfile, UnsupportedSource, InvalidActor, InvalidStorage,
    AlreadyRegistered, NotRegistered, NoPending, ConcurrentPendingUnsupported,
    UnsupportedMessage, DispatchBlocked, AllocationFailure, IoFailure
};
struct ActorMessageHandlerResult {
    ActorMessageHandlerStatus status=ActorMessageHandlerStatus::InvalidProfile;
    ActorMessageRegistration registration;
    std::uint32_t callbacks_applied=0,pending_before=0,pending_consumed=0;
    bool global31_changed=false,locals_changed=false;
    std::int32_t global31_before=0,global31_after=0;
};

bool prepare_actor_message_handlers(const std::filesystem::path& original_executable,
    const CastleHubLevelRecords&,ActorMessageHandlersProfile&,std::string& error);
// Read-only current map/profile/birth/storage validation before an adapter reads
// any inbox. A current B4 binding alone cannot establish the Harry source owner.
ActorMessageHandlerStatus validate_harry_message_owner(const ActorMessageHandlersProfile&,
    const CastleHubLevelRecords&,const ActorInstance&,std::string&);

// Source3330/333C executes actual CreateTrigger for slot12/13. Existing live
// records refuse; no callback is invented or unrecognized inbox enabled. The
// original callback pointer is represented by its typed DPSX source offset in
// record[2]; queue code treats this field as opaque. Source type8 pending=0,
// and 9C|100. This finite step does not claim all35 registrations/startup ran.
ActorMessageHandlerStatus register_harry_cutscene_messages(const ActorMessageHandlersProfile&,
    const CastleHubLevelRecords&,ActorInstance&,std::string& error);

// Applies only source slot12 message1000 or slot13 message2000 when pending.
// 2000: local11!=C000 => global31=1000; else leaves global31 unchanged.
// 1000: locals11/12=6000,global31=0. Consumes the complete pending count for
// this side-effect-idempotent callback. All other type8 pending records must
// be empty; mixed callback ordering belongs to an unimplemented scheduler.
// Each call's semantic effect is identical for any nonzero u32 pending count;
// one native callback effect represents that count, recorded separately as
// pending_consumed. No full-stack/timing equivalence claim. Source358BC waitAC
// or9Cbit40 blocks dispatch. Refusals preserve actor/Globals/result.
ActorMessageHandlerStatus dispatch_harry_cutscene_message(const ActorMessageHandlersProfile&,
    const CastleHubLevelRecords&,ActorInstance&,hp1_native::gameplay::Globals&,
    std::uint32_t message,ActorMessageHandlerResult&,std::string& error);
} //namespace hp1native
