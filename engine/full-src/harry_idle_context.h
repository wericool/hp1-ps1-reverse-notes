#pragma once
#include "harry_animation_command.h"
#include "native_random.h"
#include "selector_target_counter8192.h"

namespace hp1native {
class HarryIdleContextProfile {
    bool ready_=false;
    std::uint32_t model_=0,command_=0,idle_=0,surface_=0,surface_exit_=0,variation_=0,stop_=0;
    std::array<std::int16_t,4096> sine_{};
    HarryIdleTableProfile table_producer_;
    friend struct HarryIdleContextAccess;
    friend bool prepare_harry_idle_context(const std::filesystem::path&,
        const CastleHubLevelRecords&,const ActorArchive&,HarryIdleContextProfile&,std::string&);
};
struct HarryWorldTextState {
    // Source52F70/52F44 freshboot byte7C0E8 producer. Unknown/unported text
    // writers must invalidate known; value0 is never inferred from storage.
    bool initialized=false,known=false;
    std::int8_t active=0;
};
struct HarryIdleContextState {
    bool startup_index_qualified=false;
    std::int32_t table_owner=-1;
    std::uint64_t startup_rng_draw=0;
    bool local46_bound=false;
    std::uint32_t local46_clip=0;
    std::int32_t local46_storage_observation=0;
};
struct HarryIdleContextObservations {
    HarryAnimationIdleObservations idle;
    bool current_locals_observed=false,modal_counter_observed=false;
    std::uint32_t modal_counter=0; // actual CastleEpisode.modal_lock_counter
    HarryWorldTextState world_text;
};
bool prepare_harry_idle_context(const std::filesystem::path& original_executable,
    const CastleHubLevelRecords&,const ActorArchive&,HarryIdleContextProfile&,std::string&);
HarryAnimationCommandStatus initialize_harry_idle_context_table(const HarryIdleContextProfile&,
    const CastleHubLevelRecords&,const ActorArchive&,bool source_startup_admitted,
    ActorInstance&,HarryAnimationCommandState&,HarryIdleContextState&,NativeRandomState&,std::string&);
// Call exactly once per actual admitted original3534C clock visit, before that
// actor's ASL visit. Supports actual clips28/53/52/32; holds identity on finish.
// No implicit idle loop. Whole-quantum clock/body commit belongs to caller.
HarryAnimationCommandStatus advance_harry_idle_context_clock(const HarryIdleContextProfile&,
    const CastleHubLevelRecords&,const ActorArchive&,bool clock_visit_admitted,std::uint64_t quantum,
    ActorInstance&,PlayerTransitionState&,HarryAnimationCommandState&,PlayerTransitionTick&,std::string&);
// Atomic finite35FC..3A38 body. Requires same-quantum actual clock receipt,
// actual caller entry and typed producer receipt; never runs because68 is set.
// Current g68 uses an explicitly typed companion receipt; its integer storage
// is the native archive index. Source packed pointers are never interpreted.
HarryAnimationCommandStatus apply_harry_idle_context(const HarryIdleContextProfile&,
    const CastleHubLevelRecords&,const ActorArchive&,std::uint64_t quantum,
    const HarryIdleContextObservations&,ActorInstance&,hp1_native::gameplay::Globals&,
    PlayerTransitionState&,HarryAnimationCommandState&,HarryAnimation68Receipt&,
    HarryIdleContextState&,NativeRandomState&,HarryAnimationCommandResult&,std::string&);
bool initialize_harry_world_text(const HarryIdleContextProfile&,bool original_boot_admitted,
    HarryWorldTextState&,std::string&);
} // namespace hp1native
