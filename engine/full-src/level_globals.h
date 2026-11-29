#pragma once
#include "recovered_gameplay.h"
#include <filesystem>
#include <string>
namespace hp1native {
class LevelGlobalsResetProfile {
    bool ready_=false;
    friend bool prepare_level_globals_reset(const std::filesystem::path&,LevelGlobalsResetProfile&,std::string&);
public:
    bool ready() const noexcept { return ready_; }
};
struct LevelGlobalsContext {
    bool ready=false;
    std::uint8_t saved_episode=0;
};
// Original level loader 36E88 calls 3E8AC before constructing any actor.
// Qualification and reset do not require a CutSceneTrigger program.
bool prepare_level_globals_reset(const std::filesystem::path&,LevelGlobalsResetProfile&,std::string&);
bool initialize_level_globals(const LevelGlobalsResetProfile&,std::uint32_t saved_episode,
    hp1_native::gameplay::Globals&,LevelGlobalsContext&,std::string&);
} // namespace hp1native
