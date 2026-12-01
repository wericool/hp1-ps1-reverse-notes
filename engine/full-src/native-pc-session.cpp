#include "native-load-menu-entry.h"
#include "native-story-menu-entry.h"
#include "native-load-menu-draw.h"
#include "native-title-draw-caller.h"
#include "native-ui-tail-stamp.h"
#include "native-mode3-return-entry.h"
#include "native-mode2-return-entry.h"
#include "native-gameplay-mode-post.h"
#include "native-mode8-entry.h"
#include "native-main-mode-owner.h"
#include "native-soft-reset-post.h"
#include "native-mode-camera-return.h"
#include "native-no-actor-tail.h"
#include "native-model-render-capture.h"
#include "native-presentation-clock.h"
#include "native-hud-state.h"
#include "native-paused-menu-frame.h"
#include "native-source-render-phase.h"
#include "native-graphics-game-frame.h"
#include "native-source-audio-policy.h"
#include "native-graphics-scene-colour-bridge.h"
#include "native-pc-session.h"
#include "native-sdk-pad-window.h"
#include "native-pause-release.h"
#include "native-mode-pad-edges.h"
#include "native-modal-primary-input.h"
#include "native-loading-process.h"
#include "native-host-frame-profile.h"
#include "native-world-text.h"
#include "native-actor-camera-bind.h"
#include "native-game-over.h"
#include "native-scene-reuse.h"
#include <algorithm>
#include <cstdio>
#include <cstdlib>
#include <iostream>
namespace hp1native {
struct NativePcSession::Impl {
    NativeSdkPadWindow* pad_window=nullptr; // borrowed from the ONE renderer/process owner
    std::uint64_t gpu_input_generation=0;
    bool gpu_input_focus_filtered=false;
    NativeMainPadPrefixReceipt main_pad_prefix;
    bool main_pad_prefix_qualified=false;
    bool main_pad_prefix_probe_refused=false;
    bool gpu_draw_done=false;unsigned gpu_pad_probe_stage=0;
    NativePauseReleaseReceipt pause_release;
    NativeModalPrimaryInputReceipt modal_primary;std::uint32_t source_pause_held=0;bool modal_primary_probe_refused=false,modal_camera_probe_refused=false;
    NativeModePadEdgesProfile mode_pad_profile;NativeModePadEdgesReceipt mode_pad_edges;bool mode_pad_probe_refused=false;
    bool pause_release_qualified=false,gpu_mode_input_done=false;unsigned pause_release_probe_stage=0;
    std::filesystem::path gam,archive;
    std::unique_ptr<NativeColdSceneContext> world=std::make_unique<NativeColdSceneContext>(),candidate;
    NativeColdSceneInputs platform;
    RendererD3D11* renderer=nullptr;
    enum class LoadPhase {None,Fade,Prelude,Resources,Storage,Static,Bootstrap,Visibility,Activate};
    LoadPhase load_phase=LoadPhase::None;
    NativeSceneFadeReceipt fade;
    NativeSceneActivationReceipt activation;
    std::uint64_t transition_ticks=0,entry_ticks=0,activations=0,scene_frames=0,scene_no_actor_frames=0;
    bool front_entry_fade=false; // r607 item 139
    std::size_t host_actor_budget=2048;std::uint64_t asl_resumes=0;
    NativeActorCameraBindProfile primary_profile;
    NativeActorFramePrefixProfile frame_profile;
    ProcessFrameBudgetProfile budget_profile;
    OwnedProcessFrameBudget process;
    NativeSourceViewState source_view,candidate_view;
    bool source_visibility_done=false;
    bool gameplay_gpu_frames=false,presentation_callbacks_done=false,gpu_audio_done=false,gpu_speech_done=false,gpu_effects_done=false;
    bool gpu_loading_returned=false; // actual24790/BD8 return after actor drain; ordinary tail skipped
    bool gpu_sampled=false,gpu_geometry_done=false,gpu_windows_done=false,gpu_no_actor_frame=false;
    bool gpu_tail_budget_done=false,tail_source_qualified=false,gpu_tail_probe_refused=false;
    std::uint32_t gpu_mode_control=0;NativeCarriedFrameBudget gpu_carried;NativeMainTailBudgetReceipt tail_budget;
    bool gpu_pause_control_done=false,gpu_menu_done=false;unsigned gpu_pause_control_stage=0;std::size_t gpu_menu_sound=0;
    bool gpu_save_stepped=false;std::size_t gpu_save_sound=0;
    ProcessBudgetFrameCall gpu_sample;NativeRawPad gpu_raw;NativePausedMenuFrame gpu_menu;NativeOptionsState gpu_open_options;
    bool model_capture_requested=false;NativeModelRenderCaptureOwner model_capture;
    bool counter_presented=false;std::uint64_t counter_presentations=0,speech_observation_presentation=0;bool cpu_frame_begun=false;std::uint64_t cpu_frames=0;
    SourceActorFrameClock clock;
    NativePrimaryInputState input;
    SourceAudioListener listener;
    SourceAngleTable angles;NativeDistance12CProfile distance;
    NativePadWords frozen_pad,last_pad;
    bool poll_main_pad(std::string& error,NativeColdSceneContext* ui=nullptr){
        if(!main_pad_prefix_qualified){if(!qualify_native_main_pad_prefix(gam,error))return false;main_pad_prefix_qualified=true;}
        if(input.recording_mode_1838){error="Main10720 recording/playback caller remains uncomposed";return false;}
        const auto ordinal=cpu_frames+1;
        if(main_pad_prefix.returned&&main_pad_prefix.ordinal==ordinal){
            if(main_pad_prefix.pool_generation!=(ui?0:world->actor_pools()->generation)||main_pad_prefix.receive_generation!=gpu_input_generation){error="Main pad retry lost its actual receive/pool identity";return false;}
            return true;
        }
        NativeScenePadContext context;
        if(ui){if(!ui->snapshot_source_game_over_pad(process.snapshot().process_id,std::int16_t(frozen_pad.angle),context.pad,error))return false;}
        else if(!first){if(!world->snapshot_native_pad_context(process.snapshot().process_id,std::int16_t(frozen_pad.angle),context,error))return false;}
        else if(!world->snapshot_cold_start_pad_context(process.snapshot().process_id,std::int16_t(frozen_pad.angle),context,error,true))return false;
        NativePadWords next;if(!native_pad_poll(distance,angles,gpu_raw,context.pad,next,error))return false;
        NativeMainPadPrefixReceipt receipt;receipt.returned=true;receipt.ordinal=ordinal;receipt.pool_generation=context.pool_generation;
        receipt.receive_generation=gpu_input_generation;receipt.total_polls=main_pad_prefix.total_polls+1;receipt.context=context.pad;receipt.before=frozen_pad;receipt.after=next;
        if(!next.connected){input.previous=0;input.auxiliary_reset_known=true;input.auxiliary_reset_words={0,0,0};receipt.disconnected_reset=true;}
        frozen_pad=next;main_pad_prefix=receipt;return true;
    }
    bool finalize_mode_pad(std::string& error){
        const auto* cpu=world->source_cpu_frame();
        if(!gameplay_gpu_frames||!gpu_windows_done||!cpu_frame_begun||!cpu||cpu->ordinal!=cpu_frames){error="Mode13A20 requires this completed53568/book boundary";return false;}
        if(mode_pad_edges.returned&&mode_pad_edges.ordinal==cpu_frames){
            if(mode_pad_edges.scene!=cpu->scene_owner||input.auxiliary_reset_words!=mode_pad_edges.auxiliary_after||
               frozen_pad.axis_x!=mode_pad_edges.after.axis_x||frozen_pad.axis_y!=mode_pad_edges.after.axis_y){error="Mode13A20 retry lost committed input words";return false;}
            return true;
        }
        if(!mode_pad_profile.ready()&&!prepare_native_mode_pad_edges(gam,mode_pad_profile,error))return false;
        NativeModePadEdgesReceipt next;if(!plan_native_mode_pad_edges(mode_pad_profile,input,frozen_pad,next,error))return false;
        next.scene=cpu->scene_owner;next.ordinal=cpu_frames;next.total_calls=mode_pad_edges.total_calls+1;
        input.auxiliary_reset_words=next.auxiliary_after;frozen_pad=next.after;mode_pad_edges=next;
        if(std::getenv("HP1_SOURCE_MODE_PAD_EDGES_RETRY_CHECK")&&!mode_pad_probe_refused&&cpu_frames==20){
            mode_pad_probe_refused=true;error="Intentional host refusal after mode13A20";return false;
        }
        return true;
    }
    NativeWorldFrameReport report;
    HarryWorldTextState text;
    NativeWorldTextBridge text_bridge;
    std::uint64_t sequence=1,frames=0;
    bool pending=false,first=true,presentation_pending=false,book_presented=false,mode_audio_pending=false;
    std::uint64_t source_pause_entries=0;bool source_save_paused=false;
    bool cold_start_pad=false; // r607 item 136: first frame of a world started from the front end polls the pad (camera yaw policy)
    bool frame_pad_polled=false,last_pad_polled=false; // r607 item 118: the pad words of the last completed frame came from a real poll
    bool speech_enabled=false,speech_observer=false,speech_paused=false;
    NativeTextSpeechStatus speech_prior;
    std::unique_ptr<NativeSaveFileMenuBackend> save_storage;std::uint16_t save_held=0;
    NativeSaveMenuResult save_screen;bool save_screen_shown=false;std::uint64_t save_frames=0;
    NativeAudioOptions audio;bool audio_applied=false;unsigned gpu_source_options_boot=0;
    std::array<std::int32_t,2> display{{0,0}};   // 77814 / 77818 carried from the front end (options / 33C34 load)
    // r607 in-game pause (27028 with 77610 == 1): 2B520 on Start, 2B698 (775F8 = 3) each frame, Start again ends it.
    NativeOptionsState pause;NativeSaveMenuResult pause_calls;
    bool paused=false,pause_resume_wait=false,quit_requested=false;std::uint16_t pause_held=0;std::array<std::uint64_t,7> pause_blocked{};   // item 89: per native_pause_gate_2743c result
    NativeSoftResetPostProfile reset_post_profile;NativeSoftResetPostReceipt reset_post;bool reset_post_fading=false,reset_post_probe_refused=false;
    NativeMainModeProfile main_mode_profile;NativeMainModeOwner main_mode;
    NativeGameplayModePostPlan mode_post_plan;bool mode_post_child_failed=false;
    NativeMode8EntryReceipt mode8_entry;bool mode8_input_sampled=false,mode8_active=false,mode8_started=false,mode8_effects_done=false,mode8_audio_done=false,mode8_gpu_done=false,mode8_tail_done=false;NativeUiTailStampReceipt mode8_tail_stamp;
    NativeMode3ReturnEntryReceipt load_return;std::unique_ptr<NativeColdSceneContext> selected_candidate;
    NativeMode3ReturnEntryReceipt mode3_return;std::unique_ptr<NativeColdSceneContext> mode3_candidate;NativeSourceViewState mode3_view;
    NativeTitleProcessState title_process;
    NativeTitlePostReceipt title_post;bool mode2_effects_done=false,mode2_audio_done=false,mode2_gpu_done=false,mode2_pad_closed=false;
    NativeSourceViewState mode2_view;
    bool mode2_active=false,menu_input_sampled=false,menu_frame_started=false,mode6_active=false,mode13_active=false;
    std::unique_ptr<NativeGraphicsSceneColourPublication> mode2_colour;
    NativeMode2ReturnEntryReceipt mode2_return;std::unique_ptr<NativeColdSceneContext> mode2_candidate;
    std::uint32_t reset_hold_77614=0;   // 24790: frames with Select + Start held
    // r607 item 103: game over. 0x78ADC == 2 -> 24790's 2A2C8(1) fade (the world keeps running under it), then mode 8
    // (native-game-over.h) on the restored image; Continue -> a fresh scene from that image, Quit Game -> the title.
    std::uint32_t game_over_fade=0;NativeGameOverState game_over;SelectedProgressImage game_over_image;
    NativeSaveMenuResult game_over_calls;std::uint16_t game_over_held=0;std::uint64_t game_overs=0;
    // NATIVE PC POLICY (backend only): the options' sound engine state as the XAudio mix -- managers 0/1 (Sound Effect
    // Volume, every current native voice: bank one-shots and speech) -> the shared stereo submix volume v/128, sound mode 0
    // (Mono) -> downmix. Manager 2 (Music Volume) drives the separate music owner (sync_music). Unknown options keep the default
    // mix; a refusal (audio owner not ready) stays pending and is retried next frame -- it never stops the game.
    void apply_audio(){
        if(audio_applied||!audio.known||!world)return;
        std::string ignored;
        if(world->set_native_audio_options_mix(std::min(1.0f,float(audio.volume[0])/128.0f),audio.mode==0,ignored))audio_applied=true;
    }
    // NATIVE PC POLICY (backend only, item 76): after each world frame the scene's active stereo bank-4 stream on manager 2
    // plays on its own output at Music Volume v/128 (+ Mono), paused by the game's pause (4C6AC) and the PC (window / menu).
    // A refusal is reported once and silences music only; it never stops the game.
    bool music_failed=false;
    void sync_music(bool enabled){
        if(!enabled||!world||native_source_audio_enabled())return;
        const float volume=audio.known?std::min(1.0f,float(audio.volume[2])/128.0f):1.0f;
        std::string why;
        // r607 item 161: a music refusal silences music only. Effects keep their own sync below: a 0x9D/0xD0 request completes
        // (0x121 -> -1) only through it, and scripts wait on that (StreamSpellPlayer s56 holds G87 bit 0x800 until its voice ends).
        if(!music_failed&&!world->sync_native_music(volume,audio.known&&audio.mode==0,paused||speech_paused,why,audio.known?std::min(1.0f,float(audio.volume[0])/128.0f):1.0f)){music_failed=true;std::cerr<<"NATIVE_MUSIC_REFUSED "<<why<<"\n";}
        // Item 80: front-end manager effects (ASL 0xD0 family) at Sound Effect Volume v/128, same pause.
        if(!effects_failed){
            const float effects=audio.known?std::min(1.0f,float(audio.volume[0])/128.0f):1.0f;
            if(!world->sync_native_effects(effects,audio.known&&audio.mode==0,paused||speech_paused,why)){effects_failed=true;std::cerr<<"NATIVE_EFFECTS_REFUSED "<<why<<"\n";}
        }
    }
    bool effects_failed=false;
    // Item 84: the title's process words on this (background) world: 5D1D8 draws and [0x7B584] stores at the frame boundary.
    NativeFrontEndHooks front_end_hooks(){
        NativeFrontEndHooks h;
        h.random=[this](std::uint32_t& v){return next_process_native_random(process.snapshot().process_id,process,v);};
        h.store_7b584=[this](std::uint32_t pc,std::uint32_t value){
            std::string why;if(!store_front_end_word_7b584(budget_profile,{true,pc,process.snapshot().process_id,sequence},value,process,why))return false;
            ++sequence;return true;};
        return h;
    }
    bool source_audio_enabled()const{return native_source_audio_enabled();}
    bool advance_tail_budget(bool& pending,std::string& error){
        pending=false;if(gpu_tail_budget_done)return true;
        if(!tail_source_qualified){if(!qualify_native_main_tail_budget(gam,error))return false;tail_source_qualified=true;}
        const auto& current=process.snapshot();const auto* finished=world->finished();
        const bool title=mode2_active&&finished&&finished->mode==2&&title_post.returned&&!title_post.plan.returned&&title_post.ordinal==cpu_frames&&
            title_post.process==current.process_id&&main_mode.snapshot().last_title_ordinal==cpu_frames;
        const auto* loadFrame=mode6_active?world->source_load_menu_frame():nullptr;
        const bool load=loadFrame&&loadFrame->post_returned&&!loadFrame->post_result&&
            loadFrame->ordinal==cpu_frames&&loadFrame->process==current.process_id&&
            main_mode.snapshot().current==6&&!main_mode.snapshot().awaiting_entry;
        const auto* storyFrame=mode13_active?world->source_story_menu_frame():nullptr;
        const bool story=storyFrame&&storyFrame->post_returned&&!storyFrame->post_result&&storyFrame->ordinal==cpu_frames&&
            storyFrame->process==current.process_id&&main_mode.snapshot().current==13&&!main_mode.snapshot().awaiting_entry;
        if(!finished||(finished->mode!=3&&finished->mode!=4&&!title&&!load&&!story)||!current.main_loop_entry_sequence||current.step_open||current.loop_open){
            error="Native53F58 budget requires closed returned source mode3/4 process";return false;
        }
        if(!tail_budget.known||tail_budget.ordinal!=cpu_frames){
            NativeMainTailBudgetReceipt next;next.known=true;next.ordinal=cpu_frames;next.process=current.process_id;
            next.entry=current.main_loop_entry_sequence;next.before=current;next.total_frames=tail_budget.total_frames;next.total_waits=tail_budget.total_waits;tail_budget=std::move(next);
        }
        auto& receipt=tail_budget;
        if(receipt.process!=current.process_id||receipt.entry!=current.main_loop_entry_sequence||
           receipt.before.budget!=current.budget||receipt.before.previous_sample!=current.previous_sample||receipt.before.backlog!=current.backlog){
            error="Pending53F58 budget lost its actual same-process predecessor";return false;
        }
        NativePresentationClockSnapshot clockSample;if(!renderer->sample_source_presentation_clock(clockSample,error))return false;
        if(!receipt.first_clock.initialized){
            receipt.first_clock=clockSample;
            if(std::uint32_t(clockSample.counter_78afc-1)==current.previous_sample){
                receipt.waiting=receipt.wait_called=true;receipt.wait_counter=clockSample.counter_78afc;++receipt.total_waits;
            }
        }
        if(receipt.waiting){
            if(clockSample.counter_78afc==receipt.wait_counter){pending=true;return true;}
            receipt.waiting=false;
        }
        const auto* save=world->save_menu();const auto control=(title||load||story)?source_view.word_77610:paused?1u:save?save->control_77610:0u;
        sequence=std::max({sequence,process.snapshot().last_sequence+1,world->source_entry_sequence()});
        const ProcessBudgetFrameCall call{{true,0x53fec,current.process_id,sequence},true,true,clockSample.counter_78afc,control};
        if(!produce_process_frame_budget(budget_profile,call,process,error))return false;
        ++sequence;receipt.production=call;receipt.sequence=call.order.sequence;receipt.after=process.snapshot();receipt.final_clock=clockSample;
        receipt.returned=true;++receipt.total_frames;gpu_tail_budget_done=true;
        if(const auto* directory=std::getenv("HP1_SOURCE_TAIL_BUDGET_FIXTURES")){
            if(receipt.total_frames<=256){
                const auto folder=std::filesystem::path(directory);std::filesystem::create_directories(folder);
                std::ofstream out(folder/("tail-"+std::to_string(receipt.ordinal)+".txt"));
                const auto* cpu=world->source_cpu_frame();
                out<<receipt.ordinal<<' '<<(story?13u:load?6u:finished->mode)<<' '<<receipt.before.budget<<' '<<receipt.before.previous_sample<<' '<<unsigned(receipt.before.backlog)<<' '
                   <<receipt.first_clock.counter_78afc<<' '<<receipt.final_clock.counter_78afc<<' '<<control<<' '
                   <<receipt.after.budget<<' '<<receipt.after.previous_sample<<' '<<unsigned(receipt.after.backlog)<<' '<<receipt.wait_called<<' '
                   <<gpu_mode_control<<' '<<cpu->budget_entering<<' '<<cpu->budget_source_pc<<'\n';
                if(!out){error="Actual tail budget fixture write failed";return false;}
            }
        }
        return true;
    }

    bool play_menu_sound(unsigned kind,std::string& error){
        if(!world||effects_failed)return true;
        const float effects=audio.known?std::min(1.0f,float(audio.volume[0])/128.0f):1.0f;
        std::string why;
        if(!world->play_native_menu_effect(kind,1.0f,effects,audio.known&&audio.mode==0,why)){
            if(source_audio_enabled()){error="Source menu sound: "+why;return false;}
            effects_failed=true;std::cerr<<"NATIVE_EFFECTS_REFUSED "<<why<<"\n";
        }
        return true;
    }
    // The recovered4CDD0/4CD3C calls use bank0 on the canonical graph.
    bool play_menu_sounds(const NativeSaveMenuResult& calls,std::string& error){
        for(const auto& call:calls.calls){
            if(call.pc==native_menu_sound&&!play_menu_sound(call.a[1],error))return false;
            if(call.pc==native_menu_resume&&source_save_paused){
                if(!source_game_pause(false,error,"save_screen"))return false;
                source_save_paused=false;
            }
        }
        return true;
    }
    bool source_game_pause(bool value,std::string& error,const char* route="original_Start_route"){
        if(!source_audio_enabled())return true;
        std::filesystem::path fixture;if(const char* base=std::getenv("HP1_SOURCE_AUDIO_UI_FIXTURES"))fixture=std::filesystem::path(base)/((std::string(route)=="front_end"?"front-":"")+std::string(value?"pause-":"resume-")+std::to_string(source_pause_entries));
        if(!world->enqueue_source_audio_pause(value,error,fixture))return false;
        ++source_pause_entries;std::cout<<"SOURCE_AUDIO_GAME_PAUSE paused="<<value<<" input="<<route<<" source_entry="<<(value?"4C6AC":"4C6F8")<<"\n";return true;
    }
    void retain_speech(const NativeTextSpeechStatus& value){
        speech_prior.prepared+=value.prepared;speech_prior.starts+=value.starts;speech_prior.natural_ends+=value.natural_ends;
        speech_prior.source_starts+=value.source_starts;speech_prior.source_queries_finished+=value.source_queries_finished;
        speech_prior.cancellations+=value.cancellations;speech_prior.destructions+=value.destructions;
        speech_prior.processed_frames+=value.processed_frames;speech_prior.significant_samples+=value.significant_samples;
        if(value.natural_ends||value.source_queries_finished)speech_prior.last_finished_sample=value.last_finished_sample;
    }
    bool advance_transition(std::string& error){
        if(speech_enabled&&!world->publish_native_text_speech(error))return false;
        if(load_phase==LoadPhase::None)load_phase=LoadPhase::Fade;
        NativeSceneResourceReport resources;
        switch(load_phase){
        case LoadPhase::Fade:
            if(!world->scene_transition_fade_ready()){
                if(!world->advance_scene_transition_presentation(sequence,fade,error,&source_view))return false;
                ++sequence;++transition_ticks;report.phase="scene fade";return true;
            }
            load_phase=LoadPhase::Prelude;
            [[fallthrough]];
        case LoadPhase::Prelude:{
            // r607 item 214: 10230 -> 4C63C -> 4A704 closes the speech stream on EVERY gameplay scene change (26084 == 0), so the
            // window voice state is stopped whether or not the Windows speech backend is enabled.
            if(!world->stop_native_text_speech(error))return false;
            if(source_audio_enabled()){
                NativeAudioShutdownReceipt shutdown;
                if(!world->shutdown_source_main_audio(shutdown,error))return false;
            }
            if(gameplay_gpu_frames&&pad_window){
                const auto* cpu=world->source_cpu_frame();
                if(!cpu||!pad_window->open_loading(cpu->scene_owner,cpu_frames,error))return false;
            }
            if(renderer&&renderer->source_loading_process().native_loading_callbacks_enabled){
                sequence=std::max(sequence,world->source_entry_sequence());
                if(!world->prepare_source_heap_for_loading(*renderer,sequence,error))return false;
                sequence=std::max(sequence+1,world->source_entry_sequence());
                if(!candidate)candidate=std::make_unique<NativeColdSceneContext>();
                if(!world->prepare_requested_common_resources(platform,*renderer,*candidate,source_view,clock,process,error))return false;
                sequence=std::max(sequence,candidate->source_entry_sequence());
            }
            NativeSceneLoadPreludeReceipt receipt;
            if(!world->begin_scene_load_preparation(gam,sequence,receipt,error))return false;
            ++sequence;
            if(renderer&&renderer->source_loading_process().native_loading_callbacks_enabled){
                if(!candidate||!world->begin_requested_loading_caller(*renderer,*candidate,error))return false;
                sequence=std::max({sequence,world->source_entry_sequence(),candidate->source_entry_sequence()});
            }
            load_phase=LoadPhase::Resources;report.phase="scene prelude";return true;
        }
        case LoadPhase::Resources:
            if(!candidate)candidate=std::make_unique<NativeColdSceneContext>();
            if(!renderer||!world->stage_requested_scene_resources(gam,platform,*renderer,*candidate,resources,error))return false;
            if(renderer->source_loading_process().native_loading_callbacks_enabled){
                if(!candidate->adopt_loaded_texture_effect_flag(budget_profile,process,sequence,error))return false;
                sequence=std::max({sequence,candidate->source_entry_sequence(),process.snapshot().last_sequence+1});
            }
            if(!candidate->bind_counter_region(world->counter_region(),error))return false;
            load_phase=LoadPhase::Storage;report.phase="scene resources";return true;
        case LoadPhase::Storage:
            if(!world->prepare_requested_scene_actor_storage(gam,*candidate,resources,error))return false;
            load_phase=LoadPhase::Static;report.phase="scene storage";return true;
        case LoadPhase::Static:
            if(!world->prepare_requested_scene_static_actors(gam,*candidate,resources,error))return false;
            load_phase=LoadPhase::Bootstrap;report.phase="scene constructors";return true;
        case LoadPhase::Bootstrap:
            if(!world->prepare_requested_scene_bootstrap_return(*candidate,resources,error))return false;
            if(!candidate->service_loading_entry_boundary(*renderer,NativeColdSceneContext::LoadingEntryBoundary::ActorReturn,error))return false;
            load_phase=LoadPhase::Visibility;report.phase="scene bootstrap";return true;
        case LoadPhase::Visibility:
            candidate_view=source_view;
            candidate_view.labels.pending.clear();candidate_view.labels.visible.clear();candidate_view.labels.frame_open=false;
            if(!candidate->prepare_source_visibility(gam,std::max(std::max({candidate->heap()->last_sequence,candidate->actor_pools()->last_sequence,candidate->actor_bootstrap_return()->sequence,source_view.sequence})+2,candidate->source_entry_sequence()),candidate_view,error)||
               !candidate->service_loading_entry_boundary(*renderer,NativeColdSceneContext::LoadingEntryBoundary::SceneSetup,error))return false;
            load_phase=LoadPhase::Activate;report.phase="scene visibility resources";return true;
        case LoadPhase::Activate:{
            if(speech_enabled&&(!candidate->enable_native_text_speech(speech_observer,error)||!candidate->pause_native_text_speech(speech_paused,error)))return false;
            const auto priorSpeech=world->native_text_speech_status();
            NativeGraphicsSceneColourPublication colour;
            if(!renderer){error="Scene entry requires current renderer";return false;}
            NativeSceneActivationReceipt receipt;
            if(!world->activate_requested_native_scene(gam,*candidate,process,clock,input,listener,receipt,error,&candidate_view,renderer,&colour,&text))return false;
            if(!publish_prepared_source_scene_colour(colour)){error="Shared colour revision changed during fixed scene activation";return false;}
            if(speech_enabled)retain_speech(priorSpeech);
            // The qualified entry resets source clock.value/modal/edge fields,
            // while preserving process RNG/budget and monotonic host ordinal.
            // Fixed/no-throw publication: never retry the retired owner's API.
            activation=std::move(receipt);world.swap(candidate);candidate.reset();source_view=std::move(candidate_view);source_visibility_done=false;
            if(const auto* hud=world->source_hud_state())std::printf("SOURCE_HUD_BOOT entry=scene selected=%u points_cache=%u process=%llu sequence=%llu source=2D3A4\n",process.snapshot().word_7b584,hud->cached_points_7b57c,static_cast<unsigned long long>(hud->process),static_cast<unsigned long long>(hud->sequence));
            if(activation.native_source_audio_replacement)std::cout<<"SOURCE_SCENE_AUDIO_ACTIVATED old_device="<<activation.old_device.owner
                <<" new_device="<<activation.new_device.owner<<" requested_master="<<activation.inherited_master_volume<<" old_live=0 new_live=0\n";
            // Native output failures belong to the retired world's devices.
            // The new world has fresh audio owners and must get its own attempt.
            music_failed=false;effects_failed=false;
            sequence=std::max({sequence,activation.sequence,world->progress()->last_sequence,
                world->actor_pools()->last_sequence,world->heap()->last_sequence,world->actor_bootstrap_return()->sequence})+1;
            // r607 item 118: the pad words (gp+0x1794.., written only by the poll 0x13470..0x135DC) are globals the scene load never
            // clears, so the first frame of the next scene reads the previous scene's last poll; they are carried, not reset.
            first=true;scene_frames=0;scene_no_actor_frames=0;tail_budget={};gpu_tail_budget_done=false;pending=false;fade={};
            // The activation's 12D74 clears held (gp+0x1818) and direction (gp+0x1798); axes / magnitude / angle / kind / camera yaw stay.
            if(last_pad_polled){frozen_pad=last_pad;frozen_pad.held=0;frozen_pad.direction=0;last_pad=frozen_pad;}else{frozen_pad={};last_pad={};}
            load_phase=LoadPhase::None;++activations;audio_applied=false;gpu_loading_returned=false;
            std::printf("PC_SCENE_ACTIVATED filename=%s owner=%llu ordinal=%llu clock=%u worlds=%llu source_clock_reset=1 process_retained=1\n",
                activation.filename.c_str(),static_cast<unsigned long long>(clock.owner),static_cast<unsigned long long>(clock.last_quantum),
                clock.value,static_cast<unsigned long long>(frames));
            return true;
        }
        case LoadPhase::None:break;
        }
        error="Native PC scene load phase invalid";return false;
    }
};
struct NativePcSession::FrontEnd {
    std::filesystem::path gam,archive;RendererD3D11* renderer=nullptr;std::size_t host_actor_budget=0;
    NativeFrontEnd state;std::unique_ptr<NativeSaveFileMenuBackend> storage;std::uint16_t held=0;bool source_audio_pending=false;
    NativeSaveMenuResult screen;hp1_native::text::GameStrings strings;NativePcText pc;bool pc_known=false;std::string background_error;
    NativeSceneReuseProfile reuse_profile;
    bool source_resume_pending=false;
};
NativePcSession::NativePcSession()=default;
NativePcSession::~NativePcSession()=default;
bool NativePcSession::enable_native_speech(bool observer,std::string& error){
    if(!impl_||impl_->frames||impl_->pending||impl_->presentation_pending){error="Native speech must enable before the first game update";return false;}
    if(!impl_->world->enable_native_text_speech(observer,error))return false;
    impl_->speech_enabled=true;impl_->speech_observer=observer;return true;
}
bool NativePcSession::pause_native_speech(bool paused,std::string& error){
    if(!impl_){error="Native speech pause requires started session";return false;}
    // Normal ticks synchronize the output. A render with unchanged focus
    // has no pause transition to publish.
    if(impl_->speech_paused==paused){error.clear();return true;}
    if(native_source_audio_enabled()&&!impl_->world->pause_source_platform_audio(paused,error))return false;
    if(!impl_->world->pause_native_text_speech(paused||impl_->paused,error))return false;   // the game's own pause keeps it paused
    impl_->speech_paused=paused;impl_->sync_music(music_enabled_);return true;
}
bool NativePcSession::stop_native_speech(std::string& error){
    if(!impl_){error="Native speech stop requires started session";return false;}
    return impl_->world->stop_native_text_speech(error);
}
bool NativePcSession::set_native_speech_master_volume(float volume,std::string& error){
    if(!impl_){error="Native speech master requires started session";return false;}
    return impl_->world->set_native_audio_master_volume(volume,error);
}
NativeTextSpeechStatus NativePcSession::native_speech_status()const{
    if(!impl_)return {};
    auto value=impl_->world->native_text_speech_status();const auto& prior=impl_->speech_prior;
    if(!value.natural_ends&&!value.source_queries_finished)value.last_finished_sample=prior.last_finished_sample;
    value.prepared+=prior.prepared;value.starts+=prior.starts;value.natural_ends+=prior.natural_ends;
    value.source_starts+=prior.source_starts;value.source_queries_finished+=prior.source_queries_finished;
    value.cancellations+=prior.cancellations;value.destructions+=prior.destructions;
    value.processed_frames+=prior.processed_frames;value.significant_samples+=prior.significant_samples;return value;
}
const NativeColdSceneContext* NativePcSession::world()const noexcept{return impl_?impl_->world.get():nullptr;}
const NativeSdkPadWindowSnapshot* NativePcSession::source_pad_window()const noexcept{return impl_&&impl_->pad_window?&impl_->pad_window->snapshot():nullptr;}
const NativeModalPrimaryInputReceipt* NativePcSession::source_modal_primary_input()const noexcept{return impl_&&impl_->modal_primary.returned?&impl_->modal_primary:nullptr;}
const NativeModePadEdgesReceipt* NativePcSession::source_mode_pad_edges()const noexcept{return impl_&&impl_->mode_pad_edges.returned?&impl_->mode_pad_edges:nullptr;}
const NativePauseReleaseReceipt* NativePcSession::source_pause_release()const noexcept{return impl_&&impl_->pause_release.active?&impl_->pause_release:nullptr;}
const NativeMainPadPrefixReceipt* NativePcSession::source_main_pad_prefix()const noexcept{return impl_&&impl_->main_pad_prefix.returned?&impl_->main_pad_prefix:nullptr;}
const NativeWorldFrameReport* NativePcSession::report()const noexcept{return impl_?&impl_->report:nullptr;}
const SourceAudioListener* NativePcSession::listener()const noexcept{return impl_?&impl_->listener:nullptr;}
std::uint64_t NativePcSession::completed_frames()const noexcept{return impl_?impl_->frames:0;}
bool NativePcSession::presentation_pending()const noexcept{return (impl_&&(impl_->presentation_pending||impl_->mode_audio_pending||(impl_->pause_release.active&&!impl_->pause_release.returned)))||(front_&&front_->source_audio_pending); }
const NativeSceneFadeReceipt* NativePcSession::transition_fade()const noexcept{return impl_&&impl_->fade.known?&impl_->fade:nullptr;}
const NativeSceneActivationReceipt* NativePcSession::last_activation()const noexcept{return impl_&&impl_->activation.activated?&impl_->activation:nullptr;}
std::uint64_t NativePcSession::transition_ticks()const noexcept{return impl_?impl_->transition_ticks:0;}
std::uint64_t NativePcSession::entry_fade_ticks()const noexcept{return impl_?impl_->entry_ticks:0;}
std::uint64_t NativePcSession::scene_activations()const noexcept{return impl_?impl_->activations:0;}
std::uint64_t NativePcSession::scene_completed_frames()const noexcept{return impl_?impl_->scene_frames:0;}
const NativeMainTailBudgetReceipt* NativePcSession::source_tail_budget()const noexcept{return impl_&&impl_->tail_budget.known?&impl_->tail_budget:nullptr;}
std::uint64_t NativePcSession::source_no_actor_frames()const noexcept{return impl_?impl_->scene_no_actor_frames:0;}
std::uint64_t NativePcSession::asl_resumptions()const noexcept{return impl_?impl_->asl_resumes:0;}
const ProcessFrameBudgetSnapshot* NativePcSession::process_snapshot()const noexcept{return impl_?&impl_->process.snapshot():nullptr;}
const SourceActorFrameClock* NativePcSession::actor_clock()const noexcept{return impl_?&impl_->clock:nullptr;}
const NativePrimaryInputState* NativePcSession::primary_input_state()const noexcept{return impl_?&impl_->input:nullptr;}
const HarryWorldTextState* NativePcSession::world_text_state()const noexcept{return impl_?&impl_->text:nullptr;}
const NativeSourceViewState* NativePcSession::source_view_snapshot()const noexcept{return impl_&&impl_->source_view.known?&impl_->source_view:nullptr;}
const NativeSoftResetPostReceipt* NativePcSession::source_soft_reset_post()const noexcept{return impl_&&impl_->reset_post.returned?&impl_->reset_post:nullptr;}
const NativeGameplayModePostPlan* NativePcSession::source_gameplay_mode_post()const noexcept{return impl_&&impl_->mode_post_plan.returned?&impl_->mode_post_plan:nullptr;}
const NativeMainModeSnapshot* NativePcSession::source_main_mode()const noexcept{return impl_&&impl_->main_mode.snapshot().known?&impl_->main_mode.snapshot():nullptr;}
const NativeMode8EntryReceipt* NativePcSession::source_game_over_entry()const noexcept{return impl_&&impl_->mode8_entry.attempted?&impl_->mode8_entry:nullptr;}
const NativeColdSceneContext* NativePcSession::source_game_over_candidate()const noexcept{return impl_&&impl_->mode8_entry.tail_prepared?(impl_->mode8_active?impl_->world.get():impl_->candidate.get()):nullptr;}
const NativeMode3ReturnEntryReceipt* NativePcSession::source_loaded_game_return()const noexcept{return impl_&&impl_->load_return.attempted?&impl_->load_return:nullptr;}
const NativeMode3ReturnEntryReceipt* NativePcSession::source_game_over_continue()const noexcept{return impl_&&impl_->mode3_return.attempted?&impl_->mode3_return:nullptr;}
const NativeTitleFrameReceipt* NativePcSession::source_title_frame()const noexcept{return impl_&&impl_->mode2_active?impl_->world->source_title_frame():nullptr;}
const NativeTitlePostReceipt* NativePcSession::source_title_check()const noexcept{return impl_&&impl_->title_post.planned?&impl_->title_post:nullptr;}
const NativeTitleProcessState* NativePcSession::source_title_process()const noexcept{return impl_&&impl_->title_process.known?&impl_->title_process:nullptr;}
const NativeMode2ReturnEntryReceipt* NativePcSession::source_game_over_quit()const noexcept{return impl_&&impl_->mode2_return.attempted?&impl_->mode2_return:nullptr;}
const NativeColdSceneContext* NativePcSession::source_game_over_quit_candidate()const noexcept{return impl_&&impl_->mode2_return.common_prepared?impl_->mode2_candidate.get():nullptr;}
const NativeColdSceneContext* NativePcSession::source_game_over_continue_candidate()const noexcept{return impl_&&impl_->mode3_return.resources_returned?impl_->mode3_candidate.get():nullptr;}
bool NativePcSession::enable_gameplay_gpu_frames(std::string& error){
    if(impl_&&impl_->platform.language.mode==3&&!impl_->world->source_hud_state()){error="Native GPU gameplay needs a qualified menu predecessor";return false;}
    if(impl_&&impl_->platform.language.mode==3&&(impl_->frames||impl_->cpu_frames||impl_->pending||impl_->presentation_pending)){error="Native GPU gameplay cannot be enabled after the first presentation";return false;}
    gameplay_gpu_frames_=true;if(impl_&&impl_->platform.language.mode==3)impl_->gameplay_gpu_frames=true;error.clear();return true;
}
void NativePcSession::cancel_model_render_capture_request()noexcept{if(impl_){impl_->model_capture_requested=false;impl_->model_capture.cancel_pending();}}
const NativeModelRenderCapture* NativePcSession::model_render_capture()const noexcept{return impl_?impl_->model_capture.snapshot():nullptr;}
bool NativePcSession::request_model_render_capture(std::string& error){
    if(impl_&&impl_->gameplay_gpu_frames){error="Native GPU gameplay uses the completed font-phase capture;early model capture is unavailable";return false;}
    if(!impl_||front_||impl_->pending||impl_->paused||impl_->world->save_menu()||impl_->load_phase!=Impl::LoadPhase::None||!impl_->world->actor_frame_prefix()||!impl_->world->actor_frame_prefix()->known||impl_->world->actor_frame_prefix()->next_source_pc!=0x27748){error="Model render request requires completed ordinary gameplay world before next step";return false;}
    impl_->model_capture_requested=true;error.clear();return true;
}

const NativeSaveMenuResult* NativePcSession::save_screen()const noexcept{return impl_&&impl_->save_screen_shown?&impl_->save_screen:nullptr;}
std::uint64_t NativePcSession::save_screen_frames()const noexcept{return impl_?impl_->save_frames:0;}
void NativePcSession::use_save_file(const std::filesystem::path& path){
    save_file_=path;
    if(impl_)impl_->save_storage=std::make_unique<NativeSaveFileMenuBackend>(path);
    if(front_)front_->storage=std::make_unique<NativeSaveFileMenuBackend>(path);
}
bool NativePcSession::diagnostic_open_save_screen(std::string& error){
    if(!impl_||impl_->pending||impl_->presentation_pending){error="Diagnostic save screen needs a frame boundary";return false;}
    return impl_->world->diagnostic_open_save_screen(error);
}
bool NativePcSession::start_new_game(const std::filesystem::path& gam,const std::filesystem::path& archive,RendererD3D11& renderer,std::string& error,std::size_t host_actor_budget){
    return start_game(gam,archive,nullptr,renderer,error,host_actor_budget);
}
bool NativePcSession::start_front_end(const std::filesystem::path& gam,const std::filesystem::path& archive,RendererD3D11& renderer,
    std::string& error,std::size_t host_actor_budget,NativeFrontEndEntry entry){
    error.clear();if(impl_||front_){error="Native PC session already started";return false;}
    if(native_source_front_audio_enabled()&&native_source_audio_enabled()&&entry==NativeFrontEndEntry::LoadMenu){error="Source front-end cold LoadMenu pause before native clock admission remains pending; start at title";return false;}
    auto next=std::make_unique<FrontEnd>();next->gam=gam;next->archive=archive;next->renderer=&renderer;next->host_actor_budget=host_actor_budget;
    if(!prepare_native_scene_reuse(gam,next->reuse_profile,error))return false;
    if(hp1_native::text::load_game_strings(archive/"ENGLISH.BIN",next->strings)!=hp1_native::text::GameStringsStatus::Ok){
        error="Front-end language strings unavailable";return false;}
    {std::string pcError;next->pc_known=load_native_pc_text(default_native_pc_text_path(archive),next->strings,next->pc,pcError);}
    NativePresentationClockSnapshot presentation;if(renderer.source_presentation_clock()&&!renderer.sample_source_presentation_clock(presentation,error))return false;
    if(!native_front_end_open(gam,next->state,error,entry,presentation.initialized?&presentation.counter_78afc:nullptr))return false;
    if(entry==NativeFrontEndEntry::TitleBoot&&(gameplay_gpu_frames_||renderer.source_loading_process().native_loading_callbacks_enabled)&&
       !renderer.observe_source_loading_title_boot(gam,next->state,error))return false;
    next->storage=std::make_unique<NativeSaveFileMenuBackend>(save_file_.empty()?default_native_save_path():save_file_);
    front_=std::move(next);
    // 26864 -> 26734: the background scene is built after 25F04/4C6AC (front end open) and before 267BC's menu.
    std::string background;
    if(!start_game(front_->gam,front_->archive,&front_->state,*front_->renderer,background,front_->host_actor_budget,6)){
        retain_counter_region();impl_.reset();front_->background_error="build: "+background;}
    // Item 84: 25D18's title words on the background world's process (the scene's first frame reads [0x7B584]).
    if(impl_&&front_->state.title){
        const auto hooks=impl_->front_end_hooks();
        if(!native_front_end_backdrop_reset(front_->state.backdrop,hooks,background)){retain_counter_region();impl_.reset();front_->background_error="title words: "+background;}
    }
    return true;
}
bool NativePcSession::open_front_end_options(std::string& error){
    if(!front_){error="Options need the open front end";return false;}
    if(front_->renderer->source_presentation_clock()){NativePresentationClockSnapshot tick;if(!front_->renderer->sample_source_presentation_clock(tick,error))return false;front_->state.presentation_clock_known=true;front_->state.presentation_clock=tick.counter_78afc;}
    if(!native_front_end_open_options(front_->state,error))return false;
    front_->screen.calls.clear();return true;
}
const std::string& NativePcSession::front_end_background_error()const noexcept{static const std::string none;return front_?front_->background_error:none;}
const NativeOptionsState* NativePcSession::pause_menu()const noexcept{return impl_&&impl_->paused?&impl_->pause:nullptr;}
const NativeSaveMenuResult* NativePcSession::pause_screen()const noexcept{return impl_&&impl_->paused?&impl_->pause_calls:nullptr;}
bool NativePcSession::quit_requested()const noexcept{return impl_&&impl_->quit_requested;}
const NativeGameOverState* NativePcSession::game_over()const noexcept{return impl_&&impl_->game_over.active?&impl_->game_over:nullptr;}
const NativeSaveMenuResult* NativePcSession::game_over_screen()const noexcept{return impl_&&impl_->game_over.active?&impl_->game_over_calls:nullptr;}
float NativePcSession::game_over_black()const noexcept{
    if(!impl_)return 0;
    if(impl_->game_over.active)return native_game_over_black(impl_->game_over);
    return std::min(1.0f,float(impl_->game_over_fade)/float(native_game_over_fade_frames));
}
std::array<std::uint64_t,7> NativePcSession::pause_blocked()const noexcept{return impl_?impl_->pause_blocked:std::array<std::uint64_t,7>{};}
NativeMusicSnapshot NativePcSession::native_music()const{return impl_&&impl_->world?impl_->world->native_music():NativeMusicSnapshot{};}
NativeEffectsSnapshot NativePcSession::native_effects()const{return impl_&&impl_->world?impl_->world->native_effects():NativeEffectsSnapshot{};}
bool NativePcSession::audio_options_applied()const noexcept{return impl_&&impl_->audio_applied;}
std::array<std::uint16_t,2> NativePcSession::rumble()const noexcept{
    // 131CC: only with a vibration pad (78D55, the PC's connected XInput pad), primary 0x57 (Vibration) on, mode 3 or 5,
    // 77610 == 0 or the options cursor on item 1, no fade (789CC == 0), first port. Big motor = low byte of 78DF8 (x257 on the
    // low-frequency motor), small motor = 78E0C != 0 (on / off, the high-frequency motor).
    const auto out=[](std::uint32_t level,std::uint32_t timer){return std::array<std::uint16_t,2>{{std::uint16_t((level&0xffu)*257u),std::uint16_t(timer?0xffffu:0u)}};};
    if(!vibration_pad_)return {{0,0}};
    if(front_){
        const auto& f=front_->state;
        if(f.screen!=5||!f.progress.primary_known.test(0x57)||!f.progress.primary[0x57])return {{0,0}};
        return out(std::uint32_t(f.options.motor),f.options.word_78e0c);
    }
    if(!impl_||!impl_->world||impl_->quit_requested)return {{0,0}};
    const auto* image=impl_->world->progress();
    if(!image||!image->primary_known.test(0x57)||!image->primary[0x57])return {{0,0}};
    if(impl_->paused&&impl_->pause.cursor!=1)return {{0,0}};
    const auto* globals=impl_->world->scene_transition_globals();
    if(impl_->load_phase!=Impl::LoadPhase::None||!globals||!globals->callback_known||globals->callback_789cc)return {{0,0}};
    const auto& p=impl_->process.snapshot();
    return out(p.brightness_78df8,p.timer_78e0c);
}
std::array<std::int32_t,2> NativePcSession::display_offset()const noexcept{
    if(front_)return {front_->state.options.screen_x,front_->state.options.screen_y};
    return impl_?impl_->display:std::array<std::int32_t,2>{{0,0}};
}
const NativeFrontEnd* NativePcSession::front_end()const noexcept{return front_?&front_->state:nullptr;}
const NativeSaveMenuResult* NativePcSession::front_end_screen()const noexcept{return front_?&front_->screen:nullptr;}
const hp1_native::text::GameStrings* NativePcSession::front_end_strings()const noexcept{return front_?&front_->strings:nullptr;}
const NativePcText* NativePcSession::front_end_pc_text()const noexcept{return front_&&front_->pc_known?&front_->pc:nullptr;}
void NativePcSession::retain_counter_region(){
    if(impl_)retired_secondary_input_=std::array<std::uint32_t,2>{impl_->input.secondary_previous,impl_->input.secondary_pressed};
    if(impl_&&impl_->source_view.known)retired_scene_setup_=NativeSceneSetupProcessPreimage{impl_->source_view.scene_setup,impl_->source_view.basis,impl_->source_view.basis_known,impl_->source_view.projection};
    if(impl_&&impl_->world)if(const auto* lights=impl_->world->source_actor_lights())retired_actor_lights_=*lights;
    if(impl_&&impl_->world)retired_counter_region_=impl_->world->counter_region();
    if(impl_&&impl_->world){NativeHudProcessSnapshot snapshot;std::string error;if(impl_->world->snapshot_source_hud_process(snapshot,error))retired_hud_process_=std::move(snapshot);}

}
bool NativePcSession::start_game(const std::filesystem::path& gam,const std::filesystem::path& archive,const NativeFrontEnd* front,
    RendererD3D11& renderer,std::string& error,std::size_t host_actor_budget,std::uint32_t mode){
    error.clear();if(impl_){error="Native PC session already started";return false;}
    try{
        if(!host_actor_budget||host_actor_budget>65536){error="Native host actor budget outside1..65536";return false;}
        auto next=std::make_unique<Impl>();next->gam=gam;next->archive=archive;next->host_actor_budget=host_actor_budget;next->gameplay_gpu_frames=gameplay_gpu_frames_&&mode==3;
        if(gameplay_gpu_frames_){
            if(!renderer.boot_source_pad_transport(gam,error))return false;
            next->pad_window=renderer.source_pad_transport();
        }
        if(front){next->audio=front->audio;next->display={front->options.screen_x,front->options.screen_y};next->cold_start_pad=true;next->front_entry_fade=mode==3;}
        if(!prepare_native_actor_camera_bind(gam,next->primary_profile,error)||
           !initialize_native_world_text_byte(next->primary_profile,true,0x52f70,1,next->text,error))return false;
        next->text_bridge={&next->primary_profile,&next->text,1};
        if(!initialize_native_source_view(gam,1,next->source_view,error))return false;
        if(retired_scene_setup_){next->source_view.scene_setup=retired_scene_setup_->fixed;next->source_view.basis=retired_scene_setup_->basis;next->source_view.basis_known=retired_scene_setup_->basis_known;if(retired_scene_setup_->projection.known)next->source_view.projection=retired_scene_setup_->projection;}
        NativeColdSceneInputs caller;
        caller.world_text={&next->text_bridge,&NativeWorldTextBridge::read};
        // Explicit PC NewGame caller policy, not evidence of retail Main.
        // The actual supported CRT5B30C..5B340 sets6FD04 to80088744.
        // Native temporary parent and process globals start initialized0;
        // never import the research runner's poisoned values/counter7.
        caller.heap={true,true,0x10750,0x80088744,1,1};
        caller.language.mode_known=caller.language.selector_known=caller.language.load_gate_known=true;
        caller.language.mode=mode;caller.language.selector=0;caller.language.load_gate=2;caller.language.max_owned_bytes=64ull*1024*1024;
        caller.texture.mode_known=caller.texture.special_scene_known=true;caller.texture.mode=mode;caller.texture.special_scene=1;caller.texture.max_chunk_bytes=64ull*1024*1024;
        caller.colour.color_observed=true;caller.colour.color_coordinate=0x77808;caller.colour.color={0,0,0};caller.colour.max_chunk_bytes=64ull*1024*1024;
        caller.finish.mode_known=caller.finish.arguments_known=true;caller.finish.mode=mode;caller.finish.arguments={1,1,7,0};
        next->platform=caller;next->renderer=&renderer;
        SelectedSaveStartupCall reset;reset.sequence=2;reset.slot_selector=0;reset.slot_index_known=true;reset.slot_index=0;
        if(front?!next->world->load_front_end_game(gam,archive,caller,*front,renderer,error):
                 !next->world->load_new_game_from_crt(gam,archive,caller,{1,1},reset,renderer,error))return false;
        if(caller.language.mode==3&&!next->world->prepare_source_entry_heap(renderer,next->source_view.process_id,
           retired_hud_process_?&*retired_hud_process_:nullptr,error))return false;
        ModeProgressionInput mode;mode.mode_known=true;mode.current_mode=caller.language.mode;mode.current_table_matches_shipped_observed=true;
        if(front&&caller.language.mode==6)mode.state=front->mode_state;
        // Mode 6 skips the TPSX label (no save-image write), so the loader's own order is the later one there.
        const auto rebindAfter=caller.language.mode==3?next->world->progress()->last_sequence:std::max(next->world->progress()->last_sequence,next->world->finished()->sequence);
        if(!next->world->rebind_gameplay_progress(gam,mode,rebindAfter+1,error))return false;
        if(!front){
            auto image=*next->world->progress();std::int32_t x=0,y=0;
            native_options_defaults(image,next->audio,x,y);
            if(!next->world->apply_option_bytes(image,error)){error="Boot option defaults 3418C: "+error;return false;}
        }
        if(retired_counter_region_){if(!next->world->bind_counter_region(*retired_counter_region_,error))return false;}
        else if(!next->world->initialize_counter_region(gam,next->source_view.process_id,error))return false;
        ActorPoolBootstrapCall pool;pool.observed=pool.word_count_publication_observed=true;pool.source_address=0x36cdc;
        pool.published_words=next->world->scene()->local_pool_bytes;pool.generation=1;pool.heap_generation=next->world->heap()->generation;
        // A real loading IRQ may renew FINU/TPSX AFTER the final heap/save
        // producer. Bootstrap follows that same current owner epoch as well.
        const auto* loadedFont=next->world->source_font();
        pool.sequence=std::max({next->world->progress()->last_sequence,next->world->heap()->last_sequence,loadedFont?loadedFont->last_sequence:0})+1;pool.max_record_bytes=2ull*1024*1024;
        hp1_native::gameplay::Globals globals;
        if(!next->world->bootstrap_actor_storage(gam,pool,globals,error))return false;
        StaticActorPassBeginCall begin;begin.observed=true;begin.source_address=0x36b5c;begin.generation=next->world->actor_pools()->generation;begin.sequence=next->world->actor_pools()->last_sequence+1;
        if(!next->world->begin_static_actors(gam,begin,error))return false;
        CastleHubLevelRecords records;LevelRecordsError detail;
        if(load_castle_hub_records(archive/next->world->entry()->filename,records,&detail)!=LevelRecordsStatus::Ok){error="Native session scene records unavailable";return false;}
        while(next->world->static_actor_pass()->next_source_address==0x36bac){
            const auto& pass=*next->world->static_actor_pass();
            if(pass.next_record>=records.actors.size()){error="Native session constructor record outside current scene";return false;}
            const auto& actor=records.actors[pass.next_record];
            StaticActorPrefixCall construct;construct.observed=construct.relocation_observed=construct.scratch_flags_observed=construct.parameter_cursor_observed=true;
            construct.source_address=0x36bac;construct.record_index=pass.next_record;construct.scene_coordinate=next->world->scene()->base;
            construct.scratch_flags_a0=0;construct.generation=pass.generation;construct.sequence=pass.last_sequence+1;
            construct.parameter_cursor=actor.parameters.empty()?0:next->world->scene()->base+records.map_offset-4*std::uint32_t(records.parameters.size())+std::uint32_t(actor.parameters_byte_offset)+4*std::uint32_t(actor.parameters.size());
            StaticActorStorageCall storage;storage.observed=storage.parameter_cursor_observed=true;storage.parameter_cursor=construct.parameter_cursor;
            if(!next->world->construct_next_actor(construct,storage,error))return false;
        }
        if(!next->world->finish_actor_bootstrap(next->world->static_actor_pass()->last_sequence+1,error))return false;
        if(!next->world->service_loading_entry_boundary(renderer,NativeColdSceneContext::LoadingEntryBoundary::ActorReturn,error))return false;
        if(!next->world->prepare_source_visibility(gam,std::max(std::max({next->world->heap()->last_sequence,next->world->actor_pools()->last_sequence,next->world->actor_bootstrap_return()->sequence})+2,next->world->source_entry_sequence()),next->source_view,error)||
           !next->world->service_loading_entry_boundary(renderer,NativeColdSceneContext::LoadingEntryBoundary::SceneSetup,error))return false;

        if(!prepare_actor_frame_prefix(gam,next->frame_profile,error)||!prepare_process_frame_budget(gam,next->budget_profile,error)||
           !initialize_process_frame_budget(next->budget_profile,{true,0x5b2d0,1,1},next->process,error)||
           (retired_word167_process_&&!inherit_process_word167(next->budget_profile,*retired_word167_process_,next->process,error))||
           !initialize_process_native_random(next->budget_profile,1,1,next->process,error)||
           // 25D18 (26864 after the background load): [0x7B584] := 0, read by the title scene's ASL 07/167.
           (next->platform.language.mode==6&&!seed_front_end_word_7b584(next->budget_profile,{true,0x25d50,1,2},next->process,error))||
           !initialize_source_actor_frame_clock(next->frame_profile.clock_profile(),1,next->clock,error)||
           !initialize_native_primary_input(next->primary_profile,1,1,next->input,error)||
           !load_source_angle_table(gam,next->angles,error)||!prepare_native_distance12c(gam,next->distance,error))return false;
        if(retired_secondary_input_){next->input.secondary_previous=(*retired_secondary_input_)[0];next->input.secondary_pressed=(*retired_secondary_input_)[1];}
        if(!next->world->bind_source_hud_process(next->process,retired_hud_process_?&*retired_hud_process_:nullptr,error))return false;
        if(retired_actor_lights_&&!next->world->inherit_source_actor_lights(*retired_actor_lights_,error))return false;
        next->sequence=std::max({next->world->heap()->last_sequence,next->world->actor_pools()->last_sequence,next->world->actor_arena()->last_sequence,
            next->world->progress()->last_sequence,next->world->actor_bootstrap_return()->sequence})+1;
        next->sequence=std::max(next->sequence,next->world->source_entry_sequence());
        if(caller.language.mode==3&&next->process.snapshot().word_7b584_known){
            if(!next->world->prepare_initial_source_entry(next->process,next->input,next->source_view,next->sequence,error))return false;
            next->sequence+=3;
            if(!next->world->boot_source_hud(next->process,next->sequence,error))return false;
            const auto* hud=next->world->source_hud_state();std::printf("SOURCE_HUD_BOOT entry=initial selected=%u points_cache=%u process=%llu sequence=%llu source=2D3A4\n",next->process.snapshot().word_7b584,hud->cached_points_7b57c,static_cast<unsigned long long>(hud->process),static_cast<unsigned long long>(hud->sequence));++next->sequence;
        }
        if(caller.language.mode==3&&next->world->source_hud_state()){
            if(!next->world->boot_source_actor_lights(next->process,next->sequence,error))return false;
            ++next->sequence;
            if(!next->world->finish_initial_source_entry(next->process,next->source_view,next->sequence,error))return false;
            ++next->sequence;
            if(!next->world->service_loading_entry_boundary(renderer,NativeColdSceneContext::LoadingEntryBoundary::EntryTail,error))return false;
            next->sequence=std::max(next->sequence,next->world->source_entry_sequence());
        }
        NativeGraphicsSceneColourPublication colour;
        if(next->gameplay_gpu_frames&&!next->world->source_hud_state()){error="Native GPU gameplay needs the actual menu HUD predecessor before first frame";return false;}
        if(!next->world->boot_post_entry_resources(renderer,error))return false;
        if(next->gameplay_gpu_frames&&!next->world->begin_initial_main_frame_budget(renderer,next->process,next->sequence,error))return false;
        next->sequence=std::max(next->sequence,next->world->heap()->last_sequence+1);
        if(!next->world->prepare_graphics_colour(renderer,colour,error))return false;
        if(!publish_prepared_source_scene_colour(colour)){error="Shared colour revision changed during session publication";return false;}
        if(front&&caller.language.mode==3&&front->title&&front->title_state.enters&&front->backdrop.known){
            auto& title=next->title_process;title.known=true;title.process=next->process.snapshot().process_id;
            title.origin_sequence=front->sequence;title.origin_enters=front->title_state.enters;
            title.item_78af4=front->title_state.item_78af4;title.boot_79458=front->title_state.boot_79458;
            title.delay_79454=front->title_state.delay_1e5c;title.backdrop=front->backdrop;
            title.pause_wrapper_known=true;title.pause_wrapper_77b7c=front->gp_584;
            std::printf("SOURCE_TITLE_PROCESS_RETAINED process=%llu origin=%llu enters=%llu item=%u boot=%u delay=%u scroll=%u pause_wrapper=%u from_final_front=1 new_title_snapshot=0\n",
                static_cast<unsigned long long>(title.process),static_cast<unsigned long long>(title.origin_sequence),
                static_cast<unsigned long long>(title.origin_enters),title.item_78af4,title.boot_79458,title.delay_79454,title.backdrop.scroll_7ba54,title.pause_wrapper_77b7c);
        }
        impl_=std::move(next);retired_counter_region_.reset();retired_word167_process_.reset();retired_hud_process_.reset();retired_actor_lights_.reset();retired_scene_setup_.reset();retired_secondary_input_.reset();return true;
    }catch(const std::exception& e){error=e.what();return false;}
}
bool NativePcSession::advance(const NativeRawPad& raw,std::uint32_t platformSample,std::string& error){
    error.clear();
    if(impl_&&impl_->pad_window&&!impl_->pad_window->observe(raw,error))return false;
    if(front_){
        // Mode 6: one 318B8 + 24D34 per platform frame on the newly pressed pad; mode 3 enter once 24CA4 chose it.
        auto& f=*front_;const std::uint16_t held=std::uint16_t(~raw.buttons),pressed=std::uint16_t(held&~f.held);
        const bool sourceFront=native_source_front_audio_enabled()&&native_source_audio_enabled();
        if(sourceFront&&!impl_){error="Source front-end audio needs the actual loaded background owner";return false;}
        // A retained title's26048 belongs to mode ENTER, before its first
        // background/menu frame can enqueue more source commands.
        if(f.source_resume_pending){
            if(!impl_->source_game_pause(false,error,"front_end"))return false;
            f.source_resume_pending=false;
        }
        if(!f.source_audio_pending){
        const auto projectClock=[&](){if(f.renderer->source_presentation_clock()){NativePresentationClockSnapshot tick;if(!f.renderer->sample_source_presentation_clock(tick,error))return false;f.state.presentation_clock_known=true;f.state.presentation_clock=tick.counter_78afc;}return true;};
        const auto priorScreen=f.state.screen;
        const auto priorPauseWrapper=f.state.gp_584;
        NativeSaveMenuResult calls;
        const auto world=[&]()->bool{
            if(impl_){NativeRawPad neutral;neutral.type=4;
                if(!advance_world(neutral,platformSample,error)){
                    if(sourceFront){error="Source front-end background: "+error;return false;}
                    retain_counter_region();impl_.reset();f.background_error="frame: "+error;error.clear();}}
            return true;};
        NativeFrontEndHooks hooks;if(impl_)hooks=impl_->front_end_hooks();
        const NativeFrontEndHooks* h=impl_?&hooks:nullptr;
        if(f.state.screen==2){
            if(!projectClock())return false;
            // 26E54: the title's own work first (12660 may store [0x7B584]), the background world's frame (27028) last.
            if(sourceFront){if(!native_front_end_title_step(f.state,pressed,calls,error,h,world))return false;}
            else{if(!native_front_end_title_step(f.state,pressed,calls,error,h)||!world())return false;}
        }else if(sourceFront&&f.state.screen==13){
            if(!projectClock())return false;
            if(!native_front_end_mode13_step(f.state,pressed,calls,error,h,world))return false;
        }else{
            // 2777C: the background world's frame (27028, mode 6) first, then 318B8; the world sees no pad (the menu owns it).
            if(!world())return false;
            if(!projectClock())return false;
            if(!impl_)h=nullptr;
            // 2774C (mode 5, options) or 2777C (mode 6, load menu) after the background world's frame.
            if(f.state.screen==5){if(!native_front_end_options_step(f.state,held,calls,error,vibration_pad_,h))return false;}
            else if(f.state.screen==13){if(!native_front_end_mode13_step(f.state,pressed,calls,error,h))return false;}   // item 220
            else if(!native_front_end_step(f.state,pressed,*f.storage,calls,error,h))return false;
        }
        const auto targetMode=f.state.next_mode?f.state.next_mode:f.state.screen;
        const bool sourceModeExit=targetMode!=priorScreen;
        if(sourceFront&&sourceModeExit){
            NativeSceneReuseState before,after;NativeSceneReuseReceipt reuse;
            before.mode_known=true;before.mode=targetMode;
            before.fresh_known=impl_->process.snapshot().fresh_known;before.fresh_7d36c=impl_->process.snapshot().fresh_7d36c;
            if(!capture_native_scene_reuse_keys(*impl_->world->finished(),before,error)||
               !probe_native_scene_reuse(f.reuse_profile,before,after,reuse,error))return false;
            if(targetMode!=3&&!reuse.reuses_scene){error="Front-end retained scene failed original26084 reuse condition";return false;}
            std::cout<<"SOURCE_SCENE_REUSE from="<<priorScreen<<" mode="<<targetMode<<" retained="<<reuse.reuses_scene<<" source=26084 forced_state=0\n";
            auto reusedProcess=impl_->process;std::uint64_t reuseSequence=0;
            if(reuse.reuses_scene){
                if(impl_->process.snapshot().last_sequence>=UINT64_MAX-1){error="Scene reuse process epoch exhausted";return false;}
                reuseSequence=std::max(impl_->sequence,impl_->process.snapshot().last_sequence+1);
                if(!clear_process_scene_reuse_fresh(impl_->budget_profile,{true,0x26104,impl_->process.snapshot().process_id,reuseSequence},reusedProcess,error))return false;
                if(!after.fresh_known||after.fresh_7d36c!=reusedProcess.snapshot().fresh_7d36c){error="Scene reuse fresh store differs from real process";return false;}
            }
            if(targetMode==2){
                //1013C sets fresh=1 before the mode enter callback;264F4's
                //genuine26084 probe above clears it for this retained scene.
                after.pause_wrapper_known=true;after.pause_wrapper_gp584=priorPauseWrapper;
                NativeSceneReuseState resumed;NativeSceneReuseReceipt wrapper;
                if(!resume_native_retained_scene(f.reuse_profile,after,resumed,wrapper,error))return false;
                if(wrapper.resume_audio)f.source_resume_pending=true;
                f.state.gp_584=resumed.pause_wrapper_gp584;
                std::cout<<"SOURCE_SCENE_RESUME source=26048 resume_audio="<<wrapper.resume_audio<<" previous_gp584="<<priorPauseWrapper<<"\n";
            }
            if(reuse.reuses_scene){
                impl_->process=reusedProcess;impl_->sequence=reuseSequence+1;
                std::cout<<"SOURCE_PROCESS_SCENE_REUSE process="<<impl_->process.snapshot().process_id<<" sequence="<<reuseSequence
                         <<" store=26104 prior_known="<<before.fresh_known<<" prior_fresh="<<before.fresh_7d36c
                         <<" fresh="<<impl_->process.snapshot().fresh_7d36c<<" same_process=1\n";
            }
        }
        if(sourceFront&&f.state.screen==6&&priorScreen!=6){
            if(!impl_->source_game_pause(true,error,"front_end"))return false;
        }
        if(impl_&&!impl_->play_menu_sounds(calls,error))return false;
        f.held=held;f.screen=std::move(calls);
        if(impl_&&(impl_->audio.known!=f.state.audio.known||impl_->audio.volume!=f.state.audio.volume||impl_->audio.mode!=f.state.audio.mode)){
            impl_->audio=f.state.audio;impl_->audio_applied=false;}
        if(impl_){impl_->apply_audio();impl_->sync_music(music_enabled_);}
        // Main10200 branches directly to shutdown/reuse on a completed mode
        // check.53F58/4A334 is called ONLY when that check returned zero.
        if(sourceFront){
            if(sourceModeExit)std::cout<<"SOURCE_MAIN_MODE_EXIT from="<<priorScreen<<" target="<<targetMode<<" audio_call_skipped=1 source=10200\n";
            else f.source_audio_pending=true;
        }
        }
        if(f.source_audio_pending){
            const float volume=impl_->audio.known?std::min(1.0f,float(impl_->audio.volume[0])/128.0f):1.0f;
            if(!impl_->world->advance_source_main_audio(volume,impl_->audio.known&&impl_->audio.mode==0,impl_->speech_paused,error,&impl_->process)){error="Source front-end audio: "+error;return false;}
            f.source_audio_pending=false;
        }
        if(f.state.next_mode==3){
            NativeSourceRetirementReceipt priorAudio;
            std::unique_ptr<Impl> retired;
            if(sourceFront){
                if(std::getenv("HP1_SOURCE_AUDIO_MASTER_INPUT_CHECK")){
                    NativeSourceRetirementReceipt premature;std::string refusal;
                    if(impl_->world->inspect_source_retirement(premature,refusal)){error="Live source context admitted retirement proof before teardown";return false;}
                }
                NativeAudioShutdownReceipt shutdown;
                if(!impl_->world->shutdown_source_main_audio(shutdown,error)||!impl_->world->inspect_source_retirement(priorAudio,error))return false;
            }
            if(impl_&&f.renderer->source_loading_process().native_loading_callbacks_enabled&&
               !impl_->world->begin_front_loading_caller(f.state,*f.renderer,error))return false;
            if(impl_)retired_word167_process_=impl_->process;
            retain_counter_region();
            if(sourceFront)retired=std::move(impl_);else impl_.reset(); // retain actual retired owner until inheritance
            auto finished=std::move(front_);
            if(!start_game(finished->gam,finished->archive,&finished->state,*finished->renderer,error,finished->host_actor_budget)){
                front_=std::move(finished);return false;}
            if(retired){
                if(std::getenv("HP1_SOURCE_AUDIO_MASTER_INPUT_CHECK")){
                    NativeSourceRetirementReceipt empty;std::string refusal;
                    if(impl_->world->inherit_source_master(*retired->world,empty,refusal)||
                       impl_->world->inherit_source_master(*impl_->world,priorAudio,refusal)||
                       impl_->world->inspect_source_retirement(empty,refusal)){error="Source retirement admitted empty/wrong-owner/live-destination proof";return false;}
                    std::cout<<"SOURCE_MASTER_PROOF_NEGATIVE checks=4 failures=0 actual_owner_bound=1\n";
                    if(!retired->world->pause_source_platform_audio(true,error)||!retired->world->pause_source_platform_audio(false,error)||
                       retired->world->native_audio_device().master_volume!=0){error="Retired source graph was restarted/unmuted by host focus change";return false;}
                    std::cout<<"SOURCE_MASTER_RETIRED_FOCUS checks=2 failures=0 old_master=0 no_restart=1\n";
                }
                if(!impl_->world->inherit_source_master(*retired->world,priorAudio,error))return false;
            }
            if(!save_file_.empty())impl_->save_storage=std::make_unique<NativeSaveFileMenuBackend>(save_file_);
        }
        return true;
    }
    if(impl_->gameplay_gpu_frames&&impl_->mode13_active)return advance_source_story_menu(raw,error);
    if(impl_->gameplay_gpu_frames&&impl_->mode6_active)return advance_source_load_menu(raw,error);
    if(impl_->gameplay_gpu_frames&&impl_->mode2_active){
        if(impl_->main_mode.snapshot().awaiting_entry&&impl_->main_mode.snapshot().current==6)return advance_source_load_menu(raw,error);
        return advance_source_title(raw,error);
    }
    if(impl_->gameplay_gpu_frames&&impl_->mode8_active&&impl_->main_mode.snapshot().awaiting_entry){
        auto& s=*impl_;
        if(s.main_mode.snapshot().current==2){
            if(!s.mode2_return.attempted){
                s.mode2_return.attempted=true;s.mode2_candidate=std::make_unique<NativeColdSceneContext>();
                if(!s.candidate||!s.world->prepare_source_game_over_quit(s.platform,*s.renderer,s.main_mode.snapshot(),s.mode8_entry,*s.candidate,
                    *s.mode2_candidate,s.source_view,s.clock,s.process,s.input,s.mode2_return,error)){
                    s.mode2_return.failed=true;s.mode2_return.error=error;return false;
                }
                s.sequence=std::max({s.sequence,s.mode2_candidate->source_entry_sequence(),s.process.snapshot().last_sequence+1});
            }
            if(!s.mode2_return.failed&&!s.mode2_return.loading_attempted){
                s.mode2_return.loading_attempted=true;
                if(!s.candidate||!s.world->prepare_source_title_background(*s.renderer,s.main_mode.snapshot(),*s.candidate,
                    *s.mode2_candidate,s.process,s.mode2_return,error)){
                    s.mode2_return.failed=true;s.mode2_return.error=error;return false;
                }
                s.sequence=std::max({s.sequence,s.mode2_candidate->source_entry_sequence(),s.process.snapshot().last_sequence+1});
            }
            if(!s.mode2_return.failed&&!s.mode2_return.resources_attempted){
                s.mode2_return.resources_attempted=true;
                if(!s.candidate||!s.world->load_source_title_background(s.platform,*s.renderer,s.main_mode.snapshot(),*s.candidate,
                    *s.mode2_candidate,s.process,s.mode2_return,error)){
                    s.mode2_return.failed=true;s.mode2_return.error=error;return false;
                }
                s.sequence=std::max({s.sequence,s.mode2_candidate->source_entry_sequence(),s.process.snapshot().last_sequence+1});
            }
            if(!s.mode2_return.failed&&!s.mode2_return.actors_attempted){
                s.mode2_return.actors_attempted=true;s.mode2_view=s.source_view;
                s.mode2_view.labels.pending.clear();s.mode2_view.labels.visible.clear();s.mode2_view.labels.frame_open=false;
                if(!s.candidate||!s.world->prepare_source_title_actors(*s.renderer,s.main_mode.snapshot(),*s.candidate,
                    *s.mode2_candidate,s.process,s.mode2_view,s.mode2_return,error)){
                    s.mode2_return.failed=true;s.mode2_return.error=error;return false;
                }
                s.sequence=std::max({s.sequence,s.mode2_candidate->source_entry_sequence(),s.process.snapshot().last_sequence+1});
            }
            if(!s.mode2_return.failed&&!s.mode2_return.entry_attempted){
                s.mode2_return.entry_attempted=true;
                if(!s.candidate||!s.world->prepare_source_title_entry_tail(*s.renderer,s.main_mode.snapshot(),*s.candidate,
                    *s.mode2_candidate,s.process,s.clock,s.input,s.frozen_pad,s.listener,s.mode2_view,s.text,s.mode2_return,error)){
                    s.mode2_return.failed=true;s.mode2_return.error=error;return false;
                }
                s.sequence=std::max({s.sequence,s.mode2_candidate->source_entry_sequence(),s.process.snapshot().last_sequence+1});
            }
            if(!s.mode2_return.failed&&!s.mode2_return.parent_attempted){
                s.mode2_return.parent_attempted=true;
                if(!s.world->prepare_source_title_parent_prefix(*s.renderer,s.main_mode.snapshot(),*s.mode2_candidate,
                    s.process,s.mode2_view,s.title_process,s.mode2_return,error)){
                    s.mode2_return.failed=true;s.mode2_return.error=error;return false;
                }
                s.sequence=std::max({s.sequence,s.mode2_candidate->source_entry_sequence(),s.process.snapshot().last_sequence+1});
            }
            if(!s.mode2_return.failed&&!s.mode2_return.images_attempted){
                s.mode2_return.images_attempted=true;
                if(!s.world->load_source_title_images(*s.renderer,s.main_mode.snapshot(),*s.mode2_candidate,
                    s.process,s.title_process,s.mode2_return,error)){
                    s.mode2_return.failed=true;s.mode2_return.error=error;return false;
                }
                s.sequence=std::max({s.sequence,s.mode2_candidate->source_entry_sequence(),s.process.snapshot().last_sequence+1});
            }
            if(!s.mode2_return.failed&&!s.mode2_return.tail_attempted){
                s.mode2_return.tail_attempted=true;
                if(!s.world->finish_source_title_parent(*s.renderer,s.main_mode.snapshot(),*s.mode2_candidate,
                    s.process,s.title_process,s.mode2_return,error)){
                    s.mode2_return.failed=true;s.mode2_return.error=error;return false;
                }
                s.sequence=std::max({s.sequence,s.mode2_candidate->source_entry_sequence(),s.process.snapshot().last_sequence+1});
            }
            if(!s.mode2_return.failed&&!s.mode2_return.main_post_attempted){
                s.mode2_return.main_post_attempted=true;s.mode2_colour=std::make_unique<NativeGraphicsSceneColourPublication>();
                if(!s.world->prepare_source_title_main_post(*s.renderer,s.main_mode.snapshot(),*s.mode2_candidate,
                    s.process,s.clock,s.input,s.text,s.title_process,s.mode2_return,*s.mode2_colour,error)){
                    s.mode2_return.failed=true;s.mode2_return.error=error;return false;
                }
                s.sequence=std::max({s.sequence,s.mode2_candidate->source_entry_sequence(),s.process.snapshot().last_sequence+1});
            }
            if(s.mode2_return.failed){error="Quit2 stopped at "+s.mode2_return.phase+": "+s.mode2_return.error;return false;}
            const auto* freshCounters=s.mode2_candidate?s.mode2_candidate->counter_effect_frame():nullptr;
            const auto* freshPool=s.mode2_candidate?s.mode2_candidate->particle_boot():nullptr;
            if(!freshCounters||freshCounters->known||!freshPool||!freshPool->known||freshPool->counter_process!=s.process.snapshot().process_id){
                error="Title Main2 counter presentation lacks actual fresh4DAB4 scene owner";return false;
            }
            if(!s.mode2_colour||!s.world->activate_source_title_main(*s.renderer,s.main_mode.snapshot(),*s.mode2_candidate,
                s.process,s.clock,s.input,s.frozen_pad,s.mode2_return,*s.mode2_colour,error)){
                s.mode2_return.failed=true;s.mode2_return.error=error;return false;
            }
            s.world.swap(s.mode2_candidate);s.source_view=std::move(s.mode2_view);
            // Actual new Main/4DAB4 has no51D44 receipt in this scene. The
            // process presentation NUMBER survives;the old scene's host
            // "already presented" borrow does not belong to this CPU frame.
            const bool previousCounterPresented=s.counter_presented;s.counter_presented=false;
            std::printf("SOURCE_MODE2_COUNTER_PRESENTATION previous_scene_borrow=%u new_scene_known=0 process_ordinal=%llu ordinal_reset=0 source51D44_added=0\n",unsigned(previousCounterPresented),static_cast<unsigned long long>(s.counter_presentations));
            s.main_mode.state_.awaiting_entry=false;s.mode2_active=true;s.mode8_active=false;
            s.first=true;s.sequence=std::max(s.sequence,s.world->source_entry_sequence());
            s.pending=s.cpu_frame_begun=s.presentation_pending=false;
            s.mode2_return.phase="Title Main2 active;first26E54 frame pending";
            return true;
        }
        if(s.main_mode.snapshot().current!=3){error="Native Game Over returned through2516C; same-owner title entry remains uncomposed";return false;}
        if(!s.mode3_return.attempted){
            s.mode3_return.attempted=true;s.mode3_candidate=std::make_unique<NativeColdSceneContext>();
            if(!s.candidate||!s.world->prepare_source_game_over_continue(s.platform,*s.renderer,s.main_mode.snapshot(),s.mode8_entry,*s.candidate,
                *s.mode3_candidate,s.source_view,s.clock,s.process,s.input,s.mode3_return,error)){
                s.mode3_return.failed=true;s.mode3_return.error=error;return false;
            }
            s.sequence=std::max({s.sequence,s.mode3_candidate->source_entry_sequence(),s.process.snapshot().last_sequence+1});
        }
        return finish_source_returned_game(s.mode3_return,s.mode3_candidate,s.candidate.get(),error);
    }
    if(impl_->gameplay_gpu_frames&&impl_->main_mode.snapshot().known&&impl_->main_mode.snapshot().current==8){
        auto& s=*impl_;
        if(!s.mode8_entry.attempted){
            if(s.candidate||s.load_phase!=Impl::LoadPhase::None){error="Mode8 return overlaps an already prepared scene; preserve both owners";return false;}
            s.mode8_entry.attempted=true;
              s.mode3_return={};s.mode3_view={};s.mode3_candidate.reset();
            s.candidate=std::make_unique<NativeColdSceneContext>();
            if(!s.world->prepare_source_game_over_entry(s.platform,*s.renderer,s.main_mode.snapshot(),s.mode_post_plan,
                *s.candidate,s.source_view,s.clock,s.process,s.input,s.text,s.mode8_entry,error)){
                s.mode8_entry.failed=true;s.mode8_entry.error=error;return false;
            }
            s.sequence=std::max(s.sequence,s.mode8_entry.tail_sequence+1);
        }
        if(s.mode8_entry.failed){error="Mode8 entry stopped at "+s.mode8_entry.phase+": "+s.mode8_entry.error;return false;}
        // Retain the retired mode3 world until real Continue3 re-entry consumes
        // its process/HUD globals. The UI remains a separate actual resource owner.
        auto* ui=s.mode8_active?s.world.get():s.candidate.get();
        if(!ui){error="Game Over lost its actual resource owner";return false;}
        if(!ui->source_main_frame_budget()&&!ui->begin_initial_main_frame_budget(*s.renderer,s.process,s.sequence,error))return false;
        if(!s.mode8_started){
            if(!s.mode8_input_sampled){
                bool filtered=false;NativeRawPad received;std::uint64_t generation=0;
                if(!s.pad_window||!s.pad_window->borrow(received,generation,error,&filtered))return false;
                s.gpu_raw=received;s.gpu_input_generation=generation;s.gpu_input_focus_filtered=filtered;s.mode8_input_sampled=true;
            }
            const auto& current=s.process.snapshot();NativeCarriedFrameBudget carried;
            carried.process_=current.process_id;carried.entry_=current.main_loop_entry_sequence;
            if(s.mode8_tail_stamp.returned&&s.mode8_tail_stamp.entry==current.main_loop_entry_sequence){
                const auto& tail=s.mode8_tail_stamp;
                if(tail.process!=current.process_id||tail.after.budget!=current.budget||tail.after.previous_sample!=current.previous_sample||tail.after.backlog!=current.backlog){error="UI lost actual54094 tail stamp";return false;}
                carried.source_pc_=0x54094;carried.sequence_=tail.sequence;
            }else if(s.tail_budget.returned&&s.tail_budget.entry==current.main_loop_entry_sequence){
                const auto& tail=s.tail_budget;
                if(tail.process!=current.process_id||tail.after.budget!=current.budget||tail.after.previous_sample!=current.previous_sample||tail.after.backlog!=current.backlog){error="UI lost carried53F58 budget";return false;}
                carried.source_pc_=0x53fec;carried.sequence_=tail.sequence;carried.control_known_=true;carried.control_=tail.production.control_word_77610;
            }else{
                const auto* initial=ui->source_main_frame_budget();
                if(!initial||initial->process!=current.process_id||initial->sequence!=current.main_loop_entry_sequence||initial->after.budget!=current.budget||initial->after.previous_sample!=current.previous_sample||initial->after.backlog!=current.backlog){error="UI lost actual initial101B0";return false;}
                carried.source_pc_=0x101b0;carried.sequence_=initial->sequence;
            }
            carried.known_=true;carried.budget_=current.budget;carried.previous_=current.previous_sample;carried.backlog_=current.backlog;
            NativeBlackFadePrefixCall fadeCall{&s.source_view,false};
            struct PadCall {Impl* session;NativeColdSceneContext* ui;};PadCall context{&s,ui};
            NativeMainPadPrefixCall padCall{&context,[](void* raw,std::string& why){auto& c=*static_cast<PadCall*>(raw);return c.session->poll_main_pad(why,c.ui);},
                [](void* raw)->const NativeMainPadPrefixReceipt*{return &static_cast<PadCall*>(raw)->session->main_pad_prefix;}};
            if(!ui->begin_source_cpu_frame(*s.renderer,s.cpu_frames+1,s.clock,error,&s.process,0,true,nullptr,nullptr,&fadeCall,&carried,&padCall))return false;
            ++s.cpu_frames;s.mode8_started=true;s.gpu_tail_budget_done=false;
            s.sequence=std::max(s.sequence,ui->source_cpu_frame()->black_fade_sequence+1);
        }
        if(!ui->complete_source_game_over_ui(*s.renderer,s.process,s.input,s.frozen_pad,s.source_view,s.sequence,error))return false;
        const auto* check=ui->source_game_over_frame();
        // Source entry really returned. A first frame is admitted on the
        // private Main only after its actual UI/GPU role has completed below.
        auto before=s.main_mode.snapshot();before.awaiting_entry=false;NativeMainModeSnapshot adopted;
        if(!plan_native_main_mode_game_over(s.main_mode_profile,before,check->control,s.cpu_frames,adopted,error))return false;
        if(check->return_value){
            if(!s.mode8_active){error="First UI frame returned before entry role was admitted";return false;}
            s.main_mode.state_=adopted;s.mode8_started=false;
            std::printf("SOURCE_MODE8_RETURN process=%llu ordinal=%llu current=%u next=%u GPU_tail_skipped=1\n",static_cast<unsigned long long>(adopted.process),static_cast<unsigned long long>(s.cpu_frames),adopted.current,adopted.next);
            return true;
        }
        if(!s.mode8_effects_done){
            s.sequence=std::max(s.sequence,ui->source_entry_sequence());
            if(!ui->step_source_texture_effects(s.sequence,0,error))return false;
            ++s.sequence;s.mode8_effects_done=true;
        }
        if(!s.mode8_audio_done){
            if(!s.renderer->complete_source_draw_sync(error)||!ui->advance_source_main_audio(1,false,false,error,&s.process))return false;
            s.mode8_audio_done=true;
        }
        if(!s.mode8_tail_done){
            if(!s.tail_source_qualified){if(!qualify_native_main_tail_budget(s.gam,error))return false;s.tail_source_qualified=true;}
            NativeUiTailStampReceipt stamp;stamp.before=s.process.snapshot();stamp.process=stamp.before.process_id;stamp.entry=stamp.before.main_loop_entry_sequence;stamp.ordinal=s.cpu_frames;
            if(!s.renderer->sample_source_presentation_clock(stamp.sample,error))return false;
            stamp.sequence=std::max({s.sequence,s.process.snapshot().last_sequence+1,ui->source_entry_sequence()});
            if(!stamp_process_frame_previous(s.budget_profile,{{true,0x54094,stamp.process,stamp.sequence},true,stamp.sample.counter_78afc},s.process,error))return false;
            stamp.after=s.process.snapshot();stamp.returned=true;s.mode8_tail_stamp=stamp;s.sequence=stamp.sequence+1;s.mode8_tail_done=true;
        }
        const auto* cpu=ui->source_cpu_frame();
        if(!s.pad_window->open(cpu->scene_owner,s.cpu_frames,s.gpu_input_generation,raw,error,s.gpu_input_focus_filtered))return false;
        if(!s.mode8_gpu_done){
            if(!s.renderer->begin_source_game_frame(s.gam,*ui,error)||!ui->finish_source_font_frame(*s.renderer,s.cpu_frames,nullptr,error))return false;
            s.sequence=std::max(s.sequence,ui->source_font_frame()->sequence+1);
            NativeGraphicsPacketFrame packets;OwnedNativePacketDraw draw;
            if(!ui->snapshot_completed_source_packets(*s.renderer,packets,error)||!s.renderer->render_source_packet_candidate(packets,*ui,draw,error)||!s.renderer->finish_source_game_frame(draw,*ui,error))return false;
            s.mode8_gpu_done=true;
        }
        if(!s.pad_window->close(cpu->scene_owner,s.cpu_frames,error))return false;
        if(!s.mode8_active){std::swap(s.world,s.candidate);s.mode8_active=true;ui=s.world.get();}
        s.main_mode.state_=adopted;
        std::printf("SOURCE_MODE8_FRAME process=%llu ordinal=%llu GPU_frames=%llu selection=%u same_Main_owner=1 actor_steps=0\n",
            static_cast<unsigned long long>(adopted.process),static_cast<unsigned long long>(s.cpu_frames),static_cast<unsigned long long>(s.renderer->source_game_frame()->frames),unsigned(check->control.after.selection));
        s.mode8_started=s.mode8_input_sampled=s.mode8_effects_done=s.mode8_audio_done=s.mode8_gpu_done=s.mode8_tail_done=false;s.gpu_tail_budget_done=false;
        return true;
    }
    if(impl_->game_over.active){
        if(impl_->gameplay_gpu_frames){error="Native GPU gameplay has no qualified game-over GPU caller";return false;}
        // Mode 8 (2516C) on the newly pressed pad; the world is no longer advanced.
        auto& s=*impl_;const std::uint16_t held=std::uint16_t(~raw.buttons),pressed=std::uint16_t(held&~s.game_over_held);s.game_over_held=held;
        NativePresentationClockSnapshot tick;if(s.renderer->source_presentation_clock()&&!s.renderer->sample_source_presentation_clock(tick,error))return false;
        native_game_over_step(s.game_over,pressed,s.game_over_calls,tick.initialized?&tick.counter_78afc:nullptr);if(!s.play_menu_sounds(s.game_over_calls,error))return false;
        if(s.game_over.next_mode==2){s.quit_requested=true;return true;}       // 775F8 := 2, 77600 := 2: the PC reopens the title
        if(s.game_over.next_mode==3){                                           // 775F8 := 3, 77600 := 3: the level reloads
            NativeFrontEnd front;
            if(!s.world->prepare_game_over_continue(s.game_over_image,front,error))return false;
            front.audio=s.audio;front.options.screen_x=s.display[0];front.options.screen_y=s.display[1];
            const auto gam=s.gam,archive=s.archive;auto* renderer=s.renderer;const auto budget=s.host_actor_budget;const auto count=s.game_overs;
            retain_counter_region();impl_.reset();
            if(!start_game(gam,archive,&front,*renderer,error,budget)){error="Game over continue: "+error;return false;}
            if(!save_file_.empty())impl_->save_storage=std::make_unique<NativeSaveFileMenuBackend>(save_file_);
            impl_->game_overs=count;
            std::cout<<"PC_GAME_OVER_CONTINUE count="<<count<<"\n";
        }
        impl_->sync_music(music_enabled_);
        return true;
    }
    if(!advance_world(raw,platformSample,error))return false;
    if(!impl_->gameplay_gpu_frames&&impl_->world->game_over_requested()&&!impl_->quit_requested){
        // 24790: 2A2C8(1) then 77600 := 8; mode 8 enters once the fade ended (269C4).
        auto& s=*impl_;
        if(++s.game_over_fade>=native_game_over_fade_frames){
            auto image=*s.world->progress();
            if(!native_game_over_restore_269c4(image,error))return false;
            NativePresentationClockSnapshot tick;if(s.renderer->source_presentation_clock()&&!s.renderer->sample_source_presentation_clock(tick,error))return false;
            s.game_over_image=image;native_game_over_enter(s.game_over,tick.initialized?tick.counter_78afc:std::uint32_t(s.scene_frames));
            s.game_over_held=std::uint16_t(~raw.buttons);++s.game_overs;
            if(s.speech_enabled)stop_native_speech(error);
            std::cout<<"PC_GAME_OVER enter count="<<s.game_overs<<"\n";
        }
    }
    impl_->sync_music(music_enabled_);return true;
}
const NativeLoadMenuEntryReceipt* NativePcSession::source_load_menu_entry()const noexcept{
    return impl_?impl_->world->source_load_menu_entry():nullptr;
}
bool NativePcSession::begin_source_menu_cpu_frame(std::string& error){
    auto& s=*impl_;
    if(s.mode2_pad_closed){
        if(!s.pad_window||!s.world->begin_next_source_menu_frame(*s.renderer,s.pad_window->snapshot(),s.tail_budget,s.process,s.sequence,error))return false;
        s.menu_frame_started=s.menu_input_sampled=s.mode2_gpu_done=s.mode2_pad_closed=false;
        s.mode2_effects_done=s.mode2_audio_done=s.cpu_frame_begun=s.gpu_windows_done=s.counter_presented=false;
        if(s.mode2_active)s.title_post={};
        s.gpu_tail_budget_done=false;
    }
    if(!s.menu_frame_started){
        if(!s.menu_input_sampled){
            NativeRawPad received;bool filtered=false;std::uint64_t generation=0;
            if(!s.pad_window||!s.pad_window->borrow(received,generation,error,&filtered))return false;
            s.gpu_raw=received;s.gpu_input_generation=generation;s.gpu_input_focus_filtered=filtered;s.menu_input_sampled=true;
        }
        const auto& current=s.process.snapshot();NativeCarriedFrameBudget carried;
        carried.process_=current.process_id;carried.entry_=current.main_loop_entry_sequence;
        if(s.tail_budget.returned&&s.tail_budget.entry==current.main_loop_entry_sequence){
            const auto& tail=s.tail_budget;
            if(tail.process!=current.process_id||tail.after.budget!=current.budget||tail.after.previous_sample!=current.previous_sample||tail.after.backlog!=current.backlog){error="Menu lost carried53FEC budget";return false;}
            carried.source_pc_=0x53fec;carried.sequence_=tail.sequence;carried.control_known_=true;carried.control_=tail.production.control_word_77610;
        }else{
            const auto* initial=s.world->source_main_frame_budget();
            if(!initial||!initial->returned||initial->process!=current.process_id||initial->sequence!=current.main_loop_entry_sequence||
               initial->after.budget!=current.budget||initial->after.previous_sample!=current.previous_sample||initial->after.backlog!=current.backlog){error="Menu lost actual initial101B0 budget";return false;}
            carried.source_pc_=0x101b0;carried.sequence_=initial->sequence;
        }
        carried.known_=true;carried.budget_=current.budget;carried.previous_=current.previous_sample;carried.backlog_=current.backlog;
        NativeBlackFadePrefixCall fadeCall{&s.source_view,false};
        NativeMainPadPrefixCall padCall{&s,[](void* raw,std::string& why){return static_cast<Impl*>(raw)->poll_main_pad(why);},
            [](void* raw)->const NativeMainPadPrefixReceipt*{return &static_cast<Impl*>(raw)->main_pad_prefix;}};
        if(!s.world->begin_source_cpu_frame(*s.renderer,s.cpu_frames+1,s.clock,error,&s.process,0,true,nullptr,nullptr,&fadeCall,&carried,&padCall))return false;
        ++s.cpu_frames;s.menu_frame_started=true;s.cpu_frame_begun=true;
        std::printf("SOURCE_MODE%u_FRAME_PREFIX process=%llu ordinal=%llu pool=%llu receive=%llu polls=%llu root_present=%u camera_yaw=%u source10710=1 HUD_deferred_to27028=1 actors_advanced=0\n",
            s.main_mode.snapshot().current,static_cast<unsigned long long>(current.process_id),static_cast<unsigned long long>(s.cpu_frames),static_cast<unsigned long long>(s.main_pad_prefix.pool_generation),
            static_cast<unsigned long long>(s.main_pad_prefix.receive_generation),static_cast<unsigned long long>(s.main_pad_prefix.total_polls),unsigned(s.main_pad_prefix.context.root_present),s.main_pad_prefix.context.camera_yaw);
    }
    return true;
}
bool NativePcSession::finish_source_returned_game(NativeMode3ReturnEntryReceipt& result,
    std::unique_ptr<NativeColdSceneContext>& candidate,const NativeColdSceneContext* retired,std::string& error){
    auto& s=*impl_;
    if(result.failed){error="Native Continue3 stopped at "+result.phase+": "+result.error;return false;}
    if(!result.resources_attempted){
        result.resources_attempted=true;
        if(!s.world->load_source_returned_game_resources(s.platform,*s.renderer,s.main_mode.snapshot(),retired,*candidate,
            s.process,result,error)){
            result.failed=true;result.error=error;return false;
        }
        s.sequence=std::max({s.sequence,candidate->source_entry_sequence(),s.process.snapshot().last_sequence+1});
    }
    if(!result.actors_attempted){
        result.actors_attempted=true;s.mode3_view=s.source_view;
        s.mode3_view.labels.pending.clear();s.mode3_view.labels.visible.clear();s.mode3_view.labels.frame_open=false;
        if(!s.world->prepare_source_returned_game_actors(*s.renderer,s.main_mode.snapshot(),retired,*candidate,
            s.mode3_view,result,error)){
            result.failed=true;result.error=error;return false;
        }
        s.sequence=std::max({s.sequence,candidate->source_entry_sequence(),s.process.snapshot().last_sequence+1});
    }
    if(!result.entry_attempted){
        result.entry_attempted=true;
        if(s.speech_enabled&&(!candidate->enable_native_text_speech(s.speech_observer,error)||
            !candidate->pause_native_text_speech(s.speech_paused,error))){result.failed=true;result.error=error;return false;}
        const auto priorSpeech=s.world->native_text_speech_status();
        NativeGraphicsSceneColourPublication colour;NativeSceneActivationReceipt activation;
        if(!s.world->activate_source_returned_game(*s.renderer,s.main_mode.snapshot(),retired,*candidate,
            s.process,s.clock,s.input,s.frozen_pad,s.listener,s.mode3_view,s.text,result,activation,colour,error)||
            !publish_prepared_source_scene_colour(colour)){
            if(error.empty())error="Continue colour publication changed before Main handoff";
            result.failed=true;result.error=error;return false;
        }
        if(s.speech_enabled)s.retain_speech(priorSpeech);
        s.activation=std::move(activation);s.world.swap(candidate);s.source_view=std::move(s.mode3_view);
        s.main_mode.state_.awaiting_entry=false;result.activated=true;result.phase="Continue Main3 active;first game frame pending";
        s.sequence=std::max({s.sequence,s.activation.sequence,s.world->source_entry_sequence(),s.process.snapshot().last_sequence+1});
        s.first=true;s.scene_frames=s.scene_no_actor_frames=0;s.source_visibility_done=false;s.tail_budget={};s.fade={};
        s.pending=s.presentation_pending=s.book_presented=s.presentation_callbacks_done=s.counter_presented=s.cpu_frame_begun=false;
        s.gpu_sampled=s.gpu_geometry_done=s.gpu_windows_done=s.gpu_no_actor_frame=s.gpu_mode_input_done=s.gpu_pause_control_done=false;
        s.gpu_pause_control_stage=0;s.gpu_menu_done=false;s.gpu_menu_sound=0;s.gpu_menu={};s.gpu_save_stepped=false;s.gpu_save_sound=0;
        s.gpu_audio_done=s.gpu_speech_done=s.gpu_effects_done=s.gpu_tail_budget_done=s.gpu_loading_returned=false;
        s.mode8_active=s.mode8_input_sampled=s.mode8_started=s.mode8_effects_done=s.mode8_audio_done=s.mode8_gpu_done=s.mode8_tail_done=false;
        s.mode8_tail_stamp={};s.mode8_entry={};s.reset_post={};s.mode_post_plan={};s.mode_post_child_failed=false;
        s.frozen_pad.held=s.frozen_pad.direction=0;s.last_pad=s.frozen_pad;s.last_pad_polled=true;s.frame_pad_polled=false;s.cold_start_pad=false;
        s.music_failed=s.effects_failed=s.audio_applied=false;++s.activations;
        if(!retired){
            s.mode13_active=s.mode6_active=s.mode2_active=s.menu_input_sampled=s.menu_frame_started=false;
            s.mode2_effects_done=s.mode2_audio_done=s.mode2_gpu_done=s.mode2_pad_closed=false;
            s.mode2_candidate.reset();s.mode2_colour.reset();s.mode2_return={};s.title_post={};
        }
        s.candidate.reset();candidate.reset();
        std::printf("SOURCE_MODE3_RETURN_ACTIVATED process=%llu ordinal=%llu scene=%u entry=%llu budget=%llu actor_frames=%llu same_Session_Impl=1 Main_ack=1 old_actors_reactivated=0\n",
            static_cast<unsigned long long>(result.process),static_cast<unsigned long long>(result.ordinal),result.new_scene,
            static_cast<unsigned long long>(result.entry_sequence),static_cast<unsigned long long>(result.budget_sequence),static_cast<unsigned long long>(s.frames));
        return true;
    }
    error="Continue entry publication incomplete;no replay";return false;
}
bool NativePcSession::advance_source_loaded_game(std::string& error){
    auto& s=*impl_;
    if(s.main_mode.snapshot().current==13){
        const auto* admitted=s.world->source_story_menu_entry();
        if((!admitted||!admitted->prefix_returned||admitted->ordinal!=s.main_mode.snapshot().last_load_ordinal)&&
           !s.world->begin_source_story_menu_entry(*s.renderer,s.main_mode.snapshot(),s.process,s.clock,s.input,s.source_view,s.title_process,s.sequence,error))return false;
        if(!s.world->advance_source_story_menu_entry_tail(*s.renderer,s.process,s.title_process,s.source_view,s.sequence,error))return false;
        const auto& entry=*s.world->source_story_menu_entry();const auto* initial=s.world->source_main_frame_budget();
        if(!entry.parent_returned||!entry.main_budget.returned||!initial||!initial->returned||
           initial->sequence!=entry.main_budget.sequence||initial->process!=s.main_mode.snapshot().process||
           initial->sequence!=s.process.snapshot().main_loop_entry_sequence){error="Main13 lacks its own returned 268E4/101B0";return false;}
        s.main_mode.state_.awaiting_entry=false;s.main_mode.state_.last_story_ordinal=0;
        s.mode13_active=true;s.mode6_active=s.mode2_active=false;
        s.menu_frame_started=s.menu_input_sampled=s.mode2_effects_done=s.mode2_audio_done=s.mode2_gpu_done=s.mode2_pad_closed=false;
        s.tail_budget={};s.gpu_tail_budget_done=false;s.cpu_frame_begun=s.gpu_windows_done=s.counter_presented=false;
        error.clear();return true;
    }
    if(!s.load_return.load_heap_returned&&!s.world->begin_source_loaded_game(*s.renderer,s.main_mode.snapshot(),s.process,s.clock,s.input,s.source_view,s.load_return,error))return false;
    if(!s.selected_candidate)s.selected_candidate=std::make_unique<NativeColdSceneContext>();
    if(!s.load_return.picture_returned&&!s.world->prepare_source_loaded_game_prefix(s.platform,*s.renderer,s.main_mode.snapshot(),
       *s.selected_candidate,s.source_view,s.clock,s.process,s.load_return,error))return false;
    s.sequence=std::max({s.sequence,s.selected_candidate->source_entry_sequence(),s.process.snapshot().last_sequence+1});
    return finish_source_returned_game(s.load_return,s.selected_candidate,nullptr,error);
}
bool NativePcSession::advance_source_load_menu(const NativeRawPad& raw,std::string& error){
    if(!impl_){error="Main6 entry requires its active session";return false;}
    auto& s=*impl_;
    if(s.mode6_active){
        const auto& mode=s.main_mode.snapshot();
        if(mode.awaiting_entry&&mode.last_load_ordinal&&mode.last_load_ordinal==s.cpu_frames){
            return advance_source_loaded_game(error);
        }
        if(!mode.known||mode.awaiting_entry||mode.current!=6||mode.dispatch.draw!=0x2777c||
           mode.process!=s.process.snapshot().process_id){error="Load frame requires active Main6 draw dispatch";return false;}
        if(!s.menu_frame_started&&!qualify_native_load_menu_frame(s.gam,error))return false;
        if(!begin_source_menu_cpu_frame(error))return false;
        if(!s.world->source_load_menu_frame()&&!s.world->begin_source_load_menu_world(mode,s.process,error))return false;
        const auto& frame=*s.world->source_load_menu_frame();
        if(!frame.world_tail.world_returned&&!advance_source_menu_world(frame,error))return false;
        if(!frame.world_tail.world_returned){error="Main6 world27028 is still running";return false;}
        if(!frame.backdrop_returned&&!s.world->complete_source_title_backdrop(*s.renderer,s.process,s.input,s.title_process,s.sequence,error))return false;
        const auto* draw=s.world->source_load_menu_318b8();
        if(!draw||draw->ordinal!=s.cpu_frames||!draw->returned){
            if(!s.save_storage||!s.world->complete_source_load_menu_318b8(*s.renderer,s.process,s.input,s.frozen_pad,*s.save_storage,s.audio,s.display,s.sequence,error))return false;
        }
        if(!frame.post_returned&&!s.world->complete_source_load_menu_post(*s.renderer,mode,s.process,s.input,s.frozen_pad,s.source_view,s.sequence,error))return false;
        if(!frame.post_returned||frame.post_failed||frame.process!=mode.process||frame.ordinal!=s.cpu_frames||
           frame.post_current>=s.main_mode_profile.dispatch().size()||frame.post_next>=s.main_mode_profile.dispatch().size()){
            error="Main101F8 load check lost its same-ordinal source result";return false;
        }
        if(mode.last_load_ordinal!=s.cpu_frames){
            if(mode.last_load_ordinal>s.cpu_frames){error="Main101F8 cannot publish a stale load check";return false;}
            auto next=mode;next.current=frame.post_current;next.next=frame.post_next;next.awaiting_entry=frame.post_result!=0;
            next.dispatch=s.main_mode_profile.dispatch()[next.current];next.last_load_ordinal=s.cpu_frames;
            s.main_mode.state_=next;s.gpu_tail_budget_done=false;
        }
        if(frame.post_result){return advance_source_loaded_game(error);}
        return finish_source_menu_frame(raw,error);
    }
    if(!s.world->begin_source_load_menu_entry(*s.renderer,s.main_mode.snapshot(),s.title_post,s.process,s.clock,s.source_view,s.sequence,error))return false;
    if(!s.world->advance_source_load_menu_entry_prefix(s.title_process,s.sequence,error))return false;
    if(!s.world->source_load_menu_entry()->background_returned&&!s.world->advance_source_load_menu_background(*s.renderer,s.process,s.title_process,s.source_view,s.sequence,error))return false;
    if(!s.save_storage)s.save_storage=std::make_unique<NativeSaveFileMenuBackend>(save_file_.empty()?default_native_save_path():save_file_);
    if(!s.world->advance_source_load_menu_entry_tail(*s.renderer,s.process,s.title_process,s.source_view,*s.save_storage,s.sequence,error))return false;
    const auto* entry=s.world->source_load_menu_entry();
    if(!entry||!entry->parent_returned||!entry->main_budget.returned||entry->entry.call||!entry->entry.cursor.completed||entry->completed_children!=8){error="Main6 actual26864 still has unreturned source child";return false;}
    s.load_return={};s.selected_candidate.reset();
    s.main_mode.state_.awaiting_entry=false;s.main_mode.state_.last_load_ordinal=0;
    s.mode6_active=true;s.mode13_active=s.mode2_active=false;
    s.menu_frame_started=s.menu_input_sampled=false;
    s.mode2_effects_done=s.mode2_audio_done=s.mode2_gpu_done=s.mode2_pad_closed=false;
    s.tail_budget={};s.gpu_tail_budget_done=false;s.cpu_frame_begun=s.gpu_windows_done=s.counter_presented=false;
    std::printf("SOURCE_MAIN6_ACTIVATED process=%llu scene=%u source26864=1 source101A8=1 entry_sequence=%llu same_world=1 same_audio=1 Main_ack=1 source2777C_frame_completed=0\n",
        static_cast<unsigned long long>(entry->process),entry->scene,static_cast<unsigned long long>(entry->main_budget.sequence));
    error.clear();return true;
}

bool NativePcSession::advance_source_story_menu(const NativeRawPad& raw,std::string& error){
    auto& s=*impl_;
    const auto& mode=s.main_mode.snapshot();
    const auto enter=[&](){return mode.current==6?advance_source_load_menu(raw,error):advance_source_loaded_game(error);};
    if(mode.awaiting_entry&&mode.last_story_ordinal&&mode.last_story_ordinal==s.cpu_frames)return enter();
    if(!s.mode13_active||!mode.known||mode.awaiting_entry||mode.current!=13||mode.dispatch.draw!=0x277ac||
       mode.dispatch.check!=0x25508||mode.process!=s.process.snapshot().process_id){
        error="Main13 requires active 268E4 entry and 277AC/25508 dispatch";return false;}
    if(!begin_source_menu_cpu_frame(error)||!s.world->begin_source_story_menu_frame(mode,s.process,error))return false;
    const auto& frame=*s.world->source_story_menu_frame();
    if(!frame.backdrop_returned&&!s.world->complete_source_title_backdrop(*s.renderer,s.process,s.input,s.title_process,s.sequence,error))return false;
    if(!frame.draw_sequence&&!s.world->draw_source_story_choices(*s.renderer,s.frozen_pad,s.sequence,error))return false;
    if(!frame.world_tail.world_returned&&!advance_source_menu_world(frame,error))return false;
    if(!frame.post_returned&&!s.world->complete_source_story_check(mode,s.process,s.input,s.title_process,s.source_view,s.sequence,error))return false;
    if(!frame.post_returned||frame.post_failed||frame.ordinal!=s.cpu_frames||frame.process!=mode.process||
       frame.post_current>=s.main_mode_profile.dispatch().size()||frame.post_next>=s.main_mode_profile.dispatch().size()){
        error="Main13 lost 25508 current-ordinal return";return false;}
    if(mode.last_story_ordinal!=s.cpu_frames){
        if(mode.last_story_ordinal>s.cpu_frames){error="Main13 stale check";return false;}
        auto next=mode;next.current=frame.post_current;next.next=frame.post_next;next.awaiting_entry=frame.post_result!=0;
        next.dispatch=s.main_mode_profile.dispatch()[next.current];next.last_story_ordinal=s.cpu_frames;
        s.main_mode.state_=next;s.gpu_tail_budget_done=false;
    }
    if(frame.post_result)return enter();
    return finish_source_menu_frame(raw,error);
}
bool NativePcSession::advance_source_menu_world(const NativeMenuWorldFrame& frame,std::string& error){
    auto& s=*impl_;
    if(!frame.world_prefix.returned&&!s.world->advance_source_title_world_prefix(s.process,s.listener,s.source_view,s.sequence,error))return false;
    if(frame.world_prefix.camera_slot&&!frame.world_prefix.map_returned&&!s.world->advance_source_title_map_prefix(s.budget_profile,s.process,s.source_view,s.sequence,error))return false;
    if(!frame.actor_zones.returned&&!s.world->advance_source_title_actor_zones(s.process,s.source_view,s.sequence,error))return false;
    if(!frame.geometry.cpu_published&&!s.world->advance_source_title_geometry(*s.renderer,s.budget_profile,s.process,s.source_view,s.model_capture,s.frames,s.counter_presented,s.counter_presentations,s.sequence,error))return false;
    if(!frame.world_tail.gates_returned){
        if(s.speech_enabled&&s.speech_observation_presentation!=s.counter_presentations){
            if(!s.world->capture_native_text_speech(error))return false;
            s.speech_observation_presentation=s.counter_presentations;
        }
        if(!s.world->advance_source_title_tail_prefix(*s.renderer,s.process,s.clock,s.source_view,s.counter_presentations,s.sequence,error))return false;
    }
    s.gpu_windows_done=true;
    if(!s.finalize_mode_pad(error))return false;
    if(!frame.world_tail.world_returned&&frame.world_tail.control_after){
        if(!s.world->step_source_modal_primary_input(s.mode_pad_edges,frame.world_tail.control_after,s.process,s.frozen_pad,s.input,s.modal_primary,error)||
           !s.world->finish_source_modal_camera_return(s.modal_primary,s.process,s.listener,error)||
           !s.world->acknowledge_source_title_world(s.process,s.sequence,error))return false;
        ++s.scene_no_actor_frames;s.report={};s.report.phase="Menu modal camera returned";
    }
    if(!frame.world_tail.world_returned&&!frame.world_tail.step_begun){
        if(!s.world->begin_source_title_actor_tail(s.budget_profile,s.process,s.clock,s.input,s.frozen_pad,s.listener,s.sequence,error))return false;
        s.report={};
    }
    if(!frame.world_tail.world_returned&&frame.world_tail.no_actor_pending){
        if(!s.world->finish_source_no_actor_tail(s.mode_pad_edges,s.process,s.sequence,s.listener,error))return false;
        s.sequence=std::max(s.sequence,s.world->source_entry_sequence()+1);
        if(!s.world->acknowledge_source_title_world(s.process,s.sequence,error))return false;
        ++s.scene_no_actor_frames;s.report={};s.report.phase="Menu NoStep audio/camera returned";
    }
    if(!s.source_view.labels.frame_open&&!frame.world_tail.world_returned){
        if(!begin_native_world_labels(s.source_view.labels,s.process.snapshot().process_id,s.frames)){error="Menu label frame admission differs";return false;}
    }
    if(!frame.world_tail.world_returned){
        for(unsigned batch=0;batch<64;++batch){
            if(s.world->actor_frame_prefix()->next_source_pc==0x27684){
                const auto owner=s.process.snapshot().process_id,ordinal=s.clock.last_quantum+1;
                if(continue_process_budget_step(s.budget_profile,{true,0x276d8,owner,s.sequence},s.process,error)!=ProcessBudgetStepResult::Ready)return false;
                const NativeActorFramePrefixCall prefix{true,true,0x35cd0,0,s.world->actor_pools()->generation,s.sequence+1,owner,ordinal};
                NativePrimaryInputSample held{true,true,owner,s.input.lifetime,ordinal,s.frozen_pad.held,0};held.pad_known=true;held.pad=s.frozen_pad;
                if(!s.world->begin_primary_actor_step(prefix,s.process,s.clock,held,s.input,error))return false;
                s.sequence+=2;
            }
            NativeWorldFrameReport part;
            const bool done=drain_native_world_frame(s.gam,*s.world,s.budget_profile,s.process,s.listener,true,frame.world_tail.flags_77620,s.host_actor_budget,s.sequence,part,error,&s.source_view);
            s.asl_resumes+=part.asl_resumes;s.report.actors+=part.actors;s.report.operations+=part.operations;s.report.special_actors+=part.special_actors;s.report.deletions+=part.deletions;
            s.report.phase=part.phase;s.report.source_pc=part.source_pc;s.report.completed=done;
            if(done){
                if(!s.world->acknowledge_source_title_world(s.process,s.sequence,error))return false;
                if(!finish_native_world_labels(s.source_view.labels,s.process.snapshot().process_id,s.frames)){error="Menu label publication differs";return false;}
                ++s.frames;++s.scene_frames;s.first=false;s.last_pad=s.frozen_pad;s.last_pad_polled=true;s.cold_start_pad=false;
                std::printf("SOURCE_MODE%u_WORLD_RETURN process=%llu ordinal=%llu actors=%u operations=%u camera=%u pending=%X GPU_submitted=0\n",
                    s.main_mode.snapshot().current,static_cast<unsigned long long>(s.process.snapshot().process_id),static_cast<unsigned long long>(s.cpu_frames),
                    s.report.actors,s.report.operations,s.world->source_mode_camera_return()->camera_slot,s.main_mode.snapshot().dispatch.draw==0x2777c?0x12660u:s.main_mode.snapshot().dispatch.check);
                break;
            }
            if(part.source_pc!=0x27684||part.phase!="batch loop")return false;
        }
        if(!frame.world_tail.world_returned){error="Menu world pending after native host work budget";return false;}
    }
    return true;
}
bool NativePcSession::finish_source_menu_frame(const NativeRawPad& raw,std::string& error){
    auto& s=*impl_;
    const auto* load=s.mode6_active?s.world->source_load_menu_frame():nullptr;
    const auto* title=s.mode2_active?s.world->source_title_frame():nullptr;
    const auto* story=s.mode13_active?s.world->source_story_menu_frame():nullptr;
    if((!load&&!title&&!story)||(story&&(!story->post_returned||story->post_result||story->ordinal!=s.cpu_frames||
       story->process!=s.process.snapshot().process_id||s.main_mode.snapshot().current!=13||s.main_mode.snapshot().awaiting_entry))||(load&&(!load->post_returned||load->post_result||load->ordinal!=s.cpu_frames||
       load->process!=s.process.snapshot().process_id||s.main_mode.snapshot().current!=6||s.main_mode.snapshot().awaiting_entry))){
        error="Main menu tail requires this frame's returned check";return false;}
    const NativeMenuWorldFrame& world=story?static_cast<const NativeMenuWorldFrame&>(*story):load?static_cast<const NativeMenuWorldFrame&>(*load):*title;
    if(!s.mode2_effects_done){
        s.sequence=std::max(s.sequence,s.world->source_entry_sequence());
        if(!s.world->step_source_texture_effects(s.sequence,s.source_view.word_77610,error))return false;
        ++s.sequence;s.mode2_effects_done=true;
    }
    if(!s.mode2_audio_done){
        if(!s.renderer->complete_source_draw_sync(error))return false;
        if(s.speech_enabled&&!s.world->publish_native_text_speech(error))return false;
        if(!s.world->advance_source_main_audio(1,false,false,error,&s.process))return false;
        s.mode2_audio_done=true;
    }
    bool waiting=false;if(!s.advance_tail_budget(waiting,error))return false;
    if(waiting){s.report.phase="Menu53F58 VBlank wait";error.clear();return true;}
    const auto* cpu=s.world->source_cpu_frame();
    if(!cpu||!s.pad_window->open(cpu->scene_owner,s.cpu_frames,s.gpu_input_generation,raw,error,s.gpu_input_focus_filtered))return false;
    if(!s.mode2_gpu_done){
        if(!s.world->prepare_source_menu_palette(s.title_process,s.title_post,s.main_mode.snapshot(),s.tail_budget,s.process,s.sequence,error))return false;
        if(!s.renderer->begin_source_game_frame(s.gam,*s.world,error))return false;
        if(!s.world->finish_source_menu_palette(*s.renderer,s.title_process,s.sequence,error))return false;
        if(!s.world->finish_source_font_frame(*s.renderer,s.counter_presentations,world.world_tail.actors_admitted?&s.source_view.labels:nullptr,error))return false;
        s.sequence=std::max(s.sequence,s.world->source_font_frame()->sequence+1);
        NativeGraphicsPacketFrame frame;OwnedNativePacketDraw draw;
        if(!s.world->snapshot_completed_source_packets(*s.renderer,frame,error)||!s.renderer->render_source_packet_candidate(frame,*s.world,draw,error)||
           !s.renderer->finish_source_game_frame(draw,*s.world,error))return false;
        s.mode2_gpu_done=true;
    }
    if(!s.pad_window->close(cpu->scene_owner,s.cpu_frames,error))return false;
    s.mode2_pad_closed=true;
    std::printf("SOURCE_MODE%u_GPU_FRAME process=%llu ordinal=%llu scene=%u frame=%llu source12C50=1 source12AB4=1 source55B84=1 source1150C=1 source141C4=1 pad_closed=1 next10710_pending=1\n",
        s.main_mode.snapshot().current,static_cast<unsigned long long>(s.process.snapshot().process_id),static_cast<unsigned long long>(s.cpu_frames),cpu->scene_owner,static_cast<unsigned long long>(s.renderer->source_game_frame()->frames));
    error.clear();return true;
}
bool NativePcSession::advance_source_title(const NativeRawPad& raw,std::string& error){
    auto& s=*impl_;
    if(!s.mode2_active||!s.mode2_return.activated||s.main_mode.snapshot().awaiting_entry||
       s.main_mode.snapshot().current!=2||s.main_mode.snapshot().process!=s.process.snapshot().process_id){
        error="Title frame requires actual Main2 publication";return false;}
    if(!begin_source_menu_cpu_frame(error))return false;
    const auto finishTitle=[&](){
        if(!s.title_post.returned&&!s.world->complete_source_title_post(*s.renderer,s.budget_profile,s.process,s.input,s.title_process,s.mode2_return,s.main_mode.snapshot(),s.source_view,s.title_post,s.sequence,error))return false;
        if(s.main_mode.snapshot().last_title_ordinal!=s.cpu_frames){
            NativeMainModeSnapshot next;
            if(!plan_native_main_mode_title(s.main_mode_profile,s.main_mode.snapshot(),s.title_post,s.cpu_frames,next,error))return false;
            s.main_mode.state_=next;s.gpu_tail_budget_done=false;
        }
        if(s.title_post.plan.returned){if(s.main_mode.snapshot().current==6)return advance_source_load_menu(raw,error);error="Title24418 requested next actual Main mode entry";return false;}
        return finish_source_menu_frame(raw,error);
    };
    const auto* previousTitle=s.world->source_title_frame();
    if(previousTitle&&previousTitle->world_tail.world_returned){
        if(!previousTitle->cursor.completed||previousTitle->pending){error="Title lost its actual26E54 return";return false;}
        return finishTitle();
    }
    if(!previousTitle||!previousTitle->pending||previousTitle->pending->operation!=NativeTitleDrawOperation::World){
        if(!s.world->advance_source_title_draw(*s.renderer,s.process,s.input,s.frozen_pad,s.title_process,s.source_view,s.sequence,error))return false;
    }
    const auto* frame=s.world->source_title_frame();
    if(!frame||!frame->pending){error="Title26E54 draw lacks its actual pending child";return false;}
    if(frame->pending->operation==NativeTitleDrawOperation::World){
        if(!advance_source_menu_world(*frame,error))return false;
        return finishTitle();
    }
    error="Title26E54 waiting for native child "+std::to_string(frame->pending->target)+" before27028; no title frame submitted";
    return false;
}
bool NativePcSession::advance_world(const NativeRawPad& raw,std::uint32_t platformSample,std::string& error){
    if(!impl_){error="Native PC session not started";return false;}
    auto& s=*impl_;
    // Once Main101A8 established a real78AFC timebase, later53FEC must
    // consume that SAME clock. The legacy caller's frames*2 proxy belongs
    // only to adapters without a composed Main entry. Pending GPU/world
    // continuations retain their already-earned sample.
    if(s.process.snapshot().main_loop_entry_sequence&&!s.pending&&!s.gpu_sampled){
        NativePresentationClockSnapshot tick;
        if(!s.renderer||!s.renderer->sample_source_presentation_clock(tick,error))return false;
        platformSample=tick.counter_78afc;
    }
    NativeHostFrameProfile hostProfile(s.gameplay_gpu_frames,s.frames);
    NativeRawPad receivedRaw=raw;std::uint64_t receivedGeneration=0;bool focusFiltered=false;
    if(s.gameplay_gpu_frames&&!s.gpu_sampled){
        if(!s.pad_window||!s.pad_window->borrow(receivedRaw,receivedGeneration,error,&focusFiltered))return false;
    }
    const NativeRawPad& frameRaw=s.gameplay_gpu_frames&&s.gpu_sampled?s.gpu_raw:receivedRaw;
    if(s.gameplay_gpu_frames&&!s.presentation_pending&&!s.cpu_frame_begun&&!s.pending&&(s.load_phase!=Impl::LoadPhase::None||(s.world->scene_transition_request()&&s.world->scene_transition_fade_ready()))&&
       (!s.gpu_loading_returned||!s.renderer->source_loading_process().native_loading_callbacks_enabled)){
        error="Native GPU gameplay has no qualified loading GPU caller";return false;
    }
    const bool sourceOptions=s.gameplay_gpu_frames&&s.source_audio_enabled();
    if(sourceOptions){
        if(!s.audio.known&&!native_audio_options_from_primary(*s.world->progress(),s.audio,error))return false;
        //PC cold-world adapter imports the genuine boot/33C34 option results
        //before its first gameplay iteration. Later2B698 calls stay ordered.
        if(s.world->audio()&&s.world->audio()->main_options.known)s.gpu_source_options_boot=4;
        while(s.gpu_source_options_boot<4){const auto channel=s.gpu_source_options_boot;AudioOptionsEntryReceipt receipt;
            const AudioOptionsEntryCall call=channel<3?AudioOptionsEntryCall{0x4c770,channel,s.audio.volume[channel],128}:AudioOptionsEntryCall{0x4c810,0,s.audio.mode,128};
            if(!s.world->enqueue_source_audio_option(call,receipt,error))return false;
            ++s.gpu_source_options_boot;
        }
        s.audio_applied=true;
    }else s.apply_audio();
    try{
        // Original51D44 is a presentation-frame pass before the process step;
        // paused/save/transition frames age it too. ASL continuation and later
        // presentation retries retain this receipt and must not fade it twice.
        const auto presentCounters=[&]{
            if(s.counter_presented)return true;
            if(!s.world->prepare_counter_effect_frame(s.sequence,s.counter_presentations+1,s.source_view,error))return false;
            ++s.sequence;++s.counter_presentations;s.counter_presented=true;return true;
        };
        const auto advanceModeAudio=[&]{
            if(front_||!s.source_audio_enabled())return true;
            // The recovered1EC producer opens77610=2 in the actor transaction.
            // Consume its game-pause boundary once before the next source tick.
            if(s.world->save_menu()&&!s.source_save_paused){
                if(!s.source_game_pause(true,error,"save_screen"))return false;
                s.source_save_paused=true;
            }
            const float volume=sourceOptions?1.0f:s.audio.known?std::min(1.0f,float(s.audio.volume[0])/128.0f):1.0f;
            if(!hostProfile.run(6,[&]{return s.world->advance_source_main_audio(volume,!sourceOptions&&s.audio.known&&s.audio.mode==0,s.speech_paused,error,&s.process);})){error="Source Main audio: "+error;return false;}
            return true;
        };
        const auto finishMenuMode=[&]{
            if(s.renderer->source_graphics_ordering()){if(!s.world->finish_source_font_frame(*s.renderer,s.counter_presentations,nullptr,error))return false;s.sequence=std::max(s.sequence,s.world->source_font_frame()->sequence+1);}
            s.mode_audio_pending=true;if(!advanceModeAudio())return false;
            s.mode_audio_pending=false;s.counter_presented=false;s.cpu_frame_begun=false;return true;
        };
        // Retry only the pending completed mode boundary; no repeated input/menu writes.
        if(s.mode_audio_pending)return finishMenuMode();
        const auto finishPresentation=[&]{
            if(s.gameplay_gpu_frames&&s.world->finished()->mode==3&&s.reset_post.ordinal!=s.cpu_frames){
                if(s.mode_post_child_failed){error="Mode post child previously refused; committed source effects must not replay";return false;}
                const auto* camera=s.world->source_mode_camera_return();const auto* g=s.world->scene_transition_globals();
                if(!camera||!camera->returned||camera->ordinal!=s.cpu_frames||!g||!g->callback_known||!g->known_78adc){error="Source post24790 lacks current27028 camera/global return";return false;}
                if(!s.reset_post_profile.ready()&&!prepare_native_soft_reset_post(s.gam,s.reset_post_profile,error))return false;
                if(!s.main_mode_profile.ready()&&!prepare_native_main_mode(s.gam,s.main_mode_profile,error))return false;
                if(!s.main_mode.snapshot().known&&!s.main_mode.birth(s.main_mode_profile,s.source_view.process_id,*s.world->finished(),error))return false;
                const auto& mode=s.main_mode.snapshot();NativeGameplayModePostWords words;
                if(mode.process!=s.source_view.process_id){error="Main mode owner belongs to another source process";return false;}
                words.known=true;words.current=mode.current;words.next=mode.next;
                words.callback=g->callback_789cc;words.requested=g->mode_78adc;words.counter=s.reset_hold_77614;
                words.controller=s.frozen_pad.kind;words.direction=s.frozen_pad.direction;
                words.fade_complete_known=g->fade_known[0]==1;words.fade_complete=g->fade[0];
                NativeGameplayModePostPlan plan;
                if(!plan_native_gameplay_mode_post(s.reset_post_profile,words,plan,error))return false;
                //Preflight every child/target before publishing any source effect.
                for(unsigned n=0;n<plan.call_count;++n)if(plan.calls[n].target==0x2a2c8&&plan.calls[n].argument!=1){error="Mode post fade case not yet composed: "+std::to_string(plan.calls[n].argument);return false;}
                if(plan.return_value&&plan.after.current!=2&&plan.after.current!=8){error="Mode post target needs a composed coordinator: "+std::to_string(plan.after.current);return false;}
                NativeMainModeSnapshot adoptedMode;if(!plan_native_main_mode_post(s.main_mode_profile,mode,plan,s.cpu_frames,adoptedMode,error))return false;
                NativeSoftResetPostReceipt post;post.returned=true;post.ordinal=s.cpu_frames;post.total_calls=s.reset_post.total_calls+1;post.actor_quantum=s.clock.last_quantum;
                post.callback=words.callback;post.requested_mode=words.requested;post.controller=words.controller;post.direction=words.direction;post.before=words.counter;post.after=plan.after.counter;
                post.counter_written=!words.callback;post.next_mode=plan.after.next;post.current_mode=plan.after.current;
                for(unsigned n=0;n<plan.call_count;++n){const auto& call=plan.calls[n];
                    s.sequence=std::max(s.sequence,s.world->source_entry_sequence()+1);
                    if(call.target==0x2a2c8){if(!s.world->begin_source_mode_post_fade(s.source_view,s.sequence,error)){s.mode_post_child_failed=true;return false;}++s.sequence;post.fade_requested=true;s.reset_post_fading=true;}
                    else if(call.target==0x2a55c){if(!s.world->finish_source_mode_post_fade(s.sequence,error)){s.mode_post_child_failed=true;return false;}++s.sequence;}
                }
                post.mode_returned=plan.return_value!=0;post.fade_waiting=s.reset_post_fading&&!post.mode_returned;
                s.main_mode.state_=adoptedMode;s.mode_post_plan=plan;s.reset_hold_77614=post.after;s.reset_post=post;
                if(adoptedMode.awaiting_entry)std::printf("SOURCE_MAIN_MODE_RETURN process=%llu ordinal=%llu current=%u next=%u enter=%X draw=%X check=%X source24790=1 post_children_completed=1\n",static_cast<unsigned long long>(adoptedMode.process),static_cast<unsigned long long>(adoptedMode.last_post_ordinal),adoptedMode.current,adoptedMode.next,adoptedMode.dispatch.enter,adoptedMode.dispatch.draw,adoptedMode.dispatch.check);
                if(std::getenv("HP1_SOURCE_SOFT_RESET_POST_RETRY_CHECK")&&!s.reset_post_probe_refused&&post.ordinal==20){
                    s.reset_post_probe_refused=true;error="Intentional host refusal after source24790 post";return false;
                }
            }
            if(s.gameplay_gpu_frames&&s.reset_post.ordinal==s.cpu_frames&&s.reset_post.mode_returned){
                s.quit_requested=s.reset_post.current_mode==2;s.presentation_pending=false;return true;
            }

            if(!s.presentation_callbacks_done){
            if(const auto* book=s.world->story_book();!s.gameplay_gpu_frames&&!s.book_presented&&book&&book->loaded){
                if(!s.world->update_current_story_book(s.sequence,error))return false;
                ++s.sequence;
            }
            s.book_presented=true;
            // r607 item 139: a front-end start (mode 3) begins with the 2A2C8(2) fade-in (load_front_end_game) before any activation;
            // it is stepped with the native projection policy (no saved H, sourceView nullptr) like an activation's entry fade.
            // The same holds for every later presentation callback of that session before its first activation (e.g. the M004
            // LessonTimerFlitwick F9 iris close 0x28C9C, waited on through selector 101): the original runs 789CC every frame.
            const bool frontEntryFade=!s.activations&&s.front_entry_fade;
            if((s.activations||frontEntryFade)&&!s.gameplay_gpu_frames){
                const auto* globals=s.world->scene_transition_globals();
                if(globals&&globals->callback_known&&(globals->callback_789cc==0x2a230||globals->callback_789cc==0x2a128)){
                    if(!s.world->advance_scene_transition_presentation(s.sequence,s.fade,error,frontEntryFade?nullptr:&s.source_view,s.gameplay_gpu_frames?s.renderer:nullptr))return false;
                    ++s.sequence;++s.entry_ticks;
                }else if(globals&&globals->callback_known&&(globals->callback_789cc==0x28c9c||globals->callback_789cc==0x29088||globals->callback_789cc==0x2a178||globals->callback_789cc==0x2a1e0)){ // r607 item 215: + 2A178 / 2A1E0
                    if(!s.world->advance_iris_presentation(s.sequence,error))return false; // r607 item 127
                    ++s.sequence;
                }else if(globals&&globals->callback_known&&(globals->callback_789cc==0x2879c||globals->callback_789cc==0x2a0c0)&&
                         s.load_phase==Impl::LoadPhase::None&&!s.world->scene_transition_request()){
                    // F9 can close the screen inside a scene before its ASL
                    // owner resumes at selector 101, without requesting a map.
                    if(!s.world->advance_scene_transition_presentation(s.sequence,s.fade,error,frontEntryFade?nullptr:&s.source_view))return false;
                    ++s.sequence;
                }else if(globals&&globals->callback_known&&globals->callback_789cc&&globals->callback_789cc!=0x2879c&&globals->callback_789cc!=0x2a0c0){
                    error="Native scene presentation callback not recovered: "+std::to_string(globals->callback_789cc);return false;
                }
            }
            s.presentation_callbacks_done=true;
            }
            if(s.gameplay_gpu_frames){
                // Main10200 already admitted the returning mode boundary.
                // Run10218 once, before53F58; retries resume after this commit.
                if(!s.gpu_effects_done){
                    if(s.world->source_texture_effect_boot()&&s.world->source_main_frame_budget()){
                        const std::uint32_t control=s.paused?1:(s.world->save_menu()?s.world->save_menu()->control_77610:0);
                        s.sequence=std::max(s.sequence,s.world->source_entry_sequence());
                        if(!s.world->step_source_texture_effects(s.sequence,control,error))return false;
                        ++s.sequence;
                    }
                    s.gpu_effects_done=true;
                }
                if(!s.gpu_audio_done){
                    if(!hostProfile.run(5,[&]{return s.renderer->complete_source_draw_sync(error);}))return false;
                    if(!s.gpu_speech_done){if(s.speech_enabled&&!s.world->publish_native_text_speech(error))return false;s.gpu_speech_done=true;}
                    if(!advanceModeAudio())return false;
                    s.gpu_audio_done=true;
                }
                bool waiting=false;if(!s.advance_tail_budget(waiting,error))return false;
                if(waiting){s.report.phase="source53F58 VBlank wait";return true;}
                if(std::getenv("HP1_SOURCE_TAIL_BUDGET_RETRY_CHECK")&&!s.gpu_tail_probe_refused&&s.tail_budget.total_frames==20){
                    s.gpu_tail_probe_refused=true;error="Intentional host refusal after actual tail budget";return false;
                }
                const auto* cpu=s.world->source_cpu_frame();
                if(!s.pad_window||!cpu||!s.pad_window->open(cpu->scene_owner,s.cpu_frames,s.gpu_input_generation,raw,error,s.gpu_input_focus_filtered))return false;
                if(std::getenv("HP1_SOURCE_PAD_WINDOW_RETRY_CHECK")&&!s.gpu_pad_probe_stage&&s.cpu_frames==25){
                    ++s.gpu_pad_probe_stage;error="Intentional host refusal after SDK pad open";return false;
                }
                if(!s.gpu_draw_done&&!hostProfile.run(7,[&]{return s.renderer->begin_source_game_frame(s.gam,*s.world,error);}))return false;
            }
            if(s.renderer->source_graphics_ordering()){if(!hostProfile.run(8,[&]{return s.world->finish_source_font_frame(*s.renderer,s.counter_presentations,s.cpu_frame_begun&&!s.gpu_no_actor_frame?&s.source_view.labels:nullptr,error);}))return false;s.sequence=std::max(s.sequence,s.world->source_font_frame()->sequence+1);}
            if(!s.gameplay_gpu_frames&&s.speech_enabled&&!s.world->publish_native_text_speech(error))return false;
            // Original mode3 completes27028/24790 before53F68 calls audio.
            // A pending actor/book phase never repeats this completed boundary.
            if(s.gameplay_gpu_frames){
                if(!s.gpu_draw_done){NativeGraphicsPacketFrame frame;OwnedNativePacketDraw draw;
                    if(!hostProfile.run(9,[&]{return s.world->snapshot_completed_source_packets(*s.renderer,frame,error);})||!hostProfile.run(10,[&]{return s.renderer->render_source_packet_candidate(frame,*s.world,draw,error);})||!hostProfile.run(11,[&]{return s.renderer->finish_source_game_frame(draw,*s.world,error);}))return false;
                    s.gpu_draw_done=true;
                }
                if(std::getenv("HP1_SOURCE_PAD_WINDOW_RETRY_CHECK")&&s.gpu_pad_probe_stage==1&&s.cpu_frames==25){
                    ++s.gpu_pad_probe_stage;error="Intentional host refusal after141C4 before SDK pad close";return false;
                }
                const auto* cpu=s.world->source_cpu_frame();
                if(!s.pad_window->close(cpu->scene_owner,s.cpu_frames,error))return false;
            }else if(!advanceModeAudio())return false;
            if(s.gameplay_gpu_frames&&s.gpu_no_actor_frame)++s.scene_no_actor_frames;
            s.counter_presented=false;s.cpu_frame_begun=false;
            if(s.gameplay_gpu_frames){s.source_visibility_done=false;s.gpu_sampled=false;s.gpu_geometry_done=false;s.gpu_windows_done=false;s.gpu_no_actor_frame=false;s.gpu_mode_input_done=false;s.gpu_pause_control_done=false;s.gpu_pause_control_stage=0;s.gpu_menu_done=false;s.gpu_menu_sound=0;s.gpu_menu={};s.gpu_save_stepped=false;s.gpu_save_sound=0;}
            s.presentation_pending=false;s.book_presented=false;s.presentation_callbacks_done=false;s.gpu_audio_done=false;s.gpu_speech_done=false;s.gpu_effects_done=false;s.gpu_tail_budget_done=false;s.gpu_draw_done=false;return true;
        };
        // Actor/listener phases have ALREADY committed. A failed book update
        // resumes only that presentation, never starts/replays a world frame.
        if(s.presentation_pending)return finishPresentation();
        if(!s.pending&&!s.cpu_frame_begun&&(s.load_phase!=Impl::LoadPhase::None||s.world->scene_transition_request())&&!(s.gameplay_gpu_frames&&s.load_phase==Impl::LoadPhase::None&&!s.world->scene_transition_fade_ready())){
            if(s.gameplay_gpu_frames){
                if(!s.gpu_loading_returned||!s.renderer->source_loading_process().native_loading_callbacks_enabled){error="GPU loading requires actual completed24790 return and source callback owner";return false;}
                // Original10230 calls the loader synchronously. These finite
                // host preparation phases share ONE caller, with the old actor
                // world frozen and no extra51D44/input/audio/game GPU frames.
                for(unsigned phase=0;phase<8;++phase){
                    if(!s.advance_transition(error))return false;
                    if(s.load_phase==Impl::LoadPhase::None){
                        std::printf("SOURCE_GPU_LOADING_RETURN phases=%u activations=%llu ordinary_tail_replayed=0 old_actor_steps_added=0\n",phase+1,static_cast<unsigned long long>(s.activations));
                        return true;
                    }
                }
                error="GPU loading exceeded the bounded source coordinator phases";return false;
            }
            // Source loading blocks: host preparation slices continue one
            // presentation, with the old region frozen until owner transfer.
            if((s.load_phase==Impl::LoadPhase::None||s.load_phase==Impl::LoadPhase::Fade)&&!hostProfile.run(3,[&]{return presentCounters();}))return false;
            const bool accepted=s.advance_transition(error);
            if(accepted&&(s.load_phase==Impl::LoadPhase::None||s.load_phase==Impl::LoadPhase::Fade))s.counter_presented=false;
            return accepted;
        }
        std::uint32_t padHeld=s.gameplay_gpu_frames&&s.cpu_frame_begun?s.frozen_pad.held:std::uint16_t(~frameRaw.buttons);
        const auto renderGeometry=[&]()->bool{
            if(s.gameplay_gpu_frames&&s.gpu_geometry_done)return true;
            bool cpuAdmission=s.renderer->source_graphics_ordering()&&s.source_view.known&&s.source_view.projection.known;
            NativeSourceRenderPhase renderPhase;
            if(cpuAdmission&&!snapshot_native_source_render_phase(*s.world,renderPhase,error))return false;
            // An unqualified bare diagnostic retains its legacy initial path.
            if(cpuAdmission&&renderPhase.bootstrap_return&&!s.world->source_hud_state())cpuAdmission=false;
            NativeGraphicsFrameScene cpuScene;if(cpuAdmission&&!s.world->snapshot_source_frame_scene(cpuScene,error))return false;
            const bool continuousCpu=cpuAdmission&&(cpuScene.scene_gate==5||cpuScene.scene_gate==2);
            // Bare diagnostic starts without a qualified menu predecessor keep
            // their earlier non-HUD path. They never acquire a late HUD boot.
            if(continuousCpu&&!s.cpu_frame_begun){if(s.world->source_hud_state()){error="Source geometry has no same-frame HUD/letterbox CPU prefix";return false;}if(!s.world->begin_source_cpu_frame(*s.renderer,s.cpu_frames+1,s.clock,error))return false;++s.cpu_frames;s.cpu_frame_begun=true;}
            // Current Windows book uses its separate presentation caller.
            // A gameplay render phase is admitted only after scene activation.
            // On refusal/retry, never replay its committed same-process RNG.
            // r607 item 225: the original render pass (1F7A8 / 21E00, A0 0x800 / 0x8800 / 0x8000 for the 35DC4 gate) runs every frame,
            // also in the session's FIRST level (new game / loaded save, activations == 0), once its source view has a projection.
            if((s.activations||(s.source_view.known&&s.source_view.projection.known))&&!s.source_visibility_done){
                s.sequence=std::max({s.sequence,s.world->actor_pools()->last_sequence+1,s.world->heap()->last_sequence+1,s.source_view.sequence+1,s.world->source_entry_sequence()});
                if(!hostProfile.run(1,[&]{return s.world->advance_source_visibility(s.sequence,s.budget_profile,s.process,s.source_view,error,s.gameplay_gpu_frames&&continuousCpu);}))return false;
                ++s.sequence;s.source_visibility_done=true;
            }
            if(s.model_capture_requested||continuousCpu){
                // Original2734C->36A60/21FE0 renders models BEFORE27354
                // particle/counter draw,then2768C/35CD0 updates actors.
                // On retry visibility/RNG stays done,not replayed.
                if(!hostProfile.run(2,[&]{return s.model_capture.begin_capture(s.gam,s.archive,*s.world,s.source_view,*s.renderer,s.frames,s.counter_presented,s.counter_presentations+(s.counter_presented?0:1),error);}))return false;
            }
            if(!hostProfile.run(3,[&]{return presentCounters();}))return false;
            if(s.model_capture_requested||continuousCpu){
                if(!hostProfile.run(4,[&]{return s.model_capture.finish_capture(*s.world,s.source_view,*s.renderer,error,s.model_capture_requested);}))return false;
                s.model_capture_requested=false;
                if(continuousCpu)s.sequence=std::max(s.sequence,s.world->source_cpu_frame()->publication_sequence+1);
            }
            if(s.gameplay_gpu_frames)s.gpu_geometry_done=true;
            return true;
        };
        const auto renderWindows=[&]()->bool{
            if(s.gameplay_gpu_frames&&s.gpu_windows_done)return true;
            //53568/52FA8 queries speech before actors. Freeze the current
            //committed audio lane before that consumer, once per presentation;
            //GPU/host-slice retries must not observe a second physical time.
            if(s.speech_enabled&&s.speech_observation_presentation!=s.counter_presentations){if(!s.world->capture_native_text_speech(error))return false;s.speech_observation_presentation=s.counter_presentations;}
            if(!hostProfile.run(13,[&]{return s.world->advance_source_window_frame(*s.renderer,s.counter_presentations,s.process,s.clock,s.cpu_frame_begun,error);}))return false;
            s.sequence=std::max(s.sequence,s.world->source_window_text_frame()->sequence+1);
            if(s.gameplay_gpu_frames){if(!s.world->append_source_story_book(*s.renderer,s.source_view,error))return false;s.sequence=std::max(s.sequence,s.world->source_cpu_frame()->book_sequence+1);}
            if(s.gameplay_gpu_frames)s.gpu_windows_done=true;
            return true;
        };
        const auto modalPrimary=[&](std::uint32_t control)->bool{
            if(!s.world->step_source_modal_primary_input(s.mode_pad_edges,control,s.process,s.frozen_pad,s.input,s.modal_primary,error))return false;
            if(std::getenv("HP1_SOURCE_MODAL_PRIMARY_RETRY_CHECK")&&!s.modal_primary_probe_refused){
                s.modal_primary_probe_refused=true;error="Intentional host refusal after modal27724";return false;
            }
            if(!s.world->finish_source_modal_camera_return(s.modal_primary,s.process,s.listener,error))return false;
            if(std::getenv("HP1_SOURCE_MODE_CAMERA_RETRY_CHECK")&&!s.modal_camera_probe_refused){
                s.modal_camera_probe_refused=true;error="Intentional host refusal after modal2772C";return false;
            }return true;
        };
        const auto applyGpuPauseControl=[&]()->bool{
            if(s.gpu_pause_control_done)return true;
            if(!s.gpu_mode_control&&!s.paused&&!s.first&&!s.quit_requested&&(s.input.auxiliary_reset_words[1]&8)){
                NativePauseGates gates;
                if(const auto* t=s.world->scene_transition_globals();t&&t->fade_known[0]&&t->fade_known[1]&&t->callback_known){gates.fade_known=true;gates.bd8=t->fade[0];gates.bdc=t->fade[1];gates.callback_789cc=t->callback_789cc;}
                if(const auto* p=s.world->progress();p&&p->primary_known[3]){gates.primary3_known=true;gates.primary3=p->primary[3];}
                gates.control_77610=s.world->save_menu()?2u:0u;gates.letterbox_789b0=s.world->letterbox_789b0();if(const auto* d=s.world->dialogue_window())gates.dialogue_7c0e8=d->active;
                const auto gate=native_pause_gate_2743c(gates);if(gate){++s.pause_blocked[gate];s.pause_held=padHeld;s.gpu_pause_control_done=true;return true;}
                if(s.gpu_pause_control_stage==0){if(s.source_audio_enabled()&&!s.play_menu_sound(1,error))return false;++s.gpu_pause_control_stage;}
                if(s.gpu_pause_control_stage==1){auto image=*s.world->progress();auto options=NativeOptionsState{};options.mode=3;options.screen_x=s.display[0];options.screen_y=s.display[1];
                    if(s.renderer->source_presentation_clock()){NativePresentationClockSnapshot tick;if(!s.renderer->sample_source_presentation_clock(tick,error))return false;options.clock_78afc=tick.counter_78afc;}
                    if(!s.audio.known&&!native_audio_options_from_primary(image,s.audio,error))return false;
                    options.gp_d14=s.world->actor_globals()->hud_panel.flags;
                    if(!native_options_open(options,image,s.audio,error))return false;
                    auto process=s.process;
                    if(!set_process_motor_words(s.budget_profile,{true,0x2b5c8,process.snapshot().process_id,s.sequence},0,0,0,process,error)||!s.world->apply_option_bytes(image,error,&options.gp_d14))return false;
                    s.process=std::move(process);++s.sequence;s.gpu_open_options=options;++s.gpu_pause_control_stage;
                }
                if(s.gpu_pause_control_stage==2){if(!s.source_game_pause(true,error))return false;++s.gpu_pause_control_stage;}
                if(s.gpu_pause_control_stage==3){if(s.speech_enabled&&!s.world->pause_native_text_speech(true,error))return false;++s.gpu_pause_control_stage;}
                s.pause=s.gpu_open_options;s.pause_calls={};s.paused=true;s.pause_resume_wait=false;s.pause_held=padHeld;
            }else if(s.gpu_mode_control==1&&s.paused&&s.pause.mode_78adc==8){
                //Confirmed Quit has published78ADC=8.24790 schedules its fade
                //after the current27028 return; it does not resume the pause.
            }else if(s.gpu_mode_control==1&&s.paused&&((s.pause.pad_78e38&8)||s.pause_resume_wait)){
                if(s.gpu_pause_control_stage==0){
                    if(s.source_audio_enabled()&&!s.play_menu_sound(1,error))return false;
                    ++s.gpu_pause_control_stage;
                }
                if(s.gpu_pause_control_stage==1){
                    const auto* cpu=s.world->source_cpu_frame();
                    if(!cpu||!s.pad_window){error="Pause release lacks its CPU/receiver owner";return false;}
                    if(!s.pause_release_qualified){if(!qualify_native_pause_release(s.gam,error))return false;s.pause_release_qualified=true;}
                    if(!s.pause_release.active||s.pause_release.ordinal!=s.cpu_frames){
                        if(s.pause_release.active&&!s.pause_release.returned){error="Pause release cannot change mode identity";return false;}
                        s.pause_release={};s.pause_release.active=true;s.pause_release.scene=cpu->scene_owner;s.pause_release.ordinal=s.cpu_frames;
                    }
                    auto& release=s.pause_release;
                    const auto poll=[&](std::uint32_t,std::uint32_t& held,std::string& why){
                        if(s.input.recording_mode_1838){why="Pause recording/playback caller remains uncomposed";return false;}
                        NativeRawPad received;std::uint64_t generation=0;
                        if(!s.pad_window->borrow(received,generation,why))return false;
                        NativeScenePadContext context;
                        if(!s.first){if(!s.world->snapshot_native_pad_context(s.process.snapshot().process_id,std::int16_t(s.frozen_pad.angle),context,why))return false;}
                        else if(!s.world->snapshot_cold_start_pad_context(s.process.snapshot().process_id,std::int16_t(s.frozen_pad.angle),context,why,true))return false;
                        NativePadWords next;if(!native_pad_poll(s.distance,s.angles,received,context.pad,next,why))return false;
                        if(!next.connected){s.input.previous=0;s.input.auxiliary_reset_known=true;s.input.auxiliary_reset_words={0,0,0};}
                        s.frozen_pad=next;held=next.held;return true;
                    };
                    const auto open=[&](std::uint64_t iteration,std::string& why){
                        if(!s.pad_window->open_modal(release.scene,release.ordinal,iteration,raw,why))return false;
                        if(std::getenv("HP1_SOURCE_PAUSE_RELEASE_RETRY_CHECK")&&!s.pause_release_probe_stage){
                            ++s.pause_release_probe_stage;why="Intentional host refusal after pause pad open";return false;
                        }return true;
                    };
                    const auto sample=[&](NativePresentationClockSnapshot& tick,std::string& why){return s.renderer->sample_source_presentation_clock(tick,why);};
                    const auto close=[&](std::uint64_t iteration,std::string& why){
                        if(!s.pad_window->close_modal(release.scene,release.ordinal,iteration,why))return false;
                        if(std::getenv("HP1_SOURCE_PAUSE_RELEASE_RETRY_CHECK")&&s.pause_release_probe_stage==1){
                            ++s.pause_release_probe_stage;why="Intentional host refusal after pause pad close";return false;
                        }return true;
                    };
                    if(!advance_native_pause_release(release,poll,open,sample,close,error))return false;
                    padHeld=s.frozen_pad.held;s.pause_resume_wait=!release.returned;
                    if(!release.returned)return true;
                    if(!s.world->apply_source_pause_resume_input(release,s.source_pause_held,s.input,s.frozen_pad,error))return false;
                    padHeld=s.frozen_pad.held;
                    ++s.gpu_pause_control_stage;
                }
                if(s.gpu_pause_control_stage==2){if(!s.source_game_pause(false,error))return false;++s.gpu_pause_control_stage;}
                if(s.gpu_pause_control_stage==3){if(s.speech_enabled&&!s.world->pause_native_text_speech(s.speech_paused,error))return false;++s.gpu_pause_control_stage;}
                s.paused=false;s.pause_resume_wait=false;
            }
            if(s.paused)s.source_pause_held=s.frozen_pad.held;
            s.pause_held=padHeld;s.gpu_pause_control_done=true;return true;
        };

        if(!s.pending&&!s.cpu_frame_begun&&s.renderer->source_graphics_ordering()&&s.world->source_hud_state()){
            if(s.gameplay_gpu_frames&&!s.gpu_sampled){
                const auto& current=s.process.snapshot();NativeCarriedFrameBudget borrow;
                borrow.process_=current.process_id;borrow.entry_=current.main_loop_entry_sequence;
                if(s.tail_budget.returned&&s.tail_budget.entry==current.main_loop_entry_sequence){
                    const auto& tail=s.tail_budget;
                    if(tail.process!=current.process_id||tail.after.budget!=current.budget||tail.after.previous_sample!=current.previous_sample||tail.after.backlog!=current.backlog){error="Mode lost carried53F58 budget";return false;}
                    borrow.source_pc_=0x53fec;borrow.sequence_=tail.sequence;borrow.control_known_=true;borrow.control_=tail.production.control_word_77610;
                }else{
                    const auto* initial=s.world->source_main_frame_budget();
                    if(!initial||!initial->returned||initial->sequence!=current.main_loop_entry_sequence||initial->process!=current.process_id||
                       initial->after.budget!=current.budget||initial->after.previous_sample!=current.previous_sample||initial->after.backlog!=current.backlog){error="Mode lacks authentic initial101B0 budget";return false;}
                    borrow.source_pc_=0x101b0;borrow.sequence_=initial->sequence;
                }
                borrow.known_=true;borrow.budget_=current.budget;borrow.previous_=current.previous_sample;borrow.backlog_=current.backlog;
                s.gpu_carried=borrow;s.gpu_sample={{true,borrow.source_pc_,borrow.process_,borrow.sequence_},true,borrow.control_known_,borrow.previous_,borrow.control_};
                s.gpu_mode_control=s.paused?1u:s.world->save_menu()?2u:0u;s.gpu_raw=frameRaw;s.gpu_input_generation=receivedGeneration;s.gpu_input_focus_filtered=focusFiltered;s.gpu_sampled=true;
            }
            if(s.gameplay_gpu_frames&&s.paused&&!s.gpu_menu.completed){
                s.gpu_menu={};s.gpu_menu.state=s.pause;s.gpu_menu.audio=s.audio;s.gpu_menu.budget_profile=&s.budget_profile;
                auto& o=s.gpu_menu.state;const auto* prior=s.world->primary_input();
                if(!prior||!prior->known||!s.input.auxiliary_reset_known){error="Paused menu needs actual previous13A64/auxiliary words";return false;}
                o.held=prior->held;o.pressed=prior->pressed;o.released=prior->released;o.pad_78e14=s.input.previous;
                o.pad_78e2c=s.input.auxiliary_reset_words[0];o.pad_78e38=s.input.auxiliary_reset_words[1];o.pad_78e34=s.input.auxiliary_reset_words[2];o.vibration_pad=vibration_pad_?1:0;
                if(s.renderer->source_presentation_clock()){NativePresentationClockSnapshot tick;if(!s.renderer->sample_source_presentation_clock(tick,error))return false;o.clock_78afc=tick.counter_78afc;}else ++o.clock_78afc;
            }

            const auto control=s.paused?1u:s.world->save_menu()?2u:0u;
            const auto* fadeGlobals=s.world->scene_transition_globals();
            const bool entryProjectionPolicy=!s.activations&&s.front_entry_fade&&fadeGlobals&&fadeGlobals->callback_known&&fadeGlobals->callback_789cc==0x2a230;
            NativeBlackFadePrefixCall fadeCall{&s.source_view,entryProjectionPolicy};
            struct PadCall {Impl* session;std::uint32_t* held;};PadCall padContext{&s,&padHeld};
            NativeMainPadPrefixCall padCall{&padContext,[](void* raw,std::string& why){auto& call=*static_cast<PadCall*>(raw);auto& state=*call.session;
                if(!state.poll_main_pad(why))return false;
                if(std::getenv("HP1_SOURCE_MAIN_PAD_PREFIX_RETRY_CHECK")&&!state.main_pad_prefix_probe_refused&&state.main_pad_prefix.ordinal==20){
                    state.main_pad_prefix_probe_refused=true;why="Intentional host refusal after early Main pad poll";return false;
                }
                *call.held=state.frozen_pad.held;
                if(state.paused){auto& menu=state.gpu_menu.state;menu.held=*call.held;menu.direction=state.frozen_pad.direction;
                    menu.pad_78e14=state.input.previous;menu.pad_78e2c=state.input.auxiliary_reset_words[0];
                    menu.pad_78e38=state.input.auxiliary_reset_words[1];menu.pad_78e34=state.input.auxiliary_reset_words[2];
                    if(!state.frozen_pad.connected)menu.pressed=menu.released=0;}
                return true;},[](void* raw)->const NativeMainPadPrefixReceipt*{return &static_cast<PadCall*>(raw)->session->main_pad_prefix;}};
            if(!hostProfile.run(0,[&]{return s.world->begin_source_cpu_frame(*s.renderer,s.cpu_frames+1,s.clock,error,&s.process,control,s.gameplay_gpu_frames,s.gameplay_gpu_frames&&s.paused?&s.gpu_menu:nullptr,nullptr,s.gameplay_gpu_frames?&fadeCall:nullptr,s.gameplay_gpu_frames?&s.gpu_carried:nullptr,s.gameplay_gpu_frames?&padCall:nullptr);}))return false;
            if(s.gameplay_gpu_frames){const auto* cpu=s.world->source_cpu_frame();s.sequence=std::max(s.sequence,cpu->black_fade_sequence+1);
                if(const auto* fade=s.world->source_black_fade_frame()){s.fade=*fade;if(cpu->black_fade_callback==0x2a230)++s.entry_ticks;else if(s.world->scene_transition_request())++s.transition_ticks;}}

            ++s.cpu_frames;s.cpu_frame_begun=true;
            s.sequence=std::max({s.sequence,s.world->source_cpu_frame()->hud_sequence+1,s.world->source_entry_sequence()});
        }
        if(s.gameplay_gpu_frames&&s.gpu_menu.completed&&!s.gpu_menu_done){
            if(!s.world->apply_source_menu_input(s.gpu_menu,s.input,s.frozen_pad,error))return false;
            padHeld=s.frozen_pad.held;
            s.pause=s.gpu_menu.state;s.pause_calls=s.gpu_menu.calls;s.pause_held=padHeld;s.display={s.pause.screen_x,s.pause.screen_y};
            if(s.audio.volume!=s.gpu_menu.audio.volume||s.audio.mode!=s.gpu_menu.audio.mode||s.audio.known!=s.gpu_menu.audio.known){s.audio=s.gpu_menu.audio;s.audio_applied=false;if(!sourceOptions)s.apply_audio();}
            s.sequence=std::max({s.sequence,s.gpu_menu.sequence+1,s.process.snapshot().last_sequence+1});s.gpu_menu_done=true;
        }
        if(s.gameplay_gpu_frames&&s.gpu_menu_done){while(s.gpu_menu_sound<s.pause_calls.calls.size()){
            const auto& call=s.pause_calls.calls[s.gpu_menu_sound];
            if(call.pc==native_menu_sound&&!s.play_menu_sound(call.a[1],error))return false;
            if(sourceOptions&&(call.pc==native_options_volume||call.pc==native_options_sound_mode)){AudioOptionsEntryReceipt receipt;const AudioOptionsEntryCall option=call.pc==native_options_volume?AudioOptionsEntryCall{call.pc,call.a[0],call.a[1],call.a[2]}:AudioOptionsEntryCall{call.pc,0,call.a[0],128};if(!s.world->enqueue_source_audio_option(option,receipt,error))return false;}
            ++s.gpu_menu_sound;
        }if(sourceOptions)s.audio_applied=true;}
        // 24790 (mode 3 check, no fade): Select + Start held (78D90 & 9) for 50 frames -> 2A2C8(1), 77600 := 2: back to the title
        // (the PC's front end), the soft reset. Paused or not, as the original's check runs every mode 3 frame.
        if(!s.gameplay_gpu_frames&&!s.pending){
            s.gpu_mode_input_done=true;
            s.reset_hold_77614=(padHeld&9)==9?s.reset_hold_77614+1:0;
            if(s.reset_hold_77614==50)s.quit_requested=true;
        }
        // 2743C: Start (78E38 & 8) opens the pause at a frame boundary (the same frame's process step is skipped).
        // NATIVE POLICY gate: a completed first frame, no story book on screen, no quit pending. Item 89: the original's gates
        // (native_pause_gate_2743c): 2834C fade-in finished (no fade callback = finished: the native start has no entry fade), no save screen (77610 == 2), no dialogue window (7C0E8), primary
        // byte 3 != 3, no letterbox (789B0); a blocked Start is ignored like the original's (counted per gate in pause_blocked).
        unsigned gate=0;
        if(!s.gameplay_gpu_frames&&!s.pending&&!s.paused&&!s.quit_requested&&!s.first&&(padHeld&8)&&!(s.pause_held&8)){
            NativePauseGates g;
            if(const auto* t=s.world->scene_transition_globals();t&&t->fade_known[0]&&t->fade_known[1]&&t->callback_known){g.fade_known=true;g.bd8=t->fade[0];g.bdc=t->fade[1];g.callback_789cc=t->callback_789cc;}
            if(const auto* p=s.world->progress();p&&p->primary_known[3]){g.primary3_known=true;g.primary3=p->primary[3];}
            g.control_77610=s.world->save_menu()?2u:0u;
            if(const auto* d=s.world->dialogue_window())g.dialogue_7c0e8=d->active;
            g.letterbox_789b0=s.world->letterbox_789b0();
            gate=native_pause_gate_2743c(g);
            if(gate)++s.pause_blocked[gate];
        }
        if(!s.gameplay_gpu_frames&&!gate&&!s.pending&&!s.paused&&!s.quit_requested&&!s.first&&!s.world->save_menu()&&(padHeld&8)&&!(s.pause_held&8)&&
           !(s.world->story_book()&&s.world->story_book()->loaded&&s.world->story_book()->presentation)){   // a book on screen
            if(!hostProfile.run(3,[&]{return presentCounters();}))return false;
            // Original274EC queues confirmation BEFORE2758C game pause.
            if(s.source_audio_enabled()&&!s.play_menu_sound(1,error))return false;
            auto image=*s.world->progress();auto options=NativeOptionsState{};options.mode=3;if(s.renderer->source_presentation_clock()){NativePresentationClockSnapshot tick;if(!s.renderer->sample_source_presentation_clock(tick,error))return false;options.clock_78afc=tick.counter_78afc;}
            options.screen_x=s.display[0];options.screen_y=s.display[1];
            if(!s.audio.known&&!native_audio_options_from_primary(image,s.audio,error))return false;
            options.gp_d14=s.world->actor_globals()->hud_panel.flags;
            if(!native_options_open(options,image,s.audio,error))return false;   // 2B520 (+ 2FF90)
            auto process=s.process;
            if(!set_process_motor_words(s.budget_profile,{true,0x2b5c8,process.snapshot().process_id,s.sequence},0,0,0,process,error)||
               !s.world->apply_option_bytes(image,error,&options.gp_d14))return false;
            s.process=process;++s.sequence;
            if(!s.source_game_pause(true,error))return false;
            if(s.speech_enabled&&!s.world->pause_native_text_speech(true,error))return false;
            s.pause=options;s.pause_calls={};s.paused=true;s.pause_resume_wait=false;s.pause_held=padHeld;
            s.report={};s.report.phase="paused";return finishMenuMode();
        }
        if(!s.pending&&s.paused&&!s.gameplay_gpu_frames){
            if(!hostProfile.run(3,[&]{return presentCounters();}))return false;
            // 27028 with 77610 == 1: 53FEC samples (control != 0, no budget catch-up), 30394 runs 2B698, the process step is skipped.
            const auto owner=s.process.snapshot().process_id;
            const ProcessBudgetFrameCall sample{{true,0x53fec,owner,s.sequence},true,true,platformSample,1};
            auto process=s.process;
            if(!produce_process_frame_budget(s.budget_profile,sample,process,error))return false;
            auto o=s.pause;auto image=*s.world->progress();auto audio=s.audio;NativeSaveMenuResult calls;
            o.gp_d14=s.world->actor_globals()->hud_panel.flags;
            o.held=padHeld;o.pressed=std::uint32_t(padHeld&~s.pause_held);o.released=std::uint32_t(s.pause_held&~padHeld);
            o.direction=padHeld&0xf0u;o.pad_78e38=o.pressed;if(s.renderer->source_presentation_clock()){NativePresentationClockSnapshot tick;if(!s.renderer->sample_source_presentation_clock(tick,error))return false;o.clock_78afc=tick.counter_78afc;}else ++o.clock_78afc;o.vibration_pad=vibration_pad_?1:0;
            if(!native_options_frame(o,image,audio,calls,error)||
               !set_process_motor_words(s.budget_profile,{true,0x2b698,owner,s.sequence+1},o.word_78e0c,std::uint32_t(o.motor),std::uint32_t(o.motor_step),process,error)||
               !s.world->apply_option_bytes(image,error,&o.gp_d14))return false;
            if(!s.play_menu_sounds(calls,error))return false;
            s.process=process;s.sequence+=2;s.pause=o;s.pause_calls=std::move(calls);s.pause_held=padHeld;
            s.display={o.screen_x,o.screen_y};
            if(audio.volume!=s.audio.volume||audio.mode!=s.audio.mode||audio.known!=s.audio.known){s.audio=audio;s.audio_applied=false;s.apply_audio();}
            if(o.mode_78adc==8)s.quit_requested=true;   // 24790: 2A2C8(1), 77600 := 2 (title); the PC reopens the front end
            // 2743C again: Start (pressed, or 2B698's Continue forcing 78E38 | 8) ends the pause once Cross is released (131CC loop).
            if(!s.quit_requested&&((o.pad_78e38&8)||s.pause_resume_wait)){
                if(!s.pause_resume_wait&&s.source_audio_enabled()&&!s.play_menu_sound(1,error))return false;
                if(padHeld&0x4000)s.pause_resume_wait=true;
                else{
                    if(!s.source_game_pause(false,error))return false;
                    if(s.speech_enabled&&!s.world->pause_native_text_speech(s.speech_paused,error))return false;   // 4C6F8
                    s.paused=false;s.pause_resume_wait=false;
                }
            }
            s.report={};s.report.phase=s.paused?"paused":"pause closed";return finishMenuMode();
        }
        if(!s.gameplay_gpu_frames)s.pause_held=padHeld;
        if(!s.pending&&s.gameplay_gpu_frames&&s.gpu_sampled&&s.gpu_mode_control==2){
            if(!s.gpu_save_stepped){
                if(!s.save_storage)s.save_storage=std::make_unique<NativeSaveFileMenuBackend>(default_native_save_path());
                //30394/318B8 precedes this mode's13A20. Consume the retained
                //source78E38 from the previous actual13A20, not raw PC edges.
                if(!s.input.auxiliary_reset_known){error="Source save requires known retained78E38";return false;}
                const auto pressed=s.input.auxiliary_reset_words[1];
                if(!s.world->begin_source_save_menu_frame(*s.renderer,pressed,*s.save_storage,error))return false;
                if(!s.world->apply_source_save_input_reset(s.input,s.frozen_pad,error))return false;
                if(!set_process_motor_words(s.budget_profile,{true,0x318b8,s.process.snapshot().process_id,s.sequence},0,0,0,s.process,error))return false;
                const auto* calls=s.world->source_save_menu_calls();if(!calls){error="GPU save lost completed menu effect receipt";return false;}
                s.save_screen=*calls;++s.save_frames;++s.sequence;s.gpu_save_stepped=true;s.save_screen_shown=s.world->save_menu()!=nullptr;
            }
            if(!s.world->append_source_save_menu_packets(*s.renderer,error))return false;
            s.sequence=std::max(s.sequence,s.world->source_cpu_frame()->save_menu_sequence+1);
            while(s.gpu_save_sound<s.save_screen.calls.size()){NativeSaveMenuResult single;single.calls.push_back(s.save_screen.calls[s.gpu_save_sound]);if(!s.play_menu_sounds(single,error))return false;++s.gpu_save_sound;}
            if(!renderGeometry()||!renderWindows()||!s.finalize_mode_pad(error))return false;
            if(s.world->save_menu()||s.process.snapshot().budget<256){
                if(s.world->save_menu()&&!modalPrimary(2))return false;
                if(!s.world->save_menu()){
                    const auto owner=s.process.snapshot().process_id;const ProcessBudgetStepCall noStep{{true,0x2764c,owner,s.sequence},true,true,0,s.world->finished()->mode};
                    const auto* tail=s.world->source_no_actor_tail();
                    if(!tail||tail->scene!=s.world->source_cpu_frame()->scene_owner||tail->ordinal!=s.cpu_frames){
                        if(begin_process_budget_step(s.budget_profile,noStep,s.process,error)!=ProcessBudgetStepResult::NoStep)return false;
                        ++s.sequence;
                    }
                    if(!s.world->finish_source_no_actor_tail(s.mode_pad_edges,s.process,s.sequence,s.listener,error))return false;
                    s.sequence=std::max(s.sequence,s.world->source_entry_sequence()+1);
                }
                s.gpu_no_actor_frame=true;s.presentation_pending=true;s.report={};s.report.phase="native GPU save menu";return finishPresentation();
            }
            //24D34 closed77610. An actually retained ready budget reaches the
            //same actor caller below,without resampling53FEC or redrawing the
            //already completed geometry/windows. No budget is manufactured.
        }
        if(!s.pending&&!s.gameplay_gpu_frames&&s.world->save_menu()){
            if(!hostProfile.run(3,[&]{return presentCounters();}))return false;
            // r607: 27028 with 75F8 == 3 and 77610 == 2: 53FEC still samples (control != 0, no budget catch-up), the process step
            // is skipped, 318B8 + 24D34 run on the newly pressed pad bits (78E38 = PS1 digital bits, the native pad's own layout).
            const auto owner=s.process.snapshot().process_id;
            const ProcessBudgetFrameCall sample{{true,0x53fec,owner,s.sequence},true,true,platformSample,s.world->save_menu()->control_77610};
            auto process=s.process;
            if(!produce_process_frame_budget(s.budget_profile,sample,process,error))return false;
            if(!s.save_storage)s.save_storage=std::make_unique<NativeSaveFileMenuBackend>(default_native_save_path());
            const std::uint16_t held=std::uint16_t(~frameRaw.buttons),pressed=std::uint16_t(held&~s.save_held);
            NativeSaveMenuResult calls;bool resume=false;
            if(!s.world->step_save_screen(pressed,*s.save_storage,calls,resume,error))return false;
            s.process=process;s.save_held=held;++s.sequence;++s.save_frames;
            if(!s.play_menu_sounds(calls,error))return false;
            s.save_screen=std::move(calls);s.save_screen_shown=s.world->save_menu()!=nullptr;
            s.report={};s.report.phase=s.save_screen_shown?"save screen":"save screen closed";return finishMenuMode();
        }
        s.save_screen_shown=false;
        if(!s.pending){
            if(!renderGeometry())return false;
            if(s.gameplay_gpu_frames&&!applyGpuPauseControl())return false;
            if(s.gameplay_gpu_frames&&s.pause_release.active&&!s.pause_release.returned){s.report.phase="source27528 pause release VBlank wait";return true;}
            if(!renderWindows())return false;
            if(s.gameplay_gpu_frames&&!s.finalize_mode_pad(error))return false;
            if(s.gameplay_gpu_frames&&s.paused){if(!modalPrimary(1))return false;s.gpu_no_actor_frame=true;s.presentation_pending=true;s.report={};s.report.phase="native GPU paused";return finishPresentation();}
            if(s.gameplay_gpu_frames&&s.world->finished()->mode!=4&&s.process.snapshot().budget<256){
                const auto owner=s.process.snapshot().process_id;const ProcessBudgetStepCall noStep{{true,0x2764c,owner,s.sequence},true,true,0,s.world->finished()->mode};
                const auto* tail=s.world->source_no_actor_tail();
                if(!tail||tail->scene!=s.world->source_cpu_frame()->scene_owner||tail->ordinal!=s.cpu_frames){
                    if(begin_process_budget_step(s.budget_profile,noStep,s.process,error)!=ProcessBudgetStepResult::NoStep)return false;
                    ++s.sequence;
                }
                if(!s.world->finish_source_no_actor_tail(s.mode_pad_edges,s.process,s.sequence,s.listener,error))return false;
                s.sequence=std::max(s.sequence,s.world->source_entry_sequence()+1);
                s.gpu_no_actor_frame=true;s.presentation_pending=true;s.report={};s.report.phase="native GPU genuine NoStep audio/camera returned";return finishPresentation();
            }
            const auto owner=s.process.snapshot().process_id,ordinal=s.clock.visited?s.clock.last_quantum+1:0;
            NativePrimaryInputSample held{true,true,owner,s.input.lifetime,ordinal,0,0};s.frame_pad_polled=false;
            if(s.gameplay_gpu_frames){
                if(!s.main_pad_prefix.returned||s.main_pad_prefix.ordinal!=s.cpu_frames){error="Actor input lacks actual early10720 poll";return false;}
                held.pad_known=true;held.pad=s.frozen_pad;held.held=s.frozen_pad.held;s.frame_pad_polled=true;
            }else if(s.first&&s.last_pad_polled){held.pad_known=true;held.pad=s.frozen_pad;held.held=s.frozen_pad.held;s.frame_pad_polled=true;}
            else if(s.first&&s.cold_start_pad){
                // r607 item 136 NATIVE POLICY: the original's pad words still hold the front end's last poll (unported); this first
                // frame polls the live pad with the camera yaw of the current C6 pose. No camera -> pad stays unknown (as before).
                NativeScenePadContext context;std::string why;
                if(s.world->snapshot_cold_start_pad_context(owner,0,context,why)&&native_pad_poll(s.distance,s.angles,frameRaw,context.pad,s.frozen_pad,why)){
                    held.pad_known=true;held.pad=s.frozen_pad;held.held=s.frozen_pad.held;s.frame_pad_polled=true;
                    std::printf("COLD_START_PAD polled camera_yaw=%u\n",unsigned(context.pad.camera_yaw));
                } else std::printf("COLD_START_PAD refused: %s\n",why.c_str());
            }
            if(!s.first&&!s.gameplay_gpu_frames){
                NativeScenePadContext context;
                if(!s.world->snapshot_native_pad_context(owner,std::int16_t(s.last_pad.angle),context,error)||
                   !native_pad_poll(s.distance,s.angles,frameRaw,context.pad,s.frozen_pad,error))return false;
                held.pad_known=true;held.pad=s.frozen_pad;held.held=s.frozen_pad.held;s.frame_pad_polled=true;
            }
            const ProcessBudgetFrameCall sample=s.gameplay_gpu_frames?s.gpu_sample:ProcessBudgetFrameCall{{true,0x53fec,owner,s.sequence},true,true,platformSample,0};
            const ProcessBudgetStepCall step{{true,0x2764c,owner,s.sequence+1},true,true,0,s.world->finished()->mode};
            const NativeActorFramePrefixCall prefix{true,true,0x35cd0,0,s.world->actor_pools()->generation,s.sequence+2,owner,ordinal};
            if(s.first){
                auto process=s.process;
                if((!s.gameplay_gpu_frames&&!produce_process_frame_budget(s.budget_profile,sample,process,error))||
                   begin_process_budget_step(s.budget_profile,step,process,error)!=ProcessBudgetStepResult::Ready||
                   !s.world->begin_primary_actor_step(prefix,process,s.clock,held,s.input,error))return false;
                s.process=process;
            }else if(!s.world->begin_next_native_frame(s.budget_profile,sample,step,prefix,s.process,s.clock,held,s.input,s.listener,error,s.gameplay_gpu_frames))return false;
            if(!begin_native_world_labels(s.source_view.labels,owner,s.frames)){error="New native label frame admission differs";return false;}
            s.sequence+=3;s.pending=true;s.report={};
        }
        if(!s.source_view.labels.frame_open||s.source_view.labels.owner!=s.process.snapshot().process_id||s.source_view.labels.building_update!=s.frames){error="Pending label frame owner/update differs";return false;}
        for(unsigned batch=0;batch<64;++batch){
            // A failed quantum has not replayed already committed actors. The
            // caller may resume this exact phase with the same frozen sample.
            if(s.world->actor_frame_prefix()->next_source_pc==0x27684){
                const auto owner=s.process.snapshot().process_id,ordinal=s.clock.last_quantum+1;
                if(continue_process_budget_step(s.budget_profile,{true,0x276d8,owner,s.sequence},s.process,error)!=ProcessBudgetStepResult::Ready)return false;
                const NativeActorFramePrefixCall prefix{true,true,0x35cd0,0,s.world->actor_pools()->generation,s.sequence+1,owner,ordinal};
                NativePrimaryInputSample held{true,true,owner,s.input.lifetime,ordinal,s.frozen_pad.held,0};held.pad_known=true;held.pad=s.frozen_pad;
                if(!s.world->begin_primary_actor_step(prefix,s.process,s.clock,held,s.input,error))return false;
                s.sequence+=2;
            }
            NativeWorldFrameReport part;
            const bool done=hostProfile.run(12,[&]{return drain_native_world_frame(s.gam,*s.world,s.budget_profile,s.process,s.listener,true,0,s.host_actor_budget,s.sequence,part,error,&s.source_view);});
            s.asl_resumes+=part.asl_resumes;
            s.report.asl_resumes+=part.asl_resumes;
            s.report.actors+=part.actors;s.report.operations+=part.operations;s.report.special_actors+=part.special_actors;s.report.deletions+=part.deletions;
            s.report.phase=part.phase;s.report.source_pc=part.source_pc;s.report.completed=done;
            if(done){
                if(!finish_native_world_labels(s.source_view.labels,s.process.snapshot().process_id,s.frames)){error="Completed label publication frame differs";return false;}
                s.pending=false;s.first=false;s.source_visibility_done=false;s.last_pad=s.frozen_pad;s.last_pad_polled=s.frame_pad_polled;s.cold_start_pad=false;
                ++s.frames;++s.scene_frames;
                if(s.gameplay_gpu_frames&&s.world->scene_transition_request()&&s.world->scene_transition_fade_ready()){
                    //24790 returns1 after the completed BD8 check. Original
                    //10200 branches to10230: NO53F58/1150C/141C4 on this frame.
                    std::printf("SOURCE_GPU_LOAD_COORDINATOR cpu=%llu actors_completed=1 BD8=1 skip_53F58_1150C_141C4=1\n",static_cast<unsigned long long>(s.cpu_frames));
                    s.gpu_loading_returned=true;
                    s.counter_presented=false;s.cpu_frame_begun=false;s.gpu_sampled=false;s.gpu_geometry_done=false;s.gpu_windows_done=false;s.gpu_no_actor_frame=false;
                    s.gpu_mode_input_done=false;s.gpu_pause_control_done=false;s.gpu_pause_control_stage=0;s.gpu_menu_done=false;s.gpu_menu_sound=0;s.gpu_menu={};s.gpu_save_stepped=false;s.gpu_save_sound=0;
                    s.presentation_pending=false;s.book_presented=false;s.presentation_callbacks_done=false;s.gpu_audio_done=false;s.gpu_speech_done=false;s.gpu_effects_done=false;s.gpu_tail_budget_done=false;return true;
                }
                s.presentation_pending=true;return finishPresentation();
            }
            if(part.source_pc!=0x27684||part.phase!="batch loop")return false;
        }
        error="Native world still pending after host work budget; current phase retained";return false;
    }catch(const std::exception& e){error=e.what();return false;}
}
}

namespace hp1native {
bool NativePcSession::advance_source_room_audio(NativeAudioRoomBankRuntimeReceipt& out,std::string& error){
    if(!impl_||front_||impl_->pending||impl_->presentation_pending||impl_->load_phase!=Impl::LoadPhase::None||
       !impl_->world||!impl_->source_audio_enabled()||!impl_->source_view.known){
        error="Room audio probe requires current gameplay owner at a closed mode boundary";return false;
    }
    if(!impl_->world->advance_source_room_bank(impl_->source_view,out,error))return false;
    const bool sourceOptions=impl_->gameplay_gpu_frames&&impl_->source_audio_enabled();
    const float volume=sourceOptions?1.0f:impl_->audio.known?std::min(1.0f,float(impl_->audio.volume[0])/128.0f):1.0f;
    return impl_->world->advance_source_main_audio(volume,!sourceOptions&&impl_->audio.known&&impl_->audio.mode==0,impl_->speech_paused,error,&impl_->process);
}
}
