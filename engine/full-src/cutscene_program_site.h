#pragma once
#include "actor_instances.h"
#include <string>
namespace hp1native {
enum class CutsceneProgramPresence { Present, Absent, Ambiguous, UnsupportedProgram, InvalidLevel };
struct CutsceneProgramSite {
    ActorScriptEntry entry;
    std::uint32_t payload=0,metadata_dpsx=0;
    ActorD9Descriptor first_spawn,second_spawn;
    std::vector<std::uint32_t> static_entry_owners;
};
// Full own bank qualification, independent of whether a static actor enters it.
// Present qualifies source identity only; it does not execute the program.
// Absent means no named/shaped candidate anywhere in any script bank.
// Refusals preserve output; unknown named banks cannot become Absent.
CutsceneProgramPresence discover_cutscene_program_site(const CastleHubLevelRecords&,
    CutsceneProgramSite&,std::string&);
} // namespace hp1native
