#pragma once
#include "level_records.h"
#include <array>
#include <cstddef>
#include <cstdint>
#include <vector>

namespace hp1native {
using TerrainPosition = std::array<std::int32_t, 3>;
struct TerrainPlane {
    std::array<std::int8_t, 3> normal_q7{};
    std::uint8_t flags = 0;
    std::int16_t distance = 0;
};
struct TerrainCollisionFace {
    std::array<std::uint8_t, 32> raw{};
    std::uint32_t dpsx_offset = 0;
    std::uint8_t flags = 0, surface = 0;
    TerrainPlane plane;
    std::array<TerrainPlane, 4> edges;
};
struct TerrainCollisionModel {
    std::uint32_t header_offset = 0;
    std::uint16_t floor_count = 0, ceiling_count = 0, wall_count = 0;
    std::vector<TerrainCollisionFace> faces;
};
struct TerrainCollisionPiece {
    LevelSourcePose pose;
    std::uint32_t model = 0, pose_offset = 0, model_index_offset = 0;
};
struct TerrainCollisionLink {
    std::uint32_t piece = 0, dpsx_offset = 0;
    std::int32_t next_index = -1;
};
struct TerrainDoorRecord {
    std::array<std::uint8_t, 84> raw{};
    std::uint32_t dpsx_offset = 0;
    TerrainPosition source_cell{}, goto_raw{};
    std::uint32_t level_type = 0;
    std::uint16_t goto_rotation_flags = 0, this_rotation_flags = 0, draw_mode = 0;
    std::int16_t move_forward = 0;
};
enum class TerrainStatus;
struct TerrainError;
struct TerrainCollision {
    std::filesystem::path source;
    std::uint32_t dpsx_file_offset = 0, map_offset = 0, grid_offset = 0;
    std::uint32_t columns = 0, rows = 0;
    std::vector<std::int32_t> grid_link_indices;
    std::vector<TerrainCollisionLink> links;
    std::vector<TerrainCollisionPiece> pieces;
    std::vector<TerrainCollisionModel> models;
    std::vector<TerrainDoorRecord> doors;
    // Receipt is issued only by the real parser, for these exact DPSX bytes.
    bool matches_source(const CastleHubLevelRecords&) const noexcept;
private:
    bool source_qualified_=false;
    std::uint64_t source_digest_=0;
    friend TerrainStatus build_terrain_collision(const CastleHubLevelRecords&,
        TerrainCollision&,TerrainError*) noexcept;
};
enum class TerrainStatus {
    Ok, InvalidArgument, InvalidData, UnsupportedScene, UnsupportedRotation,
    OutOfBounds, ArithmeticFailure, CapacityExceeded, AllocationFailure
};
struct TerrainError {
    TerrainStatus status = TerrainStatus::Ok;
    std::uint32_t dpsx_offset = 0;
    const char* stage = "";
};
// Build from the original, structurally parsed EU T1L1M001 DPSX. This scene's
// 370 piece rotations are exact quarter-turns. No render triangles are used.
// Refusal leaves output unchanged; source model/chunk offsets remain visible.
TerrainStatus build_terrain_collision(const CastleHubLevelRecords&, TerrainCollision&,
                                     TerrainError* = nullptr) noexcept;

struct TerrainContact {
    bool found = false;
    std::uint32_t piece = 0, model = 0, face = 0, dpsx_offset = 0;
    std::uint8_t surface = 0;
    std::int32_t height = 0, delta = 0;
};
struct TerrainVerticalQuery {
    TerrainPosition position{}; // original raw position; grid cell is X/Z>>12
    std::uint32_t actor_flags = 0; // original actor+9C, masks are preserved
    // Original42CC8 uses1024 normally, or actor collision height/2 for bit20h
    // in the high word (0x00200000). Caller supplies that admitted height.
    std::int32_t vertical_bias = 1024;
};
struct TerrainVerticalContacts {
    TerrainContact floor_below_probe, floor_above_probe, ceiling_above_probe;
    std::uint32_t grid_cell = 0, tested_pieces = 0, tested_faces = 0;
};
// Recovered original434D0 static-terrain query, including boundary tolerances,
// surface masks and the -128 split. Does not apply gravity or actor contacts.
TerrainStatus query_terrain_vertical(const TerrainCollision&, const TerrainVerticalQuery&,
                                     TerrainVerticalContacts&, TerrainError* = nullptr) noexcept;
struct TerrainWallQuery {
    TerrainPosition previous{}, position{};
    std::int32_t radius = 0; // original actor collision+28; supported0..4096
    std::int16_t vertical_offset = 0; // original collision+26
    std::uint32_t actor_flags = 0, interaction_flags = 0; // original +9C/+A0
};
struct TerrainWallContact {
    std::uint32_t piece = 0, model = 0, face = 0, dpsx_offset = 0;
    std::uint8_t surface = 0;
    std::int32_t plane_distance = 0, penetration = 0;
    TerrainPosition normal_q12{}, correction{};
};
struct TerrainWallContacts {
    std::vector<TerrainWallContact> contacts;
    TerrainPosition correction_sum{}, average_correction{};
    std::int32_t penetration_sum = 0;
    std::int32_t dominant_contact = -1;
    std::uint32_t tested_cells = 0, tested_pieces = 0, tested_faces = 0;
};
inline constexpr std::size_t max_terrain_wall_contacts = 4096;
// Recovered443A8/444E0 static-terrain branch: motion direction, sphere/edge
// tests, native normals and averaged horizontal pushout. Entity collision,
// camera collision, gravity and the full original controller are separate.
TerrainStatus query_terrain_walls(const TerrainCollision&, const TerrainWallQuery&,
                                TerrainWallContacts&, TerrainError* = nullptr) noexcept;

//374E0 is an exact door-cell lookup, not a ground solver. -1 means no match.
std::int32_t find_terrain_door(const TerrainCollision&, const TerrainPosition&) noexcept;
struct TerrainDoorAction {
    bool updates_pose = false;
    TerrainPosition position{};
    std::int32_t yaw_q12 = 0;
    std::uint16_t collision_state_flags = 0;
    std::int16_t collision_floor_piece = -2;
    // Original38214 calls42B78(0) and1BCBC after collision/pose changes.
    bool request_transition_reset = false, request_scene_refresh = false;
};
// Pure38214/383AC effects. Position/yaw caller inputs remain unchanged until
// success. Non-quarter heading with nonzero MoveForward is explicitly refused.
TerrainStatus prepare_terrain_door_action(const TerrainDoorRecord&, const TerrainPosition&,
                                         std::int32_t yaw_q12, TerrainDoorAction&,
                                         TerrainError* = nullptr) noexcept;
} // namespace hp1native
