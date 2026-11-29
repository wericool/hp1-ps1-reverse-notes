#pragma once
#include "terrain_collision.h"

namespace hp1native {
// Temporary Windows control policy, deliberately separate from the recovered
// original terrain queries. Speed, footprint and step acceptance are NOT claims
// about the retail Harry controller. Each movement stays small to avoid tunneling.
struct NativeNavigationPolicy {
    std::int32_t radius = 512;
    std::int16_t wall_height_offset = 0;
    std::int32_t ground_bias = 1024;
    std::int32_t maximum_step = 512;
};
struct NativeNavigationStep {
    TerrainPosition position{};
    TerrainContact floor;
    std::uint32_t wall_contacts = 0;
    bool accepted = false, rejected_missing_floor = false, rejected_height = false;
};
// Delta length is bounded to128 original units per step. Queries run against
// original planes and piece placements, never the derived OBJ triangles.
TerrainStatus navigate_native_step(const TerrainCollision&, const TerrainPosition&,
                                  std::int32_t delta_x, std::int32_t delta_z,
                                  std::uint32_t original_actor_flags,
                                  const NativeNavigationPolicy&, NativeNavigationStep&,
                                  TerrainError* = nullptr) noexcept;
}
