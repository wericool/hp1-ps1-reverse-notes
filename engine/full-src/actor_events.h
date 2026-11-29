#pragma once
#include "actor_instances.h"
#include <string>

namespace hp1native {
// The three original leaf enqueue operations. No trigger callback execution,
// script scheduling, cutscene acknowledgement or gameplay reaction is implied.
struct ActorEventServiceProfile { bool ready=false; std::uint32_t max_active_actors=4096; };
struct ActorEventRequest {
    std::uint16_t opcode=0; //1E5 target,1E6 broadcast,1F4 filtered broadcast
    std::int32_t target_actor_id=-1; // used only by1E5
    std::uint32_t mask=0, message=0; // raw source values, not Q12 conversion
};
struct ActorEventRecipient {
    ActorInstance* actor=nullptr; // owner must keep pointers valid for this call
    std::uint32_t category_mask_a4=0;
    bool category_mask_known=false;
};
// References to actual current actors from both owned active lists. The special
// list is separate from the normal105 map actors/camera-created normal actors.
// Completeness is an explicit caller fact; an absent list is not assumed empty.
struct ActorEventEnvironment {
    std::vector<ActorEventRecipient> recipients;
    std::int32_t normal_head=-1,special_head=-1;
    bool normal_complete=false,special_complete=false;
};
enum class ActorEventStatus {
    Ok, InvalidProfile, UnsupportedOpcode, MissingTarget, IncompleteLists,
    InvalidActor, InvalidList, UnknownCategoryMask, InvalidTriggerStorage,
    AllocationFailure
};
struct ActorEventResult {
    ActorEventStatus status=ActorEventStatus::Ok;
    std::uint32_t visited_normal=0,visited_special=0,eligible_recipients=0;
    std::uint32_t matching_records=0,enqueued_records=0,blocked_repeats=0;
    std::uint32_t wrapped_records=0,callbacks_executed=0;
    bool applied=false; // operation completed; zero matching inboxes is valid
};
bool prepare_actor_event_service(const std::filesystem::path& original_executable,
                                ActorEventServiceProfile&,std::string& error);

// Normal348BC initializes A4=0. Special construction skips this store: unknown
// is retained. This does not register any trigger or manufacture flags100.
ActorEventRecipient constructor_actor_event_recipient(ActorInstance&) noexcept;

// Source41A24/41AC8/41C90 enqueue only: matching type8+message increments
// record[3] with original u32 wrap.1E6 suppresses repeats when A0&18000==18000;
// 1F4 excludes A0&18000==18000 or A0&880==880 even for a zero pending count.
// Both broadcasts traverse normal THEN special. Unknown category refuses only
// when it can affect eligibility. All refusals leave inbox records unchanged.
ActorEventStatus enqueue_actor_event(const ActorEventServiceProfile&,
    const ActorEventRequest&,const ActorEventEnvironment&,ActorEventResult&,
    std::string& error);
} //namespace hp1native
