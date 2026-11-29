#pragma once
#include "native_cold_scene.h"
#include "renderer_d3d11.h"
#include <memory>
namespace hp1native {
struct NativeWorldRenderStats {
    std::uint64_t actor_box_culled=0;
    std::uint64_t particle_sprite_draws=0,particle_sprite_culled=0,particle_image_uploads=0;
    std::uint64_t particle_trail_draws=0,particle_trail_culled=0;
    std::uint64_t counter_effect_draws=0;
    std::uint64_t scene_loads=0,refreshes=0,pose_uploads=0,material_uploads=0,draw_calls=0,lit_frames=0;
    std::uint32_t model_bound=0,eligible=0,source_hidden=0,animated=0;
    std::uint64_t secondary_pose_uploads=0,primary_pose_uploads=0;
    std::uint32_t map_piece_vertices=0,map_matched=0,map_unmatched=0,map_ambiguous=0,map_unresolved=0;
    std::uint64_t map_colour_uploads=0; // OBJ <-> DPSX colour binding
    std::uint64_t actor_lit_draws=0,actor_unlit_draws=0,actor_fade_hidden=0,actor_colour_uploads=0,actor_fog_draws=0,actor_fog_hidden=0; // r607 items 98/99 GTE NCT + fog
    std::int32_t actor_fog_near=0,actor_fog_far=0,actor_depth_max=0; // last fog range, deepest lit actor $fp
    std::int32_t map_fog_near=0,map_fog_far=0; // r607 item 99 map depth cue range
    std::uint32_t map_piece_swap_state=0; // r607 item 184: 1 tri->piece map exact, 2 file/scene tables consistent
    std::uint64_t map_piece_rebuilds=0;std::uint32_t map_pieces_swapped=0;
    std::uint32_t actor_light_state=0; // bits: 1 scene, 2 map, 4 tables, 8 marker 0x78AD4, 16 light view, 32 actor inputs known
};
// Read-only presentation of the ACTUAL owned native world. No viewer tick,
// game-state copies, guessed actor IDs or render-FPS-driven ASL effects.
// A0/cell visibility is published by the same native world before actor quanta.
class NativeWorldRenderer {
    struct Impl;std::unique_ptr<Impl> impl_;
public:
    NativeWorldRenderer();~NativeWorldRenderer();
    NativeWorldRenderer(const NativeWorldRenderer&)=delete;
    NativeWorldRenderer& operator=(const NativeWorldRenderer&)=delete;
    void reset()noexcept;
    // r607 item 203: view = the current source view (eye [0x78994..]) for the 0x1F8E4 far-model (+CC) choice; nullptr refuses a +CC actor.
    bool synchronize(const std::filesystem::path& root,const NativeColdSceneContext&,RendererD3D11&,std::string&,const NativeSourceViewState* view=nullptr);
    bool draw(RendererD3D11&,const NativeSourceViewState&,std::string&);
    bool ready()const noexcept;
    const NativeWorldRenderStats& stats()const noexcept;
};
}
