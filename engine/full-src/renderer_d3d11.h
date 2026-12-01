#pragma once

#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>

#include <cstdint>
#include <memory>
#include <string>
#include <vector>
#include <array>
#include <filesystem>
#include "native_tpsx_gpu_image.h"
#include "native_font_palette.h"

namespace hp1native {
class OwnedTpsxLoadPrefix;class OwnedFinuLoadPrefix;
class NativeSdkPadWindow;
class NativePresentationTimeSource;struct NativePresentationClockSnapshot;
class OwnedNativePacketDraw;
class OwnedNativeLoadingPrefix;
class NativeLoadingSceneLease;struct NativeLoadingSceneTrace;
enum class NativeLoadingProducer;struct NativeLoadingProcessWrite;struct NativeLoadingProcessSnapshot;
struct NativeLoadingDisplaySnapshot;
struct NativeLoadingCallerSnapshot;struct NativeMode3LoadingPrelude;struct NativeSceneLoadPreludeReceipt;struct NativeSceneEntryOrderReceipt;
struct NativeSceneCameraResetReceipt;
struct NativeTitleVblankReceipt;struct NativeTitleEntryCall;
struct NativeTitleLoadingPrelude;struct NativeSceneReuseState;
struct NativeLoadingBackdropSnapshot;struct NativeLoadingBackdropPlan;struct NativeFrontEnd;struct SceneFinishSnapshot;
class NativePalettedImageProfile;struct NativeTitlePictureCall;struct NativeTitleProcessState;struct NativePalettedImageSnapshot;struct TpsxImage;
class NativeSourceImageProfile;struct NativeSourceImageCall;struct NativeSourceImageSnapshot;
struct NativeGraphicsColourPlan;
class OwnedFrontEndHeap;
class OwnedNativeLoadingPackets;
struct NativeOrderingFrameState;struct NativeOrderingFramePlan;struct NativeGraphicsFrameScene;class NativeGraphicsPacketFrame;class OwnedNativePacketStorage;class NativeColdSceneContext;
struct NativeGraphicsSdkSnapshot;
struct NativeGraphicsLiveLayoutSnapshot;
struct NativeGraphicsDisplaySnapshot;
struct NativeGraphicsOrderingSnapshot;
struct NativeGraphicsGameFrameSnapshot;
struct NativeGraphicsGameFramePlan;
struct NativeGraphicsGamePendingSnapshot;
class OwnedDpsxLoadPrefix;
class NativeGraphicsSceneColourPublication;
struct TpsxImage;

struct Vertex {
    float x, y, z;
    float u, v;
};

struct Mesh {
    std::vector<Vertex> vertices;
    std::vector<std::uint32_t> indices;
    std::vector<std::uint8_t> rgba;
    std::uint32_t texture_width = 0;
    std::uint32_t texture_height = 0;
};

// Direct D3D11 rendering, including typed native draws compiled from owned
// source packet data. No guest CPU or device emulation.
class RendererD3D11 {
    friend bool native_feedback_research_background(RendererD3D11&,std::uint32_t,std::vector<std::uint16_t>&,std::string&);
public:
    RendererD3D11();
    explicit RendererD3D11(std::shared_ptr<NativePresentationTimeSource>);
    ~RendererD3D11();
    RendererD3D11(const RendererD3D11&) = delete;
    RendererD3D11& operator=(const RendererD3D11&) = delete;

    bool init(HWND window, std::string& error);
    bool resize(std::uint32_t width, std::uint32_t height, std::string& error);
    bool device_healthy() const noexcept;
    // Actual first10604/106A8/11230 SDK prefix on a fresh device. Owns its SDK
    // state for the whole renderer lifetime,independent of scene activation.
    // This does not claim the pending11288 layout/OT/submission continuation.
    bool boot_source_graphics_sdk(const std::filesystem::path& gam,std::string& error);
    bool boot_source_pad_transport(const std::filesystem::path& gam,std::string& error);
    NativeSdkPadWindow* source_pad_transport()noexcept;
    const NativeGraphicsSdkSnapshot* source_graphics_sdk()const noexcept;
    const NativePresentationClockSnapshot* source_presentation_clock()const noexcept;
    bool sample_source_presentation_clock(NativePresentationClockSnapshot&,std::string&);
    // Source11C44 file/heap/VRAM leaf; caller mode/lifetime admission is separate.
    bool load_source_image_11c44(const NativeSourceImageProfile&,const std::filesystem::path& archive,const NativeSourceImageCall&,
        OwnedFrontEndHeap&,NativeSourceImageSnapshot&,std::string&);
    bool reset_source_background_colour_111cc(NativeGraphicsColourPlan&,std::string&);
    bool boot_source_graphics_layout(const std::filesystem::path& gam,std::string& error);
    const NativeGraphicsLiveLayoutSnapshot* source_graphics_layout()const noexcept;
    bool boot_source_draw_environment(const std::filesystem::path& gam,std::string& error);
    bool readback_source_surface(std::vector<std::uint8_t>& rgba,std::string& error);
    bool boot_source_display_environment(const std::filesystem::path& gam,std::string& error);
    const NativeGraphicsDisplaySnapshot* source_graphics_display()const noexcept;
    bool readback_source_display(std::vector<std::uint8_t>& rgba,std::string& error);
    // Copy the completed scanout to the current PC frame, nearest sampled in a
    // 4:3 viewport. Does not run source GPU phases or consume source state.
    bool draw_source_display(std::string& error);
    // Actual GPU RGB plus the bit15 ownership learned from completed draws.
    // Unknown words remain marked0 in the separate known vector.
    bool readback_source_framebuffer(std::vector<std::uint16_t>& words,std::vector<std::uint8_t>& known,std::string& error);
    bool boot_source_ordering(const std::filesystem::path& gam,std::string& error);
    const NativeGraphicsOrderingSnapshot* source_graphics_ordering()const noexcept;
    bool boot_source_graphics_tail(const std::filesystem::path& gam,std::string& error);
    bool render_source_packet_candidate(const NativeGraphicsPacketFrame&,const NativeColdSceneContext&,OwnedNativePacketDraw&,std::string&);
    bool readback_source_packet_candidate(const OwnedNativePacketDraw&,std::vector<std::uint8_t>&,std::vector<std::uint8_t>&,std::string&,std::vector<std::uint8_t>* framebuffer_bit15=nullptr);
    // Publishes the exact immutable candidate into the persistent native
    // framebuffer after observed host wait and previous-buffer scanout.
    // Completes backend1150C/141C4 work;does not certify missing game callers.
    bool publish_source_packet_candidate(const OwnedNativePacketDraw&,const NativeColdSceneContext&,std::string&);
    const NativeGraphicsGameFrameSnapshot* source_game_frame()const noexcept;
    std::uint64_t source_image_uploads()const noexcept;
    bool complete_source_draw_sync(std::string&)const;
    bool begin_source_game_frame(const std::filesystem::path&,const NativeColdSceneContext&,std::string&);
    bool prepare_source_loading_prefix(const std::filesystem::path&,std::uint32_t,bool,OwnedNativeLoadingPrefix&,std::string&);
    bool validate_source_loading_prefix(const OwnedNativeLoadingPrefix&,std::string&)const;
    bool readback_source_loading_prefix(const OwnedNativeLoadingPrefix&,std::vector<std::uint8_t>&,std::string&)const;
    bool observe_source_loading_scene(const NativeLoadingSceneLease&,std::string&);
    void retire_source_loading_scene()noexcept;
    NativeLoadingSceneLease source_loading_scene_lease()const;
    NativeLoadingSceneTrace source_loading_scene_trace()const;
    NativeLoadingProcessSnapshot source_loading_process()const;
    NativeLoadingDisplaySnapshot source_loading_display()const;
    NativeLoadingBackdropSnapshot source_loading_backdrop()const;
    NativeLoadingCallerSnapshot source_loading_caller()const;
    bool prepare_source_loading_packets(const std::filesystem::path&,const NativeLoadingSceneLease&,OwnedNativeLoadingPackets&,std::string&);
    bool validate_source_loading_packets(const OwnedNativeLoadingPackets&,std::string&)const;
    bool render_source_loading_packets(const std::filesystem::path&,const OwnedNativeLoadingPackets&,OwnedNativePacketDraw&,std::string&);
    bool service_source_loading_callbacks(const std::filesystem::path&,std::string&);
    bool finish_source_game_frame(const OwnedNativePacketDraw&,const NativeColdSceneContext&,std::string&);
    const NativeGraphicsGamePendingSnapshot* source_game_frame_pending()const noexcept;
    bool validate_source_packet_frame(const NativeGraphicsPacketFrame&,const NativeColdSceneContext&,std::string&)const;
    bool boot_source_first_submission(const std::filesystem::path& gam,std::string& error);
    const std::array<std::uint32_t,6>* source_graphics_draw_state()const noexcept;
    bool boot_source_first_frame(const std::filesystem::path& gam,std::string& error);
    bool prepare_source_scene_colour(const OwnedDpsxLoadPrefix&,NativeGraphicsSceneColourPublication&,std::string& error);
    bool publish_source_scene_colour(NativeGraphicsSceneColourPublication&)noexcept;
    bool set_mesh(const Mesh& mesh, std::string& error);
    using MeshId = std::uint32_t;
    bool upload_mesh(const Mesh& mesh, MeshId& id, std::string& error);
    // Release this exact generation; a stale handle never names a later scene.
    bool release_mesh(MeshId id) noexcept;
    std::array<std::size_t,2> mesh_residency()const noexcept; // live / allocated slots
    // R16_UINT level words + per-word byte-known bits and stored descriptors.
    // Uses this renderer's real device, waits for GPU upload completion, and
    // publishes only after all resources succeed. Reserved16 journal slots are
    // not uploaded as initialized descriptors. No guest command/GPU execution.
    bool upload_tpsx_image(const TpsxImage&,OwnedNativeTpsxGpuImage&,std::string& error);
    bool tpsx_image_matches(const OwnedNativeTpsxGpuImage&,const TpsxImage&)const noexcept;
    bool upload_font_bitmap(const std::vector<std::uint16_t>&,std::uint32_t word_width,std::uint32_t height,std::uint16_t source_x,std::uint16_t source_y,OwnedNativeFontBitmap&,std::string&);
    bool readback_font_bitmap(const OwnedNativeFontBitmap&,std::vector<std::uint16_t>&,std::string&);
    bool upload_font_palette(const std::array<std::uint16_t,16>&,std::uint16_t source_x,std::uint16_t source_y,OwnedNativeFontPalette&,std::string&);
    bool font_palette_matches(const OwnedNativeFontPalette&,const std::array<std::uint16_t,16>&,std::uint16_t source_x,std::uint16_t source_y)const noexcept;
    bool readback_font_palette(const OwnedNativeFontPalette&,std::array<std::uint16_t,16>&,std::string&);
    // Explicit QA: actual GPU staging readback, not retained CPU bytes.
    bool readback_tpsx_image(const OwnedNativeTpsxGpuImage&,std::vector<std::uint8_t>&,
                            std::vector<std::uint8_t>& known,std::string& error);
    bool readback_tpsx_descriptors(const OwnedNativeTpsxGpuImage&,
                                  std::vector<std::array<std::uint8_t,12>>&,std::string& error);
    bool update_vertices(MeshId id, const std::vector<Vertex>& vertices, std::string& error);
    // Atomically replace the native mesh image/view; geometry and MeshId stay owned.
    bool replace_mesh_texture(MeshId id, std::uint32_t width, std::uint32_t height,
                              const std::vector<std::uint8_t>& rgba, std::string& error);
    // Stage UV/geometry buffer and image together, then publish all handles.
    bool replace_mesh_material(MeshId id, const std::vector<Vertex>& vertices,
                               std::uint32_t width, std::uint32_t height,
                               const std::vector<std::uint8_t>& rgba, std::string& error);
    bool draw_mesh(MeshId id, const float mvp[16], std::string& error);
    // Original effect texels: RGB/binary alpha and a separate raw STP bit.
    // The returned mesh handle owns an effect-only image, not ordinary alpha.
    bool upload_effect_image(std::uint32_t width,std::uint32_t height,
        const std::vector<std::uint8_t>& rgba,const std::vector<std::uint8_t>& stp,MeshId& id,std::string& error);
    // Corners TL/TR/BL/BR in client pixels, z in D3D 0..1, with explicit UVs.
    // RGB 128 is neutral modulation. Semi-enabled draws blend only STP texels.
    // Modes 0..3: B/2+F/2, B+F, B-F, B+F/4. Depth testing never writes depth.
    bool draw_effect_quad(MeshId image,const std::array<Vertex,4>& corners,
        const std::array<std::uint8_t,3>& colour,bool semi,unsigned mode,bool depth_test,std::string& error);
    // One primitive composed of nonoverlapping quads (e.g. source line pixels).
    // Same image/colour/depth policy as draw_effect_quad; bounded to4096 quads.
    bool draw_effect_quads(MeshId image,const std::vector<std::array<Vertex,4>>& quads,
          const std::array<std::uint8_t,3>& colour,bool semi,unsigned mode,bool depth_test,std::string& error);
    // Untextured G4 with original independent RGB bytes at all four vertices.
    bool draw_effect_gouraud_quad(const std::array<Vertex,4>& corners,
          const std::array<std::array<std::uint8_t,3>,4>& colour,bool semi,unsigned mode,bool depth_test,std::string& error);
    // r607 0x152 lights (native-map-light.h): world xyz, radius and channels in source terms; 0 lights = draw_mesh.
    struct MapLight { float position[3]; float radius; float shift_distance; float shift_intensity; float channels[3]; };
    // 56390 map depth cue: SZ = dot(row, position) in source units; far_z == 0 disables.
    struct MapFog { float row[4]; float near_z; float shift; float third; float far_z; };
    bool draw_mesh_lit(MeshId id, const float mvp[16], const MapLight* lights, unsigned count, std::string& error, const MapFog* fog = nullptr);
    // Per-vertex PS1 colour bytes (R, G, B, unused) for draw_mesh_lit; the map texel is modulated by colour / 128.
    bool set_mesh_colours(MeshId id, const std::vector<std::uint32_t>& rgba, std::string& error);

    bool begin_frame(std::string& error, const float clear_rgba[4] = nullptr);
    // Column-major MVP. The projection must use D3D's 0..1 clip-depth range.
    bool draw_frame(const float mvp[16], std::string& error);
    // Straight RGBA, top-left screen coordinates in actual client pixels.
    // Drawn at this point in the frame; text disables depth and uses alpha blend.
    bool draw_text_rgba(const std::uint8_t* rgba,
                        std::uint32_t width, std::uint32_t height,
                        std::uint32_t stride_bytes,
                        float x, float y, float screen_width, float screen_height,
                        float opacity, std::string& error);
    // r607 item 90: blend of the following draw_text_rgba calls: 0 alpha (default), 1 additive (dst + src * a), 2 subtractive
    // (dst - src * a) = the PS1 semi-transparency modes 1 / 2. Reset to 0 before other drawing.
    bool set_text_blend(unsigned mode, std::string& error);
    bool present(bool vsync, std::string& error, bool* displayed = nullptr);
    // Native PC policy for the original Center Screen (77814 / 77818 via 1120C): the whole composed frame
    // (scene and overlays) moves by this many client pixels from the next begin_frame on.
    void set_display_offset(float x, float y) noexcept;
    // 25138/1120C consumes the current 77814/18; 33C34 supplies the loaded values.
    bool store_source_load_slot_offset(const std::array<std::uint32_t,2>&,std::string&);
    bool apply_source_display_offset(std::string& error,const std::array<std::uint32_t,2>* loaded=nullptr);
    // Explicit QA capture; call before Present. Copies the composed backbuffer.
    bool readback_rgba(std::vector<std::uint8_t>& pixels,
                       std::uint32_t& width, std::uint32_t& height,
                       std::string& error);

    bool using_warp() const noexcept;
    const std::string& adapter_name() const noexcept;
    std::uint32_t width() const noexcept;
    std::uint32_t height() const noexcept;

private:
    friend class NativePcSession;
    bool accept_source_title_heap_return(const std::filesystem::path&,const NativeLoadingCallerSnapshot&,
        const OwnedFrontEndHeap&,std::uint32_t,std::uint64_t,std::string&);
    bool prepare_source_retained_background_caller(const std::filesystem::path&,const NativeColdSceneContext&,unsigned,NativeLoadingCallerSnapshot&,std::string&);
    bool finish_source_retained_background_caller(const NativeColdSceneContext&,unsigned,NativeLoadingCallerSnapshot&,std::string&);
    bool wait_source_story_menu_vblank(const std::filesystem::path&,const NativeColdSceneContext&,std::uint64_t,NativeTitleVblankReceipt&,std::string&);
    bool wait_source_retained_menu_vblank(const std::filesystem::path&,std::uint64_t,std::uint32_t,std::uint64_t,std::uint32_t,
        std::uint64_t,NativeTitleVblankReceipt&,std::string&);
    bool wait_source_load_menu_vblank(const std::filesystem::path&,const NativeColdSceneContext&,
        const struct NativeLoadMenuEntryCall&,std::uint64_t,NativeTitleVblankReceipt&,std::string&);
    bool wait_source_title_vblank(const std::filesystem::path&,const NativeColdSceneContext&,
        std::uint64_t,std::uint64_t,const NativeTitleEntryCall&,NativeTitleVblankReceipt&,std::string&);
    bool upload_source_menu_palette(const NativeColdSceneContext&,const struct NativeMenuPaletteUpload&,TpsxImage&,
        OwnedNativeTpsxGpuImage&,struct NativeMenuPaletteUploadReceipt&,std::string&);
    bool acknowledge_source_menu_palette(const NativeColdSceneContext&,std::string&);
    bool load_source_image_1183c(const NativePalettedImageProfile&,const std::filesystem::path&,
        const NativeTitlePictureCall&,std::uint64_t,OwnedFrontEndHeap&,NativeTitleProcessState&,
        TpsxImage&,OwnedNativeTpsxGpuImage&,NativePalettedImageSnapshot&,std::string&);
    bool finish_source_title_loading_caller(const std::filesystem::path&,const NativeColdSceneContext&,
        std::uint32_t,std::string&);
    bool accept_source_title_entry_return(const std::filesystem::path&,const NativeColdSceneContext&,unsigned,std::string&);
    bool accept_source_title_loader_return(const std::filesystem::path&,OwnedFrontEndHeap&,const SceneFinishSnapshot&,
        const OwnedDpsxLoadPrefix&,const OwnedTpsxLoadPrefix&,const OwnedFinuLoadPrefix&,std::uint32_t,
        const std::array<std::uint32_t,4>&,std::uint64_t,std::string&);
    bool prepare_source_title_loading_caller(const std::filesystem::path&,const NativeTitleLoadingPrelude&,
        const NativeSceneLoadPreludeReceipt&,const NativeSceneReuseState&,std::uint64_t,std::uint64_t,
        NativeLoadingCallerSnapshot&,std::string&);
    bool prepare_source_mode3_loading_caller(const std::filesystem::path&,NativeFrontEnd&,std::string&);
    bool prepare_source_mode3_loading_caller_impl(const std::filesystem::path&,const NativeMode3LoadingPrelude&,NativeLoadingCallerSnapshot&,std::string&);
    bool prepare_source_world_loading_caller(const std::filesystem::path&,const NativeMode3LoadingPrelude&,const NativeSceneLoadPreludeReceipt&,
        std::uint64_t,std::uint64_t,NativeLoadingCallerSnapshot&,std::string&);
    bool finish_source_loading_caller_prefix(const std::filesystem::path&,NativeLoadingCallerSnapshot&,std::string&);
    bool accept_source_loading_scene_return(const std::filesystem::path&,OwnedFrontEndHeap&,
        const SceneFinishSnapshot&,const std::array<std::uint32_t,4>&,std::uint64_t,std::string&);
    bool accept_source_loading_heap_return(const std::filesystem::path&,const NativeLoadingCallerSnapshot&,
        const OwnedFrontEndHeap&,std::uint64_t,std::string&);
    bool accept_source_loading_entry_return(const std::filesystem::path&,const NativeLoadingCallerSnapshot&,
        const NativeLoadingSceneLease&,unsigned,std::uint64_t,std::string&);
    bool accept_source_loading_camera_return(const std::filesystem::path&,const NativeLoadingCallerSnapshot&,
        const NativeSceneCameraResetReceipt&,std::string&);
    bool finish_source_loading_caller(const std::filesystem::path&,const NativeLoadingCallerSnapshot&,
        const NativeLoadingSceneLease&,const NativeSceneEntryOrderReceipt&,std::uint32_t,std::string&);
    bool require_source_loading_disabled_for_scene_entry(std::string&)const;
    bool observe_source_loading_title_boot(const std::filesystem::path&,const NativeFrontEnd&,std::string&);
    bool plan_source_loading_backdrop(const std::filesystem::path&,const NativeFrontEnd&,const SceneFinishSnapshot&,NativeLoadingBackdropPlan&,std::string&);
    bool plan_source_loading_backdrop(const std::filesystem::path&,const std::array<std::uint32_t,4>&,const SceneFinishSnapshot&,NativeLoadingBackdropPlan&,std::string&);
    bool publish_source_loading_backdrop(const NativeLoadingBackdropPlan&,const std::vector<std::uint8_t>&,std::string&);
    bool prepare_source_loading_packets_impl(const std::filesystem::path&,const NativeLoadingSceneLease&,OwnedNativeLoadingPackets&,std::string&,bool);
    bool prepare_source_loading_prefix_impl(NativeGraphicsGameFramePlan&&,const OwnedNativeLoadingPackets*,OwnedNativeLoadingPrefix&,std::string&);
    bool publish_source_loading_callback(const OwnedNativeLoadingPrefix&,const OwnedNativePacketDraw&,const NativeLoadingProcessSnapshot&,std::string&);
    bool render_source_packet_candidate_impl(const NativeGraphicsPacketFrame&,const NativeColdSceneContext*,OwnedNativePacketDraw&,std::string&);
    friend class NativeColdSceneContext;
    bool consume_source_loading_producer(NativeLoadingProducer,const std::vector<NativeLoadingProcessWrite>&,std::string&);
    bool consume_source_loading_ordering_scene(const OwnedDpsxLoadPrefix&,bool,std::string&);
    bool begin_source_cpu_ordering(const std::filesystem::path&,const NativeGraphicsFrameScene&,const OwnedNativePacketStorage&,const OwnedNativeTpsxGpuImage&,const std::vector<std::array<std::uint8_t,12>>&,NativeOrderingFramePlan&,std::string&);
    bool publish_source_cpu_ordering(NativeGraphicsPacketFrame&,const NativeColdSceneContext&,std::string&);
    bool publish_source_font_ordering(const NativeGraphicsFrameScene&,const NativeOrderingFrameState&,std::uint64_t,std::string&);
    friend bool prepare_source_packet_frame_from_scene(RendererD3D11&,const std::filesystem::path&,const NativeGraphicsFrameScene&,const OwnedNativePacketStorage&,const OwnedNativeTpsxGpuImage&,const std::vector<std::array<std::uint8_t,12>>&,NativeGraphicsPacketFrame&,std::string&,const NativeOrderingFramePlan*);
    bool prepare_source_packet_frame(const std::filesystem::path&,const NativeGraphicsFrameScene&,const OwnedNativePacketStorage&,const OwnedNativeTpsxGpuImage&,const std::vector<std::array<std::uint8_t,12>>&,NativeGraphicsPacketFrame&,std::string&,const NativeOrderingFramePlan*);
    friend struct RendererResizeFixture;
    friend struct RendererSourceDrawFixture;
    friend struct RendererSourceDisplayFixture;
    struct State;
    std::unique_ptr<State> state_;
};

} // namespace hp1native
