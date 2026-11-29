#pragma once
#include "actor_instances.h"
#include "recovered_gameplay.h"
#include <string>

namespace hp1native {
struct NpcVisibleStartupProfile { bool ready=false; };
enum class NpcStartupRandomProvenance { Unobserved, ObservedPlatformService, NativePlatformPolicy };
// These are the two platform rand values consumed by literal script6+03D8
// and0498, in that order. Native replacement policy is explicit; this module
// never selects a seed or claims the original ROM startup draw sequence.
struct NpcStartupRandomObservation {
    bool observed=false;
    NpcStartupRandomProvenance provenance=NpcStartupRandomProvenance::Unobserved;
    std::uint32_t handler=0x3B328, bios_wrapper=0x5D1D8;
    std::array<std::uint32_t,2> source_sites{{0x3D8,0x498}}, raw_returns{};
};
struct NpcStartupFloorObservation {
    bool observed=false;
    bool query_flags_observed=false, complete_dynamic_domain_observed=false;
    std::uint32_t query_flags_9c=0, query_flags_a0=0;
    std::uint32_t source_site=0x18D4, handler=0x39934;
    ActorInstancePose probe; // F6 current first waypoint, before70 restores map
    std::int32_t floor_height=0;
};
struct NpcVisibleStartupContext {
    // Actual update admission and zero-wait1A64 resume are caller facts.
    bool update_admitted=false, first_zero_wait_resumed=false;
    bool player_position_observed=false;
    std::array<std::int32_t,3> player_position{};
    NpcStartupRandomObservation random;
    NpcStartupFloorObservation floor;
};
enum class NpcVisibleStartupStatus {
    Ok, WaitingForProgress, StoppedByProgress, InvalidProfile, InvalidSource,
    InvalidActor, InvalidContext, NotRunnable, UnsupportedStartup,
    MissingFloorObservation, MissingRandomObservation, PlayerInTalkRange
};
struct NpcVisibleStartupPlan {
    bool model_bound=false, first_animation_selected=false, renderer_eligible=false;
    std::int32_t actor_id=-1;
    hp1_native::gameplay::NpcProgressGate progress_gate=hp1_native::gameplay::NpcProgressGate::UnsupportedScript;
    std::uint32_t progress_id=0, blocking_source_byte=0;
    std::uint32_t model=0, model_dpsx_offset=0, clip=0, clip_dpsx_offset=0;
    std::uint32_t model_consumer_byte=0x17C4, clip_consumer_byte=0x48C;
    std::uint32_t frame=0, random_calls=0, first_random_remainder=0;
    NpcStartupRandomProvenance random_provenance=NpcStartupRandomProvenance::Unobserved;
    std::uint16_t fraction=0, rate_q12=0;
    std::uint32_t flags_9c_after=0, flags_a0_after=0;
    std::uint32_t floor_query_flags_9c=0, floor_query_flags_a0=0;
    std::uint32_t category_mask_a4=0x10000400, category_consumer_byte=0x1A00;
    bool selector_field_160_known=false;
    std::uint32_t selector_field_160_after=0;
    std::uint32_t selector_zero_constructor=0x348C0;
    ActorInstancePose pose;
};
bool prepare_npc_visible_startup(const std::filesystem::path& executable,
    const CastleHubLevelRecords&,NpcVisibleStartupProfile&,std::string& error);
// Source-qualified finite FIRST animation selection, not a persistent NPC FSM.
// Input locals/progress are the caller's original startup allocation checkpoint.
// Waiting/stopped actors return their blocked plan without binding model/clip.
// Only fresh actor6/type3000, zero saved path scalar and no previous animation
// are admitted. Floor/query, BIOS randomness and scheduling remain explicit
// observations. This does not apply writes or invent a floor/RNG/talk result.
NpcVisibleStartupStatus plan_npc_visible_startup(const NpcVisibleStartupProfile&,
    const CastleHubLevelRecords&,const ActorInstance&,
    const hp1_native::gameplay::ActorState&,
    const hp1_native::gameplay::ProgressState&,const NpcVisibleStartupContext&,
    NpcVisibleStartupPlan&,std::string& error);
}
