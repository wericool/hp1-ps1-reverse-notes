#pragma once
#include <cstdint>
#include <filesystem>
#include <string>

namespace hp1native {
class SourceActionInputProfile {
    bool ready_=false;
    friend bool prepare_source_action_input(const std::filesystem::path&,SourceActionInputProfile&,std::string&);
    friend bool initialize_native_action_input(const SourceActionInputProfile&,std::uint64_t,std::uint64_t,struct SourceActionInputState&,std::string&);
    friend bool advance_source_action_input(const SourceActionInputProfile&,const struct SourceActionHeldSample&,struct SourceActionInputState&,struct SourceActionInputSnapshot&,std::string&);
};
// Native session reset replaces platform startup ownership. Zero initialization
// is explicitly a Windows policy, not proof that the retail boot called12D74.
struct SourceActionInputState {
    bool initialized=false,has_pass=false;
    std::uint64_t owner=0,lifetime=0,last_quantum=0;
    std::uint32_t previous_held=0;
};
struct SourceActionHeldSample {
    bool held_observed=false,actual_actor_pass_admitted=false;
    std::uint64_t owner=0,lifetime=0,quantum=0;
    std::uint32_t held=0;
};
struct SourceActionInputSnapshot {
    bool observed=false;
    std::uint64_t owner=0,lifetime=0,quantum=0;
    // Literal primary-pad13A64 stores, all U32. Field IDs are hexadecimal:
    // 3F/3CE74 held78E10;40/3CE9C released78E04;41/3CE88 pressed78E08.
    // Decimal65 is hex41. Hex65 is a different engine field.
    std::uint32_t held=0,previous_held=0,pressed=0,released=0;
};
bool prepare_source_action_input(const std::filesystem::path&,SourceActionInputProfile&,std::string&);
bool initialize_native_action_input(const SourceActionInputProfile&,std::uint64_t owner,
    std::uint64_t lifetime,SourceActionInputState&,std::string&);
// One primary edge update per actual admitted actor pass, including each
// catch-up pass. No device polling, face-button semantics, secondary-pad stores,
// callback dispatch, timer advance, ASL execution or action permission is inferred.
// Invalid/stale/repeated passes preserve state and output atomically.
bool advance_source_action_input(const SourceActionInputProfile&,const SourceActionHeldSample&,
    SourceActionInputState&,SourceActionInputSnapshot&,std::string&);
}
