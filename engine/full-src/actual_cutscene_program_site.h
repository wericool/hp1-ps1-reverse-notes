#pragma once
#include "actor_instances.h"
#include <string>
namespace hp1native {
struct ActualCutsceneProgramSite {
    ActorScriptEntry entry;
    std::uint32_t payload=0,metadata_dpsx=0;
    std::vector<ActorD9Descriptor> creation_sites;
    std::vector<std::uint32_t> static_entry_owners;
};
enum class ActualCutsceneProgramPresence {Present,Absent,Ambiguous,UnsupportedProgram,InvalidLevel};
// Complete shared dynamic program and own literal creators only. Neither bank
// presence nor a D9 reference proves the caller ran or admits its scene data.
ActualCutsceneProgramPresence discover_actual_cutscene_program(const CastleHubLevelRecords&,
    ActualCutsceneProgramSite&,std::string& error);
enum class IntroPreparation {
    Unprepared,AbsentProgram,PresentProgramNoAdmittedStartupConsumer,FiniteStartupPrepared
};
} //namespace hp1native
