#pragma once
#include "actor_instances.h"
#include <string>
namespace hp1native {
// Shared program identity from all 41 carrying maps; addresses belong to this
// map. Dynamic-only programs do not require a static actor or CutSceneTrigger.
struct StreamProgramSite {
    ActorScriptEntry entry;
    std::uint32_t payload = 0, metadata_dpsx = 0;
    std::array<std::array<std::uint32_t,4>,3> inbox{};
    std::vector<ActorD9Descriptor> literal_spawns;
    ActorScriptEntry source(std::uint32_t byte) const {return {entry.script_index,byte/4,payload+byte};}
    bool owns_source(const ActorScriptEntry& value,std::uint32_t byte) const {
        return value.script_index==entry.script_index&&value.word_offset==byte/4&&value.dpsx_offset==payload+byte;
    }
};
enum class StreamProgramStatus { Present, Absent, Ambiguous, Unsupported, InvalidLevel };
// Refusals preserve output. Present qualifies bytes/references, not execution.
StreamProgramStatus discover_stream_program_site(const CastleHubLevelRecords&,
    StreamProgramSite&, std::string& error);
} // namespace hp1native
