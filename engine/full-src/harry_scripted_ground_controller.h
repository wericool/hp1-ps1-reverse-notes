#pragma once
#include "player_scripted_ground_motion.h"
#include "player_motion_animation.h"
#include "actor_animation_context.h"
#include "actor_collision_context.h"
#include "recovered_gameplay.h"

namespace hp1native {
class HarryScriptedGroundControllerProfile {
    bool ready_=false;
    bool finite_caller_=false;
    std::uint64_t source_hash_=0;
    PlayerScriptedGroundProfile motion_;
    PlayerGroundAnimationProfile animation_;
    ActorAnimationContextProfile context_;
    friend struct HarryScriptedGroundControllerAccess;
    friend bool prepare_harry_scripted_ground_controller(const std::filesystem::path&,
        const CastleHubLevelRecords&,const ActorArchive&,const CastlePlayerBinding&,
        HarryScriptedGroundControllerProfile&,std::string&);
};
struct HarryScriptedGroundControllerState {
    bool visited=false;
    std::uint64_t last_quantum=0;
    std::uint32_t next_source=0x3A44;
};
struct HarryScriptedGroundControllerObservations {
    bool admitted_update=false,resume_prefix_observed=false;
    bool clock_observed=false;
    std::uint64_t clock_quantum=0;
    // Actual4528 reads localHEX44 (decimal68). B1/0 is resource-base+0,
    // not NULL: require its typed startup provenance and storage alias.
    bool local68_observed=false;
    std::int32_t local68_owner=-1,local68_storage=0;
    std::uint32_t local68_source_store=0,local68_resource_offset=0;
    // Second actual rate comparison455C reads localHEX4A (decimal74).
    bool local74_observed=false;
    std::int32_t local74_owner=-1,local74_storage=0;
    std::uint32_t local74_source_store=0,local74_resource_offset=0;
    bool local78_observed=false;
    std::int32_t local78_owner=-1,local78_storage=0;
    std::uint32_t local78_source_store=0,local78_resource_offset=0;
    // G10-zero ordinary route bypasses local70. Preserve it uninterpreted.
    PlayerScriptedGroundCallerObservations motion;
    ActorAnimationContextOwnerObservation context_owner;
    ActorPrimaryCollisionObservation primary;
};
struct HarryScriptedGroundControllerPlan {
    ActorInstance actor_after;
    hp1_native::gameplay::Globals globals_after;
    PlayerTransitionState animation_after;
    PlayerGroundTick motion;
    PlayerGroundAnimationResult animation_result;
    OwnedActorAnimationContext context_after;
    ActorAnimationContextHostCapacity capacity_after;
    HarryScriptedGroundControllerState state_after;
    std::uint64_t context_sequence_after=0;
    std::vector<ActorAnimationContextResult> context_calls;
    std::uint32_t yield_source=0;
    // Stop3D24/1ED and11B8 entry are staged, not a yield. Caller must compose
    // same-quantum35FC body and17B0 tail before publishing this transaction.
    bool stop_idle_entry=false;
};
bool prepare_harry_scripted_ground_controller(const std::filesystem::path&,
    const CastleHubLevelRecords&,const ActorArchive&,const CastlePlayerBinding&,
    HarryScriptedGroundControllerProfile&,std::string&);
// Atomic ASL-only plan after the actual pre-dispatch clock and resume prefix.
// Initial3A44 includes mode entry; genuine45C4 yields to3A5C, which bypasses it.
// Does not sample physical input, run contacts, advance clocks or release G12.
// Caller commits together with its owned state and then runs actual contacts.
bool plan_harry_scripted_ground_controller(const HarryScriptedGroundControllerProfile&,
    const CastleHubLevelRecords&,const ActorArchive&,const PlayerPoseTables&,
    std::uint64_t,const HarryScriptedGroundControllerObservations&,
    const NativeActorCollisionSnapshot&,const ActorInstance&,
    const hp1_native::gameplay::Globals&,const PlayerGroundState&,
    const PlayerTransitionState&,const OwnedActorAnimationContext&,
    const ActorAnimationContextHostCapacity&,std::uint64_t,
    const HarryScriptedGroundControllerState&,HarryScriptedGroundControllerPlan&,std::string&);
}
