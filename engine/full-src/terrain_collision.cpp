#include "terrain_collision.h"
#include <algorithm>
#include <cstring>
#include <limits>
#include <new>
#include <utility>

namespace hp1native { namespace {
struct Failure { TerrainStatus status; std::uint32_t offset; const char* stage; };
std::uint16_t u16(const std::uint8_t* p) noexcept {
    return std::uint16_t(p[0]) | (std::uint16_t(p[1]) << 8);
}
std::uint32_t u32(const std::uint8_t* p) noexcept {
    return std::uint32_t(p[0]) | (std::uint32_t(p[1]) << 8) |
           (std::uint32_t(p[2]) << 16) | (std::uint32_t(p[3]) << 24);
}
std::int32_t signed32(std::uint32_t v) noexcept {
    return static_cast<std::int32_t>(v <= 0x7fffffffu ? std::int64_t(v) : std::int64_t(v) - 0x100000000ll);
}
std::int16_t signed16(std::uint16_t v) noexcept {
    return static_cast<std::int16_t>(v <= 0x7fffu ? std::int32_t(v) : std::int32_t(v) - 0x10000);
}
std::int8_t signed8(std::uint8_t v) noexcept {
    return static_cast<std::int8_t>(v < 128 ? std::int16_t(v) : std::int16_t(v) - 256);
}
std::int32_t add(std::int32_t a, std::int32_t b) noexcept {
    return signed32(std::uint32_t(a) + std::uint32_t(b));
}
std::int32_t sub(std::int32_t a, std::int32_t b) noexcept {
    return signed32(std::uint32_t(a) - std::uint32_t(b));
}
std::int32_t mul(std::int32_t a, std::int32_t b) noexcept {
    return signed32(std::uint32_t(a) * std::uint32_t(b));
}
std::int32_t sar(std::int32_t v, unsigned n) noexcept {
    const auto bits = std::uint32_t(v);
    return signed32((bits >> n) | ((bits & 0x80000000u) ? (0xffffffffu << (32 - n)) : 0u));
}
std::int32_t quotient(std::int32_t a, std::int32_t b, std::uint32_t offset) {
    if (!b || (a == std::numeric_limits<std::int32_t>::min() && b == -1))
        throw Failure{TerrainStatus::ArithmeticFailure, offset, "division"};
    return a / b;
}
TerrainStatus fail(TerrainStatus status, std::uint32_t offset, const char* stage, TerrainError* error) noexcept {
    if (error) *error = {status, offset, stage};
    return status;
}
struct Reader {
    const std::vector<std::uint8_t>& bytes;
    std::size_t at;
    const std::uint8_t* take(std::size_t n, const char* stage) {
        if (at > bytes.size() || n > bytes.size() - at)
            throw Failure{TerrainStatus::InvalidData, static_cast<std::uint32_t>(at), stage};
        const auto* result = bytes.data() + at;
        at += n;
        return result;
    }
};
void require_range(const CastleHubLevelRecords& level, LevelByteRange range, const char* stage) {
    if (range.offset > level.dpsx.size() || range.size > level.dpsx.size() - range.offset)
        throw Failure{TerrainStatus::InvalidData, range.offset, stage};
}
TerrainPlane plane(const std::uint8_t* p) noexcept {
    return {{{signed8(p[0]), signed8(p[1]), signed8(p[2])}}, p[3], signed16(u16(p + 4))};
}
TerrainPosition normal(const TerrainPlane& p) noexcept {
    return {{std::int32_t(p.normal_q7[0]) * 32, std::int32_t(p.normal_q7[1]) * 32,
             std::int32_t(p.normal_q7[2]) * 32}};
}
std::int32_t dot32(const TerrainPosition& a, const TerrainPosition& b) noexcept {
    return add(add(mul(a[0], b[0]), mul(a[1], b[1])), mul(a[2], b[2]));
}
TerrainPosition difference(const TerrainPosition& a, const TerrainPosition& b) noexcept {
    return {{sub(a[0], b[0]), sub(a[1], b[1]), sub(a[2], b[2])}};
}
bool supported_rotation(const LevelSourcePose& p) noexcept {
    return p.rotation[0] == 0 && p.rotation[2] == 0 && (p.rotation[1] & 0xfc00u) == p.rotation[1] &&
           p.rotation[1] < 4096;
}
// Original6C940 sine table: values at0,1024,2048,3072 are exactly
// 0,4096,0,-4096. Every supported T1 piece uses one of these rotations.
TerrainPosition rotate(const TerrainPosition& p, std::uint16_t yaw, bool inverse) {
    unsigned quarter = yaw / 1024;
    if (inverse) quarter = (4 - quarter) & 3;
    switch (quarter) {
    case 0: return p;
    case 1: return {{p[2], p[1], sub(0, p[0])}};
    case 2: return {{sub(0, p[0]), p[1], sub(0, p[2])}};
    default: return {{sub(0, p[2]), p[1], p[0]}};
    }
}
// Original0x434D0 tests only that the runtime scene's columns (scene+0x10,
// 0x43520) and rows (scene+0x14, 0x4353C) are nonzero, then indexes
// cell = columns*z + x (0x43564-0x43570). A scene's 126/370/1024 is one map's
// shape, never the format's, so only self-consistency is enforced here; the
// counts are asserted against the parsed level at build time.
void valid_scene(const TerrainCollision& scene) {
    if (!scene.columns || !scene.rows ||
        scene.grid_link_indices.size() != std::size_t(scene.columns) * scene.rows ||
        scene.pieces.size() != scene.links.size())
        throw Failure{TerrainStatus::UnsupportedScene, scene.map_offset, "scene_profile"};
}
const TerrainCollisionPiece& valid_piece(const TerrainCollision& scene, std::uint32_t index) {
    if (index >= scene.pieces.size()) throw Failure{TerrainStatus::InvalidData, scene.map_offset, "piece_index"};
    const auto& p = scene.pieces[index];
    if (p.model >= scene.models.size()) throw Failure{TerrainStatus::InvalidData, p.model_index_offset, "model_index"};
    if (!supported_rotation(p.pose)) throw Failure{TerrainStatus::UnsupportedRotation, p.pose_offset, "piece_rotation"};
    const auto& m = scene.models[p.model];
    if (m.faces.size() != std::size_t(m.floor_count) + m.ceiling_count + m.wall_count)
        throw Failure{TerrainStatus::InvalidData, m.header_offset, "collision_count"};
    return p;
}
template<class Visitor>
void visit_cell(const TerrainCollision& scene, std::uint32_t cell, Visitor visit) {
    if (cell >= scene.grid_link_indices.size()) throw Failure{TerrainStatus::InvalidData, scene.grid_offset, "grid_index"};
    auto index = scene.grid_link_indices[cell];
    for (std::size_t count = 0; index != -1; ++count) {
        if (count >= scene.links.size() || index < 0 || static_cast<std::size_t>(index) >= scene.links.size())
            throw Failure{TerrainStatus::InvalidData, scene.grid_offset + cell * 4, "grid_link"};
        const auto& link = scene.links[static_cast<std::size_t>(index)];
        const auto& p = valid_piece(scene, link.piece);
        if (!visit(link.piece, p, scene.models[p.model])) return;
        index = link.next_index;
    }
}
bool vertical_edges(const TerrainCollisionFace& face, const TerrainPosition& point, std::int32_t ny) noexcept {
    const auto threshold = sub(-64, sar(sub(4096, ny), 6));
    const std::size_t count = (face.flags & 1) ? 4 : 3;
    for (std::size_t i = 0; i < count; ++i) {
        const auto distance = sub(sar(dot32(normal(face.edges[i]), point), 12), face.edges[i].distance);
        if (distance < threshold) return false;
    }
    return true;
}
} // namespace

namespace {
std::uint64_t terrain_source_digest(const CastleHubLevelRecords& level) noexcept {
    std::uint64_t hash=14695981039346656037ull;
    for(auto byte:level.dpsx)hash=(hash^byte)*1099511628211ull;
    return hash;
}
}
bool TerrainCollision::matches_source(const CastleHubLevelRecords& level) const noexcept {
    return source_qualified_ && source==level.source &&
        dpsx_file_offset==level.dpsx_file_offset && map_offset==level.map_offset &&
        grid_offset==std::uint64_t(level.map_offset)+152 &&
        columns==level.map_columns && rows==level.map_rows &&
        level.map_offset<=level.dpsx.size() &&
        level.dpsx.size()-level.map_offset>=level.raw_map_header.size() &&
        std::memcmp(level.dpsx.data()+level.map_offset,level.raw_map_header.data(),
                    level.raw_map_header.size())==0 &&
        source_digest_==terrain_source_digest(level);
}

TerrainStatus build_terrain_collision(const CastleHubLevelRecords& level, TerrainCollision& output,
                                     TerrainError* error) noexcept {
    try {
        // The scene profile comes from the already-parsed level header; the
        // original query has no count equality anywhere. Only the native
        // allocation cap and the header's own self-consistency remain.
        if (level.dpsx.size() > max_castle_hub_wad_bytes)
            return fail(TerrainStatus::UnsupportedScene, 0, "dpsx_capacity", error);
        require_range(level, {level.map_offset, 152}, "map_header");
        const auto* h = level.dpsx.data() + level.map_offset;
        if (std::memcmp(h, level.raw_map_header.data(), 152) != 0 || u32(h) != level.pieces ||
            u32(h + 12) != level.map_cells || u32(h + 16) != level.map_columns ||
            u32(h + 20) != level.map_rows || u16(h + 24) != level.door_records)
            return fail(TerrainStatus::InvalidData, level.map_offset, "map_header", error);
        const std::uint32_t map_cells = level.map_cells, piece_count = level.pieces;
        TerrainCollision candidate;
        candidate.source = level.source; candidate.dpsx_file_offset = level.dpsx_file_offset;
        candidate.map_offset = level.map_offset; candidate.columns = level.map_columns; candidate.rows = level.map_rows;
        candidate.models.reserve(level.terrain_models.size());
        for (const auto& original : level.terrain_models) {
            require_range(level, original.header, "model_header");
            require_range(level, original.bound_data, "collision_payload");
            if (!original.terrain || original.header.size != 104 ||
                std::memcmp(level.dpsx.data() + original.header.offset, original.raw_header.data(), 104) != 0)
                return fail(TerrainStatus::InvalidData, original.header.offset, "model_header", error);
            TerrainCollisionModel m; m.header_offset = original.header.offset;
            const auto* mh = original.raw_header.data();
            m.floor_count = u16(mh + 92); m.ceiling_count = u16(mh + 94); m.wall_count = u16(mh + 96);
            const auto count = std::size_t(m.floor_count) + m.ceiling_count + m.wall_count;
            if (count != original.bound_records || count * 32 != original.bound_data.size)
                return fail(TerrainStatus::InvalidData, original.bound_data.offset, "collision_count", error);
            m.faces.reserve(count);
            for (std::size_t i = 0; i < count; ++i) {
                TerrainCollisionFace f;
                f.dpsx_offset = original.bound_data.offset + static_cast<std::uint32_t>(i * 32);
                std::copy_n(level.dpsx.data() + f.dpsx_offset, 32, f.raw.begin());
                f.flags = f.raw[0]; f.surface = f.raw[1]; f.plane = plane(f.raw.data() + 2);
                for (std::size_t j = 0; j < 4; ++j) f.edges[j] = plane(f.raw.data() + 8 + j * 6);
                m.faces.push_back(f);
            }
            candidate.models.push_back(std::move(m));
        }
        Reader r{level.dpsx, std::size_t(level.map_offset) + 152};
        candidate.grid_offset = static_cast<std::uint32_t>(r.at);
        const auto* grid = r.take(std::size_t(map_cells) * 4, "map_grid");
        const auto link_offset = static_cast<std::uint32_t>(r.at);
        const auto* links = r.take(std::size_t(piece_count) * 8, "piece_links");
        for (std::uint32_t i = 0; i < map_cells; ++i) {
            const auto raw = u32(grid + i * 4);
            if (raw != 0xffffffffu && ((raw & 7) || raw / 8 >= piece_count))
                return fail(TerrainStatus::InvalidData, candidate.grid_offset + 4 * i, "grid_link", error);
            candidate.grid_link_indices.push_back(raw == 0xffffffffu ? -1 : static_cast<std::int32_t>(raw / 8));
        }
        for (std::uint32_t i = 0; i < piece_count; ++i) {
            const auto piece = u32(links + i * 8), next = u32(links + i * 8 + 4);
            const auto offset = link_offset + i * 8;
            if (piece >= piece_count || (next != 0xffffffffu && ((next & 7) || next / 8 >= piece_count)))
                return fail(TerrainStatus::InvalidData, offset, "piece_link", error);
            candidate.links.push_back({piece, offset, next == 0xffffffffu ? -1 : static_cast<std::int32_t>(next / 8)});
        }
        r.take(256, "zone_header");
        if (u32(r.take(4, "zone_count")) != map_cells)
            return fail(TerrainStatus::InvalidData, static_cast<std::uint32_t>(r.at - 4), "zone_count", error);
        r.take(std::size_t(map_cells) * 4, "zone_data");
        if (r.at > level.dpsx.size() || level.dpsx.size() - r.at < 4)
            return fail(TerrainStatus::InvalidData, static_cast<std::uint32_t>(r.at), "lighting_marker", error);
        if (std::memcmp(level.dpsx.data() + r.at, "fvw\0", 4) == 0)
            r.take(4 + std::size_t(map_cells) * 2, "lighting_payload");
        const auto poses_offset = static_cast<std::uint32_t>(r.at);
        const auto* poses = r.take(std::size_t(piece_count) * 24, "piece_poses");
        const auto models_offset = static_cast<std::uint32_t>(r.at);
        const auto* indices = r.take(std::size_t(piece_count) * 4, "piece_models");
        for (std::uint32_t i = 0; i < piece_count; ++i) {
            TerrainCollisionPiece p;
            p.pose_offset = poses_offset + static_cast<std::uint32_t>(i * 24);
            p.model_index_offset = models_offset + static_cast<std::uint32_t>(i * 4);
            p.model = u32(indices + i * 4);
            for (std::size_t j = 0; j < 3; ++j) {
                p.pose.rotation[j] = u16(poses + i * 24 + j * 2);
                p.pose.position[j] = signed32(u32(poses + i * 24 + 8 + j * 4));
            }
            p.pose.rotation_padding = u16(poses + i * 24 + 6);
            p.pose.position_padding = u32(poses + i * 24 + 20);
            if (p.model >= candidate.models.size()) return fail(TerrainStatus::InvalidData, p.model_index_offset, "piece_model", error);
            if (!supported_rotation(p.pose)) return fail(TerrainStatus::UnsupportedRotation, p.pose_offset, "piece_rotation", error);
            candidate.pieces.push_back(p);
        }
        for (std::size_t i = 0; i < level.door_records; ++i) {
            TerrainDoorRecord d; d.dpsx_offset = static_cast<std::uint32_t>(r.at);
            const auto* p = r.take(84, "door_record"); std::copy_n(p, 84, d.raw.begin());
            for (std::size_t j = 0; j < 3; ++j) {
                d.source_cell[j] = signed32(u32(p + j * 4)); d.goto_raw[j] = signed32(u32(p + 12 + j * 4));
            }
            d.level_type = u32(p + 24); d.goto_rotation_flags = u16(p + 28); d.this_rotation_flags = u16(p + 30);
            d.draw_mode = u16(p + 48); d.move_forward = signed16(u16(p + 50));
            candidate.doors.push_back(d);
        }
        // Validate every source link, not merely currently occupied grid cells.
        for (std::size_t i = 0; i < candidate.links.size(); ++i) {
            auto cursor = static_cast<std::int32_t>(i);
            for (std::size_t steps = 0; cursor != -1; ++steps) {
                if (steps >= candidate.links.size())
                    return fail(TerrainStatus::InvalidData, candidate.links[i].dpsx_offset, "piece_link_cycle", error);
                cursor = candidate.links[static_cast<std::size_t>(cursor)].next_index;
            }
        }
        // The scene counts must match the parsed level (and each other), but
        // they are no longer pinned to the accepted corridor's numbers.
        if (candidate.models.size() != level.terrain_models.size() || candidate.pieces.size() != piece_count ||
            candidate.links.size() != candidate.pieces.size() ||
            candidate.grid_link_indices.size() != std::size_t(candidate.columns) * candidate.rows)
            return fail(TerrainStatus::InvalidData, level.map_offset, "scene_profile", error);
        candidate.source_digest_=terrain_source_digest(level);
        candidate.source_qualified_=true;
        output = std::move(candidate);
        if (error) *error = {};
        return TerrainStatus::Ok;
    } catch (const Failure& e) { return fail(e.status, e.offset, e.stage, error); }
      catch (const std::bad_alloc&) { return fail(TerrainStatus::AllocationFailure, 0, "allocation", error); }
      catch (...) { return fail(TerrainStatus::InvalidArgument, 0, "unexpected", error); }
}

TerrainStatus query_terrain_vertical(const TerrainCollision& scene, const TerrainVerticalQuery& query,
                                     TerrainVerticalContacts& output, TerrainError* error) noexcept {
    try {
        valid_scene(scene);
        if (query.vertical_bias < -65536 || query.vertical_bias > 65536)
            return fail(TerrainStatus::InvalidArgument, 0, "vertical_bias", error);
        const auto x = sar(query.position[0], 12), z = sar(query.position[2], 12);
        // Original0x43518/0x43534 read columns/rows from the runtime scene and
        // 0x43564-0x43570 addresses cell = columns*z + x (scene+0x40).
        const auto columns = static_cast<std::int32_t>(scene.columns);
        const auto rows = static_cast<std::int32_t>(scene.rows);
        if (x < 0 || z < 0 || x >= columns || z >= rows)
            return fail(TerrainStatus::OutOfBounds, scene.grid_offset, "grid_cell", error);
        TerrainVerticalContacts result; result.grid_cell = static_cast<std::uint32_t>(z * columns + x);
        std::int32_t below_limit = 1000000, above_limit = -1000000, ceiling_limit = -1000000;
        const auto surface_mask = (query.actor_flags & 0x08000000u) ? 0x10u : 0x20u;
        visit_cell(scene, result.grid_cell, [&](std::uint32_t piece_id, const TerrainCollisionPiece& piece,
                                               const TerrainCollisionModel& model) {
            ++result.tested_pieces;
            auto local = difference(query.position, piece.pose.position);
            local[1] = add(local[1], query.vertical_bias);
            local = rotate(local, piece.pose.rotation[1], true);
            for (std::size_t i = 0; i < model.faces.size(); ++i) {
                const auto& face = model.faces[i]; ++result.tested_faces;
                if (face.surface & surface_mask) continue;
                const auto n = normal(face.plane);
                const auto ny = n[1];
                if (!ny || (ny < 0 && !(query.actor_flags & 0x00200000u))) continue;
                const auto numerator = sub(mul(face.plane.distance, 4096), dot32(n, local));
                const auto delta = quotient(numerator, sub(0, ny), face.dpsx_offset);
                auto projected = local; projected[1] = sub(local[1], delta);
                if (delta >= -128) {
                    if (delta >= below_limit || ny <= 0 || !vertical_edges(face, projected, ny)) continue;
                    below_limit = delta;
                    result.floor_below_probe = {true, piece_id, piece.model, static_cast<std::uint32_t>(i),
                                               face.dpsx_offset, face.surface,
                                               add(projected[1], piece.pose.position[1]), delta};
                    if (query.actor_flags & 0x00100000u) return false;
                } else {
                    if (!((ny > 0 && delta > above_limit) || delta > ceiling_limit) ||
                        !vertical_edges(face, projected, ny)) continue;
                    TerrainContact contact{true, piece_id, piece.model, static_cast<std::uint32_t>(i), face.dpsx_offset,
                                           face.surface, add(projected[1], piece.pose.position[1]), delta};
                    if (ny > 0 && delta > above_limit) { result.floor_above_probe = contact; above_limit = delta; }
                    else { result.ceiling_above_probe = contact; ceiling_limit = delta; }
                }
            }
            return true;
        });
        output = result;
        if (error) *error = {};
        return TerrainStatus::Ok;
    } catch (const Failure& e) { return fail(e.status, e.offset, e.stage, error); }
      catch (...) { return fail(TerrainStatus::InvalidArgument, 0, "unexpected", error); }
}

TerrainStatus query_terrain_walls(const TerrainCollision& scene, const TerrainWallQuery& query,
                                TerrainWallContacts& output, TerrainError* error) noexcept {
    try {
        valid_scene(scene);
        if (query.radius < 0 || query.radius > 4096)
            return fail(TerrainStatus::InvalidArgument, 0, "radius", error);
        TerrainWallContacts result;
        const auto columns = static_cast<std::int32_t>(scene.columns);
        const auto rows = static_cast<std::int32_t>(scene.rows);
        const auto min_x = std::max(0, sar(sub(query.position[0], query.radius), 12));
        const auto max_x = std::min(columns - 1, sar(add(query.position[0], query.radius), 12));
        const auto min_z = std::max(0, sar(sub(query.position[2], query.radius), 12));
        const auto max_z = std::min(rows - 1, sar(add(query.position[2], query.radius), 12));
        const auto surface_mask = (query.actor_flags & 0x08000000u) ? 0x10u : 0x20u;
        for (auto x = min_x; x <= max_x; ++x) for (auto z = min_z; z <= max_z; ++z) {
            ++result.tested_cells;
            visit_cell(scene, static_cast<std::uint32_t>(z * columns + x),
                [&](std::uint32_t piece_id, const TerrainCollisionPiece& piece, const TerrainCollisionModel& model) {
                ++result.tested_pieces;
                auto local = difference(query.position, piece.pose.position);
                auto previous = difference(query.previous, piece.pose.position);
                local[1] = add(local[1], query.vertical_offset); previous[1] = add(previous[1], query.vertical_offset);
                local = rotate(local, piece.pose.rotation[1], true);
                previous = rotate(previous, piece.pose.rotation[1], true);
                const auto movement = difference(local, previous);
                for (std::size_t i = 0; i < model.faces.size(); ++i) {
                    ++result.tested_faces; const auto& f = model.faces[i]; const auto n = normal(f.plane);
                    if ((f.surface & surface_mask) || (!(query.interaction_flags & 0x100u) && n[1] > 2048) ||
                        (!n[0] && !n[2]) || dot32(movement, n) > 0) continue;
                    const auto distance = sub(sar(dot32(n, local), 12), f.plane.distance);
                    if (distance < -query.radius || distance >= query.radius) continue;
                    const auto disk_squared = sub(mul(query.radius, query.radius), mul(distance, distance));
                    const auto edge_min = sub(0, sar(mul(distance, 5), 2));
                    const std::size_t edge_count = (f.flags & 1) ? 4 : 3;
                    bool contained = true;
                    for (std::size_t e = 0; e < edge_count; ++e) {
                        const auto edge_d = sub(sar(dot32(normal(f.edges[e]), local), 12), f.edges[e].distance);
                        if (edge_d < 0 && (edge_d < edge_min || disk_squared < mul(edge_d, edge_d))) {
                            contained = false; break;
                        }
                    }
                    if (!contained) continue;
                    if (result.contacts.size() >= max_terrain_wall_contacts)
                        throw Failure{TerrainStatus::CapacityExceeded, f.dpsx_offset, "wall_contacts"};
                    TerrainWallContact contact;
                    contact.piece = piece_id; contact.model = piece.model; contact.face = static_cast<std::uint32_t>(i);
                    contact.dpsx_offset = f.dpsx_offset; contact.surface = f.surface;
                    contact.plane_distance = distance; contact.penetration = sub(query.radius, distance);
                    contact.normal_q12 = rotate(n, piece.pose.rotation[1], false);
                    contact.correction = {{sar(mul(contact.normal_q12[0], contact.penetration), 12), 0,
                                           sar(mul(contact.normal_q12[2], contact.penetration), 12)}};
                    for (std::size_t axis = 0; axis < 3; ++axis)
                        result.correction_sum[axis] = add(result.correction_sum[axis], contact.correction[axis]);
                    result.penetration_sum = add(result.penetration_sum, contact.penetration);
                    if (result.dominant_contact < 0 ||
                        (result.contacts[static_cast<std::size_t>(result.dominant_contact)].surface & 15) < (contact.surface & 15))
                        result.dominant_contact = static_cast<std::int32_t>(result.contacts.size());
                    result.contacts.push_back(contact);
                }
                return true;
            });
        }
        if (!result.contacts.empty()) for (std::size_t axis = 0; axis < 3; ++axis)
            result.average_correction[axis] = quotient(result.correction_sum[axis], static_cast<std::int32_t>(result.contacts.size()), 0);
        output = std::move(result);
        if (error) *error = {};
        return TerrainStatus::Ok;
    } catch (const Failure& e) { return fail(e.status, e.offset, e.stage, error); }
      catch (const std::bad_alloc&) { return fail(TerrainStatus::AllocationFailure, 0, "allocation", error); }
      catch (...) { return fail(TerrainStatus::InvalidArgument, 0, "unexpected", error); }
}

std::int32_t find_terrain_door(const TerrainCollision& scene, const TerrainPosition& position) noexcept {
    const auto x = sar(position[0], 12), y = sar(position[1], 12), z = sar(position[2], 12);
    std::int32_t nearest_y = 10000000, selected = -1;
    for (std::size_t i = 0; i < scene.doors.size(); ++i) {
        const auto& d = scene.doors[i];
        if (d.source_cell[0] != x || d.source_cell[2] != z) continue;
        const auto threshold = (d.goto_rotation_flags & 1) ? add(y, 1) :
                               ((d.goto_rotation_flags & 2) ? sub(y, 1) : y);
        if (d.source_cell[1] >= threshold && d.source_cell[1] < nearest_y) {
            nearest_y = d.source_cell[1]; selected = static_cast<std::int32_t>(i);
        }
    }
    return selected;
}
TerrainStatus prepare_terrain_door_action(const TerrainDoorRecord& door, const TerrainPosition& position,
                                         std::int32_t yaw_q12, TerrainDoorAction& output, TerrainError* error) noexcept {
    TerrainDoorAction action;
    action.position = position; action.yaw_q12 = yaw_q12;
    action.updates_pose = (door.this_rotation_flags & 4) == 0;
    if (action.updates_pose) {
        for (std::size_t i = 0; i < 3; ++i)
            action.position[i] = signed32(std::uint32_t(door.goto_raw[i]) & 0x0fffff00u);
        action.yaw_q12 = static_cast<std::int32_t>((door.goto_rotation_flags & 0x0ff0u) * 4096u);
    }
    if (!(door.goto_rotation_flags & 2) && door.move_forward != 0) {
        const auto angle = static_cast<std::uint16_t>(std::uint32_t(sar(action.yaw_q12, 12)) & 4095u);
        if (angle & 1023u) return fail(TerrainStatus::UnsupportedRotation, door.dpsx_offset, "door_heading", error);
        const auto direction = rotate({{0, 0, door.move_forward}}, angle, false);
        action.position[0] = add(action.position[0], direction[0]);
        action.position[2] = add(action.position[2], direction[2]);
    }
    action.request_transition_reset = true; action.request_scene_refresh = true;
    output = action;
    if (error) *error = {};
    return TerrainStatus::Ok;
}
} // namespace hp1native
