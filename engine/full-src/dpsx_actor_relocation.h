#pragma once
#include <cstdint>
#include <string>
#include <vector>
namespace hp1native {
struct DpsxRelocationWrite {
    std::uint32_t source_pc=0, offset=0, value=0;
};
struct DpsxActorRelocationResult {
    std::uint32_t previous_waypoint=0;
    std::vector<DpsxRelocationWrite> writes;
};
// Native translation of 18CE0..18E60, stopping before 18E64.
// Input is a loaded DPSX image AFTER the caller's map+24/+28/+30 publications.
// Coordinates are source data values, never host pointers. This bounded helper
// neither allocates a source heap nor admits the complete loader/startup.
// incoming_previous is the caller's FP (zero on a fresh 17754 entry).
// Modern bounds/cycle/allocation refusal is atomic; original has no such check.
bool relocate_dpsx_actor_links(std::vector<std::uint8_t>& image,
    std::uint32_t scene_base,std::uint32_t map_offset,std::uint32_t incoming_previous,
    DpsxActorRelocationResult& result,std::string& error);
// Same source translation with a modern operation budget, including each
// waypoint-chain read. Refusal preserves both image and output receipt.
bool relocate_dpsx_actor_links_bounded(std::vector<std::uint8_t>& image,
    std::uint32_t scene_base,std::uint32_t map_offset,std::uint32_t incoming_previous,
    std::uint64_t max_steps,DpsxActorRelocationResult& result,std::string& error);
}
