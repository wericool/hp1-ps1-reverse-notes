#pragma once
#include "harry_idle_context.h"
#include "actor_collision_context.h"

namespace hp1native {
class HarryScriptedGroundEntryProfile {
    bool ready_=false,finite_caller_=false;
    std::uint64_t source_hash_=0;
    std::int32_t actor_id_=-1;
    ActorScriptEntry entry_;
    std::uint32_t model_=0;
    std::array<std::uint32_t,2> prefix_headers_{};
    std::uint32_t idle_clip_=0;
    friend struct HarryScriptedGroundEntryAccess;
    friend bool prepare_harry_scripted_ground_entry(const std::filesystem::path&,
        const CastleHubLevelRecords&,const ActorArchive&,HarryScriptedGroundEntryProfile&,std::string&);
};
struct HarryScriptedGroundEntryObservations {
    bool source_idle_35fc_admitted=false,current_globals_observed=false;
    bool current_locals_observed=false,pose_observed=false,animation_observed=false;
    // Actual field2F read through current owned actor+E4 alias, not a cached
    // terrain floor. Raw current collision bytes are verified against this.
    ActorPrimaryCollisionObservation primary;
    NpcFloorDomainOwnerToken current_owner;
    // Sourcefield30: current actor+E4 byte4 low nibble (3CD34), not the
    // static auxiliary byte1C. Conservative next-ground-class admission.
    bool primary_surface_observed=false;
    std::uint8_t primary_surface=0;
};
struct HarryScriptedGroundEntryResult {
    std::uint32_t source_yaw_store=0,source_mode_store=0;
    std::uint32_t next_source_boundary=0;
    bool floor_y_snapped=false;
};
bool prepare_harry_scripted_ground_entry(const std::filesystem::path& original_executable,
    const CastleHubLevelRecords&,const ActorArchive&,HarryScriptedGroundEntryProfile&,std::string&);
// Finite actual35FC..3694 path ending BEFORE3A44, without a yield or3A44
// counter clear. Same-quantum source clock must already be admitted; no clock,
// input, movement, RNG or command receipt is synthesized here. Caller owns
// entire clock/body/nextstage transaction and current collision generations.
HarryAnimationCommandStatus apply_harry_scripted_ground_entry(
    const HarryScriptedGroundEntryProfile&,const CastleHubLevelRecords&,const ActorArchive&,
    std::uint64_t quantum,const HarryScriptedGroundEntryObservations&,
    const NativeActorCollisionSnapshot&,ActorInstance&,const hp1_native::gameplay::Globals&,
    const PlayerTransitionState&,HarryAnimationCommandState&,const HarryIdleContextState&,
    const HarryAnimation68Receipt&,HarryScriptedGroundEntryResult&,std::string&);
}

namespace hp1native {
// Own 35FC prefix after an actually admitted update and same-quantum clock.
// Ends at3698 (idle remainder) or BEFORE3A44 (mode dispatcher). Does not
// execute entry helpers, animations, input, callbacks, contact queries or yield.
HarryAnimationCommandStatus apply_harry_owned_ground_prefix(
    const HarryScriptedGroundEntryProfile&,const CastleHubLevelRecords&,const ActorArchive&,
    std::uint64_t,const HarryScriptedGroundEntryObservations&,const NativeActorCollisionSnapshot&,
    ActorInstance&,const hp1_native::gameplay::Globals&,const PlayerTransitionState&,
    HarryAnimationCommandState&,HarryScriptedGroundEntryResult&,std::string&);
}
