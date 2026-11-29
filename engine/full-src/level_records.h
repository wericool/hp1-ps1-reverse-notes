#pragma once

#include <array>
#include <cstddef>
#include <cstdint>
#include <filesystem>
#include <map>
#include <utility>
#include <vector>

namespace hp1native {

// These are asset offsets into the copied DPSX payload, never guest pointers.
struct LevelByteRange { std::uint32_t offset = 0, size = 0; };
struct LevelSourcePose {
    std::array<std::uint16_t, 3> rotation{};
    std::uint16_t rotation_padding = 0;
    std::array<std::int32_t, 3> position{};
    std::uint32_t position_padding = 0;
};
struct LevelModelRecord {
    std::array<std::uint8_t, 104> raw_header{};
    std::uint32_t vertices = 0, faces = 0, bound_records = 0;
    bool terrain = false;
    LevelByteRange header, data, vertex_data, normal_data, face_data, bound_data;
};
struct LevelAnimationRecord {
    std::array<std::uint8_t, 48> raw_header{};
    std::uint32_t trigger_count = 0, total_frames = 0, vertex_groups = 0;
    std::uint32_t stored_frames_header = 0, stored_frames = 0;
    bool quaternion_frames = false, has_position_deltas = false;
    LevelByteRange entire, triggers, position_deltas, frame_info, stored_frame_info, poses;
};
struct LevelScriptRecord {
    std::uint32_t length_offset = 0;
    LevelByteRange payload;
    std::vector<std::uint32_t> words; // code AND data; not all words are opcodes
    // r607 item 135: an ASL 0x42 store of a typed handle (gameplay::ValueKind as byte, origin) into a script word; absent = Integer.
    std::map<std::uint32_t,std::pair<std::uint8_t,std::uint32_t>> word_kinds;
};
struct LevelWaypointRecord {
    std::array<std::uint8_t, 36> raw{};
    std::uint32_t offset = 0, next_raw = 0, previous_raw = 0;
    LevelSourcePose pose;
    std::int32_t value = 0;
    // This supported scene stores contiguous waypoint chains: nonzero next
    // markers lead to the following record. Preserve raw markers separately.
    std::int32_t next_index = -1, previous_index = -1;
};
struct LevelActorRecord {
    std::array<std::uint8_t, 64> raw{};
    std::uint32_t offset = 0;
    LevelSourcePose pose;
    std::uint32_t entry_offset = 0, script_index = 0, entry_byte_offset = 0;
    std::int32_t parameters_byte_offset = -1;
    std::vector<std::int32_t> parameters;
    std::uint32_t locals = 0, triggers = 0, collision_flags = 0, collision_bones = 0;
    std::int32_t first_waypoint_byte_offset = -1, first_waypoint_index = -1, last_waypoint_index = -1;
    std::uint32_t last_waypoint_placeholder = 0;
    std::uint16_t flags = 0, wait = 0;
};
struct CastleHubLevelRecords {
    // This note was OUR OWN policy, not a recovered original constraint: it dates
    // from the single-map loader.  r57a replaced the eight one-map equalities
    // (script64/terrain126/pieces370/actors120/cols32/rows32/models33/anims119)
    // with per-map structural bounds, and this loader has parsed all 59 shipped
    // maps since.  r69 generalised the last one-map gate that stood on the same
    // note (actor_instances.cpp supported_level).  Nothing here is sized from
    // T1L1M001: every count is read from the map's own XSPD payload.
    std::filesystem::path source;
    std::uint32_t source_bytes = 0, wad_prefix = 0, dpsx_file_offset = 0;
    std::uint32_t dpsx_flags = 0, unique_textures_field = 0;
    std::vector<std::uint8_t> dpsx; // owned original bytes, including unparsed tail
    std::vector<LevelModelRecord> models, terrain_models;
    std::vector<LevelAnimationRecord> animations;
    std::vector<LevelScriptRecord> scripts;
    std::vector<std::int32_t> parameters;
    std::vector<LevelWaypointRecord> waypoints;
    std::vector<LevelActorRecord> actors;
    std::array<std::uint8_t, 152> raw_map_header{};
    std::uint32_t level_offset = 0, map_offset = 0, waypoint_offset = 0, actor_offset = 0;
    std::uint32_t pieces = 0, map_cells = 0, map_columns = 0, map_rows = 0;
    std::uint16_t max_actors = 0, polygon_list_size = 0, level_flags = 0;
    std::uint16_t door_records = 0, other_piece_records = 0;
    std::uint32_t local_pool_kib = 0, max_particles = 0;
    // This parser exposes no behavior identity, collision solver, or VM execution.
};
enum class LevelRecordsStatus {
    Ok, InvalidArgument, TooLarge, IoFailure, Truncated, UnsupportedScene,
    InvalidCount, InvalidModel, InvalidAnimation, InvalidIndex, InvalidEntry,
    InvalidParameters, InvalidWaypoint, AllocationFailure
};
struct LevelRecordsError {
    LevelRecordsStatus status = LevelRecordsStatus::Ok;
    std::uint32_t file_offset = 0;
    const char* stage = ""; // static literal; remains valid after refusal
};
inline constexpr std::size_t max_castle_hub_wad_bytes = 64u * 1024u * 1024u;

// Structurally walk models, animation payloads, scripts and map; old absolute
// fixture offsets are not used to locate data. Refusal leaves output unchanged.
LevelRecordsStatus parse_castle_hub_records(const std::uint8_t*, std::size_t,
                                          CastleHubLevelRecords&, LevelRecordsError* = nullptr) noexcept;
// Explicit supported basename prevents accidental silent use with other scenes.
LevelRecordsStatus load_castle_hub_records(const std::filesystem::path&,
                                         CastleHubLevelRecords&, LevelRecordsError* = nullptr) noexcept;

} // namespace hp1native
