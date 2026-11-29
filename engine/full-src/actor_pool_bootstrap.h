#pragma once
#include "level_records.h"
#include "word_arena.h"
#include "level_globals.h"
#include <array>
namespace hp1native {
class ActorPoolBootstrapProfile {
    WordArenaProfile arena_;
    FrontEndHeapProfile heap_;
    LevelGlobalsResetProfile globals_;
    std::uint32_t words_=0,normal_=0,special_=0;
    std::uint64_t map_identity_=0;
    bool ready_=false;
    friend struct ActorPoolBootstrapAccess;
    friend bool prepare_actor_pool_bootstrap(const std::filesystem::path&,const CastleHubLevelRecords&,ActorPoolBootstrapProfile&,std::string&);
};
struct ActorPoolRegion {
    std::uint32_t base=0,count=0,stride=0;
    std::vector<std::uint8_t> bytes,byte_known;
};
struct ActorPoolBootstrapSnapshot {
    bool known=false;
    std::uint64_t generation=0,heap_generation=0,last_sequence=0,map_identity=0;
    std::uint32_t heap_frontier=0,normal_free_head=0,special_free_head=0;
    std::uint32_t auxiliary_cursor=0; //Known7BA60 from36E00, not aux payload.
    std::uint32_t next_source_address=0;
    std::uint64_t globals_reset_sequence=0;
    bool static_counters_known=false;
    std::uint32_t normal_used=0,special_used=0;
    ActorPoolRegion normal,special,auxiliary;
    // Actual3E4A0 stores actor at RAM0x10 when anchor.next is NULL.
    // Retain this otherwise non-actor store in the same transactional owner;
    // unknown until written, never manufacture a normal actor at address0.
    std::uint32_t null_successor_backlink_10=0;
    bool null_successor_backlink_10_known=false;
    // Exact prologue words in source order; free-head entries are subsequently
    // replaced by the final prepend results.7B590 is deliberately absent.
    std::array<std::array<std::uint32_t,2>,14> shared_words{};
};
class OwnedActorPoolBootstrap {
    ActorPoolBootstrapSnapshot state_;
    std::uint64_t arena_identity_=0;
    friend struct ActorPoolBootstrapAccess;
    friend struct StaticActorPrefixAccess;
    friend struct NativeActorFramePrefixAccess;
public:
    const ActorPoolBootstrapSnapshot& snapshot() const noexcept{return state_;}
};
struct ActorPoolBootstrapCall {
    bool observed=false,word_count_publication_observed=false;
    std::uint32_t source_address=0,published_words=0; //36CDC, current79158
    std::uint64_t generation=0,heap_generation=0,sequence=0;
    // Explicit host memory budget; no original limit/failure branch implied.
    std::uint64_t max_record_bytes=0;
};
struct ActorPoolGlobalsResetCall {
    bool observed=false,saved_episode_observed=false;
    std::uint32_t source_address=0,saved_episode=0; //36E88 call, native level context.
    std::uint64_t generation=0,sequence=0;
};
bool prepare_actor_pool_bootstrap(const std::filesystem::path&,const CastleHubLevelRecords&,ActorPoolBootstrapProfile&,std::string&);
// Native36CDC pool phase, ending immediately BEFORE36E88 globals reset.
// Four allocations from one current heap; sparse record writes/free chains.
// Atomic host refusal rolls back all three owners. Not the static constructor
// pass, full bootstrap return, loader admission or original heap preimages.
bool execute_actor_pool_bootstrap(const ActorPoolBootstrapProfile&,const ActorPoolBootstrapCall&,
    OwnedFrontEndHeap&,OwnedWordArena&,OwnedActorPoolBootstrap&,std::string&);
// The actual36E88 ->3E8AC transition AFTER committed pools. Clears only the
//256 source globals; preserves script-frame nesting and every pool byte.
// The saved episode is caller-qualified native context, not a3E8AC producer.
// Atomically commits globals/context/phase and stops BEFORE36E90 ->36B5C.
bool execute_actor_pool_globals_reset(const ActorPoolBootstrapProfile&,const ActorPoolGlobalsResetCall&,
    OwnedActorPoolBootstrap&,hp1_native::gameplay::Globals&,LevelGlobalsContext&,std::string&);
void invalidate_actor_pool_bootstrap(OwnedActorPoolBootstrap&) noexcept;
// r607 item 211: normal-pool actors hosted in the special list [0x78A3C] (D9 children of special parents, 34C44). The normal LIST
// [0x78A34] then holds normal_used - hosted members. Walks the special list through both pools; false when it is malformed.
inline bool native_hosted_normal_count(const ActorPoolBootstrapSnapshot& p,std::uint32_t& hosted){
    hosted=0;if(p.shared_words[12][0]!=0x78a3c)return false;
    const auto inRegion=[](const ActorPoolRegion& r,std::uint32_t slot,unsigned stride){return r.stride==stride&&slot>=r.base&&(slot-r.base)%stride==0&&std::uint64_t(slot-r.base)+stride<=r.bytes.size()&&r.byte_known.size()==r.bytes.size();};
    std::uint32_t cursor=p.shared_words[12][1];std::uint64_t visited=0;
    while(cursor){
        if(++visited>std::uint64_t(p.special_used)+p.normal_used)return false;
        const bool special=inRegion(p.special,cursor,200);if(!special&&!inRegion(p.normal,cursor,364))return false;
        const auto& r=special?p.special:p.normal;const auto at=std::size_t(cursor-r.base)+12;std::uint32_t next=0;
        for(unsigned b=0;b<4;++b){if(!r.byte_known[at+b])return false;next|=std::uint32_t(r.bytes[at+b])<<(8*b);}
        if(!special){++hosted;}
        cursor=next;
    }
    return true;
}
}
