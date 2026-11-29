#pragma once
#include "player_control_gate.h"
#include "selector_target_counter8192.h"
#include "harry_idle_table.h"

namespace hp1native {
class HarryAnimationCommandProfile {
    bool ready_=false;
    std::uint32_t model_=0,command_=0,idle_=0,surface_=0,surface_exit_=0,variation_=0;
    std::array<std::int16_t,4096> sine_{};
    friend struct HarryAnimationCommandAccess;
    friend bool prepare_harry_animation_command(const std::filesystem::path&,
        const CastleHubLevelRecords&,const ActorArchive&,HarryAnimationCommandProfile&,std::string&);
};
struct HarryAnimationCommandState {
    // Typed source local26. No packed guest address is put in actor.locals26.
    bool idle_table_bound=false;
    std::int32_t table_owner=-1;
    std::int32_t local26_storage_observation=0; // opaque native companion storage
    std::array<std::uint32_t,1> idle_table_clips{};
    HarryIdleTableState idle_table_source;
    bool clock_visited=false,iteration_visited=false;
    std::uint64_t last_clock_quantum=0,last_iteration_quantum=0,last_command_sequence=0;
};
struct HarryAnimation68Receipt {
    bool pending=false,observed=false,producer_precedes_visit=false;
    std::int32_t producer_actor_id=-1;
    std::uint64_t sequence=0,producer_quantum=0;
    SelectorTargetAnimation68Command command;
};
struct HarryAnimationIdleObservations {
    bool admitted_idle_35fc=false,current_globals_observed=false;
    bool collision_observed=false,pose_observed=false,animation_observed=false;
    std::int32_t primary_floor_height=0;
    std::uint8_t primary_floor_surface=0;
    // Exact fieldAE globals: 789AC and signedbyte7C0E8, not an actor flag.
    bool field_ae_observed=false;
    std::uint32_t field_ae_word=0;
    std::int8_t field_ae_byte=0;
};
enum class HarryAnimationCommandStatus {
    Applied,ClockApplied,TableInitialized,Retained,NotAdmitted,UnqualifiedSource,
    InvalidActor,InvalidState,UnknownObservations,InvalidCommand,InvalidQuantum,
    IdleLoopBreakRequired,UnsupportedRoute,UnsupportedIdleContext,UnsupportedVariation
};
struct HarryAnimationCommandResult {
    bool acknowledged=false,replaced_completed_command=false;
    std::uint32_t source_byte=0;
    // Finite animation body stops before routine17B0 at3A3C. This is no yield.
    std::uint32_t next_source_boundary=0;
};
bool prepare_harry_animation_command(const std::filesystem::path& original_executable,
    const CastleHubLevelRecords&,const ActorArchive&,HarryAnimationCommandProfile&,std::string&);
HarryAnimationCommandStatus initialize_harry_idle_table(const HarryAnimationCommandProfile&,
    const CastleHubLevelRecords&,const ActorArchive&,bool source_startup_admitted,
    ActorInstance&,HarryAnimationCommandState&,std::string&);
// Call exactly once per actual admitted original3534C clock visit, before that
// actor's ASL visit. Retains clip28 identity on finish. No implicit idle loop.
HarryAnimationCommandStatus advance_harry_animation_command_clock(const HarryAnimationCommandProfile&,
    const CastleHubLevelRecords&,const ActorArchive&,bool clock_visit_admitted,std::uint64_t quantum,
    ActorInstance&,PlayerTransitionState&,HarryAnimationCommandState&,PlayerTransitionTick&,std::string&);
// Atomic finite35FC..3A38 body. Requires same-quantum actual clock receipt,
// actual caller entry and typed producer receipt; never runs because68 is set.
// Current g68 uses an explicitly typed companion receipt; its integer storage
// is the native archive index. Source packed pointers are never interpreted.
HarryAnimationCommandStatus apply_harry_animation_command_idle(const HarryAnimationCommandProfile&,
    const CastleHubLevelRecords&,const ActorArchive&,std::uint64_t quantum,
    const HarryAnimationIdleObservations&,ActorInstance&,hp1_native::gameplay::Globals&,
    PlayerTransitionState&,HarryAnimationCommandState&,HarryAnimation68Receipt&,
    HarryAnimationCommandResult&,std::string&);
} // namespace hp1native
