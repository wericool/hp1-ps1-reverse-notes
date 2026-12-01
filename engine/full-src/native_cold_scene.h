#include "native-game-over-frame.h"
#include "native-main-tail-budget.h"
#include "native-main-pad-prefix.h"
#include "native-main-room-frame.h"
#include "native-source-visibility.h"
#include "native-scene-activation.h"
#include "native-scene-resource-candidate.h"
#include "native-scene-load-prelude.h"
#include "native-scene-fade.h"
#include "native-scene-transition.h"
#include "native-post-actor-pairs.h"
#include "native-primary-input.h"
#include "native-scene-entry-order.h"
#include "native-scene-camera-reset.h"
#include "native-main-projection.h"
#include "native-main-actor-clock.h"
#include "native-main-common-tail.h"
#include "native-main-pad-boot.h"
#include "native-main-text-reset.h"
#include "native-main-frame-budget.h"
#include "native-world-text.h"
#include "source_audio_spatial.h"
#include "native-story-book.h"
#pragma once
#include "terrain_collision.h"
#include "native_actor_contacts.h"
#include "dpsx_load_prefix.h"
#include "language_string_heap.h"
#include "native-pc-text.h"
#include "native-save-screen.h"
#include "native-front-end.h"
#include "native_audio_startup.h"
#include <memory>
#include "trop_load.h"
#include "scene_loader_entry.h"
#include "selected_save_startup.h"
#include "progress_rebind.h"
#include "actor_pool_bootstrap.h"
#include "static_actor_prefix.h"
#include "actor_vm_snapshot.h"
#include "actor_animation_context.h"
#include "actor_vm_writeback.h"
#include "native-d9-prefix.h"
#include "native-dynamic-actor-vm.h"
#include "crt_save_data.h"
#include "process_frame_budget.h"
#include "actor_update_order.h"
#include "actor_frame_prefix.h"
#include "startup_command_block.h"
#include "particle_templates.h"
#include "native-particle-emit.h"
#include "native-front-end-sound.h"
#include "native-world-text-window.h"
#include "native-text-speech.h"
#include "particle_boot.h"
#include "native-mode8-main-tail.h"
#include "native-counter-effects.h"
#include "levelsetup_firstyield.h"
#include "word_arena_reference_bank.h"
namespace hp1native {
struct NativeLoadingBackdropPlan;
struct FinuRegion;struct NativeHudStateSnapshot;struct NativeHudProcessSnapshot;
struct NativePausedMenuFrame;
struct FinuLoadPrefixSnapshot;struct NativeGraphicsFrameScene;class NativeGraphicsPacketFrame;
struct NativePacketArenasReceipt;
struct NativePacketStorageSnapshot;
class OwnedProcessFrameBudget;
// Caller inputs are deliberately mandatory. This composition does not mint
// original save, colour, mode, heap-base or special-scene provenance.
struct NativeColdSceneInputs {
    FrontEndHeapInitializeCall heap;
    LanguageStringColdCall language;
    TpsxLoadPrefixCall texture;
    DpsxLoadPrefixCall colour;
    SelectedProgressImage progress;
    SceneFinishCall finish;
    hp1_native::gameplay::WorldTextReadService world_text; // External process owner, no copied text state.
};
// Detached research receipt at the real marker return, including failures later in the loader.
struct NativeSceneResourceInitializationProof {
 bool reached=false;
 NativeSceneResourceInitReceipt initialization;
 SceneResourceProgramSnapshot program;
 TpsxImage image;
 OwnedNativeTpsxGpuImage gpu;
};
struct NativeCpuFrameReceipt {
 bool begun=false,published=false,ui_prefix=false,title_prefix=false;
 bool black_fade_checked=false,black_fade_stepped=false,load_menu_prefix=false,story_menu_prefix=false;unsigned black_fade_packets=0;
 std::uint32_t black_fade_callback=0;std::uint64_t black_fade_sequence=0;
 std::uint64_t ordinal=0,ordering_revision=0,publication_sequence=0,view_sequence=0;
 std::uint32_t index=0,scene_owner=0;
 std::uint64_t geometry_pool_revision=0,geometry_particle_revision=0;
 unsigned environment_packets=0,pending_environment_resources=0,pending_fade_resources=0,pending_texture_resources=0,batches=0;
 unsigned packets=0,resource_quads=0,resource_triangles=0,near_pending=0;
    bool letterbox_stepped=false;std::uint32_t letterbox=0;unsigned letterbox_packets=0;
 bool geometry_from_bootstrap=false;std::uint32_t geometry_predecessor=0;
 bool hud_checked=false,hud_admitted=false;unsigned hud_glyphs=0,hud_sprites=0,hud_fade_packets=0,hud_random_draws=0;
 std::uint32_t hud_control=0;std::uint64_t hud_sequence=0;
 bool screen_effects_checked=false;unsigned screen_effect_packets=0;
 unsigned screen_feedback_packets=0,screen_feedback_index=0;
 std::uint32_t screen_effect_latch=0,screen_effect_e04=0,screen_effect_e08=0;
 std::uint8_t screen_effect_cooldown=0;
 bool budget_sample_known=false,menu_checked=false;
 bool budget_carried=false,budget_control_known=false;std::uint32_t budget_source_pc=0,budget_entering=0;
 std::uint64_t budget_sample_sequence=0,menu_sequence=0;
 std::uint32_t budget_sample_value=0,budget_sample_control=0;
 unsigned menu_labels=0,menu_glyphs=0,menu_sprites=0;
 bool save_menu_checked=false;std::uint64_t save_menu_sequence=0;
 bool book_checked=false,book_skipped=false;std::uint64_t book_sequence=0;
 unsigned book_quads=0,book_transfers=0;
 unsigned save_menu_labels=0,save_menu_glyphs=0,save_menu_sprites=0,save_menu_tint_packets=0;
 bool play_time_owned=false,play_time_stepped=false,play_time_unknown=false;
};
struct NativeFontFrameReceipt {
 bool known=false,resources_bound=false,scratch_uploaded=false,initial_phase_skipped=false;
 std::uint64_t ordinal=0,cpu_ordinal=0,sequence=0,gpu_before=0,gpu_after=0,label_update=0;
 unsigned labels=0,glyphs=0,emitted=0,hits=0,misses=0,full=0,skipped_budget=0,syncs=0,gpu_uploads=0,known_bytes=0;
 unsigned story_transfers=0;std::uint64_t story_texture_serial=0;
};
struct NativeWindowTextFrameReceipt {
    bool known=false,packets_published=false;
    bool source_pad_known=false;
    std::uint32_t pad_78e10=0;
    std::uint64_t pad_ordinal=0,pad_receive_generation=0;
    bool presentation_clock_known=false;std::uint32_t presentation_clock=0;
    std::uint64_t presentation_callbacks=0,presentation_sample_ns=0;
    std::uint64_t ordinal=0,actor_ordinal=0,cpu_ordinal=0,sequence=0;
    unsigned windows=0,lines=0,glyphs=0,emitted=0,hits=0,misses=0,full=0,pending_ui=0,prompt_glyphs=0;
};
struct NativeActorBootstrapGlobals {
    bool known=false;
    std::uint32_t current_marker=0; //native variable replacing source7C7F4
    std::uint32_t language_selector_q12=0; //native variable replacing source7CB4C
};
struct NativeActorBootstrapReturn {
    bool returned=false;
    std::uint64_t sequence=0;
    // Source coordinates, never native object pointers or actor handles.
    std::uint32_t selected_marker=0,selector_q12=0;
    std::uint32_t source_return=0,stack_restore=0;
};
struct NativeActorQuantum {
    std::uint32_t record_index=0;
    std::uint64_t sequence=0;
    hp1_native::gameplay::Result result;
    //Immutable research evidence, never a second writable world authority.
    bool wall_applied=false;
    TerrainWallContacts wall_contacts;
    std::array<std::int32_t,3> wall_before{},wall_after{};
    std::uint32_t wall_flags=0,wall_a0=0;
    NativeActorCollisionSnapshot wall_before_collision;
    bool process_budget_bound=false;
    std::uint64_t process_id=0,process_revision_before=0,process_revision_after=0;
    std::uint32_t process_budget_before=0,process_budget_after=0;
    // Scheduler-only source3515C outcome; result is not an ASL execution.
    bool actor_deleted=false;
    bool special_actor=false,actor_skipped=false;
    std::uint32_t trigger_event_calls=0,trigger_event_increments=0;
    std::uint32_t broadcast_event_calls=0,broadcast_event_increments=0;
    std::uint32_t projection_updates=0,projection_word_after=0;std::uint16_t projection_h_after=0;
};
// Caller-qualified original4DAB4 entry, not proof of retail Main execution.
struct NativeParticleBootEntryCall {
    bool observed=false;
    std::uint32_t source_address=0;
    std::uint64_t generation=0,sequence=0;
    std::uint32_t host_record_limit=2000;
};
struct NativeScenePadContext {
    NativePadContext pad;
    std::uint64_t owner=0,lifetime=0,ordinal=0,pool_generation=0;
    std::uint32_t root_slot=0,root_record=UINT32_MAX;
};
struct NativeFrameSourceCounters;
struct NativeBlackFadePrefixCall {
 NativeSourceViewState* view=nullptr;bool native_projection_policy=false;
};
class NativeColdSceneContext {
    friend class NativePcSession;
    bool load_source_title_background(const NativeColdSceneInputs&,RendererD3D11&,const struct NativeMainModeSnapshot&,
        const NativeColdSceneContext&,NativeColdSceneContext&,OwnedProcessFrameBudget&,struct NativeMode2ReturnEntryReceipt&,std::string&);
    bool prepare_source_title_background(RendererD3D11&,const struct NativeMainModeSnapshot&,
        const NativeColdSceneContext&,NativeColdSceneContext&,OwnedProcessFrameBudget&,
        struct NativeMode2ReturnEntryReceipt&,std::string&);
    bool prepare_source_game_over_quit(const NativeColdSceneInputs&,RendererD3D11&,
        const struct NativeMainModeSnapshot&,const struct NativeMode8EntryReceipt&,const NativeColdSceneContext&,
        NativeColdSceneContext&,NativeSourceViewState&,SourceActorFrameClock&,OwnedProcessFrameBudget&,
        NativePrimaryInputState&,struct NativeMode2ReturnEntryReceipt&,std::string&);
    bool complete_source_game_over_ui(RendererD3D11&,OwnedProcessFrameBudget&,NativePrimaryInputState&,NativePadWords&,const NativeSourceViewState&,std::uint64_t&,std::string&);
    bool prepare_source_game_over_continue(const NativeColdSceneInputs&,RendererD3D11&,
        const struct NativeMainModeSnapshot&,const struct NativeMode8EntryReceipt&,const NativeColdSceneContext&,
        NativeColdSceneContext&,NativeSourceViewState&,SourceActorFrameClock&,OwnedProcessFrameBudget&,
        NativePrimaryInputState&,struct NativeMode3ReturnEntryReceipt&,std::string&);
    bool begin_initial_main_frame_budget(RendererD3D11&,OwnedProcessFrameBudget&,std::uint64_t&,std::string&);
    bool load_source_returned_game_resources(const NativeColdSceneInputs&,RendererD3D11&,
        const struct NativeMainModeSnapshot&,const NativeColdSceneContext*,NativeColdSceneContext&,
        OwnedProcessFrameBudget&,struct NativeMode3ReturnEntryReceipt&,std::string&);
    bool activate_source_title_main(RendererD3D11&,const struct NativeMainModeSnapshot&,NativeColdSceneContext&,
        const OwnedProcessFrameBudget&,const SourceActorFrameClock&,const NativePrimaryInputState&,const NativePadWords&,
        struct NativeMode2ReturnEntryReceipt&,class NativeGraphicsSceneColourPublication&,std::string&);
    template<class Entry> bool complete_retained_menu_main(RendererD3D11&,const struct NativeMainModeSnapshot&,
        const class NativeSceneReuseProfile&,const struct NativeSceneReuseState&,const ProcessFrameBudgetProfile&,const NativeMainCommonTailProfile&,
        OwnedProcessFrameBudget&,SourceActorFrameClock&,NativeSourceViewState&,Entry&,std::uint64_t&,std::string&);
    bool begin_source_story_menu_entry(RendererD3D11&,const struct NativeMainModeSnapshot&,OwnedProcessFrameBudget&,SourceActorFrameClock&,
        const NativePrimaryInputState&,NativeSourceViewState&,struct NativeTitleProcessState&,std::uint64_t&,std::string&);
    bool advance_source_story_menu_entry_tail(RendererD3D11&,OwnedProcessFrameBudget&,struct NativeTitleProcessState&,NativeSourceViewState&,std::uint64_t&,std::string&);
    bool begin_source_load_menu_entry(RendererD3D11&,const struct NativeMainModeSnapshot&,const struct NativeTitlePostReceipt&,
        OwnedProcessFrameBudget&,SourceActorFrameClock&,NativeSourceViewState&,std::uint64_t&,std::string&);
    bool advance_source_load_menu_entry_prefix(struct NativeTitleProcessState&,std::uint64_t&,std::string&);
    template<class Entry> bool advance_retained_menu_background(unsigned,Entry&,RendererD3D11&,OwnedProcessFrameBudget&,
        struct NativeTitleProcessState&,NativeSourceViewState&,std::uint64_t&,std::string&);
    template<class Entry> bool prepare_retained_menu_pictures(unsigned,Entry&,OwnedProcessFrameBudget&,struct NativeTitleProcessState&,
        const class NativeTitlePicturesProfile&,const FrontEndHeapProfile&,const ProcessFrameBudgetProfile&,std::uint64_t,std::uint64_t&,std::string&);
    bool advance_source_load_menu_background(RendererD3D11&,OwnedProcessFrameBudget&,struct NativeTitleProcessState&,
        NativeSourceViewState&,std::uint64_t&,std::string&);
    bool advance_source_load_menu_entry_tail(RendererD3D11&,OwnedProcessFrameBudget&,struct NativeTitleProcessState&,
        NativeSourceViewState&,const struct NativeSaveFileMenuBackend&,std::uint64_t&,std::string&);
    bool begin_source_load_menu_world(const struct NativeMainModeSnapshot&,const OwnedProcessFrameBudget&,std::string&);
    bool begin_next_source_menu_frame(const RendererD3D11&,const struct NativeSdkPadWindowSnapshot&,const NativeMainTailBudgetReceipt&,
        const OwnedProcessFrameBudget&,std::uint64_t&,std::string&);
    bool advance_source_title_map_prefix(const ProcessFrameBudgetProfile&,OwnedProcessFrameBudget&,NativeSourceViewState&,std::uint64_t&,std::string&);
    bool advance_source_visibility_impl(std::uint64_t,const ProcessFrameBudgetProfile&,OwnedProcessFrameBudget&,NativeSourceViewState&,
        std::string&,bool,bool,bool);
    bool complete_source_title_backdrop(RendererD3D11&,OwnedProcessFrameBudget&,const NativePrimaryInputState&,
        struct NativeTitleProcessState&,std::uint64_t&,std::string&);
    bool complete_source_title_logo(RendererD3D11&,const OwnedProcessFrameBudget&,const NativeSourceViewState&,
        struct NativeTitleProcessState&,std::uint64_t&,std::string&);
    bool prepare_source_menu_palette(const struct NativeTitleProcessState&,const struct NativeTitlePostReceipt&,
        const struct NativeMainModeSnapshot&,const struct NativeMainTailBudgetReceipt&,const OwnedProcessFrameBudget&,std::uint64_t&,std::string&);
    bool finish_source_menu_palette(RendererD3D11&,const struct NativeTitleProcessState&,std::uint64_t&,std::string&);
    bool complete_source_title_post(RendererD3D11&,const ProcessFrameBudgetProfile&,OwnedProcessFrameBudget&,
        const NativePrimaryInputState&,struct NativeTitleProcessState&,const struct NativeMode2ReturnEntryReceipt&,
        const struct NativeMainModeSnapshot&,const NativeSourceViewState&,struct NativeTitlePostReceipt&,std::uint64_t&,std::string&);
    bool advance_source_title_tail_prefix(RendererD3D11&,const OwnedProcessFrameBudget&,const SourceActorFrameClock&,
        NativeSourceViewState&,std::uint64_t presentation,std::uint64_t&,std::string&);
    bool begin_source_title_actor_tail(const ProcessFrameBudgetProfile&,OwnedProcessFrameBudget&,SourceActorFrameClock&,
        NativePrimaryInputState&,const NativePadWords&,const SourceAudioListener&,std::uint64_t&,std::string&);
    bool acknowledge_source_title_world(const OwnedProcessFrameBudget&,std::uint64_t&,std::string&);
    bool advance_source_title_geometry(RendererD3D11&,const ProcessFrameBudgetProfile&,OwnedProcessFrameBudget&,NativeSourceViewState&,
        class NativeModelRenderCaptureOwner&,std::uint64_t completed_updates,bool& counter_presented,std::uint64_t& counter_presentations,std::uint64_t&,std::string&);
    bool advance_source_title_actor_zones(const OwnedProcessFrameBudget&,const NativeSourceViewState&,std::uint64_t&,std::string&);
    bool advance_source_title_world_prefix(const OwnedProcessFrameBudget&,const SourceAudioListener&,NativeSourceViewState&,std::uint64_t&,std::string&);
    bool advance_source_title_draw(RendererD3D11&,OwnedProcessFrameBudget&,NativePrimaryInputState&,
        const NativePadWords&,struct NativeTitleProcessState&,const NativeSourceViewState&,std::uint64_t&,std::string&);
    bool execute_main_pad_text_effects(const class NativeSceneEntryOrderProfile&,OwnedProcessFrameBudget&,
        NativePrimaryInputState&,HarryWorldTextState&,NativeTextWindow&,NativeTextWindow&,std::uint64_t&,std::string&);
    bool execute_main_entry_budget(RendererD3D11&,OwnedProcessFrameBudget&,std::uint64_t&,std::string&);
    bool boot_post_entry_resources_impl(RendererD3D11&,const std::vector<ParticleLiveRecord>&,std::string&);
    bool boot_particle_registry_impl(const NativeParticleBootEntryCall&,const std::vector<ParticleLiveRecord>&,std::string&);
    bool prepare_source_title_main_post(RendererD3D11&,const struct NativeMainModeSnapshot&,NativeColdSceneContext&,
        OwnedProcessFrameBudget&,const SourceActorFrameClock&,NativePrimaryInputState&,HarryWorldTextState&,
        struct NativeTitleProcessState&,struct NativeMode2ReturnEntryReceipt&,class NativeGraphicsSceneColourPublication&,std::string&);
    bool finish_source_title_parent(RendererD3D11&,const struct NativeMainModeSnapshot&,NativeColdSceneContext&,
        const OwnedProcessFrameBudget&,struct NativeTitleProcessState&,struct NativeMode2ReturnEntryReceipt&,std::string&);
    bool load_source_title_images(RendererD3D11&,const struct NativeMainModeSnapshot&,NativeColdSceneContext&,
        const OwnedProcessFrameBudget&,struct NativeTitleProcessState&,struct NativeMode2ReturnEntryReceipt&,std::string&);
    bool prepare_source_title_parent_prefix(RendererD3D11&,const struct NativeMainModeSnapshot&,NativeColdSceneContext&,
        OwnedProcessFrameBudget&,NativeSourceViewState&,struct NativeTitleProcessState&,struct NativeMode2ReturnEntryReceipt&,std::string&);
    bool execute_source_hud_boot(const OwnedProcessFrameBudget&,std::uint64_t,std::string&);
    bool prepare_source_title_entry_tail(RendererD3D11&,const struct NativeMainModeSnapshot&,
        const NativeColdSceneContext&,NativeColdSceneContext&,OwnedProcessFrameBudget&,SourceActorFrameClock&,
        NativePrimaryInputState&,const NativePadWords&,SourceAudioListener&,NativeSourceViewState&,HarryWorldTextState&,
        struct NativeMode2ReturnEntryReceipt&,std::string&);
    bool prepare_source_title_actors(RendererD3D11&,const struct NativeMainModeSnapshot&,
        const NativeColdSceneContext&,NativeColdSceneContext&,OwnedProcessFrameBudget&,NativeSourceViewState&,
        struct NativeMode2ReturnEntryReceipt&,std::string&);
    bool prepare_source_returned_game_actors(RendererD3D11&,const struct NativeMainModeSnapshot&,
        const NativeColdSceneContext*,NativeColdSceneContext&,NativeSourceViewState&,
        struct NativeMode3ReturnEntryReceipt&,std::string&);
    bool prepare_actor_resources_impl(const std::filesystem::path&,const ModeProgressionInput&,
        const hp1_native::gameplay::Globals&,NativeSceneResourceReport&,std::string&);
    bool prepare_static_actor_resources_impl(const std::filesystem::path&,NativeSceneResourceReport&,std::string&);
    bool activate_source_returned_game(RendererD3D11&,const struct NativeMainModeSnapshot&,
        const NativeColdSceneContext*,NativeColdSceneContext&,OwnedProcessFrameBudget&,SourceActorFrameClock&,
        NativePrimaryInputState&,const NativePadWords&,SourceAudioListener&,NativeSourceViewState&,HarryWorldTextState&,
        struct NativeMode3ReturnEntryReceipt&,NativeSceneActivationReceipt&,class NativeGraphicsSceneColourPublication&,std::string&);
    bool describe_source_selected_game_return(const struct NativeMainModeSnapshot&,struct NativeSelectedGameReturn&,std::string&)const;
    bool owns_source_mode3_return(const struct NativeMainModeSnapshot&,const NativeColdSceneContext*,const NativeColdSceneContext&,
        const struct NativeMode3ReturnEntryReceipt&,std::string&)const;
    bool prepare_source_mode3_return_prefix(const NativeColdSceneInputs&,RendererD3D11&,const struct NativeMainModeSnapshot&,
        const ModeProgressionState&,const OwnedSelectedProgressImage&,NativeColdSceneContext&,NativeSourceViewState&,
        SourceActorFrameClock&,OwnedProcessFrameBudget&,struct NativeMode3ReturnEntryReceipt&,std::string&);
    bool activate_scene_entry_impl(const std::filesystem::path&,NativeColdSceneContext&,
        OwnedProcessFrameBudget&,SourceActorFrameClock&,NativePrimaryInputState&,SourceAudioListener&,
        NativeSceneActivationReceipt&,std::string&,NativeSourceViewState*,RendererD3D11*,
        class NativeGraphicsSceneColourPublication*,HarryWorldTextState*,bool,bool=false);
    bool prepare_source_heap_for_loading(RendererD3D11&,std::uint64_t,std::string&);
    bool prepare_source_game_over_entry(const NativeColdSceneInputs&,RendererD3D11&,
        const struct NativeMainModeSnapshot&,const struct NativeGameplayModePostPlan&,NativeColdSceneContext&,
        NativeSourceViewState&,SourceActorFrameClock&,OwnedProcessFrameBudget&,NativePrimaryInputState&,HarryWorldTextState&,
        struct NativeMode8EntryReceipt&,std::string&);
    bool begin_front_loading_caller(NativeFrontEnd&,RendererD3D11&,std::string&);
    bool prepare_requested_common_resources(const NativeColdSceneInputs&,RendererD3D11&,NativeColdSceneContext&,NativeSourceViewState&,SourceActorFrameClock&,OwnedProcessFrameBudget&,std::string&)const;
    bool adopt_loaded_texture_effect_flag(const ProcessFrameBudgetProfile&,OwnedProcessFrameBudget&,std::uint64_t,std::string&);
    bool begin_requested_loading_caller(RendererD3D11&,NativeColdSceneContext&,std::string&);
    bool prepare_source_entry_heap(RendererD3D11&,std::uint64_t,const NativeHudProcessSnapshot*,std::string&);
    bool publish_loading_backdrop_plan(const NativeLoadingBackdropPlan&,RendererD3D11&,std::string&);
    enum class LoadingEntryBoundary {ActorReturn=1,SceneSetup=2,EntryTail=3};
    bool service_loading_entry_boundary(RendererD3D11&,LoadingEntryBoundary,std::string&);
    std::uint64_t source_entry_sequence()const noexcept;
    friend bool native_feedback_research_request(NativeColdSceneContext&,std::uint32_t,std::string&);
    struct Impl;
    std::unique_ptr<Impl> impl_;
    bool snapshot_mode_listener_camera(ActorInstance&,std::uint32_t&,std::string&)const;
    bool apply_actor_audio_tail(std::uint64_t,const OwnedProcessFrameBudget&,std::uint64_t,std::string&);
    bool apply_runtime_audio(std::uint64_t,const OwnedProcessFrameBudget&,std::uint64_t,std::string&);
    bool load_impl(const std::filesystem::path&,const std::filesystem::path&,
        const std::filesystem::path&,const NativeColdSceneInputs&,bool,
        RendererD3D11&,std::string&,bool = false,const char** = nullptr,bool = false,NativeSceneResourceInitializationProof* = nullptr);
    bool bootstrap_actor_storage_impl(const std::filesystem::path&,const ActorPoolBootstrapCall&,
        const hp1_native::gameplay::Globals&,bool,std::string&);
    bool finish_actor_bootstrap_impl(std::uint64_t,bool,std::string&);
    bool run_actor_quantum_impl(std::uint32_t,std::size_t,std::uint64_t,
        const ProcessFrameBudgetProfile*,OwnedProcessFrameBudget*,NativeActorQuantum&,std::string&,const std::filesystem::path* =nullptr,NativeSourceViewState* =nullptr);
public:
    NativeColdSceneContext();
    ~NativeColdSceneContext();
    NativeColdSceneContext(const NativeColdSceneContext&)=delete;
    NativeColdSceneContext& operator=(const NativeColdSceneContext&)=delete;
    // Direct mode4 first-scene path. Completes native archive handlers and final
    // continuation; excluded earlier17754 entry/MAIN/actor boot remain unproven.
    bool load(const std::filesystem::path& gam,const std::filesystem::path& archive,
        const std::filesystem::path& wad,const NativeColdSceneInputs&,
        RendererD3D11&,std::string&);
    // Executes the actual fresh3407C/A1=0 reset before reading its produced
    // key tuple. Requires a mode3 caller; no fake typed save re-observation.
    bool load_new_game(const std::filesystem::path& gam,const std::filesystem::path& archive,
        const NativeColdSceneInputs&,const SelectedSaveSlots&,const SelectedSaveStartupCall&,
        RendererD3D11&,std::string&);
    // First process-start NewGame path: actually produce initial raw save bytes
    // using the native CRT clear before3407C. Other loader inputs/caller remain
    // qualified; no frontend/Main/BIOS policy or selected file is fabricated.
    bool load_new_game_from_crt(const std::filesystem::path&,const std::filesystem::path&,
        const NativeColdSceneInputs&,const CrtSaveDataCall&,const SelectedSaveStartupCall&,
        RendererD3D11&,std::string&);
    // r607 mode 3 enter after the PC front end (native-front-end.h): 264F4 / 17754 cold-loads the scene tuple of the front end's
    // image (primary[1], [2], [4..5], [3]) -- the saved scene after 33C34, or 1,1,7,0 after a new game -- on the same loader
    // path as load_new_game; the image (raw save bytes, slots, transition globals) is the front end's, no second reset runs.
    bool load_front_end_game(const std::filesystem::path&,const std::filesystem::path&,const NativeColdSceneInputs&,
        const NativeFrontEnd&,RendererD3D11&,std::string&);
    bool publish_source_loading_backdrop(const NativeFrontEnd&,RendererD3D11&,std::string&);
    const CrtSaveDataSnapshot* crt_save_data()const noexcept;
    // r607 item 103: game over. game_over_requested() = 0x78ADC == 2 (ASL 0xBE with save word 0x560 == 0). The "Continue" of
    // mode 8 hands the restored image (native_game_over_restore_269c4) to a fresh scene through load_front_end_game as mode 3
    // enter: same CRT data, slots and transition profile/globals (78ADC := 0 as the scene activation does), next_mode 3.
    bool game_over_requested()const noexcept;
    bool prepare_game_over_continue(const SelectedProgressImage& restored,NativeFrontEnd& out,std::string&)const;
    // Isolated resource inventory: diagnostic mode4 or actual mode8 loader
    // branches for exact269C4 tuple(0,0,999,3). Neither can bootstrap actors
    // or become an active gameplay world; retained Main lifetime is separate.
    bool inspect_scene_resources(const std::filesystem::path&,const std::filesystem::path&,
        const std::filesystem::path&,const NativeColdSceneInputs&,RendererD3D11&,NativeSceneResourceReport&,std::string&,NativeSceneResourceInitializationProof* = nullptr);
    // Unpublished generic Main tail on real loaded mode8 resources. Does not
    // activate this context or acknowledge269C4/common Main lifetime.
    bool plan_source_mode8_main_tail(const OwnedProcessFrameBudget&,const NativePrimaryInputState&,
        const NativeTextWindow&,const NativeTextWindow&,const ParticleCounterRegion&,
        std::uint64_t,NativeMode8MainTailPlan&,std::string&)const;
    // Prepare the REAL requested scene using current retained save bytes.
    // Separate native arena/audio resource owners; no old-world release or
    // activation is claimed until an explicit lifecycle handoff is implemented.
    bool stage_requested_scene_resources(const std::filesystem::path&,const NativeColdSceneInputs&,RendererD3D11&,
        NativeColdSceneContext&,NativeSceneResourceReport&,std::string&)const;
    // Private next-world preparation: retained typed save and real36CDC/3E8AC.
    // No static constructors, owner transfer, audio retirement or activation.
    bool prepare_requested_scene_actor_storage(const std::filesystem::path&,NativeColdSceneContext&,
        NativeSceneResourceReport&,std::string&)const;
    // Transactional36B5C static constructors, still inactive until owner transfer.
    bool prepare_requested_scene_static_actors(const std::filesystem::path&,NativeColdSceneContext&,
        NativeSceneResourceReport&,std::string&)const;
    bool prepare_requested_scene_bootstrap_return(NativeColdSceneContext&,NativeSceneResourceReport&,std::string&)const;
    // Windows scene-resource owner transfer; no original full-coordinator receipt.
    // Old world becomes read-only, retaining storage until the caller releases it.
    bool activate_requested_native_scene(const std::filesystem::path&,NativeColdSceneContext&,
        OwnedProcessFrameBudget&,SourceActorFrameClock&,NativePrimaryInputState&,SourceAudioListener&,
        NativeSceneActivationReceipt&,std::string&,NativeSourceViewState* =nullptr,
        RendererD3D11* =nullptr,class NativeGraphicsSceneColourPublication* =nullptr,HarryWorldTextState* =nullptr);
    // Reconstruct actual typed progression from the current raw save only
    // after the returned loader; caller mode/table/preimage still qualified.
    bool rebind_gameplay_progress(const std::filesystem::path&,const ModeProgressionInput&,
        std::uint64_t,std::string&);
    const hp1_native::gameplay::ProgressState* gameplay_progress()const noexcept;
    const hp1_native::gameplay::ProgressAllocation* gameplay_allocation()const noexcept;
    // Qualified actual36CDC caller; derives pool words from this loaded WAD.
    // Preserves the supplied current nesting-counter preimage across3E8AC.
    // Stops before static constructors; no scheduler/audio-frame admission.
    bool bootstrap_actor_storage(const std::filesystem::path&,const ActorPoolBootstrapCall&,
        const hp1_native::gameplay::Globals&,std::string&);
    const ActorPoolBootstrapSnapshot* actor_pools()const noexcept;
    const WordArenaSnapshot* actor_arena()const noexcept;
    const hp1_native::gameplay::Globals* actor_globals()const noexcept;
    const LevelGlobalsContext* actor_level_context()const noexcept;
    bool begin_static_actors(const std::filesystem::path&,const StaticActorPassBeginCall&,std::string&);
    // One actual current record, including storage/matrix/list when constructed.
    // Temporary-parent flags/cursor and rotation padding remain caller-qualified.
    bool construct_next_actor(const StaticActorPrefixCall&,const StaticActorStorageCall&,std::string&);
    const StaticActorPrefixSnapshot* static_actor_pass()const noexcept;
    const std::vector<StaticActorPrefixSnapshot>* static_actor_receipts()const noexcept;
    // Actual42B60 marker copy and36E98..36EC0 selector/return continuation.
    bool finish_actor_bootstrap(std::uint64_t,std::string&);
    const NativeActorBootstrapGlobals* actor_bootstrap_globals()const noexcept;
    const NativeActorBootstrapReturn* actor_bootstrap_return()const noexcept;
    // PC wording of the 204 global strings for display (native-pc-text.h); nullptr when the PC file is absent.
    const NativePcText* pc_text()const noexcept;
    // The original 204 global strings of the loaded language heap; nullptr before it is loaded.
    const hp1_native::text::GameStrings* game_strings()const noexcept;
    const LanguageStringHeapSnapshot* source_language()const noexcept;
    // r607: in-game save screen opened by ASL 0x1EC: while active the frame driver runs this instead of the process step
    // (2763C skips it while 77610 != 0); one call = 318B8 then 24D34 with the pad's newly pressed bits (78E38).
    // Closes when 24CA4 sets 77610 back to 0 (resume_audio = its 4C6F8).
    const NativeSaveMenuState* save_menu()const noexcept;
    bool step_save_screen(std::uint32_t pad_pressed,NativeSaveMenuBackend&,NativeSaveMenuResult&,bool& resume_audio,std::string&);
    // A completed318B8/24D34 effect is retained at its actual CPU boundary;
    // retrying packet/font/GPU publication never repeats a storage operation.
    bool begin_source_save_menu_frame(RendererD3D11&,std::uint32_t pad_pressed,NativeSaveMenuBackend&,std::string&);
    const NativeSaveMenuResult* source_save_menu_calls()const noexcept;
    bool apply_source_save_input_reset(NativePrimaryInputState&,NativePadWords&,std::string&);
    const struct NativeSaveInputOwnerReceipt* source_save_input_owner()const noexcept;
    bool append_source_save_menu_packets(RendererD3D11&,std::string&);
    //2760C after the actual53568 window receipt, before13A20/actor continuation.
    bool append_source_story_book(RendererD3D11&,const NativeSourceViewState&,std::string&);
    // r607: the in-game pause menu's writes (2B698 / 2B5EC: primary AND backup 0x52..0x57, 0x570, 0x571) into this scene's
    // progress image, between frames (backup only where the source has it: 3418C writes primary only). Every other byte stays;
    // the image is re-witnessed against the gameplay progress.
    bool apply_option_bytes(const SelectedProgressImage& from,std::string&,const std::uint16_t* hud_flags=nullptr);
    // Research only: the 0x1EC effects (native_open_save_screen_1ec) applied between frames, for testing the in-game screen where
    // no save book is reachable. Never called by the game.
    bool diagnostic_open_save_screen(std::string&);
    // The slot image the open save screen works on (read from the save file at its state 0); nullptr when it is closed.
    const SelectedSaveSlots* save_screen_slots()const noexcept;
    const ActorScriptEntry* dynamic_actor_birth(std::uint32_t record,std::uint32_t slot)const noexcept;
    bool snapshot_actor_vm(const std::filesystem::path&,std::uint32_t,NativeActorVmSnapshot&,std::string&)const;
    // Read-only diagnostic projection through the CURRENT world's real actor
    // capability bank/lifetime. Output is a source coordinate, never a host pointer.
    bool snapshot_actor_reference(std::int32_t,std::uint32_t,std::uint32_t&,std::string&)const;
    bool snapshot_actor_animation_context(std::uint32_t,OwnedActorAnimationContext&,std::string&)const;
    bool commit_actor_vm(const NativeActorVmSnapshot&,const hp1_native::gameplay::ActorState&,
        std::uint64_t,NativeActorVmSnapshot&,std::string&);
    // One explicit native ASL dispatch. Missing world services remain refusals;
    // completed operations, typed metadata and pending requests share this owner.
    bool run_actor_quantum(std::uint32_t,std::size_t,std::uint64_t,NativeActorQuantum&,std::string&);
    // External process owner survives scene lifetime. It must already hold an
    // admitted world step; this operation neither initializes nor drains it.
    // Budget, actor, globals and world mutations publish in one transaction.
    bool run_actor_quantum(std::uint32_t,std::size_t,std::uint64_t,
        const ProcessFrameBudgetProfile&,OwnedProcessFrameBudget&,NativeActorQuantum&,std::string&);
    // Read-only current links/identity/flags; not a scheduler or callee receipt.
    bool snapshot_actor_update_order(NativeActorUpdateOrder&,std::string&)const;
    const ModelTextureOverlay* frame_texture_resources()const noexcept;
    bool snapshot_source_hud_descriptors(FinuRegion&,std::uint32_t&,std::string&)const;
    bool boot_source_hud(const OwnedProcessFrameBudget&,std::uint64_t,std::string&);
    bool prepare_initial_source_entry(const OwnedProcessFrameBudget&,NativePrimaryInputState&,NativeSourceViewState&,std::uint64_t,std::string&);
    bool finish_initial_source_entry(const OwnedProcessFrameBudget&,const NativeSourceViewState&,std::uint64_t,std::string&);
    bool boot_post_entry_resources(RendererD3D11&,std::string&);
    const NativeSceneEntryOrderReceipt* source_entry_order()const noexcept;
    const NativeSceneCameraResetReceipt* source_camera_reset()const noexcept;
    const NativeMainProjectionReceipt* source_main_projection()const noexcept;
    const NativeMainActorClockReceipt* source_main_actor_clock()const noexcept;
    const NativeMainProcessTailReceipt* source_main_process_tail()const noexcept;
    const NativeMainPadBootReceipt* source_main_pad_boot()const noexcept;
    const NativeMainTextResetReceipt* source_main_text_reset()const noexcept;
    const NativeTextureEffectBootReceipt* source_texture_effect_boot()const noexcept;
    const NativeTextureEffectStepReceipt* source_texture_effect_step()const noexcept;
    bool step_source_texture_effects(std::uint64_t sequence,std::uint32_t control,std::string&);
    const NativeTextureEffectLoadReceipt* source_texture_effect_load()const noexcept;
    const NativeMainFrameBudgetReceipt* source_main_frame_budget()const noexcept;
    bool inherit_source_actor_lights(const NativeActorLightTable&,std::string&);
    bool boot_source_actor_lights(const OwnedProcessFrameBudget&,std::uint64_t,std::string&);
    const NativeActorLightTable* source_actor_lights()const noexcept;
    const NativeActorLightBootSnapshot* source_actor_light_boot()const noexcept;
    bool bind_source_hud_process(const OwnedProcessFrameBudget&,const NativeHudProcessSnapshot*,std::string&);
    bool snapshot_source_hud_process(NativeHudProcessSnapshot&,std::string&)const;
    const NativeHudStateSnapshot* source_hud_state()const noexcept;
    const NativeActorFramePrefixSnapshot* actor_frame_prefix()const noexcept;
    // Source35CD0..35D48 including full34E64 restore. Stops before actor callees.
    bool begin_actor_frame_prefix(const NativeActorFramePrefixCall&,const OwnedProcessFrameBudget&,
        SourceActorFrameClock&,std::string&);
    bool begin_primary_actor_step(const NativeActorFramePrefixCall&,const OwnedProcessFrameBudget&,
        SourceActorFrameClock&,const NativePrimaryInputSample&,NativePrimaryInputState&,std::string&);
    // Real27724 input-only return;does not admit a process or actor quantum.
    bool step_source_modal_primary_input(const struct NativeModePadEdgesReceipt&,std::uint32_t,const OwnedProcessFrameBudget&,
        const NativePadWords&,NativePrimaryInputState&,struct NativeModalPrimaryInputReceipt&,std::string&);
    bool apply_source_menu_input(const NativePausedMenuFrame&,NativePrimaryInputState&,NativePadWords&,std::string&);
    bool apply_source_pause_resume_input(const struct NativePauseReleaseReceipt&,std::uint32_t,NativePrimaryInputState&,NativePadWords&,std::string&);
    const NativePrimaryInputSnapshot* primary_input()const noexcept;
    NativeFrameSourceCounters frame_source_counters()const noexcept;
    // Read-only131CC context at a completed native frame boundary. No invented
    // executing actor; root may be any qualified common-layout subject.
    bool snapshot_source_game_over_pad(std::uint64_t,std::int16_t,NativePadContext&,std::string&)const;
    bool snapshot_native_pad_context(std::uint64_t,std::int16_t,NativeScenePadContext&,std::string&)const;
    // r607 item 136 NATIVE POLICY: the FIRST frame of a world started from the front end (new game / "Load and continue") has no
    // previous native poll; its pad context takes the camera yaw 0x240D4 would compute from the live C6 camera pose now.
    bool snapshot_cold_start_pad_context(std::uint64_t,std::int16_t,NativeScenePadContext&,std::string&,bool source_global_yaw=false)const;
    bool cold_camera_listener(std::uint64_t owner,std::uint64_t lifetime,std::uint64_t quantum,SourceAudioListener& out)const;
    const NativeStoryBookSnapshot* story_book()const noexcept;
    const std::vector<NativeParticleEmitRequest>* particle_emit_requests()const noexcept;
    // The native backend consumes the recorded ASL 0x1A3/0x1A7 emit requests; the staged queue is bounded (4096), so it must be drained regularly.
    std::size_t drain_particle_emit_requests(std::vector<NativeParticleEmitRequest>& out);
    const std::vector<NativeFrontEndSoundRequest>* front_end_sound_requests()const noexcept;
    const struct NativeMenuPaletteFrame* source_menu_palette_frame()const noexcept;
    bool complete_source_load_menu_post(RendererD3D11&,const NativeMainModeSnapshot&,const OwnedProcessFrameBudget&,
        NativePrimaryInputState&,NativePadWords&,const NativeSourceViewState&,std::uint64_t&,std::string&);

    const struct NativeStoryMenuFrameReceipt* source_story_menu_frame()const noexcept;
    bool begin_source_story_menu_frame(const NativeMainModeSnapshot&,const OwnedProcessFrameBudget&,std::string&);
    bool draw_source_story_choices(RendererD3D11&,const NativePadWords&,std::uint64_t&,std::string&);
    bool complete_source_story_check(const NativeMainModeSnapshot&,const OwnedProcessFrameBudget&,const NativePrimaryInputState&,NativeTitleProcessState&,NativeSourceViewState&,std::uint64_t&,std::string&);
    const struct NativeLoadMenuFrameReceipt* source_load_menu_frame()const noexcept;
    const struct NativeMenuWorldFrame* pending_source_menu_world()const noexcept;
    bool prepare_source_loaded_game_prefix(const NativeColdSceneInputs&,RendererD3D11&,const struct NativeMainModeSnapshot&,
        NativeColdSceneContext&,NativeSourceViewState&,SourceActorFrameClock&,OwnedProcessFrameBudget&,struct NativeMode3ReturnEntryReceipt&,std::string&);
    bool begin_source_loaded_game(RendererD3D11&,const struct NativeMainModeSnapshot&,const OwnedProcessFrameBudget&,
        const SourceActorFrameClock&,const NativePrimaryInputState&,const struct NativeSourceViewState&,struct NativeMode3ReturnEntryReceipt&,std::string&);
    bool complete_source_load_slot(RendererD3D11&,NativeAudioOptions&,std::array<std::int32_t,2>&,std::uint64_t&,std::string&);
    const struct NativeLoadSlotReceipt* source_load_slot_apply()const noexcept;
    const struct NativeStoryMenuEntryReceipt* source_story_menu_entry()const noexcept;
    const struct NativeLoadMenuEntryReceipt* source_load_menu_entry()const noexcept;
    bool complete_source_load_menu_318b8(RendererD3D11&, OwnedProcessFrameBudget&, NativePrimaryInputState&, NativePadWords&, NativeSaveFileMenuBackend&, struct NativeAudioOptions&, std::array<std::int32_t,2>&, std::uint64_t&, std::string&);
    const struct NativeLoadMenuDrawReceipt* source_load_menu_318b8()const noexcept;
    const NativeSaveMenuState* source_load_menu_state()const noexcept;
    const struct NativeTitleFrameReceipt* source_title_frame()const noexcept;
    const NativeTextWindow* dialogue_window()const noexcept;
    const NativeTextWindow* narration_window()const noexcept;
    std::uint32_t letterbox_789b0()const noexcept;
    bool update_current_story_book(std::uint64_t,std::string&);
    // Explicit native Windows caller policy AFTER a completed current update
    // tail. Not a receipt that all retail27028 menu/pause routing executed.
    bool begin_next_native_frame(const ProcessFrameBudgetProfile&,const ProcessBudgetFrameCall&,
        const ProcessBudgetStepCall&,const NativeActorFramePrefixCall&,OwnedProcessFrameBudget&,
        SourceActorFrameClock&,const NativePrimaryInputSample&,NativePrimaryInputState&,
        const SourceAudioListener&,std::string&,bool sample_owned=false);
    // Explicit qualified single3E314 command, not a whole36EC4 actor return.
    bool continue_owned_frame_asl(const std::filesystem::path&,std::size_t,std::uint64_t,
        const ProcessFrameBudgetProfile&,OwnedProcessFrameBudget&,NativeActorQuantum&,std::string&,NativeSourceViewState* =nullptr);
    bool execute_owned_d9_command(std::uint32_t,std::uint64_t,std::string&);
    bool plan_dynamic_actor_vm(const ActorD9Descriptor&,std::uint32_t,std::uint64_t,NativeDynamicActorVmBinding&,NativeActorVmSnapshot&,std::string&)const;
    bool plan_dynamic_actor_prefix(const ActorD9Descriptor&,std::uint32_t,std::uint64_t,ActorPoolBootstrapSnapshot&,WordArenaSnapshot&,NativeD9PrefixReceipt&,std::string&)const;
    bool resume_normal_frame_cursor(std::uint64_t,std::string&);
    bool run_special_frame_actor(const std::filesystem::path&,std::size_t,std::uint64_t,
        const ProcessFrameBudgetProfile&,OwnedProcessFrameBudget&,NativeActorQuantum&,std::string&,NativeSourceViewState* =nullptr);
    bool advance_empty_special_actor_pass(std::uint64_t,std::string&);
    bool advance_post_actor_normal(std::uint64_t,const OwnedProcessFrameBudget&,bool,std::string&);
    bool advance_post_actor_pairs(std::uint64_t,const OwnedProcessFrameBudget&,std::string&);
    bool advance_empty_post_actor_pairs(std::uint64_t sequence,const OwnedProcessFrameBudget& process,std::string& error){return advance_post_actor_pairs(sequence,process,error);} // Historical caller alias.
    bool finish_post_actor_pass(std::uint64_t,const OwnedProcessFrameBudget&,std::string&);
    bool finish_actor_world_matrices(std::uint64_t,const OwnedProcessFrameBudget&,std::string&);
    bool finish_empty_particle_step(std::uint64_t,const OwnedProcessFrameBudget&,std::string&);
    bool finish_particle_step(std::uint64_t,OwnedProcessFrameBudget&,std::string&); // 4F8FC incl. non-empty live list (appended ABI)
    bool finish_world_batch(std::uint64_t,const ProcessFrameBudgetProfile&,OwnedProcessFrameBudget&,std::string&);
    bool finish_actor_audio_tail(std::uint64_t,const OwnedProcessFrameBudget&,std::string&);
    const struct NativeNoActorTailReceipt* source_no_actor_tail()const noexcept;
    bool finish_source_no_actor_tail(const struct NativeModePadEdgesReceipt&,const OwnedProcessFrameBudget&,std::uint64_t,SourceAudioListener&,std::string&);
    bool finish_runtime_audio(std::uint64_t,const OwnedProcessFrameBudget&,std::string&);
    const struct NativeModeCameraReturnReceipt* source_mode_camera_return()const noexcept;
    bool finish_source_modal_camera_return(const struct NativeModalPrimaryInputReceipt&,const OwnedProcessFrameBudget&,SourceAudioListener&,std::string&);
    bool finish_frame_listener(std::uint64_t,const OwnedProcessFrameBudget&,bool,std::uint32_t,SourceAudioListener&,std::string&);
    bool begin_post_actor_pass(std::uint64_t,const OwnedProcessFrameBudget&,std::string&);
    const NativePostActorPassSnapshot* post_actor_pass()const noexcept;
    // Explicit research-only clone verification; never called by ordinary Main.
    bool diagnostic_waypoint_word_borrow(unsigned&,std::string&)const;
    bool diagnostic_contact_slope(unsigned&,std::string&)const;
    bool finish_actor_frame_tail(std::uint64_t,const ProcessFrameBudgetProfile&,OwnedProcessFrameBudget&,std::string&);
    bool run_first_normal_frame_actor(const std::filesystem::path&,std::size_t,std::uint64_t,
        const ProcessFrameBudgetProfile&,OwnedProcessFrameBudget&,NativeActorQuantum&,std::string&,NativeSourceViewState* =nullptr);
    // Source-current first normal actor only, stop before36EC4. Draft admission.
    bool prepare_first_normal_frame_actor(const std::filesystem::path&,std::uint64_t,std::string&);
    const std::vector<NativeActorQuantum>* actor_quanta()const noexcept;
    const LevelSetupSharedWords* scene_shared_words()const noexcept;
    const WordArenaReferenceBank* word_arena_references()const noexcept;
    const SceneLoaderEntryResult* entry()const noexcept;
    const SelectedSaveSlots* save_slots()const noexcept;
    const SelectedSaveStartupResult* startup_reset()const noexcept;
    const DpsxLoadPrefixSnapshot* scene()const noexcept;
    bool prepare_graphics_colour(RendererD3D11&,class NativeGraphicsSceneColourPublication&,std::string&)const;
    // r607 0x13E calls (light record address, intensity) in effective order; presentation only.
    const std::vector<std::pair<std::uint32_t,std::int32_t>>* scene_light_log()const noexcept;
    // r607 item 184: live ASL 0x10F/0x10E piece-model array (map+0x4C, level-file values) and, for the piece table map+0x54
    // (pieces + records entries, filled by the loader), the index of the LOADED entry each slot holds now (identity until a swap);
    // nullptr when the level has no recovered piece layout. Presentation reads only.
    const std::vector<std::uint32_t>* map_piece_models()const noexcept;
    const std::vector<std::uint32_t>* map_piece_table()const noexcept;
    const NativeSourceVisibilityState* source_visibility()const noexcept;
    bool prepare_source_visibility(const std::filesystem::path&,std::uint64_t,NativeSourceViewState&,std::string&);
    bool advance_source_visibility(std::uint64_t,const ProcessFrameBudgetProfile&,OwnedProcessFrameBudget&,NativeSourceViewState&,std::string&,bool source_gpu_map_lights=false);

    std::uint32_t scene_reference_owner()const noexcept;
    const TropLoadSnapshot* trop()const noexcept;
    const DpsxTailPoolSnapshot* scene_tail_pool()const noexcept;
    const ScenePostloopSnapshot* cells()const noexcept;
    const SceneFinishSnapshot* finished()const noexcept;
    const FrontEndHeapSnapshot* heap()const noexcept;
    const SelectedWadStreamSnapshot* stream()const noexcept;
    const NativeStartupCommandBlock* startup_command_block()const noexcept;
    const ParticleTemplateSnapshot* particle_templates()const noexcept;
    bool boot_particle_registry(const NativeParticleBootEntryCall&,std::string&);
    bool snapshot_source_frame_scene(NativeGraphicsFrameScene&,std::string&)const;
    // Current sole marker owner: normal near/far, alternate near/far.
    bool snapshot_source_actor_light_ranges(std::array<std::int32_t,4>&,std::string&)const;
    bool prepare_source_packet_frame(RendererD3D11&,NativeGraphicsPacketFrame&,std::string&)const;
    bool begin_source_cpu_frame(RendererD3D11&,std::uint64_t,const SourceActorFrameClock&,std::string&,OwnedProcessFrameBudget* =nullptr,std::uint32_t control=0,bool screen_effects=false,NativePausedMenuFrame* menu=nullptr,const ProcessBudgetFrameCall* sample=nullptr,const NativeBlackFadePrefixCall* fade=nullptr,const NativeCarriedFrameBudget* carried=nullptr,const NativeMainPadPrefixCall* pad=nullptr);
    const NativeSceneFadeReceipt* source_black_fade_frame()const noexcept;
    bool publish_source_cpu_frame(RendererD3D11&,NativeGraphicsPacketFrame&,const struct NativeResourceDrawPlan&,std::uint64_t,std::string&);
    const NativeCpuFrameReceipt* source_cpu_frame()const noexcept;
    const NativeGameOverFrameReceipt* source_game_over_frame()const noexcept;
    const NativeMainRoomFrameReceipt* source_room_bank_frame()const noexcept;
    const SceneResourceProgramSnapshot* source_resource_draw_preimage()const noexcept;
    bool initialize_source_packet_arenas(std::string&);
    const NativePacketArenasReceipt* source_packet_arenas()const noexcept;
    const NativePacketStorageSnapshot* source_packet_storage()const noexcept;
    const TpsxImage* source_texture_image()const noexcept;
    const TpsxLoadPrefixSnapshot* source_texture_state()const noexcept;
    const SceneMarkerHelperSnapshot* source_scene_marker()const noexcept;
    const FinuLoadPrefixSnapshot* source_font()const noexcept;
    const NativeFontFrameReceipt* source_font_frame()const noexcept;
    const NativeWindowTextFrameReceipt* source_window_text_frame()const noexcept;
    bool advance_source_window_frame(RendererD3D11&,std::uint64_t,const OwnedProcessFrameBudget&,const SourceActorFrameClock&,bool,std::string&);
    const OwnedNativeTpsxGpuImage* source_texture_gpu()const noexcept;
    bool finish_source_font_frame(RendererD3D11&,std::uint64_t,const NativeWorldLabelState*,std::string&);
    bool snapshot_completed_source_packets(RendererD3D11&,NativeGraphicsPacketFrame&,std::string&)const;
    const SceneResourceProgramSnapshot* source_resource_program()const noexcept;
    const NativeSceneResourceInitReceipt* source_resource_initialization()const noexcept;
    const ParticleBootSnapshot* particle_boot()const noexcept;
    ParticleCounterRegion counter_region()const;
    bool bind_counter_region(const ParticleCounterRegion&,std::string&);
    bool initialize_counter_region(const std::filesystem::path&,std::uint64_t process,std::string&);
    const NativeCounterEffectFrame* counter_effect_frame()const noexcept;
    bool prepare_counter_effect_frame(std::uint64_t sequence,std::uint64_t update,const NativeSourceViewState&,std::string&);
    const SelectedProgressImage* progress()const noexcept;
    const NativeSceneTransitionReceipt* scene_transition_request()const noexcept;
    const NativeSceneTransitionGlobals* scene_transition_globals()const noexcept;
    bool advance_scene_transition_presentation(std::uint64_t,NativeSceneFadeReceipt&,std::string&,NativeSourceViewState* =nullptr,RendererD3D11* =nullptr);
    // r607 item 127: per-frame iris callbacks 789CC = 0x28C9C (close, F9 raw 3.0) / 0x29088 (open, FA raw 3.0): BD8/BDC/BE0 step.
    bool advance_iris_presentation(std::uint64_t,std::string&);
    bool scene_transition_fade_ready()const noexcept;
    bool begin_source_mode_post_fade(const NativeSourceViewState&,std::uint64_t,std::string&);
    bool finish_source_mode_post_fade(std::uint64_t,std::string&);
    bool begin_scene_load_preparation(const std::filesystem::path&,std::uint64_t,NativeSceneLoadPreludeReceipt&,std::string&);
    const NativeSceneLoadPreludeReceipt* scene_load_preparation()const noexcept;
    bool preview_pending_scene_entry(const std::filesystem::path&,SceneLoaderEntryResult&,std::string&)const;
    const NativeAudioStartupSnapshot* audio()const noexcept;
    bool copy_native_speech_asset(unsigned,NativeSpeechAsset&,std::string&)const;
    bool decode_native_speech_one_shot(unsigned,NativePcmAudio&,std::string&)const;
    bool submit_native_speech(unsigned,unsigned,float,NativeSpeechVoiceId&,std::string&,bool observe_processing=false);
    bool start_native_speech(NativeSpeechVoiceId,std::string&);
    bool pause_native_speech(NativeSpeechVoiceId,bool,std::string&);
    bool native_speech_snapshot(NativeSpeechVoiceId,NativeSpeechPlaybackSnapshot&,std::string&)const;
    bool release_native_speech(NativeSpeechVoiceId,NativeSpeechReleaseReceipt&,std::string&);
    bool set_native_audio_master_volume(float,std::string&);
    bool set_native_audio_options_mix(float,bool mono,std::string&);
    NativeAudioDeviceSnapshot native_audio_device()const;
    bool advance_source_main_audio(float volume,bool mono,bool paused,std::string&,OwnedProcessFrameBudget* current_process=nullptr);
    bool enqueue_source_audio_option(const AudioOptionsEntryCall&,AudioOptionsEntryReceipt&,std::string&);
    bool enqueue_source_audio_pause(bool paused,std::string&,const std::filesystem::path& fixture={});
    bool shutdown_source_main_audio(NativeAudioShutdownReceipt&,std::string&);
    bool inspect_source_retirement(NativeSourceRetirementReceipt&,std::string&)const;
    bool inherit_source_master(const NativeColdSceneContext&,const NativeSourceRetirementReceipt&,std::string&);
    bool pause_source_platform_audio(bool,std::string&);
    bool source_audio_runtime_snapshot(NativeSourceAudioRuntimeSnapshot&,std::string&)const;
    bool advance_source_room_bank(const NativeSourceViewState&,NativeAudioRoomBankRuntimeReceipt&,std::string&);
    bool source_audio_output_snapshot(NativeSourceAudioOutputSnapshot&,std::string&)const;
    bool sync_native_music(float volume,bool mono,bool paused,std::string&,float effects_volume=1);
    NativeMusicSnapshot native_music()const;
    bool sync_native_effects(float volume,bool mono,bool paused,std::string&);   // item 80
    NativeEffectsSnapshot native_effects()const;
    bool play_native_menu_effect(unsigned kind,float gain,float volume,bool mono,std::string&);   // item 83
    bool inspect_native_speech_retirement(NativeSpeechRetirementReceipt&,std::string&)const;
    bool inherit_native_speech_master(const NativeColdSceneContext&,const NativeSpeechRetirementReceipt&,std::string&);
    bool enable_native_text_speech(bool observe_processing,std::string&);
    bool capture_native_text_speech(std::string&);
    bool publish_native_text_speech(std::string&);
    bool pause_native_text_speech(bool,std::string&);
    bool stop_native_text_speech(std::string&);
    NativeTextSpeechStatus native_text_speech_status()const;
    const NativeSceneGroupBindingReceipt* scene_audio_group_binding()const noexcept;
    bool read_scene_audio_groups(std::uint32_t&,std::uint32_t&,std::string&)const;
};
}
