#pragma once
#include "player_scripted_ground_motion.h"
#include "actor_instances.h"
#include "recovered_gameplay.h"
namespace hp1native {
struct HarrySceneReferenceOwner {std::uint64_t scene=0,generation=0;};
struct HarrySceneLocalReference {
    bool observed=false;
    HarrySceneReferenceOwner owner;
    std::uint32_t local=0,source_store=0,resource_offset=0;
    std::int32_t storage=0;
};
struct HarrySceneReferences {
    bool initialized=false;
    std::int32_t actor_id=-1;
    HarrySceneReferenceOwner owner;
    std::array<HarrySceneLocalReference,12> locals;
    std::uint32_t source_next=0,debug_name=0;
};
class HarrySceneReferenceProfile {
    bool ready_=false;
    std::uint64_t source_hash_=0;
    std::int32_t actor_id_=-1;
    ActorScriptEntry entry_{};
    std::array<std::uint32_t,12> offsets_{};
    friend bool prepare_harry_scene_references(const std::filesystem::path&,const CastleHubLevelRecords&,HarrySceneReferenceProfile&,std::string&);
    friend bool initialize_harry_scene_references(const HarrySceneReferenceProfile&,const CastleHubLevelRecords&,bool,HarrySceneReferenceOwner,
        ActorInstance&,hp1_native::gameplay::ActorState&,HarrySceneReferences&,std::string&);
};
bool prepare_harry_scene_references(const std::filesystem::path&,const CastleHubLevelRecords&,HarrySceneReferenceProfile&,std::string&);
// Actual fresh CF + twelve B1/41 producers, ending BEFORE2FA0. Immutable
// source words are not relocated in place. Native storage contains offsets;
// typed scene ownership distinguishes scene-base+0 from a null reference.
bool initialize_harry_scene_references(const HarrySceneReferenceProfile&,const CastleHubLevelRecords&,
    bool fresh_source_entry_observed,HarrySceneReferenceOwner,ActorInstance&,
    hp1_native::gameplay::ActorState&,HarrySceneReferences&,std::string&);
}
