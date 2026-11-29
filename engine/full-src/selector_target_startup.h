#pragma once
#include "actor_instances.h"
#include <string>
namespace hp1native {
struct SelectorTargetStartupProfile { bool ready=false; };
struct SelectorTargetStartupState {
    std::uint32_t source_byte=0x3F8,metadata_dpsx_offset=0;
    bool prefix_applied=false,metadata_known=false;
    std::uint64_t dispatch_quantum=0;
};
enum class SelectorTargetStartupStatus {
    Ok,NotAdmitted,AlreadyApplied,InvalidProfile,InvalidSource,InvalidActor,InvalidState
};
bool prepare_selector_target_startup(const std::filesystem::path&,
    const CastleHubLevelRecords&,SelectorTargetStartupProfile&,std::string& error);
// Original actor63/script26 first dispatch through414; stops BEFORE ED418.
// Caller supplies actual source update admission. CF metadata, A4 dirty and
// raw160 stores apply once. ED success/retry/inbox/FSM are not fabricated.
SelectorTargetStartupStatus apply_selector_target_startup(const SelectorTargetStartupProfile&,
    const CastleHubLevelRecords&,bool update_admitted,std::uint64_t quantum,
    ActorInstance&,std::uint32_t& category_a4,bool& category_dirty,
    SelectorTargetStartupState&,std::string& error);
}
