#pragma once
#include "actor_animation_context.h"
#include "harry_scene_references.h"
namespace hp1native {
class HarryNullIdleEntryProfile {
    bool ready_=false;
    std::uint64_t source_hash_=0;
    std::int32_t actor_id_=-1;
    ActorScriptEntry entry_{};
    friend struct HarryNullIdleEntryAccess;
    friend bool prepare_harry_null_idle_entry(const std::filesystem::path&,
        const CastleHubLevelRecords&,HarryNullIdleEntryProfile&,std::string&);
};
struct HarryNullIdleEntryCall {
    bool observed=false,admitted=false,startup_chain_admitted=false,dispatch_observed=false;
    ActorAnimationContextOwner owner;
    HarrySceneReferenceOwner scene;
    std::uint64_t sequence=0,quantum=0;
    std::uint32_t call_site=0,callee=0,return_site=0,flags_9c=0;
};
struct HarryNullIdleEntryLedger {
    bool visited=false;
    ActorAnimationContextOwner owner;
    std::uint64_t last_sequence=0,last_quantum=0;
};
struct HarryNullIdleEntryResult {
    ActorAnimationContextOwner owner;
    std::uint64_t sequence=0,quantum=0;
    std::uint32_t source_call=0,source_return=0;
    bool playing_cleared=false;
};
bool prepare_harry_null_idle_entry(const std::filesystem::path& original_executable,
    const CastleHubLevelRecords&,HarryNullIdleEntryProfile&,std::string&);
// Actual own35F8 ->11B8 NULL lane ->35FC. The caller must establish the full
// startup/update/message-dispatch chain. This leaf consumes its real typed
// return stack entry; no default rendered clip supplies base animation.
bool enter_harry_owned_null_idle(const HarryNullIdleEntryProfile&,
    const CastleHubLevelRecords&,const HarryNullIdleEntryCall&,
    const ActorAnimationContextOwnerObservation&,const OwnedActorBaseAnimation&,
    const ActorBaseAnimationObservation&,const HarrySceneReferences&,
    ActorInstance&,hp1_native::gameplay::ActorState&,hp1_native::gameplay::Globals&,
    HarryNullIdleEntryLedger&,HarryNullIdleEntryResult&,std::string&);
}
