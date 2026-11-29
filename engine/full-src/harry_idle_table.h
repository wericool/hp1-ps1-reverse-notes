#pragma once
#include "actor_instances.h"
#include "native_random.h"
#include <string>

namespace hp1native {
class HarryIdleTableProfile {
    bool ready_=false;
    std::uint64_t source_hash_=0;
    std::int32_t actor_id_=-1;
    ActorScriptEntry entry_{};
    std::array<std::int32_t,11> parameters_{};
    std::array<std::uint32_t,6> headers_{},clips_{};
    friend struct HarryIdleTableAccess;
    friend bool prepare_harry_idle_table_producer(const std::filesystem::path&,
        const CastleHubLevelRecords&,HarryIdleTableProfile&,std::string&);
};
// Explicit native inline allocation policy replaces the original seven-word heap
// allocation. It must belong to the current actor lifetime, including count0.
struct HarryIdleTableCapacity {
    bool available=false;
    std::int32_t actor_id=-1;
    std::uint64_t generation=0;
    std::uint32_t words=0;
};
struct HarryIdleTableState {
    bool initialized=false;
    std::int32_t actor_id=-1;
    std::uint64_t generation=0,source_hash=0,rng_draw_after=0;
    std::uint32_t count=0,index=0;
    // word0 is countQ12; words1..6 carry typed own scene-resource references.
    std::array<std::uint32_t,7> source_words{};
    std::array<std::uint32_t,6> clips{};
};
bool prepare_harry_idle_table_producer(const std::filesystem::path& original_executable,
    const CastleHubLevelRecords&,HarryIdleTableProfile&,std::string&);
// Atomic source3444..35C4 producer only. No animation, clock, yield or FSM visit.
// Supports shipped0/1000 enable parameters; count0 performs no RNG draw.
bool initialize_harry_idle_table_producer(const HarryIdleTableProfile&,
    const CastleHubLevelRecords&,bool source_startup_admitted,
    const HarryIdleTableCapacity&,ActorInstance&,HarryIdleTableState&,
    NativeRandomState&,std::string&);
// Read-only1C9 result: first matching one-based Q12 index, or0. nullptr is an
// explicitly observed NULL animation reference; source offset0 is not NULL.
bool find_harry_idle_table_member(const HarryIdleTableProfile&,
    const CastleHubLevelRecords&,const HarryIdleTableCapacity&,
    const HarryIdleTableState&,const ActorResourceReference* current,
    std::uint32_t& index_q12,std::string&);
struct HarryIdleTableSelection {
    std::int32_t actor_id=-1;
    std::uint64_t generation=0,source_hash=0;
    std::uint32_t selected_index=0;
    ActorResourceReference clip;
};
// Bounded own lookup only. Caller supplies current local27, not startup state.index.
// Does not play7D, write local46, advance1FB, change RNG or fabricate a clock visit.
bool select_harry_idle_table_clip(const HarryIdleTableProfile&,
    const CastleHubLevelRecords&,const HarryIdleTableCapacity&,
    const HarryIdleTableState&,std::uint32_t current_index_q12,
    HarryIdleTableSelection&,std::string&);
}
