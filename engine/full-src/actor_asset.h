#pragma once

#include <array>
#include <cstdint>
#include <filesystem>
#include <string>
#include <vector>

namespace hp1native {

struct ActorSourceSpan { std::uint32_t offset = 0, bytes = 0; };
struct ActorPoint {
    std::array<std::int16_t, 3> position{};
    std::uint16_t countdown = 0;
    std::uint32_t group = 0;
};
struct ActorFace {
    std::array<std::int16_t, 3> normal{};
    std::uint16_t countdown = 0;
    std::array<std::uint16_t, 4> vertices{};
    std::uint16_t texture = 0, flags = 0;
    bool quad() const noexcept { return (flags & 0x0800u) != 0; }
};
struct ActorModel {
    ActorSourceSpan source;
    std::array<std::uint8_t, 0x68> raw_header{};
    std::vector<ActorPoint> vertices, normals;
    std::vector<ActorFace> faces;
    std::vector<std::uint8_t> extended_records;
    std::uint32_t group_count = 0;
};
struct ActorTexture {
    std::array<std::uint8_t, 12> raw{};
    // Top-origin UVs for the existing 1024x1024 Argonaut RGBA atlas.
    std::array<std::array<float, 2>, 4> uv{};
};
struct ActorGroupSample {
    // Quaternion w,x,y,z (Q12), or 9 signed Q12 matrix words, unmodified.
    std::array<std::int16_t, 9> rotation{};
    std::array<std::int16_t, 3> translation{};
    // Original new-format u16; old matrix records have no index, so use ordinal.
    std::uint16_t raw_frame_index = 0;
};
struct ActorAnimation {
    ActorSourceSpan source;
    std::array<std::uint32_t, 12> raw_header{};
    std::uint32_t total_frames = 0, stored_frames = 0, group_count = 0;
    bool matrix_format = false;
    std::vector<std::uint32_t> flags, frame_table, stored_frame_table;
    std::vector<std::array<std::uint32_t, 2>> additional_frame_table;
    std::vector<std::vector<ActorGroupSample>> samples;
    // New-format indices must be strictly ordered and within total_frames.
    // Old matrix clips use ordinals. This does not prove retail playback rate.
    bool sample_indices_valid = false;
};
struct ActorArchive {
    std::filesystem::path source;
    ActorSourceSpan dpsx;
    std::vector<ActorTexture> textures;
    std::vector<ActorModel> models;
    std::vector<ActorAnimation> animations;
};
struct ActorRenderVertex { float x, y, z, u, v; };
struct ActorRenderMesh {
    std::vector<ActorRenderVertex> vertices;
    std::vector<std::uint32_t> indices;
    // One original texture and flags entry per triangle, retained for materials.
    std::vector<std::uint16_t> triangle_textures, triangle_flags;
};

// Europe HP1 raw WAD parser. No PS1 runtime or automatic actor/clip selection.
// Failure leaves out unchanged; all ranges/counts are bounded to source bytes.
bool load_actor_archive(const std::filesystem::path& wad, ActorArchive& out,
                        std::string& error);

// Original local vertex groups with identity transforms. This is a bind-pose
// asset view, not an inferred initial animation or playback state.
bool pose_actor_bind(const ActorArchive& archive, std::uint32_t model,
                     ActorRenderMesh& out, std::string& error);

// Explicit IDs are selections, NOT proof of a Harry/action binding.
// Output is actor-LOCAL source/1024, Y up (negated local source Y).
// World actor placement/rotation is separate and is not changed by this API.
// Group rotation matches the existing Argonaut row-vector pose convention.
bool pose_actor_sample(const ActorArchive& archive, std::uint32_t model,
                       std::uint32_t animation, std::uint32_t sample,
                       ActorRenderMesh& out, std::string& error);
bool blend_actor_samples(const ActorArchive& archive, std::uint32_t model,
                         std::uint32_t animation, std::uint32_t first,
                         std::uint32_t second, float alpha,
                         ActorRenderMesh& out, std::string& error);

// Fractional source frame coordinate, not seconds/FPS. Uses each group's stored
// u16 indices only when sample_indices_valid; no guessed uniform compressed timing.
bool pose_actor_frame(const ActorArchive& archive, std::uint32_t model,
                      std::uint32_t animation, float frame,
                      ActorRenderMesh& out, std::string& error);

} // namespace hp1native
