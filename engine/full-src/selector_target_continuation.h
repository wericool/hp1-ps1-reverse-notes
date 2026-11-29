#pragma once
#include "camera_service.h"
#include "selector_target_scene.h"
#include "selector_target_startup.h"

namespace hp1native {
struct SelectorTargetContinuationProfile {
    bool ready=false;std::uint32_t max_active_actors=0;
    // Map-derived scene site (selector_target_scene.h). The former index26/actor63
    // and 0x3F8/0x86264/0x85E6C/0x458 literals are gone.
    SelectorTargetSceneSite scene;
};
struct SelectorTargetContinuationState {
    bool initialized=false,registered=false,yielded=false;
    std::uint64_t last_quantum=0;
};
enum class SelectorTargetContinuationStatus {
    Ok,NotAdmitted,InvalidProfile,InvalidSource,InvalidState,InvalidActor,
    InvalidQuantum,AwaitingNextQuantum,IncompleteNormalList,InvalidList,
    MissingRootActor,UnsupportedSelfTarget,UnsupportedLocals,InvalidInbox,
    DispatchBlocked,RetryRootMissing,Yielded,ContinuationUnsupported,AllocationFailure
};
struct SelectorTargetContinuationResult {
    SelectorTargetContinuationStatus status=SelectorTargetContinuationStatus::InvalidState;
    std::uint32_t source_byte=0x418;
    std::int32_t caller_actor_id=63,target_actor_id=-1;
    bool reordered=false,backup_copied=false,inbox_registered=false,yielded=false;
    ActorScriptEntry callback;
};
bool prepare_selector_target_continuation(const std::filesystem::path& executable,
    const CastleHubLevelRecords&,SelectorTargetContinuationProfile&,std::string& error);

// Original actor63/script26 ED418 through its FIRST yield450 only. Actual
// complete normal list/current head and root78A1C binding are owner facts.
// Null binding retries ED (9C|2), with no list/pose/inbox change. Non-null stale
// IDs, invalid links, nonzero currentlocal3 or an existing inbox refuse atomically.
// Success inserts63 BEFORE the bound root, copies current six-field backup71,
// applies2F1/15E1, registers slot0/type8/msg44D000/callback1B0, then self-yields450.
// No current/previous pose, raw160, category, matrix or callback execution is
// manufactured. Admitted dispatch clears the old yield bit, as36EEC does.
// A yielded quantum cannot be dispatched again; later450/FSM/callback work is
// explicitly unsupported. Startup prefix and successful ED may share a quantum.
SelectorTargetContinuationStatus advance_selector_target_continuation(
    const SelectorTargetContinuationProfile&,const CastleHubLevelRecords&,
    bool update_admitted,std::uint64_t quantum,const CameraServiceBindings&,
    bool normal_list_complete,std::vector<ActorInstance>& normal_actors,
    ActorOrderState&,SelectorTargetStartupState&,SelectorTargetContinuationState&,
    SelectorTargetContinuationResult&,std::string& error);
}
