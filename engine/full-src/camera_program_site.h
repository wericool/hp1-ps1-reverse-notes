#pragma once
#include "actor_instances.h"
#include <string>
#include <utility>
namespace hp1native {
enum class CameraProgramIdentity { Camera, CameraBroomBehind, TitleScreenCamera };
struct CameraProgramSite {
    CameraProgramIdentity identity=CameraProgramIdentity::Camera;
    ActorScriptEntry entry;
    std::uint32_t payload=0,metadata_dpsx=0;
    std::vector<ActorScriptEntry> c6_sites;
    std::vector<ActorD9Descriptor> creation_sites;
    std::vector<std::uint32_t> static_entry_owners;
    std::vector<std::pair<std::uint32_t,std::uint32_t>> variable_operands;
};
enum class CameraProgramPresence { Present, Absent, Ambiguous, UnsupportedProgram, InvalidLevel };
// Identity and map-owned source sites only. No actor is created or bound here.
// Refusals preserve output; later camera logic is not admitted by this result.
CameraProgramPresence discover_camera_program_site(const CastleHubLevelRecords&,
    CameraProgramSite&,std::string& error);
} // namespace hp1native
