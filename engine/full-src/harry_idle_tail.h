#pragma once
#include "harry_animation_command.h"
namespace hp1native {
class HarryIdleTailProfile {
    bool ready_=false;
    friend bool prepare_harry_idle_tail(const std::filesystem::path&,const CastleHubLevelRecords&,HarryIdleTailProfile&,std::string&);
    friend HarryAnimationCommandStatus apply_harry_idle_tail(const HarryIdleTailProfile&,const CastleHubLevelRecords&,bool,bool,std::uint32_t,ActorInstance&,const hp1_native::gameplay::Globals&,std::uint32_t&,std::string&);
};
bool prepare_harry_idle_tail(const std::filesystem::path&,const CastleHubLevelRecords&,HarryIdleTailProfile&,std::string&);
// Caller must admit preceding genuine body in its same-quantum candidate and
// observe current owned globals. Applies source3A3C ->17B0 no-effect return ->
// actual3A40 opcode2B yield; source89/87 gate true remains unsupported.
HarryAnimationCommandStatus apply_harry_idle_tail(const HarryIdleTailProfile&,
    const CastleHubLevelRecords&,bool source_body_admitted,bool current_globals_observed,
    std::uint32_t source_boundary,ActorInstance&,const hp1_native::gameplay::Globals&,
    std::uint32_t& next_source,std::string&);
}
