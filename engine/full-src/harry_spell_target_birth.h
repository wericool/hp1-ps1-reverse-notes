#pragma once
#include "actor_registry.h"
#include "recovered_gameplay.h"
namespace hp1native {
class HarrySpellTargetBirthProfile {
    bool ready_=false;
    std::uint64_t source_hash_=0;
    std::int32_t parent_id_=-1;
    ActorScriptEntry parent_entry_{};
    ActorD9Descriptor descriptor_{};
    friend struct HarrySpellTargetBirthAccess;
    friend bool prepare_harry_spell_target_birth(const std::filesystem::path&,
        const CastleHubLevelRecords&,HarrySpellTargetBirthProfile&,std::string&);
};
struct HarrySpellTargetBirthCall {
    bool observed=false,admitted=false,prior_startup_admitted=false;
    std::int32_t parent_id=-1;
    std::uint64_t owner=0,lifetime=0,sequence=0,quantum=0;
    std::uint32_t source_call=0;
};
struct HarrySpellTargetBirthResult {
    bool born=false;
    std::int32_t parent_id=-1,child_id=-1;
    std::uint64_t owner=0,lifetime=0,sequence=0,quantum=0;
    std::uint32_t parent_next=0;
    ActorScriptEntry child_entry;
    // Pending original CF/script cursor. Birth is not child startup/completion.
    hp1_native::gameplay::ActorState child_state;
};
bool prepare_harry_spell_target_birth(const std::filesystem::path& original_executable,
    const CastleHubLevelRecords&,HarrySpellTargetBirthProfile&,std::string&);
// Own3118 D9, BEFORE camera3138. One actual typed SceneReference target on
// parent's stack, no parameters. Commits constructor/list/sidecars/DC and
// cursor3130 atomically; never executes or marks the child script complete.
bool create_harry_spell_target_child(const HarrySpellTargetBirthProfile&,
    const CastleHubLevelRecords&,const HarrySpellTargetBirthCall&,
    NativeActorRegistry&,hp1_native::gameplay::ActorState& parent_state,
    HarrySpellTargetBirthResult&,std::string&);
}
