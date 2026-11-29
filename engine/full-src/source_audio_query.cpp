#include "source_audio_query.h"
#include <cstring>
#include <fstream>
#include <set>
#include <stdexcept>
#include <utility>

namespace hp1native {
namespace {
bool fail(std::string& error,const char* message) {error=message;return false;}
bool group_equal(const SourceAudioGroupId& a,const SourceAudioGroupId& b) {
    return a.owner==b.owner&&a.value==b.value&&a.generation==b.generation;
}
bool valid_group(const SourceAudioGroupId& group,std::uint64_t owner,std::uint64_t generation) {
    return group.value&&group.owner==owner&&group.generation&&group.generation<=generation;
}
}
bool prepare_source_audio_query(const std::filesystem::path& path,SourceAudioQueryProfile& out,std::string& error) {
    try {
        std::ifstream source(path,std::ios::binary|std::ios::ate);
        if(!source||source.tellg()!=432128)return fail(error,"Audio-query original executable size/open differs");
        std::vector<std::uint8_t> bytes(432128);source.seekg(0);
        if(!source.read(reinterpret_cast<char*>(bytes.data()),static_cast<std::streamsize>(bytes.size()))
           ||std::memcmp(bytes.data(),"PS-X EXE",8))return fail(error,"Audio-query executable header/read differs");
        std::uint64_t hash=14695981039346656037ull;
        for(auto byte:bytes)hash=(hash^byte)*1099511628211ull;
        if(hash!=0x01AC5FBD8197D1C9ull)return fail(error,"Audio-query Europe EnFrDe full source differs");
        SourceAudioQueryProfile profile;profile.ready_=true;out=profile;error.clear();return true;
    } catch(const std::exception& ex) {error=ex.what();return false;}
}
bool initialize_source_actor_audio_context(const SourceAudioQueryProfile& profile,const ActorInstance& actor,
    std::uint64_t owner,std::uint64_t generation,SourceAudioActorContext& out,std::string& error) {
    if(!profile.ready_||!owner||!generation||actor.actor_id<0||!actor.normal_defaults_initialized
       ||actor.construction_pool!=ActorInstance::ConstructionPool::Normal)
        return fail(error,"Actual qualified normal constructor and owned actor required");
    SourceAudioActorContext value;value.actor_id=actor.actor_id;value.owner=owner;value.generation=generation;
    value.b8_known=value.bc_known=true; // actual normal source stores, AF deliberately unknown
    out=value;error.clear();return true;
}
bool initialize_source_special_actor_audio_context(const SourceAudioQueryProfile& profile,const ActorInstance& actor,
    std::uint64_t owner,std::uint64_t generation,SourceAudioActorContext& out,std::string& error) {
    if(!profile.ready_||!owner||!generation||actor.actor_id<0||actor.normal_defaults_initialized
       ||actor.construction_pool!=ActorInstance::ConstructionPool::Special||!(actor.flags_a0&0x20000u))
        return fail(error,"Actual qualified special constructor and owned actor required");
    SourceAudioActorContext value;value.actor_id=actor.actor_id;value.owner=owner;value.generation=generation;
    value.b8_known=value.bc_known=true;
    out=value;error.clear();return true;
}
bool query_source_audio_raw32(const SourceAudioQueryProfile& profile,const SourceAudioActorContext& actor,
    std::int32_t raw_id,const SourceAudioQueryObservation& observation,SourceAudioQueryResult& out,std::string& error) {
    if(!profile.ready_||actor.actor_id<0||!actor.owner||!actor.generation||!actor.bc_known)
        return fail(error,"Audio query requires qualified actor BC owner observation");
    SourceAudioQueryResult result;
    if(!actor.group.value) {result.actor_early_absent=true;out=result;error.clear();return true;}
    if(!valid_group(actor.group,actor.owner,actor.generation)||!actor.b8_known)
        return fail(error,"Nonnull actor audio group or B8 observation is invalid");
    if(!actor.mask_b8||raw_id==-1) {result.actor_early_absent=true;out=result;error.clear();return true;}
    if(raw_id!=32||!actor.manager_known||actor.manager_af!=2)
        return fail(error,"Only qualified raw32 bank4 manager2 query is recovered");
    if(observation.owner!=actor.owner||observation.generation!=actor.generation||!observation.bank4_slot_known)
        return fail(error,"Audio query bank observation is missing/stale");
    result.bank_lookup_performed=true;
    if(!observation.bank4_present||!observation.bank4_descriptor_count) {out=result;error.clear();return true;}
    if(observation.bank4_descriptor_count!=153||!observation.manager2_slot_known||!observation.engine_known)
        return fail(error,"Audio query bank count/manager slot/engine is unqualified");
    result.manager_query_performed=true;
    if(!observation.engine_enabled||!observation.manager2_present) {out=result;error.clear();return true;}
    if(!observation.complete_manager2_voice_list||observation.manager2_descriptor_kind!=1
       ||observation.manager2_capacity!=16||observation.voices.size()>16||observation.groups.size()>16)
        return fail(error,"Audio query requires complete actual manager2 descriptor-kind1 capacity16 list");
    try {
        std::set<std::uint64_t> groups,voices;
        bool actor_group_present=false;
        for(const auto& group:observation.groups) {
            if(!valid_group(group,actor.owner,actor.generation)||!groups.insert(group.value).second)
                return fail(error,"Audio query group ownership/identity invalid");
            if(group_equal(group,actor.group))actor_group_present=true;
        }
        if(!actor_group_present)return fail(error,"Actor audio group is not owned by current manager2");
        for(const auto& voice:observation.voices) {
            if(!voice.identity||!voice.generation||voice.generation>actor.generation||!voices.insert(voice.identity).second
               ||voice.index_38<0||voice.index_38>=16||!voice.descriptor_known)
                return fail(error,"Audio query voice index/identity/descriptor unknown");
            bool member=false;
            for(const auto& group:observation.groups)if(group_equal(group,voice.group))member=true;
            if(!member)return fail(error,"Audio query voice points to a stale/unowned group");
        }
        for(const auto& voice:observation.voices) {
            ++result.visited_voices;
            if(!group_equal(voice.group,actor.group))continue;
            if(voice.descriptor_bank==4&&voice.descriptor_index==32&&(voice.flags_1c&8)) {
                result.raw_index=voice.index_38;break;
            }
            // Original4C11C counts same-group misses and checks this voice's3D.
            ++result.visited_matching_group;
            if(result.visited_matching_group==voice.group_search_bound_3d)break;
        }
        out=result;error.clear();return true;
    } catch(const std::exception& ex) {error=ex.what();return false;}
}
}
