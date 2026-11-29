#pragma once
#include "actor_registry.h"
#include "actual_cutscene_program_site.h"
#include "source_action_input.h"
#include "actor_update_gate.h"
#include "npc_visible_startup.h"
#include "npc_first_wait.h"
#include "npc_first_animation.h"
#include "npc_quiet_loop.h"
#include "npc_animation_restart.h"
#include "npc_palette_callback.h"
#include "npc_timer_rearm.h"
#include "npc_timer_visit.h"
#include "actor_selector_distance.h"
#include "native_actor_selector.h"
#include "selector_target_startup.h"
#include "selector_target_continuation.h"
#include "selector_target_message.h"
#include "selector_target_message_continuation.h"
#include "selector_target_counter8192.h"
#include "npc_floor_domain.h"
#include "actor4_door_startup.h"
#include "door_controller_startup.h"
#include "door_contact108_adapter.h"
#include "door_controller_postcontact.h"
#include "door_controller_loop.h"
#include "door_type32_callback.h"
#include "door_post_type32_loop.h"
#include "actor_collision_context.h"
#include "actor_animation_context.h"
#include "actor_primary_contact_fields.h"
#include "player_scripted_ground_motion.h"
#include "harry_scripted_ground_controller.h"
#include "harry_scene_references.h"
#include "selector_target_empty_follow.h"
#include "cutscene_trigger.h"
#include "cutscene_parent_continuation.h"
#include "cutscene_parent_completion.h"
#include "cutscene_parent_wait_stop.h"
#include "stream_child_startup.h"
#include "stream_child_order.h"
#include "stream_child_audio_entry.h"
#include "stream_child_resume.h"
#include "stream_child_phase12288.h"
#include "source_audio_queue.h"
#include "source_audio_spatial.h"
#include "actor_message_handlers.h"
#include "camera_pose.h"
#include "cutscene_camera.h"
#include "terrain_collision.h"
#include "camera_focus.h"
#include "cutscene_camera_tail.h"
#include "camera_release_clearance.h"
#include "camera_message_response.h"
#include "harry_idle_context.h"
#include "harry_idle_tail.h"
#include "harry_scripted_ground_entry.h"

namespace hp1native {
// Finite source services within the native episode. The complete ASL startup,
// scheduler and child44 playback are separately qualified stages.
struct CastleEpisode {
    LevelGlobalsResetProfile globals_reset_profile;
    SourceActionInputSnapshot primary_action_input;
    std::uint64_t primary_action_input_passes=0;
    NativeActorRegistry registry;
    ActorCollisionContextProfile primary_collision_profile;
    bool primary_collision_profile_qualified=false;
    NativeActorCollisionSnapshot harry_primary_raw;
    ActorPrimaryStaticFloorReceipt harry_primary_static_receipt;
    std::uint64_t harry_primary_static_commits=0,harry_primary_raw_observations=0;
    std::uint64_t harry_primary_raw_binding_generation=0;
    ActorPrimaryContactFieldsProfile harry_contact_fields_profile;
    bool harry_contact_fields_qualified=false,harry_contact_flags_observed=false;
    ActorPrimaryContactFieldsReceipt harry_contact_fields_receipt;
    std::uint64_t harry_static_contact_phases=0,harry_idle_contact_phases=0,harry_wall_angle_writes=0;
    PlayerScriptedGroundProfile harry_scripted_motion_profile;
    bool harry_scripted_motion_profile_qualified=false;
    HarryScriptedGroundControllerProfile harry_scripted_controller_profile;
    bool harry_scripted_controller_qualified=false;
    HarryScriptedGroundControllerState harry_scripted_controller_state;
    HarrySceneReferenceProfile harry_scene_reference_profile;
    HarrySceneReferences harry_scene_references;
    std::uint64_t harry_scripted_controller_visits=0;
    bool harry_scripted_entry_executed=false,harry_scripted_controller_boundary=false;
    std::string harry_scripted_controller_boundary_reason;
    std::vector<std::array<std::int64_t,24>> harry_scripted_controller_rows;
    ActorAnimationContextProfile harry_owned_context_profile;
    bool harry_owned_context_profile_qualified=false;
    ActorAnimationContextOwnerObservation harry_owned_context_owner;
    OwnedActorAnimationContext harry_owned_context;
    ActorAnimationContextHostCapacity harry_owned_context_capacity;
    ActorAnimationContextResult harry_owned_context_last;
    std::uint64_t harry_owned_context_source_sequence=0;
    std::uint64_t harry_owned_context_secondary_clears=0;
    std::uint64_t harry_owned_context_secondary_writes=0;
    // Quantum, qualified script producer, source handler, call sequence,
    // actual new allocation, resulting known-byte mask.
    std::vector<std::array<std::uint64_t,6>> harry_owned_context_events;
    HarryIdleContextProfile harry_idle_profile;
    HarryIdleTailProfile harry_idle_tail_profile;
    HarryScriptedGroundEntryProfile harry_scripted_ground_entry_profile;
    bool harry_scripted_ground_entry_qualified=false;
    HarryAnimation68Receipt harry_animation68_receipt;
    std::uint64_t harry_idle_body_visits=0,harry_idle_source_yields=0;
    std::uint32_t harry_idle_next_source=0;
    HarryAnimationCommandResult harry_idle_last_result;
    HarryAnimationCommandState harry_animation_command_state;
    HarryIdleContextState harry_idle_context_state;
    HarryWorldTextState harry_world_text;
    NativeRandomState platform_random; //shared known native source consumers; retail draw order unqualified
    bool harry_idle_table_initialized=false;
    ActorUpdateGateProfile update_gate_profile;
    NpcVisibleStartupProfile npc_startup_profile;
    NpcFirstQueryProfile npc_first_query_profile;
    NpcFirstQueryObservation npc_first_allocation;
    NpcFirstWaitPlan npc_first_wait;
    NpcFirstAnimationProfile npc_first_animation_profile;
    NpcFirstAnimationPlan npc_first_animation;
    NpcQuietLoopProfile npc_quiet_loop_profile;
    NpcQuietLoopState npc_quiet_loop;
    NpcAnimationRestartProfile npc_restart_profile;
    NpcAnimationRestartState npc_restart;
    NpcPaletteCallbackProfile npc_palette_profile;
    NpcPaletteCallbackReceipt npc_palette;
    NpcTimerRearmProfile npc_rearm_profile;
    NpcTimerRearmReceipt npc_rearm;
    NpcTimerVisitProfile npc_visit_profile;
    NpcTimerVisitReceipt npc_visit;
    std::uint64_t npc_visit_last_quantum=0; //quantum of the last committed visit; 0 before the first
    bool npc_visits_stopped=false;
    // THE NPC PROGRAM IS OPTIONAL, by the same reasoning as the selector-target
    // scene below. Its presence is determined FROM THE MAP by the shared measured
    // search (npc_bank_discovery.h: the 16-word callback80 shape, uniqueness
    // mandatory). 45 of the 59 shipped maps carry no such program at all, so the
    // original CANNOT require it unconditionally; our former mandatory call was
    // over-strictness of the same class as the scene's. When the map HAS the
    // program every npc_* module stays exactly as strict as before - only ABSENCE
    // is optional, and it is a NAMED and COUNTED event, never a silent skip. No
    // other map's values are substituted for it.
    //
    // UNVERIFIED BOUNDARY: we INFER from the corpus that no program in this map
    // means the NPC subsystem does not run here. We have NOT verified against the
    // original code that absence is the real condition - the original may gate it
    // on something else entirely (chapter type, a flag).
    bool npc_program_present=false;
    std::string npc_program_status;
    // 1 when THIS map has no such program (the named+counted absence event),
    // 0 when it has one; the corpus split is measured separately.
    std::uint64_t npc_program_absent_maps=0;
    // The EIGHT npc_* prepare entry points THIS map does not run because the
    // program is absent. This is the COUNT of the named absence event, not a
    // per-frame skip and not a claim about the original scheduler.
    std::uint64_t npc_program_absent_skips=0;
    ModelTextureOverlay texture_overlay;
    std::uint64_t texture_generation=1,texture_restore_count=0;
    NpcFloorDomainProfile npc_floor_domain_profile;
    bool npc_floor_domain_qualified=false;
    ActorSelectorDistanceProfile selector_distance_profile;
    NativeActorSelectorProfile selector_profile;
    // THE SELECTOR TRIGGER PROGRAM IS OPTIONAL (r67). Presence is determined FROM
    // THE MAP by the SAME exact whole-word search native_actor_selector uses: the
    // 34-word routine at a script bank's own program start. MEASURED over all 59
    // parsed maps, the routine occurs in exactly 16 and at NO other offset of NO
    // bank; the other 43 carry a DIFFERENT first program (the universal 217-word
    // "CutScene" driver). Its absence is therefore a NAMED and COUNTED event, never
    // a silent skip, and no other map's program is substituted for it. When the
    // map HAS the routine every check stays exactly as strict as before.
    //
    // UNVERIFIED BOUNDARY: we INFER from the corpus that a map with no trigger
    // program has no cutscene trigger. We have NOT verified that in the original
    // code - the original may gate it on something else entirely.
    bool selector_program_present=false;
    std::string selector_program_status;
    // 1 when THIS map has no such program (the named+counted absence event),
    // 0 when it has one; the corpus split is measured separately.
    std::uint64_t selector_program_absent_maps=0;
    // The ONE consumer entry point (select_native_actor) that must refuse BY NAME
    // for such a map. This is the COUNT of the named absence event, not a per-frame
    // skip and not a claim about the original scheduler.
    std::uint64_t selector_program_absent_consumers=0;
    // THE SELECTOR-TARGET SCENE IS OPTIONAL. Its presence is determined FROM THE
    // MAP (selector_target_scene.h) and its absence is a NAMED and COUNTED
    // event, never a silent skip. No other map values are substituted for it.
    bool selector_target_scene_present=false;
    bool selector_target_scene_program_ready=false;
    std::string selector_target_scene_status;
    std::size_t selector_target_scene_script=0,selector_target_scene_actor=0,selector_target_scene_entry_actors=0;
    std::uint32_t selector_target_scene_entry_byte=0;
    // 1 when THIS map has no such program (the named+counted absence event),
    // 0 when it has one; the corpus split is measured separately.
    std::uint64_t selector_target_scene_absent_maps=0;
    std::uint64_t selector_target_scene_absent_skips=0;
    // THE CUTSCENE-PARENT CONTINUATION SUBSYSTEM IS OPTIONAL (r68). Presence is
    // determined FROM THE MAP by its own 0xCF debug header ("CutSceneTrigger" at an
    // entering actor's entry byte, the accepted source-shape lookup). MEASURED over
    // all 59 shipped maps: 13 carry it, 10 with exactly ONE entering actor and 3
    // with TWO (ambiguous -> named hard refusal). Absence is a NAMED and COUNTED
    // event, never a silent skip, and no other map's values are substituted.
    //
    // Source/corpus proof of absence of THIS bank and its late leaves:
    // analysis/native/parent-presence-audit-r72/. Other cutscene programs remain
    // independent; absence here does not qualify their execution.
    bool parent_continuation_present=false;
    std::uint64_t trigger_absent_preparations=0,trigger_absent_visits=0;
    std::string parent_continuation_status;
    std::size_t parent_continuation_script=0,parent_continuation_actor=0;
    // 1 when THIS map has no such bank (the named+counted absence event), 0 when
    // it has one; the corpus split is measured separately.
    std::uint64_t parent_continuation_absent_maps=0;
    // The TWO consumer entry points (begin_/request_ cutscene parent continuation)
    // that must refuse BY NAME for such a map; a count of the named absence, not a
    // per-frame skip and not a claim about the original scheduler.
    std::uint64_t parent_continuation_absent_consumers=0;
    // Separate from the two runtime consumers above: completion/wait-stop
    // preparations omitted for a bank absent from this map.
    std::uint64_t parent_late_preparations_skipped=0;
    SelectorTargetStartupProfile selector_target_profile;
    SelectorTargetStartupState selector_target_state;
    SelectorTargetContinuationProfile selector_target_continuation_profile;
    SelectorTargetContinuationState selector_target_continuation_state;
    SelectorTargetContinuationResult selector_target_continuation_result;
    SelectorTargetMessageProfile selector_target_message_profile;
    SelectorTargetMessageReturnStack selector_target_return_stack;
    SelectorTargetMessageState selector_target_message_state;
    SelectorTargetMessageResult selector_target_message_result;
    SelectorTargetMessageContinuationProfile selector_target_message_continuation_profile;
    SelectorTargetMessageContinuationResult selector_target_message_continuation_result;
    std::uint64_t selector_target_first_message_quantum=0,selector_target_completion_quantum=0;
    std::uint32_t selector_target_repeat_yields=0;
    bool selector_target_continuation_boundary=false;
    std::uint64_t selector_target_boundary_quantum=0;
    std::uint32_t selector_target_boundary_counter=0;
    ActorInstancePose selector_target_boundary_root_pose;
    std::array<std::int32_t,12> selector_target_boundary_globals{};
    std::array<std::int32_t,6> selector_target_boundary_root_locals{};
    std::array<std::int32_t,3> selector_target_boundary_ground_locals{}; //11/18/58
    std::uint64_t target_enqueue_sequence=0,target_enqueue_quantum=0,event_enqueue_sequence=0;
    NativeActorContactsProfile actor_contacts_profile;
    SelectorTargetCounter8192Profile selector_target_counter8192_profile;
    bool selector_target_counter8192_qualified=false;
    bool selector_target_counter8192_preflight_admitted=false;
    SelectorTargetCounter8192Status selector_target_counter8192_preflight_status=SelectorTargetCounter8192Status::UnqualifiedSource;
    SelectorTargetCounter8192Result selector_target_counter8192_preflight;
    bool selector_target_counter8192_committed=false;
    std::uint64_t selector_target_counter8192_quantum=0,selector_target_post324_quantum=0;
    NativeActorCollisionSnapshot selector_target_primary_raw;
    SelectorTargetPost324Profile selector_target_post324_profile;
    SelectorTargetPost324State selector_target_post324_state;
    SelectorTargetEmptyFollowProfile selector_target_empty_follow_profile;
    SourceAngleTable selector_follow_angles;
    std::uint64_t selector_target_empty_follow_visits=0;
    SelectorTargetEmptyFollowReceipt selector_target_empty_follow_receipt;
    std::int32_t selector_target_near157_metric=-1;
    bool selector_target_near157_executed=false;
    std::uint64_t selector_target_near157_quantum=0;
    std::int32_t selector_target_near157_selected=-1;
    std::uint32_t selector_target_near157_yield=0;
    std::int32_t selector_target_near157_global6=-1;
    ActorEventResult selector_target_near157_event;
    std::int32_t selector_target_near157_domain_head=-1;
    std::vector<std::array<std::int64_t,7>> selector_target_near157_domain_rows;
    bool selector_target_last158_boundary=false;
    std::int32_t selector_target_last158_metric=-1;
    bool selector_target_terminal158_executed=false;
    std::uint64_t selector_target_terminal158_last_quantum=0,selector_target_terminal158_resume_visits=0;
    bool selector_target_scene0_exit_executed=false;
    std::uint64_t selector_target_scene0_exit_quantum=0;
    std::int32_t selector_target_scene0_exit_g12_before=0,selector_target_scene0_exit_g12_after=0;
    std::uint64_t selector_target_main450_yields=0;
    std::int32_t selector_target_terminal158_yaw_before=0,selector_target_terminal158_yaw_after=0;
    std::vector<std::array<std::int64_t,9>> selector_target_follow_rows;
    bool script_resume_prefix_qualified=false;
    bool source_category_dirty=false;
    Actor4DoorStartupProfile door_startup_profile;
    Actor4DoorStartupState door_startup_state;
    std::int32_t door_child_actor_id=-1;
    bool door_spawn_committed=false;
    DoorControllerStartupProfile door_controller_profile;
    DoorContact108AdapterProfile door_contact_profile;
    DoorControllerPostcontactProfile door_postcontact_profile;
    DoorControllerPostcontactReceipt door_postcontact_result;
    DoorControllerFirstYieldReceipt door_first_yield;
    bool door_postcontact_committed=false;
    DoorControllerLoopProfile door_loop_profile;
    DoorControllerLoopState door_loop_state;
    DoorControllerLoopReceipt door_loop_receipt;
    DoorType32CallbackProfile door_type32_profile;
    DoorType32CallbackReceipt door_type32_receipt;
    bool door_type32_qualified=false,door_type32_committed=false;
    std::uint64_t door_type32_quantum=0;
    DoorPostType32LoopProfile door_post_type32_profile;
    bool door_post_type32_qualified=false;
    std::uint64_t door_post_type32_visits=0;
    bool door_loop_qualified=false,door_loop_boundary=false;
    std::uint64_t door_loop_visits=0,door_loop_boundary_quantum=0;
    DoorControllerLoopStatus door_loop_boundary_status=DoorControllerLoopStatus::InvalidObservation;
    // Typed companions for original normal-phase clear stores E0 and 130.
    bool door_e0_known=false,door_130_known=false;
    std::int32_t door_e0_actor_id=-1;
    std::uint16_t door_130=0;
    std::array<std::int32_t,3> door_camera_order_links{};
    NativeActorFloorContactResult door_first_contact;
    bool door_first_contact_committed=false;
    std::uint64_t door_first_contact_quantum=0;
    hp1_native::gameplay::ActorState door_controller_asl;
    DoorControllerStartupReceipt door_controller_prefix;
    DoorControllerContactBoundaryReceipt door_controller_contact;
    bool door_controller_prefix_applied=false,door_controller_contact_boundary=false;
    bool update_category_mask_ready=false;
    std::uint32_t next_update_category_mask=0,frame_update_category_mask=0;
    CastleCameraServiceProfile camera_profile;
    CameraStartupState camera_startup;
    CameraServiceBindings camera_bindings;
    CutsceneTriggerProfile trigger_profile;
    CutsceneLevelContext level_context;
    CutsceneTriggerState trigger_state;
    CutsceneTriggerResult trigger_result;
    // First phase uses the actual first-child commit and synchronous current
    // normal-pool snapshot; target messages and second-child services follow.
    CutsceneParentContinuationProfile parent_continuation_profile;
    CutsceneParentContinuationState parent_continuation_state;
    CutsceneParentContinuationResult parent_continuation_result;
    CutsceneParentContinuationResult parent_next_result;
    std::int32_t parent_second_child_id=-1;
    bool parent_second_spawn_committed=false;
    std::uint64_t parent_second_spawn_quantum=0;
    std::uint64_t parent_snapshot_generation=0;
    std::int32_t parent_counter_written=0;
    std::array<std::int32_t,4> parent_second_birth_links{};
    StreamChildStartupProfile stream_child_profile;
    StreamChildStartupState stream_child_state;
    StreamChildStartupResult stream_child_result;
    StreamChildOrderProfile stream_child_order_profile;
    StreamChildOrderState stream_child_order_state;
    StreamChildOrderResult stream_child_camera_order_result,stream_child_tail_order_result;
    CutsceneParentCompletionReturnStack stream_child_stack;
    std::array<std::int32_t,3> stream_child_camera_links{};
    bool stream_child_audio_boundary=false;
    StreamChildResumeProfile stream_child_resume_profile;
    StreamChildResumePlan stream_child_resume_last,stream_child_resume_first;
    std::array<StreamChildResumeStackCell,4> stream_child_stack_cells{};
    StreamChildPhaseProfile stream_child_phase_profile;
    bool stream_child_later_callback_executed=false,stream_child_partial_stop=false;
    ChildDeletionProfile stream_child_deletion_profile;
    AudioTailToken stream_child_partial_stop_snapshot;
    std::uint64_t stream_child_deletion_generation=0,stream_child_deletion_visits=0;
    bool stream_child_retired=false;
    std::uint64_t stream_child_retirement_quantum=0;
    std::vector<std::array<std::int64_t,12>> stream_child_deletion_rows;
    std::vector<std::array<std::int32_t,3>> stream_child_reference_clears;
    std::vector<std::array<std::int32_t,6>> stream_child_deletion_initial_references;
    std::uint64_t stream_child_phase_visits=0,stream_child_callback_quantum=0;
    SourceAudioStopRequestReceipt stream_child_stop_receipt;
    std::vector<std::array<std::int64_t,11>> stream_child_phase_rows;
    std::uint32_t stream_child_stack_cells_known=0;
    SourceAudioVolumeRequestReceipt stream_child_e1_receipt;
    std::uint64_t stream_child_resume_visits=0,stream_child_resume_quantum=0;
    std::uint64_t stream_child_query_calls=0,stream_child_absent_frame_reads=0;
    bool stream_child_pending_callback_boundary=false;
    std::vector<std::array<std::int64_t,9>> stream_child_resume_rows;
    SourceAudioQueryProfile source_audio_query_profile;
    SourceActorFrameClockProfile source_actor_frame_profile;
    SourceActorFrameClock source_actor_frame_clock;
    StreamChildAudioEntryProfile stream_child_audio_entry_profile;
    SourceAudioActorContext stream_child_audio_context;
    AudioTailProfile audio_tail_profile;
    AudioTailRequest audio_tail_request;
    AudioTailScratch audio_tail_scratch;
    SourceAudioListener audio_tail_listener;
    std::uint64_t audio_tail_generation=0,audio_tail_visits=0,audio_tail_queued=0,audio_tail_dropped=0;
    bool audio_tail_child_b8_cleared=false;
    std::uint64_t audio_tail_child_b8_clear_quantum=0;
    std::vector<std::array<std::uint64_t,10>> audio_tail_rows;
    SourceAudioQueryResult stream_child_first_query;
    bool stream_child_audio_entry_executed=false;
    std::uint32_t stream_child_audio_cursor_byte=0;
    std::uint64_t stream_child_audio_entry_quantum=0;
    std::int32_t stream_child_audio_pending_raw_operand=0;
    // Owned raw queue preparation; no manager callback/backend is installed yet.
    SourceAudioQueueProfile source_audio_queue_profile;
    SourceAudioQueue source_audio_command_queue;
    SourceAudioSpatialProfile source_audio_spatial_profile;
    SourceAudioListener stream_child_audio_listener;
    SourceAudioRequestScalars stream_child_audio_request_scalars;
    ActorInstancePose stream_child_audio_camera_pose;
    bool stream_child_audio_preflight_observed=false;
    // Borrowed from the main-thread episode owner; fresh snapshots hold null.
    // Native output lifetime is reset on NewGame, never copied into checkpoint.
    SourceAudioProvider* audio_provider=nullptr;
    SourceAudioAcquireReceipt stream_child_audio_acquire;
    SourceAudioQueryResult stream_child_after_acquire_query;
    bool stream_child_first_audio_yielded=false;

    CutsceneParentCompletionProfile parent_completion_profile;
    CutsceneParentCompletionState parent_completion_state;
    CutsceneParentCompletionResult parent_completion_result;
    CutsceneParentCompletionReturnStack parent_completion_stack;
    CutsceneParentCompletionQueueObservation parent_completion_queue;
    CutsceneParentWaitStopProfile parent_wait_stop_profile;
    CutsceneParentWaitStopState parent_wait_stop_state;
    CutsceneParentWaitStopResult parent_wait_stop_result;
    CutsceneParentStopEventCommit parent_stop_commit;
    std::uint64_t parent_completion_enqueue_quantum=0,parent_pose_copies=0;
    ActorEventServiceProfile event_profile;
    ActorMessageHandlersProfile message_profile;
    struct Category {bool known=false;std::uint32_t mask=0;};
    std::vector<Category> categories;
    std::vector<ActorEventResult> event_results;
    std::vector<ActorMessageHandlerResult> message_results;
    SourceCameraTables source_camera_tables;
    CameraReleaseClearanceProfile camera_clearance_profile;
    CameraMessageResponseProfile camera_message_profile;
    CameraReleaseCollisionState camera_collision;
    CameraMessageResponseResult camera_release_result;
    bool camera_release_completed=false;
    std::uint64_t camera_release_quantum=0;
    bool source_camera_pose_active=false;
    ActualCutsceneProgramSite actual_cutscene_program;
    bool actual_cutscene_program_present=false;
    IntroPreparation intro_preparation=IntroPreparation::Unprepared;
    CastleIntroCameraProfile intro_profile;
    CastleIntroFocusProfile intro_focus_profile;
    CastleIntroCameraState intro_state;
    CastleIntroCameraTailProfile intro_tail_profile;
    CastleIntroCameraTailState intro_tail_state;
    bool intro_tail_yield_pending=false;
    std::vector<std::array<std::int32_t,5>> intro_tail_effects;
    IntroCameraPreludePlan intro_plan;
    IntroCameraPreludeApplied intro_applied;
    IntroCameraOtherPlayer other_player;
    std::uint32_t modal_lock_counter=0;
    std::int32_t cutscene_counter_q12=0;
    bool level_service_state_ready=false,counter_known=false,actor_property_dirty=false;
    std::vector<std::array<std::int32_t,4>> intro_scalar_writes;
    std::vector<std::array<std::int32_t,11>> intro_camera_samples;
    IntroCameraPoseAction last_intro_base_action;
    std::int32_t cutscene_actor_id=-1;
    std::uint64_t trigger_spawn_quantum=0, camera_order_calls=0;
    bool initialized=false;
    // [quantum,script,source byte,opcode,caller ID,target ID]. Startup service
    // order is supplied by this native checkpoint, not full original scheduling.
    std::vector<std::array<std::int32_t,6>> events;
};

bool prepare_castle_episode(const std::filesystem::path& executable,
    const CastleHubLevelRecords&, hp1_native::gameplay::Globals&,
    CastleEpisode&, std::string& error);
// One admitted native audio frame: complete normal/special tail, source audio
// service, then actual bound-camera240D4 listener producer for the next tail.
// Cadence is native30Hz wall time, not a claim about the full retail scheduler.
bool advance_castle_episode_audio_frame(std::uint64_t quantum,CastleEpisode&,std::string& error);
bool initialize_castle_episode_camera(const CastleHubLevelRecords&,std::int32_t player_actor_id,
    const std::array<std::int32_t,3>& actual_player_position,
    std::uint32_t player_flags, std::uint32_t player_flags_a0,
    CastleEpisode&, std::string& error);
bool tick_castle_episode(const CastleHubLevelRecords&,
    const std::array<std::int32_t,3>& actual_player_position,
    hp1_native::gameplay::Globals&,const TerrainCollision&,
    hp1_native::gameplay::ProgressState&, hp1_native::gameplay::ProgressAllocation&,
    hp1_native::gameplay::ActorState& door_parent_state,
    std::uint64_t quantum, CastleEpisode&, std::string& error);
// Recovered queue leaves act on owned normal/special lists. Category values
// persist after source field1A writes; they are not reset to constructor zero.
bool enqueue_castle_episode_event(const ActorEventRequest&,std::uint64_t quantum,
    std::uint32_t source_byte,CastleEpisode&,ActorEventResult&,std::string& error);
// Shared owned-list snapshot for source enqueue and camera callbacks. Pointers
// remain valid only until the owner inserts/reallocates an actor pool.
bool build_castle_episode_event_environment(CastleEpisode&,ActorEventEnvironment&,
    std::string& error);
bool dispatch_castle_episode_camera_message(const CastleHubLevelRecords&,
    const TerrainCollision&,const SourceAngleTable&,hp1_native::gameplay::Globals&,
    std::uint64_t quantum,CastleEpisode&,std::string& error);
// Native finite scheduling boundary before the next Harry ground update.
// Only the two qualified source callbacks are dispatched, not full ASL.
bool dispatch_castle_episode_messages(const CastleHubLevelRecords&,
    hp1_native::gameplay::Globals&,std::uint64_t quantum,CastleEpisode&,
    std::string& error);
bool prepare_castle_episode_intro(const std::filesystem::path&,
    const CastleHubLevelRecords&,CastleEpisode&,std::string& error);
bool begin_castle_episode_intro(const TerrainCollision&,
    hp1_native::gameplay::Globals&,std::uint64_t quantum,CastleEpisode&,
    std::string& error);
bool tick_castle_episode_intro(const TerrainCollision&,
    hp1_native::gameplay::Globals&,std::uint64_t quantum,CastleEpisode&,
    std::string& error);
} // namespace hp1native
