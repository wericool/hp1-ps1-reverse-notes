#pragma once
#include <array>
#include <cstdint>
#include <filesystem>
#include <string>

namespace hp1native {
struct ActorSelectorDistanceProfile { bool ready=false; };
bool prepare_actor_selector_distance(const std::filesystem::path&,
    ActorSelectorDistanceProfile&,std::string& error);
// Original45424 horizontal metric: wrapping subtraction, arithmetic >>6,
// signed16 truncation, squares and wrapping sum. Y is deliberately absent.
// The native calculation contains no GTE device state or instruction dispatch.
bool actor_selector_distance(const ActorSelectorDistanceProfile&,
    const std::array<std::int32_t,3>& candidate,
    const std::array<std::int32_t,3>& parent,std::int32_t& output) noexcept;
}
