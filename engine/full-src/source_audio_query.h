#pragma once
#include "actor_instances.h"
#include <cstdint>
#include <filesystem>
#include <string>
#include <vector>

namespace hp1native {
struct SourceAudioGroupId { std::uint64_t owner=0, value=0, generation=0; };
struct SourceAudioActorContext {
    std::int32_t actor_id=-1;
    std::uint64_t owner=0,generation=0;
    bool b8_known=false,bc_known=false,manager_known=false;
    std::uint32_t mask_b8=0;
    SourceAudioGroupId group; // value0 is observed nullable source BC, not a host pointer
    std::uint8_t manager_af=0; // storage default is not a producer
};
struct SourceAudioVoiceObservation {
    std::uint64_t identity=0,generation=0;
    SourceAudioGroupId group;
    bool descriptor_known=false;
    unsigned descriptor_bank=0,descriptor_index=0;
    std::uint32_t flags_1c=0;
    std::int16_t index_38=-1;
    std::uint8_t group_search_bound_3d=0;
};
struct SourceAudioQueryObservation {
    std::uint64_t owner=0,generation=0;
    bool bank4_slot_known=false,bank4_present=false;
    std::uint32_t bank4_descriptor_count=0;
    bool engine_known=false,engine_enabled=false;
    bool manager2_slot_known=false,manager2_present=false;
    bool complete_manager2_voice_list=false;
    std::uint32_t manager2_descriptor_kind=0,manager2_capacity=0;
    std::vector<SourceAudioGroupId> groups;
    // Complete actual linked-list order, not sorted by actor/index/descriptor.
    std::vector<SourceAudioVoiceObservation> voices;
};
struct SourceAudioQueryResult {
    std::int32_t raw_index=-1;
    bool actor_early_absent=false,bank_lookup_performed=false,manager_query_performed=false;
    std::uint32_t visited_voices=0,visited_matching_group=0;
};
class SourceAudioQueryProfile {
    bool ready_=false;
    friend bool prepare_source_audio_query(const std::filesystem::path&,SourceAudioQueryProfile&,std::string&);
    friend bool initialize_source_actor_audio_context(const SourceAudioQueryProfile&,const ActorInstance&,std::uint64_t,std::uint64_t,SourceAudioActorContext&,std::string&);
    friend bool initialize_source_special_actor_audio_context(const SourceAudioQueryProfile&,const ActorInstance&,std::uint64_t,std::uint64_t,SourceAudioActorContext&,std::string&);
    friend bool query_source_audio_raw32(const SourceAudioQueryProfile&,const SourceAudioActorContext&,std::int32_t,const SourceAudioQueryObservation&,SourceAudioQueryResult&,std::string&);
};
// Full immutable Europe EnFrDe executable qualification. Data read only.
bool prepare_source_audio_query(const std::filesystem::path&,SourceAudioQueryProfile&,std::string&);
// Invoke at actual normal constructor commit, before any audio operation.
// 349D4/349D8 establish B8/BC zero. AF is not initialized there; remains unknown.
bool initialize_source_actor_audio_context(const SourceAudioQueryProfile&,const ActorInstance&,
    std::uint64_t owner,std::uint64_t generation,SourceAudioActorContext&,std::string&);
// Separate special-pool constructor admission. 36AC4/36ACC and the shared
// actual birth stores349D4/349D8 establish B8/BC zero, but never AF.
// Call only at constructor commit; this is not a reset of a live context.
bool initialize_source_special_actor_audio_context(const SourceAudioQueryProfile&,const ActorInstance&,
    std::uint64_t owner,std::uint64_t generation,SourceAudioActorContext&,std::string&);
// Native arithmetic of121/38DF4 + bank4 query path. -1 is a qualified source
// absence; false is an unqualified snapshot/refusal and preserves output.
// Raw32 is the currently qualified stream descriptor; high16 remap and other
// bank/manager layouts require separate recovery. Raw-1 exits before lookup.
// Flags bit8 is source reservation/query state, not native audible/finished state.
bool query_source_audio_raw32(const SourceAudioQueryProfile&,const SourceAudioActorContext&,
    std::int32_t raw_id,const SourceAudioQueryObservation&,SourceAudioQueryResult&,std::string&);
}
