#pragma once
#include <array>
#include <cstdint>
#include <filesystem>
#include <string>
#include <vector>
namespace hp1native {
class ModeProgressionProfile {
    std::vector<std::array<std::uint32_t,4>> rows_;
    bool ready_=false;
    friend struct ModeProgressionAccess;
    friend bool prepare_mode_progression(const std::filesystem::path&,ModeProgressionProfile&,std::string&);
};
struct ModeProgressionState {
    // Exact halfwords GP330,332,334,336,338: previous scalar/bit,
    // current scalar/bit, selected row byte offset (56*row, not row number).
    std::array<std::uint16_t,5> slots{};
    std::uint8_t known_slots=0;
};
struct ModeProgressionInput {
    bool mode_known=false,current_table_matches_shipped_observed=false;
    std::uint32_t current_mode=0;
    bool episode_first_known=false,episode_second_known=false,level_known=false;
    std::uint8_t episode_first=0,episode_second=0;
    std::uint16_t saved_level=0;
    ModeProgressionState state;
};
struct ModeProgressionResult {
    ModeProgressionState state;
    std::uint8_t written_slots=0;
    bool searched_table=false,returned=false;
    std::uint32_t return_value=0;
};
bool prepare_mode_progression(const std::filesystem::path&,ModeProgressionProfile&,std::string&);
// Complete16D58..16E44. Actual current mode is an input, never derived from a
// filename. Separate captured episode reads preserve T0/T2's different roles.
// Table and stable level observations are needed only on paths that read them.
// Original absent row leaves current cursor zero and preserves mode3 row offset;
// mode4 clears that offset first. No source payload reset or row-not-found error.
// Raw32 accumulations and SH truncation retained. Unknown required inputs refuse
// atomically as native policy. No save/frontend/loader ownership or main readiness.
bool execute_mode_progression(const ModeProgressionProfile&,const ModeProgressionInput&,
    ModeProgressionResult&,std::string&);
}
