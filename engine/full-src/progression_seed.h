#pragma once

#include "level_records.h"
#include "recovered_gameplay.h"

#include <cstdint>
#include <filesystem>
#include <string>

namespace hp1native {

// Direct native map admission extracts the saved episode/level fields from
// original26638..26648 archive names. Preceding save writers and original
// frontend mode selection are not established by this filename adapter.
struct ProgressionSeedIndex {
    bool derived = false;
    // Original LBU82422 (the name's second number) and LHU82424 (its third).
    std::uint32_t saved_episode = 0;
    std::uint32_t saved_level = 0;
    const char* reason = ""; // static literal; valid on refusal
};

// Recovers the seed key from the map's own archive name. Refuses BY NAME when
// the name does not carry the original T<chapter><kind><index>M<map> shape; it
// never substitutes another map's key and never defaults to zero.
ProgressionSeedIndex derive_progression_seed_index(const std::filesystem::path& map);

// Fresh direct gameplay supplies its explicit modern mode3 policy to the
// complete source-qualified16D58 kernel in mode_progression.h, then resets
// native payload through initialize_fresh_progress. Table6AC98 is inline rows,
// not a loaded pointer. Search uses the second episode read and saved level;
// first episode9 selects totals. Other modes and retained state use the kernel.
// Original absent-row search succeeds with zero cursors. Refusal here is the
// modern direct-start admission policy, as are field-width and payload bounds.
// On refusal progress and allocation are unchanged.
bool prepare_fresh_progression_seed(const std::filesystem::path& original_executable,
    std::uint32_t saved_episode, std::uint32_t saved_level,
    hp1_native::gameplay::ProgressState&,
    hp1_native::gameplay::ProgressAllocation&, std::string& error);

} // namespace hp1native
