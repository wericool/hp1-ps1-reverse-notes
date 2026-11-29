#pragma once
#include <utility>
#include "renderer_d3d11.h"
#include "native_math.h"
#include <filesystem>
#include <string>
#include <vector>

namespace hp1native {
struct SceneAsset {
    Mesh mesh;
    Vec3 minimum{},maximum{};
    std::filesystem::path source;
    std::size_t source_vertices=0, source_faces=0;
    std::vector<Vec3> positions;                 // OBJ "v" records in file order
    std::vector<std::uint32_t> vertex_position;  // per mesh vertex: its OBJ position index
    std::vector<std::pair<float,float>> texcoords; // r607 item 184: OBJ "vt" records in file order (V flipped as the mesh)
};
// Reads derived OBJ/PNG assets, not an executable or live device state.
// The source Argonaut tools establish these world positions and UVs.
// Source and native world both use positiveY up; no vertical reflection.
bool load_scene_asset(const std::filesystem::path& obj,SceneAsset& out,std::string& error);
bool load_rgba_png(const std::filesystem::path&,std::vector<std::uint8_t>&,
                   std::uint32_t& width,std::uint32_t& height,std::string& error);
bool save_rgba_png(const std::filesystem::path& path,const std::vector<std::uint8_t>& pixels,
                   std::uint32_t width,std::uint32_t height,std::string& error);
}
