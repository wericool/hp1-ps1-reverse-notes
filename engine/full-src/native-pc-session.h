#include "native-main-tail-budget.h"
#pragma once
#include "native-world-frame-driver.h"
#include "native-windows-pad.h"
#include "native-game-over.h"
#include "native-hud-process-data.h"
#include <array>
#include <memory>
#include <optional>
namespace hp1native {
struct NativeSdkPadWindowSnapshot;
struct NativeMainPadPrefixReceipt;
struct NativePauseReleaseReceipt;
struct NativeModePadEdgesReceipt;
struct NativeModalPrimaryInputReceipt;
struct NativeMode8EntryReceipt;
struct NativeMode3ReturnEntryReceipt;
struct NativeMode2ReturnEntryReceipt;
struct NativeTitleProcessState;
struct NativeTitleFrameReceipt;
struct NativeModelRenderCapture;
// Native Windows caller for the translated game APIs. It owns ONE current
// world/process/input/listener. No oracle, pre-executed test scripts or viewer.
// The first bootstrap step is neutral, before host gameplay input is enabled.
class NativePcSession {
    struct Impl;
    std::unique_ptr<Impl> impl_;
    std::optional<ParticleCounterRegion> retired_counter_region_;
    std::optional<OwnedProcessFrameBudget> retired_word167_process_;
    std::optional<NativeHudProcessSnapshot> retired_hud_process_;
    std::optional<NativeActorLightTable> retired_actor_lights_;
    std::optional<NativeSceneSetupProcessPreimage> retired_scene_setup_;
    std::optional<std::array<std::uint32_t,2>> retired_secondary_input_;
    void retain_counter_region();
    struct FrontEnd;
    std::unique_ptr<FrontEnd> front_;
    std::filesystem::path save_file_;
    bool vibration_pad_=false,music_enabled_=false;
    bool gameplay_gpu_frames_=false;
    bool start_game(const std::filesystem::path&,const std::filesystem::path&,const NativeFrontEnd*,
        RendererD3D11&,std::string&,std::size_t,std::uint32_t mode=3);
    bool advance_source_menu_world(const struct NativeMenuWorldFrame&,std::string&);
    bool begin_source_menu_cpu_frame(std::string&);
    bool finish_source_menu_frame(const NativeRawPad&,std::string&);
    bool advance_source_title(const NativeRawPad&,std::string&);
    bool finish_source_returned_game(NativeMode3ReturnEntryReceipt&,std::unique_ptr<NativeColdSceneContext>&,const NativeColdSceneContext*,std::string&);
    bool advance_source_story_menu(const NativeRawPad&,std::string&);
    bool advance_source_loaded_game(std::string&);
    bool advance_source_load_menu(const NativeRawPad&,std::string&);
    bool advance_world(const NativeRawPad&,std::uint32_t,std::string&);
public:
    NativePcSession();
    // Diagnostic composition for admitted ordinary mode3 presentations only.
    // Must be enabled before first gameplay;other GPU callers remain explicit.
    bool enable_gameplay_gpu_frames(std::string&);
    ~NativePcSession();
    NativePcSession(const NativePcSession&)=delete;
    NativePcSession& operator=(const NativePcSession&)=delete;
    // Explicit host work slice,1..65536. A slice preserves36F78 continuation;
    // resuming never repeats input, animation or RNG effects, or starts a frame.
    bool start_new_game(const std::filesystem::path& gam,const std::filesystem::path& archive,
        RendererD3D11&,std::string&,std::size_t host_actor_budget=2048);
    // r607 PC front end (native-front-end.h): the original load menu (mode 6, E84 = 1) before any scene; advance() runs it on the
    // pad until it finishes, then mode 3 cold-loads the image's scene (saved game after "Load and continue", or the new game).
    // Item 84: entry = where it opens (the title after boot / after Quit Game, or the load menu as items 70..83).
    bool start_front_end(const std::filesystem::path& gam,const std::filesystem::path& archive,RendererD3D11&,std::string&,
        std::size_t host_actor_budget=2048,NativeFrontEndEntry entry=NativeFrontEndEntry::LoadMenu);
    // While the front end is open: its state, last frame's calls and the strings to draw them (original + PC wording).
    const NativeFrontEnd* front_end()const noexcept;
    const NativeSaveMenuResult* front_end_screen()const noexcept;
    const hp1_native::text::GameStrings* front_end_strings()const noexcept;
    const NativePcText* front_end_pc_text()const noexcept;
    // The front end's background scene (26734 -> 264F4 mode 6, T1I0M000) is this session's world() while the front end is open.
    // It is cosmetic: when it cannot be built or a frame refuses, it is dropped (reason kept here) and the menu goes on.
    const std::string& front_end_background_error()const noexcept;
    // PC entry to the original options screen (mode 5) from the load menu; it returns to the load menu when finished.
    bool open_front_end_options(std::string&);
    // The original display offset 77814 / 77818 (Center Screen, -24..24 / -16..16 in 512x240 display pixels).
    std::array<std::int32_t,2> display_offset()const noexcept;
    // Rumble: the PC tells whether a vibration-capable pad is connected (78D55); rumble() = {low-frequency, high-frequency}
    // XInput motor speeds from the original motor words (131CC) in the front-end options, the game and its pause.
    void set_vibration_pad(bool connected)noexcept{vibration_pad_=connected;}
    std::array<std::uint16_t,2> rumble()const noexcept;
    bool audio_options_applied()const noexcept;
    // Music (item 76): the scene's manager-2 stereo stream on its own XAudio2 owner; off until enabled (smoke / checks stay silent).
    void enable_native_music(bool enabled)noexcept{music_enabled_=enabled;}
    NativeMusicSnapshot native_music()const;
    NativeEffectsSnapshot native_effects()const;
    // The original in-game pause menu (Start): its state and this frame's draw calls while open; Quit Game -> Yes asks the PC
    // to return to the front end (the title's place).
    const NativeOptionsState* pause_menu()const noexcept;
    const NativeSaveMenuResult* pause_screen()const noexcept;
    bool quit_requested()const noexcept;
    const struct NativeSoftResetPostReceipt* source_soft_reset_post()const noexcept;
    const struct NativeGameplayModePostPlan* source_gameplay_mode_post()const noexcept;
    const struct NativeMainModeSnapshot* source_main_mode()const noexcept;
    // r607 item 103: game over (mode 8, native-game-over.h): the screen's state and calls while it is open, and the black
    // overlay (0..1) of the 24790 fade before it / the mode-8 fades.
    const NativeGameOverState* game_over()const noexcept;
    const NativeSaveMenuResult* game_over_screen()const noexcept;
    float game_over_black()const noexcept;
    std::array<std::uint64_t,7> pause_blocked()const noexcept;   // r607 item 89: Start presses refused per native_pause_gate_2743c result
    bool advance(const NativeRawPad&,std::uint32_t platform_sample,std::string&);
    bool enable_native_speech(bool observe_processing,std::string&);
    bool pause_native_speech(bool,std::string&);
    bool stop_native_speech(std::string&);
    bool set_native_speech_master_volume(float,std::string&);
    NativeTextSpeechStatus native_speech_status()const;
    const NativeColdSceneContext* world()const noexcept;
    // Finite owner/cadence probe with the actor/render loop stopped. This is
    // not the normal10710 hook; room bank3 voice admission is still separate.
    bool advance_source_room_audio(NativeAudioRoomBankRuntimeReceipt&,std::string&);
    const NativeWorldFrameReport* report()const noexcept;
    const SourceAudioListener* listener()const noexcept;
    std::uint64_t completed_frames()const noexcept;
    bool presentation_pending()const noexcept;
    const NativeSceneFadeReceipt* transition_fade()const noexcept;
    const NativeSceneActivationReceipt* last_activation()const noexcept;
    std::uint64_t transition_ticks()const noexcept;
    std::uint64_t entry_fade_ticks()const noexcept;
    std::uint64_t scene_activations()const noexcept;
    std::uint64_t scene_completed_frames()const noexcept;
    const NativeMainTailBudgetReceipt* source_tail_budget()const noexcept;
    std::uint64_t source_no_actor_frames()const noexcept;
    std::uint64_t asl_resumptions()const noexcept;
    const ProcessFrameBudgetSnapshot* process_snapshot()const noexcept;
    const SourceActorFrameClock* actor_clock()const noexcept;
    const NativeSdkPadWindowSnapshot* source_pad_window()const noexcept;
    const NativeModalPrimaryInputReceipt* source_modal_primary_input()const noexcept;
    const NativeModePadEdgesReceipt* source_mode_pad_edges()const noexcept;
    const NativePauseReleaseReceipt* source_pause_release()const noexcept;
    const NativeMainPadPrefixReceipt* source_main_pad_prefix()const noexcept;
    const NativePrimaryInputState* primary_input_state()const noexcept;
    const NativeMode8EntryReceipt* source_game_over_entry()const noexcept;
    const NativeMode3ReturnEntryReceipt* source_loaded_game_return()const noexcept;
    const NativeMode3ReturnEntryReceipt* source_game_over_continue()const noexcept;
    const struct NativeTitlePostReceipt* source_title_check()const noexcept;
    const NativeTitleProcessState* source_title_process()const noexcept;
    const struct NativeLoadMenuEntryReceipt* source_load_menu_entry()const noexcept;
    const NativeTitleFrameReceipt* source_title_frame()const noexcept;
    const NativeMode2ReturnEntryReceipt* source_game_over_quit()const noexcept;
    const NativeColdSceneContext* source_game_over_quit_candidate()const noexcept;
    const NativeColdSceneContext* source_game_over_continue_candidate()const noexcept;
    const NativeColdSceneContext* source_game_over_candidate()const noexcept;
    const HarryWorldTextState* world_text_state()const noexcept;
    const NativeSourceViewState* source_view_snapshot()const noexcept;
    // One explicit private capture after visibility,before counters and the next actor step.
    // It does not publish a full source frame or switch the visible compositor.
    bool request_model_render_capture(std::string&);
    void cancel_model_render_capture_request()noexcept;
    const NativeModelRenderCapture* model_render_capture()const noexcept;
    // r607: the in-game save screen's calls of the last frame (nullptr when it is closed) and how many frames it ran.
    const NativeSaveMenuResult* save_screen()const noexcept;
    std::uint64_t save_screen_frames()const noexcept;
    // Save file of the screen (default: default_native_save_path()); research runs point it at a scratch file.
    void use_save_file(const std::filesystem::path&);
    bool diagnostic_open_save_screen(std::string&);
};
}
