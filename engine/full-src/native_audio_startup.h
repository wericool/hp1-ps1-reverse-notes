#include "audio_menu_bank.h"
#include "audio_engine_shutdown.h"
#include "audio_disc_read.h"
#include "audio_stream_refill.h"
#include "audio_stream_progress.h"
#include "audio_stream_dispatch.h"
#include "audio_frame_schedule.h"
#include "audio_reverb_mode.h"
#include "native-sound-descriptor.h"
#include "native-front-end-sound.h"
#include <tuple>
#include "native-sound-bank-selection.h"
#include "audio_reverb_mask.h"
#include "audio_key_command.h"
#include "audio_attribute_lowering.h"
#include "audio_bank_physical.h"
#include "audio_bank_active_gain.h"
#include "audio_bank_active_rate.h"
#include "audio_bank_channel_launch.h"
#include "audio_manager_child_return.h"
#include "audio_kind1_cold_dispatch.h"
#include "audio_frame_prefix.h"
#include "audio_sdk_seed.h"
#include "audio_manager_dispatch.h"
#include "audio_bank_request.h"
#pragma once
#include "native_audio_output.h"
#include "scene_audio_control.h"
#include "audio_service_tail.h"
#include "audio_streaming_services.h"
#include "audio_resource_manager.h"
#include "audio_kind1_voice.h"
#include "audio_irq_clock.h"
#include "audio_bank_load_prefix.h"
#include "audio_bank_group.h"
#include "audio_manager_queue.h"
#include <memory>
namespace hp1native {
struct NativeAudioRoomBankRuntimeReceipt;
class OwnedProcessFrameBudget;class NativeRuntimeGainProfile;}

namespace hp1native {
class OwnedProcessFrameBudget;
class OwnedSelectedWadStream;
struct NativeSourceClockSnapshot {
    bool known=false,irq9_bound=false;
    unsigned physical_index=0;
    std::uint64_t pcm_loop_frames=0,frames_per_source_chunk=0,observed_source_chunks=0;
    NativeAudioVoiceId native_voice;
    NativeAudioSnapshot native;
    NativeAudioDeviceSnapshot device;
};
struct NativeSourceIRQProgress {
    bool bound=false;
    std::uint64_t delivered=0,consumed_voice_events=0,pending_voice_events=0;
    std::uint32_t position=0,counter=0;
    AudioIRQClockEventResult last_event;
};
struct NativeAudioCommandState {
    bool known=false,initial_idle_keyoff_admitted=false;
    std::uint64_t generation=0,native_owner=0;
    std::uint32_t reset_last_source_address=0;
    AudioKeyCommandControls controls;
    AudioReverbMaskPair reverb_mask;
    std::uint32_t mask_init_last_source_address=0;
    AudioKeyCommandPlan initial_keyoff;
};
struct NativeAudioFlushWrite {std::uint32_t pc=0,coordinate=0,value=0;unsigned width=0;bool native_control=false;};
struct NativeAudioFrameFlushReceipt {
    bool known=false,returned=false,native_keyon_admitted=false;
    std::uint64_t generation=0,sequence=0,frame_sequence=0;
    std::uint32_t engine_coordinate=0,keyon_mask=0,reverb_mask=0,raw_return=0;
    unsigned active_nodes=0,envelope_queries_skipped=0;
    AudioTransferCompletionResult pump;
    std::vector<NativeAudioFlushWrite> writes;
};
struct NativeAudioActiveEnvelopeQuery {
    std::uint32_t physical_coordinate=0,physical_index=0,previous_value=0;
    std::uint32_t control_offset=0,raw_return=0;
    std::uint16_t observed_level=0;
    std::uint64_t native_samples=0,envelope_frames=0;
    bool source_sentinel_skipped=false,native_observed=false,native_stream_completed=false;
};
struct NativeAudioActiveEnvelopePlan {
    bool known=false;
    std::uint64_t generation=0,source_sequence=0;
    std::vector<NativeAudioActiveEnvelopeQuery> queries;
};
struct NativeAudioRepeatedFrameReceipt {
    bool known=false,returned=false;
    std::uint64_t ordinal=0;
    AudioFramePrefixReceipt prefix;
    NativeAudioActiveEnvelopePlan envelopes;
    NativeAudioFrameFlushReceipt flush;
};
struct NativeSceneAudioControlReceipt {
    bool known=false,returned=false;
    std::uint64_t generation=0,sequence=0;
    SceneAudioManagerPreimage before;
    SceneAudioControlEffect effect;
    std::vector<NativeAudioFlushWrite> writes;
};
class NativeDistance12CProfile;
struct SourceAudioListener;
struct NativeMainAudioOptionsReceipt {
    bool known=false;
    std::uint64_t device=0,last_sequence=0;
    std::array<std::uint8_t,3> raw_options{}; // Actual primary52/53/54.
    std::array<AudioOptionsEntryCall,4> arguments{};
    std::array<AudioOptionsEntryReceipt,4> calls{};
};
struct NativeAudioStartupSnapshot {
    NativeMainAudioOptionsReceipt main_options;
    //Canonical7C89C request image: only proved current runtime writes known.
    AudioEngineRegion runtime_request;
    bool known=false;
    // Explicit modern idle policy, not a reconstruction of unwritten chip reads.
    bool native_idle_read_policy=false,source_tail_controls_rendered=false;
    std::uint64_t generation=0;
    // Historical initialization receipt. Live device state is in clock snapshot.
    NativeAudioDeviceSnapshot device;
    std::array<AudioVoiceReadObservations,24> voices{};
    std::array<std::uint8_t,16> initial_sample{};
    AudioSdkSeedReceipt sdk_seed;
    NativeAudioCommandState key_commands;
    AudioServiceTailSnapshot tail;
    NativeSceneAudioControlReceipt last_scene_audio_control;
    AudioStreamingServicesSnapshot services;
    AudioBankHeadersSnapshot headers;
    AudioResourceManagerSnapshot first_manager;
    bool native_copy_control_policy=false;
    AudioKind1PrefixSnapshot kind1;
    AudioGeneratedStreamSnapshot generated;
    AudioSampleBackendSnapshot sample_backend;
    AudioKind1VoiceSnapshot kind1_voice;
    AudioStreamQueueSnapshot queue;
    AudioResourceManagerSnapshot second_manager,third_manager;
    AudioCallerReturnSnapshot caller_return;
    AudioBankLoadPrefixSnapshot bank_prefix;
    AudioBankUploadEntrySnapshot first_bank_upload;
    AudioBankUploadEntrySnapshot second_bank_upload;
    bool bank_sample_borrows_expired=false;
    AudioBankGroupSnapshot bank_group;
    AudioManagerQueueReceipt manager_queue_event;
    AudioBankRequestReceipt bank_request;
    AudioManagerDispatchReceipt manager_dispatch;
    AudioBankPhysicalReceipt bank_physical;
    AudioBankActiveGainReceipt bank_gain;
    AudioBankActiveRateReceipt bank_rate;
    AudioBankChannelLaunchReceipt bank_launch;
    AudioManagerChildReturnReceipt manager_child_return;
    std::array<AudioKind1ColdDispatchReceipt,2> cold_stream_dispatch{};
    AudioFramePrefixReceipt frame_prefix;
    NativeAudioFrameFlushReceipt frame_flush; // retained first-keyon receipt
    std::uint64_t repeated_frames_completed=0;
    bool native_bank_released=false;
    NativeAudioRepeatedFrameReceipt last_repeated_frame;
    std::uint64_t selected_wad_bytes=0,selected_wad_fnv1a=0;
};
// Read-only current-owner preflight at the pending47D78 boundary, not a
// source call/SDK commit. The original frame remains pending after this query.
struct NativeFrameAttributePlan {
    bool known=false,sdk_executed=false;
    std::uint64_t generation=0,frame_sequence=0;
    std::uint32_t engine_coordinate=0;
    std::vector<AudioAttributeLoweringResult> nodes;
};
// Actual owned Windows submission plus source-facing preparation metadata.
// Requested gains/rate are policy values; native contains real backend readback.
struct NativePreparedClockVoiceSnapshot {
    bool prepared=false,source_keyon_consumed=false;
    std::uint64_t generation=0,frame_sequence=0;
    std::uint32_t physical_coordinate=0,physical_index=0,start_byte_address=0,loop_byte_address=0;
    std::uint16_t raw_pitch=0,adsr1=0,adsr2=0;
    unsigned first_source_chunk=0;
    NativeSourceClockSnapshot clock;
    NativeAudioProcessingSnapshot processing;
};
struct NativePreparedBankReverbSnapshot {
    bool prepared=false,source_writes_enabled=false;
    std::uint32_t mode=0,workspace=0,voice_mask=0;
    std::array<std::uint16_t,2> depth{};
    std::array<std::uint16_t,32> preset{};
    NativeReverbSnapshot native;
};
struct NativePreparedBankVoiceSnapshot {
    bool prepared=false,adsr_pending=true,reverb_pending=true,source_keyon_consumed=false;
    std::uint64_t generation=0,frame_sequence=0,pcm_frames=0,pcm_fnv1a=0;
    std::uint32_t physical_coordinate=0,physical_index=0,bank=0,sample_index=0;
    std::uint32_t start_byte_address=0,loop_byte_address=0,nominal_pcm_rate=0;
    std::uint16_t raw_pitch=0,adsr1=0,adsr2=0;
    std::array<float,2> requested_gains{};
    float requested_frequency_ratio=1;
    NativeAudioVoiceId native_voice;
    NativeAudioSnapshot native;
    NativeAudioDeviceSnapshot device;
    NativeAudioProcessingSnapshot processing;
    NativePreparedBankReverbSnapshot reverb;
};
// Main-thread owned Windows device and recovered fresh constructor state.
// No borrowed external backend and no fixture-provided platform admission flags.
// Initial controls are software source-facing state; no MMIO/guest CPU exists.
// Later voice/mixer/stream operations must consume the requested source controls.
class OwnedDpsxLoadPrefix;
class OwnedDpsxGroupPending;
struct NativeSceneGroupBindingReceipt {
    bool known=false,changed=false;
    std::uint64_t generation=0,sequence=0;
    std::uint32_t header=0,count=0,denominator=0,quotient=0,secondary=0,primary=0;
};
struct NativeAudioColdResetSnapshot {
    bool known=false,returned=false,native_fresh_engine_policy=false;
    std::uint64_t generation=0,sequence=0,native_owner=0;
    std::uint32_t caller=0,source_return=0;
    std::array<AudioEngineRegion,3> cleared;
    std::array<std::uint32_t,3> clear_callers{};
    std::vector<NativeAudioFlushWrite> writes;
};
struct NativeAudioShutdownReceipt {
    bool returned=false;
    AudioEngineShutdownPlan source;
    std::array<NativeAudioGraphRetirement,3> graphs;
    std::uint64_t source_frames=0,source_tick=0,delivered_IRQ=0;
    std::array<AudioEngineShutdownWrite,2> main_callbacks;
};
struct NativeSceneStreamGlobals {
    bool known=false;
    std::uint64_t generation=0,last_sequence=0,native_owner=0;
    std::uint32_t auxiliary=0,directory=0,auxiliary_writer=0,directory_writer=0;
};
class OwnedTropLoad;
class OwnedSceneFinish;
struct NativeSceneEndReceipt {
    bool known=false,native_file_position_policy=false,original_cd_cursor_proven=false,end_payload_read=false;
    std::uint64_t generation=0,sequence=0,file_position=0;
    std::uint32_t aligned_position=0,auxiliary_updates=0,directory_updates=0;
    std::uint32_t callee_return=0,caller_return=0,source_local_store=0,next_source_address=0;
    std::uint16_t termination_word=0;
    std::vector<NativeAudioFlushWrite> writes;
};
// Detached, owned bytes from the current scene's original speech descriptor.
// Metadata is provenance, NOT a playback token or proof of codec/channel flags.
// 3684C + 4D0EC for one manager-2 actor group this frame: volume pair +14 / +18 (signed, 0..127; the sign is the original's
// rear phase inversion) from listener distance (near B0, far B4) and the 4CF7C angle.
struct NativeEffectsSnapshot{
    bool output=false,failed=false;
    std::uint64_t starts=0,stops=0,restarts=0,ends=0,skipped=0,loops=0,routings=0,attenuated=0,menu=0;unsigned live=0;
    std::string refusal,last_skip;
};
struct NativeStreamGain {
    std::uint32_t group=0;
    std::int32_t left=127,right=127;
    std::uint32_t volume=128;   // latest published 99 / E1 request volume of the group (0..128)
};
// NATIVE BACKEND (r607 items 76 / 77): the scene's streamed bank-4 voices on the third manager (78880, Music Volume).
// sample / playing / ... describe the stereo music voice; streams / mono_* the mono (actor ambient) streams.
struct NativeMusicSnapshot {
    bool output=false,playing=false,finished=false,paused=false,looping=false,mono=false,failed=false;
    std::int32_t sample=-1;          // bank-4 sample whose voice this is (kept after a natural end while the member stays active)
    std::uint32_t rate=0;
    std::uint64_t frames=0,samples_played=0,starts=0,completions=0;
    float volume=0;
    std::int32_t left=0,right=0;     // the music voice's current L / R routing (x127)
    unsigned streams=0,mono_streams=0,mono_playing=0;
    std::int32_t mono_sample=-1,mono_left=0,mono_right=0;bool mono_looping=false;
    std::string refusal;
};
struct NativeSpeechAsset {
    bool known=false;
    std::uint32_t index=0,count=0,begin=0,nominal_rate=0,channels=0;
    std::uint16_t descriptor_flags=0;
    std::uint64_t output_owner=0,context_generation=0,archive_generation=0;
    std::uint64_t archive_bytes=0,archive_fnv1a=0;
    std::array<std::uint8_t,16> descriptor{};
    std::vector<std::uint8_t> encoded;
};
class NativeSceneSoundGroupPlan {
    friend class NativeAudioStartupContext;
    unsigned manager_index_=2; // selected live owner; never a separate audio manager
    AudioBankRequestReceipt bank_request_;
    OwnedAudioResourceManager manager_;
    OwnedAudioBankGroup group_;
    OwnedAudioStreamingServices services_;
    AudioKind1StreamBindReceipt binding_;
    AudioManagerQueueReceipt last_command_;
    AudioSoundParameterReceipt parameters_;
    AudioSoundStartReceipt start_;
    AudioSoundAdmissionReceipt admission_;
    AudioSoundEarlyReceipt early_;
    bool indexed_request_complete_=false;
    std::uint32_t indexed_request_return_=0;
    AudioGroupChannelSelection channel_;
    std::uint32_t member_=0;
    NativeSoundDescriptorSelection descriptor_;
    AudioStreamOpenPrefix stream_open_;
    std::uint32_t service_=0;
    std::shared_ptr<const std::vector<std::uint8_t>> image_;
    std::uint64_t image_generation_=0;
    bool native_wad_mode_configured_=false;
    std::uint8_t native_read_mode_=0;

    const void* owner_=nullptr;
    std::uint64_t expected_sequence_=0;
    bool committed_=false;
    AudioEngineRegion tail_engine_preimage_; // canonical live engine (tail) this plan was built on
public:
    unsigned manager_index()const noexcept{return manager_index_;}
    const AudioBankRequestReceipt& bank_request()const noexcept{return bank_request_;}
    bool committed()const noexcept{return committed_;}
    const AudioResourceManagerSnapshot& manager()const noexcept{return manager_.snapshot();}
    const AudioBankGroupSnapshot& group()const noexcept{return group_.snapshot();}
    const AudioStreamingServicesSnapshot& services()const noexcept{return services_.snapshot();}
    const AudioKind1StreamBindReceipt& binding()const noexcept{return binding_;}
    const AudioManagerQueueReceipt& last_command()const noexcept{return last_command_;}
    const AudioSoundParameterReceipt& parameters()const noexcept{return parameters_;}
    const AudioSoundStartReceipt& start()const noexcept{return start_;}
    const AudioSoundAdmissionReceipt& admission()const noexcept{return admission_;}
    const AudioSoundEarlyReceipt& early()const noexcept{return early_;}
    bool indexed_request_complete()const noexcept{return indexed_request_complete_;}
    std::uint32_t indexed_request_return()const noexcept{return indexed_request_return_;}
    const AudioGroupChannelSelection& channel()const noexcept{return channel_;}
    std::uint32_t member_coordinate()const noexcept{return member_;}
    const NativeSoundDescriptorSelection& descriptor()const noexcept{return descriptor_;}
    const AudioStreamOpenPrefix& stream_open()const noexcept{return stream_open_;}
    std::uint32_t service_coordinate()const noexcept{return service_;}
    bool native_wad_mode_configured()const noexcept{return native_wad_mode_configured_;}
    std::uint8_t native_read_mode()const noexcept{return native_read_mode_;}
    bool owned()const noexcept{return owner_!=nullptr;}
};
// Fully staged live-audio replacement for one completed scene sound plan. Built by
// prepare_scene_sound_commit (all fallible work); published by a noexcept swap.
class NativeSceneSoundCommit {
    friend class NativeAudioStartupContext;
    struct Data;
    std::shared_ptr<Data> data_;
public:
    bool ready()const noexcept{return data_!=nullptr;}
};
// Private whole49B78 continuation + existing typed queue/SDK backend. No publication API:
// pending transfer/event and source producer ownership must be qualified before world commit.
struct NativeSourceAudioSampleCopySnapshot {
 std::uint32_t target=0,source=0,length=0,address_return=0,size_return=0,copied_bytes=0;
 std::uint64_t event_identity=0,sequence=0;
};
class NativeStreamDispatchPlan {
 friend class NativeAudioStartupContext;
 const void* owner_=nullptr;std::uint64_t generation_=0,owner_device_=0,expected_manager_=0,expected_services_=0,expected_tail_=0,expected_queue_=0;
 OwnedAudioResourceManager manager_;OwnedAudioStreamingServices services_;AudioEngineRegion physical_,physical_before_;
 OwnedAudioStreamDispatch dispatch_;OwnedAudioStreamStart start_;
 OwnedAudioDiscQueue disc_;OwnedAudioDiscFile file_;OwnedAudioStreamRead read_;OwnedNativeAudioDiscRead native_read_;
 OwnedAudioStreamQueue sample_;
 OwnedAudioStreamActivation activation_;OwnedAudioStreamRefill refill_;OwnedAudioSampleBackend backend_;
 OwnedAudioSampleSource source_;OwnedAudioSampleTransfer transfer_;OwnedAudioTransferServices transfer_services_;
 std::vector<NativeSourceAudioSampleCopySnapshot> sample_copies_;
 bool frame_bound_=false;std::uint64_t frame_sequence_floor_=0; // owner ledger, never a source/game clock
public:bool owned()const noexcept{return owner_!=nullptr;}
 const AudioStreamDispatchSnapshot& dispatch()const noexcept{return dispatch_.snapshot();}
 const AudioResourceManagerSnapshot& manager()const noexcept{return manager_.snapshot();}
 const AudioStreamStartSnapshot& start()const noexcept{return start_.snapshot();}
 const AudioStreamReadSnapshot& read()const noexcept{return read_.snapshot();}
 const NativeAudioDiscReadSnapshot& native_read()const noexcept{return native_read_.snapshot();}
 const AudioDiscQueueSnapshot& disc()const noexcept{return disc_.snapshot();}
 const AudioStreamingServicesSnapshot& services()const noexcept{return services_.snapshot();}
 const AudioStreamActivationSnapshot& activation()const noexcept{return activation_.snapshot();}
 const AudioStreamRefillSnapshot& refill()const noexcept{return refill_.snapshot();}
};
enum class NativeSourceAudioFramePhase {Disc,Managers,StreamStart,StreamHandler,BankChild,FlushPending,Returned,StreamRead,StreamActivation,Entry};
struct NativeSourceAudioFrameSnapshot {
 bool known=false;NativeSourceAudioFramePhase phase=NativeSourceAudioFramePhase::Disc;
 std::uint64_t last_sequence=0;
 std::uint32_t tick=0,manager=0,next_source_address=0;
 unsigned callbacks=0;std::array<unsigned,3> manager_callbacks{};
 std::vector<unsigned> callback_order;
};
struct NativeSourceAudioFlushSnapshot {
 bool known=false,has_keyoff=false,has_keyon=false,has_reverb_attributes=false,has_reverb_mask=false;
 bool execution_pending=true;
 std::uint64_t frame_sequence=0;
 NativeFrameAttributePlan attributes;
 AudioTransferCompletionResult pump;
 AudioKeyCommandPlan keyoff,keyon;AudioReverbMaskPlan reverb_mask;
 AudioReverbWorkspacePlan workspace;AudioReverbModePlan reverb_attributes;
 std::vector<std::uint32_t> envelope_queries;
};
class NativeSourceAudioFlushPlan {
 friend class NativeAudioStartupContext;
 const void* owner_=nullptr;std::uint64_t generation_=0,device_=0;
 AudioEngineRegion engine_before_,physical_before_;
 NativeSourceAudioFlushSnapshot state_;
public:const NativeSourceAudioFlushSnapshot& snapshot()const noexcept{return state_;}
};
struct NativeSourceAudioOutputVoice {
 bool clock=false,stream=false,copied_prefix_matches=false,loop_history_matches=false,loop_history_streamed=false,bank_toggle_detached=false,source_keyoff_consumed=false;
 std::uint32_t logical_member=0;
 std::uint32_t stream_member=0,stream_service=0,encoded_asset_bytes=0,ready_sample_bytes=0,stream_channel=0,stream_channels=0;
 std::uint64_t copied_prefix_frames=0,loop_begin_frames=0;
 NativePreparedBankVoiceSnapshot prepared;
};
struct NativeSourceAudioOutputSnapshot {
 bool prepared=false,execution_pending=true;
 std::uint64_t generation=0,frame_sequence=0,observed_control_passes=0;
 std::uint32_t keyon_mask=0,pending_mask=0;
 unsigned first_clock_chunk=0;
 std::vector<NativeSourceAudioOutputVoice> voices,release_tails,keyon_replacements;
 std::uint64_t completed_release_tails=0,replaced_release_tails=0;
 std::uint64_t restarted_bank_voices=0;
 NativeAudioDeviceSnapshot device;
 NativePreparedBankReverbSnapshot reverb;
};
struct NativeSourceAudioRuntimeSnapshot {
 bool active=false,engine_aliases_coherent=false,disc_read_active=false;
 std::uint64_t last_sequence=0,published_frames=0,disc_generation=0,sample_generation=0,disc_start_sequence=0,read_start_sequence=0;
 std::uint32_t tick=0,irq_position=0,irq_counter=0;
 std::array<std::uint32_t,3> manager_delays{},manager_volumes{};std::uint32_t sound_mode=0;
 std::array<bool,3> manager_volume_known{};bool sound_mode_known=false;
 std::size_t retained_files=0;
 NativeAudioVoiceId clock_voice;
};
struct NativeSourceAudioDiscEventSnapshot {
 bool known=false,active=false;std::uint64_t sequence=0,active_start_sequence=0,disc_generation=0;
 unsigned manager=0;std::uint32_t service=0,slot=0,identity=0,sectors_before=0,sectors_after=0,bytes_copied=0,tick=0,irq_counter=0;
};
// One private canonical source world. No publication/next-frame shortcut API:
// source47D78 flush, output ownership and live sample lifetimes remain explicit.
class NativeSourceAudioFramePlan {
 friend class NativeAudioStartupContext;
 const void* owner_=nullptr;std::uint64_t generation_=0,device_=0;
 std::array<std::uint64_t,3> expected_managers_{};
 std::array<std::size_t,3> manager_journal_begin_{};
 std::uint64_t expected_tail_=0,expected_services_=0,expected_sample_=0,expected_backend_=0,expected_voice_=0,expected_prefix_=0,expected_irq_=0,expected_arena_=0,expected_transfer_=0;
 AudioEngineRegion physical_before_;
 std::array<OwnedAudioResourceManager,3> managers_;
 OwnedAudioServiceTail tail_;OwnedAudioStreamingServices services_;OwnedAudioKind1Voice voice_;
 OwnedAudioKind1Prefix prefix_;OwnedAudioKind1IRQ irq_;OwnedAudioStreamQueue sample_;OwnedAudioSampleBackend backend_;
 OwnedAudioAddressArena arena_;OwnedAudioTransferServices transfer_services_;
 OwnedAudioSampleSource sample_source_;OwnedAudioSampleTransfer sample_transfer_;
 std::vector<NativeSourceAudioSampleCopySnapshot> sample_copies_;
 OwnedAudioDiscQueue disc_;std::vector<OwnedAudioDiscFile> files_;OwnedNativeAudioDiscRead native_read_;
 OwnedAudioFrameTick tick_;OwnedAudioManagerSchedule schedule_;NativeStreamDispatchPlan stream_;
 OwnedAudioBankGroup bank_group_;NativeSourceAudioFrameSnapshot state_;
 NativeAudioCommandState commands_;NativeAudioFrameFlushReceipt flush_;NativeAudioActiveEnvelopePlan flush_envelopes_;
 AudioStreamReadSnapshot last_read_;AudioStreamDispatchSnapshot last_read_parent_;AudioStreamActivationSnapshot last_activation_;
 std::vector<AudioBankCompletionEvent> bank_completions_;
 std::vector<AudioBankToggleDetach> bank_toggle_detached_;
 std::vector<AudioKind1StreamCompletionReceipt> stream_completions_;
public:bool owned()const noexcept{return owner_!=nullptr;}
 const NativeSourceAudioFrameSnapshot& snapshot()const noexcept{return state_;}
 const AudioResourceManagerSnapshot& manager(unsigned i)const{return managers_.at(i).snapshot();}
 const AudioStreamingServicesSnapshot& services()const noexcept{return services_.snapshot();}
 const NativeAudioFrameFlushReceipt& flush()const noexcept{return flush_;}
 const NativeAudioActiveEnvelopePlan& flush_envelopes()const noexcept{return flush_envelopes_;}
 const std::vector<AudioKind1StreamCompletionReceipt>& stream_completions()const noexcept{return stream_completions_;}
 const std::vector<AudioBankCompletionEvent>& bank_completions()const noexcept{return bank_completions_;}
 bool sample_event_pending()const noexcept{return backend_.snapshot().event_pending;}
 const std::vector<NativeSourceAudioSampleCopySnapshot>& sample_copies()const noexcept{return sample_copies_;}
 const AudioStreamDispatchSnapshot& pending_stream()const noexcept{return stream_.dispatch();}
 const AudioStreamReadSnapshot& pending_read()const noexcept{return stream_.read();}
 const AudioStreamReadSnapshot& last_read()const noexcept{return last_read_;}
 const AudioStreamDispatchSnapshot& last_read_parent()const noexcept{return last_read_parent_;}
 const AudioStreamActivationSnapshot& last_activation()const noexcept{return last_activation_;}
 const AudioDiscQueueSnapshot& disc()const noexcept{return disc_.snapshot();}
 const NativeAudioDiscReadSnapshot& native_read()const noexcept{return native_read_.snapshot();}
};
class NativeDiscQueuePlan {
 friend class NativeAudioStartupContext;
 const void* owner_=nullptr;std::uint64_t owner_device_=0,generation_=0,expected_tail_=0;
 OwnedAudioDiscQueue queue_;OwnedAudioDiscFile file_;
public:const AudioDiscFileSnapshot& file()const noexcept{return file_.snapshot();}
 bool owned()const noexcept{return owner_!=nullptr;}
 const AudioDiscQueueSnapshot& queue()const noexcept{return queue_.snapshot();}
};
class NativeStreamRefillPlan {
    friend class NativeAudioStartupContext;
    const void* owner_=nullptr;
    std::uint64_t owner_device_=0,generation_=0,expected_manager_=0,expected_services_=0,expected_queue_=0;
    unsigned manager_index_=2;
    OwnedAudioResourceManager manager_;OwnedAudioStreamingServices services_;OwnedAudioStreamQueue queue_;
    OwnedAudioStreamRefill refill_;OwnedAudioSampleBackend backend_;OwnedAudioSampleSource source_;OwnedAudioSampleTransfer transfer_;
public:
    bool owned()const noexcept{return owner_!=nullptr;}
    const AudioStreamRefillSnapshot& refill()const noexcept{return refill_.snapshot();}
    const AudioResourceManagerSnapshot& manager()const noexcept{return manager_.snapshot();}
    const AudioStreamingServicesSnapshot& services()const noexcept{return services_.snapshot();}
    const AudioStreamQueueSnapshot& queue()const noexcept{return queue_.snapshot();}
    const AudioSampleTransferSnapshot& transfer()const noexcept{return transfer_.snapshot();}
};
// Windows speech lanes are platform playback identities. They are deliberately
// separate from original manager indices, allocated groups and signed channels.
struct NativeSpeechVoiceId {
    NativeAudioVoiceId native;
    std::uint64_t context_generation=0;
    unsigned lane=0;
};
struct NativeSpeechPlaybackSnapshot {
    bool known=false,processing_observed=false;
    NativeSpeechVoiceId id;
    std::uint32_t sample=0,rate=0;
    std::uint64_t pcm_frames=0;
    NativeAudioSnapshot native;
    NativeAudioProcessingSnapshot processing;
    NativeAudioDeviceSnapshot device;
};
struct NativeSpeechReleaseReceipt {
    bool known=false,destroyed=false,cancel_attempted=false,natural_end=false,backend_failed=false;
    NativeSpeechVoiceId id;
    NativeAudioState observed=NativeAudioState::Submitted;
};
class NativeSpeechRetirementReceipt {
    friend class NativeAudioStartupContext;
    const void* owner_=nullptr;
    std::uint64_t generation_=0,submitted_=0,destroyed_=0,source_submitted_=0,source_destroyed_=0;
    NativeAudioDeviceSnapshot device_;
public:
    bool known()const noexcept{return owner_!=nullptr;}
    const NativeAudioDeviceSnapshot& device()const noexcept{return device_;}
    std::uint64_t submitted()const noexcept{return submitted_;}
    std::uint64_t destroyed()const noexcept{return destroyed_;}
};
class NativeSourceRetirementReceipt {
    friend class NativeAudioStartupContext;
    const void* owner_=nullptr;
    std::uint64_t generation_=0,source_frames_=0;
    std::array<NativeAudioDeviceSnapshot,3> devices_;
    float requested_master_=0;
public:
    bool known()const noexcept{return owner_!=nullptr;}
    const NativeAudioDeviceSnapshot& device()const noexcept{return devices_[0];}
    float requested_master()const noexcept{return requested_master_;}
};
class NativeAudioStartupContext {
public:
    NativeAudioStartupContext();
    ~NativeAudioStartupContext();
    NativeAudioStartupContext(const NativeAudioStartupContext&)=delete;
    NativeAudioStartupContext& operator=(const NativeAudioStartupContext&)=delete;
    bool initialize(const std::filesystem::path& gam,OwnedFrontEndHeap&,
                    std::uint64_t generation,std::uint64_t sequence,std::string& error);
    const NativeAudioStartupSnapshot& snapshot() const noexcept;
    // Live Windows scene-resource retirement admission, not an original IRQ/
    // source-manager acknowledgement. Bounded to contexts with no PCM submitted.
    bool inspect_native_silent_retirement(NativeAudioDeviceSnapshot&,std::string&)const;
    bool inherit_native_silent_master(const NativeAudioDeviceSnapshot&,std::string&);
    // Actual same-scene output primitives, NOT original manager/group admission.
    // Submission does not Start. One token per lane; explicit release before
    // replacement. Completion is the actual XAudio2 callback, never a timer.
    bool uses_source_text_speech()const noexcept;
    bool start_source_text_speech(unsigned lane,unsigned sample,std::string&,bool* admitted=nullptr);
    bool stop_source_text_speech(unsigned lane,std::string&);
    bool query_source_text_speech(unsigned lane,bool& active,std::string&);
    bool submit_native_speech(unsigned lane,unsigned sample,float volume,NativeSpeechVoiceId&,std::string&,bool observe_processing=false);
    bool start_native_speech(NativeSpeechVoiceId,std::string&);
    bool pause_native_speech(NativeSpeechVoiceId,bool,std::string&);
    bool native_speech_snapshot(NativeSpeechVoiceId,NativeSpeechPlaybackSnapshot&,std::string&)const;
    // Success means actual owned cleanup; the receipt distinguishes natural
    // stream end, cancellation and backend failure. Destruction is never EOS.
    bool release_native_speech(NativeSpeechVoiceId,NativeSpeechReleaseReceipt&,std::string&);
    // Every historical submission must be tracked AND actually DestroyVoice'd.
    // Unmanaged/legacy PCM or a backend fault refuses. The old silent API keeps
    // its stricter no-PCM-ever contract. Revalidate the explicit prior owner;
    // receipt alone cannot authorize transfer or outlive/rebind its context.
    bool inspect_native_speech_retirement(NativeSpeechRetirementReceipt&,std::string&)const;
    bool inherit_native_speech_master(const NativeAudioStartupContext&,const NativeSpeechRetirementReceipt&,std::string&);
    bool prepare_scene_fade_in_commit(const AudioEngineRegion&,const AudioEngineRegion&,NativeSceneSoundCommit&,std::string&)const;
    // r607 item 142: 4C744(a0, a1) -> 4C2CC stores engine +B8 = a0 & 0x1FFF and +BC = (int16)a1; the ASL 0xFA fade-in cases pass
    // (0x7000, 512) -> B8 0x1000 / BC 0x200. Commit an engine fade with those explicit source values.
    bool prepare_scene_fade_commit_values(const AudioEngineRegion&,const AudioEngineRegion&,std::uint32_t b8,std::uint32_t bc,NativeSceneSoundCommit&,std::string&)const;
    // Historical4C63C reset effects; live pointers are a distinct current view.
    const NativeAudioColdResetSnapshot& cold_reset_snapshot()const noexcept;
    bool shutdown_source_main_audio(NativeAudioShutdownReceipt&,std::string&);
    bool inspect_source_retirement(NativeSourceRetirementReceipt&,std::string&)const;
    bool inherit_source_master(const NativeAudioStartupContext&,const NativeSourceRetirementReceipt&,std::string&);
    const NativeSceneStreamGlobals& scene_stream_globals()const noexcept;
    // Actual nonzero-END4C8C8 against private current XSPS data. Windows byte-
    // cursor is the explicit native IO adapter; original CD cursor is not claimed.
    // No END payload read/skip or whole17754/postloop return is manufactured.
    bool complete_loaded_scene_end(std::uint64_t generation,std::uint64_t sequence,
        std::uint64_t max_updates,const OwnedTropLoad&,const OwnedFrontEndHeap&,
        OwnedSelectedWadStream&,NativeSceneEndReceipt&,std::string&);

    // Actual4C850->4A468 on the current loaded-scene manager. Requires genuine
    // completed caller/bank and idle same-owner queue. Updates live aliases,
    // not historical boot/caller/upload receipts. Deferred DSP is not executed.
    bool apply_loaded_scene_audio_control(const SceneAudioControlProfile&,
        std::uint32_t a0,std::uint32_t a1,NativeSceneAudioControlReceipt&,std::string&);
    // Diagnostic native rendering of the genuine generated silent clock.
    // No source IRQ dispatch/constructor continuation is implied by starting it.
    bool start_native_clock_probe(std::string& error);
    bool native_clock_snapshot(NativeSourceClockSnapshot&,std::string& error) const;
    bool pause_native_clock(bool paused,std::string& error);
    bool stop_native_clock(std::string& error);
    bool complete_native_irq_binding(std::string& error);
    bool dispatch_native_clock_events(NativeSourceIRQProgress&,std::string& error);
    bool complete_native_resource_managers(OwnedFrontEndHeap& current_heap,std::string& error);
    bool load_native_menu_bank(const std::vector<std::uint8_t>&,OwnedFrontEndHeap&,std::string&);
    const AudioMenuBankSnapshot& menu_bank_snapshot()const noexcept;
    const AudioBankUploadEntrySnapshot& menu_bank_upload_snapshot()const noexcept;
    const AudioSampleTransferSnapshot& menu_sample_transfer_snapshot()const noexcept;
    const AudioSoundRequestCapture& menu_request_snapshot()const noexcept;
    bool stage_source_title_menu_store(std::uint32_t pc,std::uint32_t address,unsigned width,std::uint32_t value,std::string&);
    bool select_source_title_menu_sound(unsigned kind,std::string&);
    bool enqueue_source_menu_sound(unsigned kind,AudioMenuSoundReceipt&,std::string&,const std::filesystem::path& fixture={},bool prepared=false);
    bool load_native_bank_metadata(const std::filesystem::path& selected_wad,OwnedFrontEndHeap& current_heap,std::string& error);
    // Actual pending XSPS on the shared immutable WAD. Accepts the proven
    // external TPSX/label heap evolution on the SAME private heap identity;
    // the current unplayed audio engine/caller/headers remain authoritative.
    // File cursor advances only after metadata succeeds. No bank upload or
    // successful whole-XSPS handler completion is implied.
    bool load_native_bank_metadata(OwnedSelectedWadStream&,OwnedFrontEndHeap&,std::string& error);
    bool upload_native_first_bank(std::string& error);
    bool allocate_native_bank_group(unsigned channels,std::string& error);
    // Plan only: retained SAME scene source state, no publication or backend.
    // Fresh manager0/channel0 actor request, using the existing resident-bank source implementation.
    // r607: the read-only 0x4CDD0 bank selection of an actor sound request (bank 3 when raw_id has high bits, else 1) under the same
    // current remap-global authority as plan_actor_sound_request; no audio state is planned or changed.
    bool select_actor_sound(std::int32_t raw_id,NativeSoundBankSelection&,std::string&)const;
    // Current 0x7C6EC word from the SAME process source view (read by 4CDD0 for remapped ids).
    void borrow_remap_index(std::uint32_t word7c6ec)noexcept;
    bool remap_index(std::uint32_t& word7c6ec)const noexcept;
    bool advance_source_room_bank(NativeAudioRoomBankRuntimeReceipt&,std::string&);
    const NativeAudioRoomBankRuntimeReceipt* source_room_bank()const noexcept;
    // r607: 0x4CEAC(manager, root) -> 0x4B0D4 on manager 0 (first) or 2 (third); same release as plan_scene_sound_release.
    bool plan_sound_group_release(unsigned manager,std::uint64_t sequence,std::uint32_t root,NativeSceneSoundGroupPlan&,std::string&)const;
    // r607: source 0x4CA0C: the current remap global 0x788A0 NULL -> 0, else its first word, with -1 -> 0 (read from the SAME retained
    // bank metadata chunk the 0x4CDD0 selection uses).
    bool read_sound_mode_mask(std::uint32_t& out,std::string& error)const;
    bool plan_actor_sound_request(std::int32_t raw_id,std::uint32_t range_flags,std::uint32_t volume,std::uint32_t pitch_factor,
        NativeSceneSoundGroupPlan&,NativeSoundBankSelection&,std::string&)const;
    bool plan_actor_bank_sound(const NativeAudioBankRequest&,NativeSceneSoundGroupPlan&,std::string&)const;
    bool plan_actor_source_bank_request(std::int32_t raw_id,std::uint32_t root,std::uint32_t range_flags,
        std::uint32_t volume,std::uint32_t pitch_factor,NativeSceneSoundGroupPlan&,std::int32_t& channel,std::string&,
        const NativeSceneSoundGroupPlan* preceding=nullptr)const;
    bool plan_scene_sound_group(std::uint64_t sequence,unsigned channels,NativeSceneSoundGroupPlan&,std::string&,unsigned manager_index=2) const;
    // r607: plan on the scene (third) manager for a group already live at root (actor +BC); continue with plan_scene_sound_channel (0x4B2BC).
    bool plan_scene_sound_live_group(std::uint32_t root,NativeSceneSoundGroupPlan&,std::string&,unsigned manager_index=2,
        const NativeSceneSoundGroupPlan* preceding=nullptr) const;
    // r607: 0x4CEAC(2, root) -> 0x4B0D4 group release on the scene manager, as a complete plan for prepare/publish_scene_sound_commit.
    bool plan_scene_sound_release(std::uint64_t sequence,std::uint32_t root,NativeSceneSoundGroupPlan&,std::string&) const;
    bool plan_scene_sound_channel(std::uint64_t sequence,NativeSceneSoundGroupPlan&,std::string&) const;
    bool plan_scene_sound_descriptor(unsigned bank,std::int32_t rawId,NativeSceneSoundGroupPlan&,std::string&) const;
    bool plan_scene_stream_open_prefix(NativeSceneSoundGroupPlan&,std::string&) const;
    // Explicit portable WAD transport policy; no original SDK/MMIO acknowledgement.
    bool configure_scene_wad_stream_transport(NativeSceneSoundGroupPlan&,std::string&) const;
    bool finish_scene_stream_open_native_transport(NativeSceneSoundGroupPlan&,std::string&) const;
    bool plan_scene_kind1_stream_binding(std::uint64_t sequence,std::uint32_t startOffset,NativeSceneSoundGroupPlan&,std::string&) const;
    bool plan_scene_audio_command(std::uint64_t sequence,const NativeAudioCommandCapture&,std::uint32_t delay,NativeSceneSoundGroupPlan&,std::string&) const;
    bool plan_scene_sound_parameters(std::uint64_t sequence,const AudioSoundRequestCapture&,NativeSceneSoundGroupPlan&,std::string&) const;
    bool plan_scene_sound_start(std::uint64_t sequence,const AudioSoundRequestCapture&,NativeSceneSoundGroupPlan&,std::string&) const;
    bool plan_scene_sound_admission(std::uint64_t sequence,const AudioSoundRequestCapture&,NativeSceneSoundGroupPlan&,std::string&) const;
    bool plan_scene_indexed_sound_request(std::uint64_t sequence,unsigned bank,std::int32_t rawId,const AudioSoundRequestCapture&,NativeSceneSoundGroupPlan&,std::string&) const;
    // Descriptor facts of bank `bank` kind1 sample `sample` (source 0x4BC00..0x4BC54 layout): byte length (+0xC) and the
    // descriptor sample rate ((signed half at +4) * 44100 >> 12). Read-only; unknown/NULL refuses.
    bool scene_sound_descriptor_info(unsigned bank,std::int32_t sample,std::uint32_t& length_bytes,std::uint32_t& rate_hz,std::string&) const;
    // Asset-only bank4 copy; does not allocate a group/channel, start output or
    // mutate source queues. All checks/allocation precede output publication.
    bool copy_native_speech_asset(unsigned index,NativeSpeechAsset&,std::string&) const;
    // Bounded asset profile: original descriptor flags2, mono, final END1.
    // Stereo/looping entries refuse; this never starts a source/native voice.
    bool decode_native_speech_one_shot(unsigned index,NativePcmAudio&,std::string&) const;
    // Source 0x4CF48 -> 0x4C14C -> 0x4C0D8 (flags=1 query used by ASL 0x121): channel index
    // of the active member of `group` playing sample `rawId` of `bank` in the scene manager,
    // or -1. Read-only; unknown/unsupported inputs refuse (kind0 manager, high16 remapping).
    bool query_actor_sound_position(unsigned manager,std::uint32_t group,std::int32_t channel,
        const NativeSceneSoundGroupPlan* staged,bool& active,bool& written,std::uint32_t& position,std::string&) const;
    bool can_publish_runtime_request(std::uint64_t generation,const AudioEngineRegion& before,const AudioEngineRegion& after) const noexcept;
    bool publish_runtime_request(std::uint64_t generation,const AudioEngineRegion& before,AudioEngineRegion&& after) noexcept;
    bool query_scene_actor_sound(unsigned bank,std::int32_t rawId,std::uint32_t group,std::int32_t& result,std::string&) const;
    // r607 item 106: the same query on manager 0 (AF 0, published 0x78878) or 2; `staged` = same-quantum start plan, if any.
    bool query_actor_sound(unsigned managerIndex,unsigned bank,std::int32_t rawId,std::uint32_t group,const NativeSceneSoundGroupPlan* staged,std::int32_t& result,std::string&) const;
    // Source 0x4BB2C (as reached by 0x4CEE0) for a group already live in the scene manager,
    // single channel (request+14 != -1), no start tail: member lookup 0x4B448, early reuse
    // branch, admission and parameter commands. Request bits other than 2/4/8 (+high bit)
    // are not composed. Plan only; publish with prepare/publish_scene_sound_commit.
    bool plan_scene_sound_update(std::uint64_t sequence,const AudioSoundRequestCapture&,NativeSceneSoundGroupPlan&,std::string&) const;
    // r607 item 120: the same 4BB2C update reached by 0x4CEE0(AF) on manager 0 (actor AF 0, published 0x78878) or 2.
    bool plan_sound_update(unsigned manager,std::uint64_t sequence,const AudioSoundRequestCapture&,NativeSceneSoundGroupPlan&,std::string&,const NativeSceneSoundGroupPlan* preceding=nullptr) const;
    // Source 0x4C044 (stop channel): 0x4B448 member lookup, then 0x478E4 queues command code 1 with the member in the 0x79484 buffer.
    bool plan_scene_sound_stop(std::uint64_t sequence,std::uint32_t group,std::int32_t channel,NativeSceneSoundGroupPlan&,std::string&) const;
    // r607 item 101: the same 0x4CF14 channel stop on manager 0 (actor AF 0) or 2 (scene manager).
    bool plan_sound_stop(unsigned manager,std::uint64_t sequence,std::uint32_t group,std::int32_t channel,NativeSceneSoundGroupPlan&,std::string&,const NativeSceneSoundGroupPlan* preceding=nullptr) const;
    // Two-phase publication of a COMPLETE indexed request plan into the live SAME
    // scene audio owner: manager/services/engine aliases/shared scratch/queue.
    // prepare mutates nothing; publish refuses stale/foreign/replayed plans.
    bool prepare_scene_sound_commit(const NativeSceneSoundGroupPlan&,NativeSceneSoundCommit&,std::string&) const;
    bool publish_scene_sound_commit(NativeSceneSoundGroupPlan&,NativeSceneSoundCommit&) noexcept;
    // Source4C2CC scene fade: only engineB8/BC, no group/member fabrication.
    bool prepare_scene_fade_commit(const AudioEngineRegion&,const AudioEngineRegion&,NativeSceneSoundCommit&,std::string&) const;
    bool publish_scene_fade_commit(NativeSceneSoundCommit&) noexcept;
    // Asset-only copy; does not advance source request cursor or create read completion.
    bool copy_scene_sound_block(const NativeSceneSoundGroupPlan&,std::uint32_t relative,unsigned bytes,
        std::vector<std::uint8_t>&,std::string&) const;
    bool enqueue_native_manager_command(const NativeAudioCommandCapture&,std::uint32_t delay,std::string& error);
    // Explicit diagnostic input on an already running isolated source graph.
    // Uses real requests/queue/callback/flush; never writes gameplay or voice state.
    bool check_source_room_bank_output(const std::filesystem::path&,std::string&);
    bool check_source_bank_keyon_replacement(const std::filesystem::path&,std::string&);
    bool pop_native_manager_command(std::string& error);
    bool dispatch_native_first_manager_prefix(std::string& error);
    bool prepare_native_first_bank_physical(std::string& error);
    bool apply_native_first_bank_gain(std::string& error);
    bool apply_native_first_bank_rate(std::string& error);
    bool launch_native_first_bank_channel(std::string& error);
    bool resume_native_first_manager_after_bank(std::string& error);
    bool dispatch_native_idle_stream_managers(std::string& error);
    bool advance_native_audio_frame_prefix(std::string& error);
    // Current pending frame keyon plan only. No Start, cache/mask/dirty commit.
    // Original mode8 mask plan only, no source2C dirty clear/device commit.
    // Current first-keyon path of47D78; genuine effects/observations before
    // source commit. Unsupported query/reverb/active/free domains refuse.
    bool flush_native_audio_frame(std::string& error);
    // Read-only current active47DF8/482F0/60888 adaptation after first keyon.
    // Actual native envelope atomics, not source MMIO or simultaneous snapshot.
    // Does not invoke the next4A334 frame, store47E18, or migrate/free voices.
    bool plan_native_active_envelopes(NativeAudioActiveEnvelopePlan&,std::string& error) const;
    // Native owner-driven subsequent4A334+47D78 current idle-resource/clean
    // bank22-clock23 branch. No timer or renderer-FPS scheduling implied.
    // Runs real manager callbacks/pump/query stores; no repeated native Start.
    bool advance_native_repeated_audio_frame(std::string& error);
    // User-level native attenuation, separate from source gain and frame state.
    bool set_native_master_volume(float,std::string& error);
    bool set_native_options_mix(float,bool mono,std::string& error);
    NativeAudioDeviceSnapshot native_output_device()const;
    // Active kind1 members on actual managers1/2, with canonical group/sample/start sector.
    struct ActiveStream {std::uint32_t member=0,group=0;std::int32_t sample=-1;bool stereo=false;std::uint32_t start_sector=0;unsigned manager=2;};
    bool active_scene_streams(std::vector<ActiveStream>& out,std::string& error)const;
    // Existing XAudio owner mirrors manager1/2 streams, preserving stereo interleave and loop/seek order.
    // Manager1 uses Sound Effect options level; manager2 uses Music options level, per voice.
    // Native voice completion/requested keyoff publishes existing source member/service cleanup.
    // Hardware scheduling/SPU filter restart remain native backend policies. Group gains route L/R.
    bool sync_native_streams(const std::vector<NativeStreamGain>& gains,float volume,bool mono,bool paused,std::string& error,float effects_volume=1);
    NativeMusicSnapshot native_music()const;
    // Item 80 (NATIVE PC POLICY, backend only): the scene's ASL 0xD0 / A7 / DD / D1 / DE requests (manager 0, front-end manager)
    // play as one-shot voices on a separate effects owner: a request new since the last sync starts its bank sample (bank 1;
    // decode_native_bank_one_shot) at min(volume, 128) / 128 and the 4D7CC Q12 pitch factor as frequency ratio (<= 2), replacing
    // the actor's previous voice on that manager (the 3879C existing-group restart); a request erased by 0x98 stops its voice; an
    // E1 revision re-applies the volume. Samples outside the composed banks are skipped and counted, never fatal.
    // Item 81: gains = this frame's 3684C / 4D0EC pairs of the requesting actors (by slot), applied as the voice's L / R routing / 127
    // (mono samples; a stereo sample takes the mean level on both sides); an actor without a pair keeps full centred level.
    bool sync_native_effects(const std::vector<NativeFrontEndSoundRequest>& requests,const std::vector<std::pair<std::uint32_t,NativeStreamGain>>& gains,
        float volume,bool mono,bool paused,std::string&,
        std::vector<std::tuple<std::uint64_t,std::uint32_t,std::uint32_t,std::int32_t>>* ended=nullptr);   // item 82: natural one-shot ends
    NativeEffectsSnapshot native_effects()const;
    // Item 83 (NATIVE PC POLICY, backend only): a menu's 4CDD0(0, kind) + 4CD3C (load menu, options, pause, save screen, title)
    // plays bank-1 sample `kind` once on the effects owner at gain / Sound Effect Volume + Mono; menu voices are never paused
    // (the pause menu sounds while the game is paused) and are released once ended.
    bool play_native_menu_effect(unsigned kind,float gain,float volume,bool mono,std::string&);
    bool pause_source_platform_audio(bool paused,std::string&);
    // Item 79: publish the 49778 / 48450 terminal cleanup of one scene-manager stream member (complete_audio_kind1_stream).
    // Source leaf staging only. Caller must supply a qualified original audio heartbeat delta.
    // It never synthesizes physical binding/cached status from Windows EOS or elapsed game time.
    bool plan_stream_progress(std::uint64_t sequence,std::uint32_t member,std::uint32_t audio_delta,
        NativeSceneSoundGroupPlan&,AudioStreamProgressReceipt&,std::string&)const;
    bool plan_stream_tick(std::uint64_t sequence,NativeSceneSoundGroupPlan&,AudioStreamTickReceipt&,std::string&)const;
    bool plan_disc_queue(NativeDiscQueuePlan&,std::string&)const;
    // Private real-owner callback/pop qualification; no source-state publication.
    bool plan_stream_dispatch(unsigned manager,NativeStreamDispatchPlan&,std::string&)const;
    bool plan_source_audio_frame_tick(OwnedAudioFrameTick&,std::string&)const;
    bool plan_source_audio_frame(NativeSourceAudioFramePlan&,std::string&)const;
    bool step_source_audio_frame(NativeSourceAudioFramePlan&,std::string&,OwnedProcessFrameBudget* current_process=nullptr)const;
    bool write_source_audio_frame_fixture(const NativeSourceAudioFramePlan&,const std::filesystem::path&,std::string&,bool include_flush=false,std::uint32_t pending_handler_pc=0,bool include_entry=false)const;
    bool plan_source_audio_frame_flush(const NativeSourceAudioFramePlan&,NativeSourceAudioFlushPlan&,std::string&)const;
    bool prepare_source_audio_frame_output(const NativeSourceAudioFramePlan&,const NativeSourceAudioFlushPlan&,NativeSourceAudioOutputSnapshot&,std::string&);
    bool source_audio_frame_output_snapshot(NativeSourceAudioOutputSnapshot&,std::string&)const;
    bool observe_source_audio_frame_output(NativeSourceAudioOutputSnapshot&,std::string&,bool wait_for_processing=true);
    bool release_source_audio_frame_output(std::string&);
    bool deliver_source_audio_frame_sample_event(NativeSourceAudioFramePlan&,AudioTransferCompletionResult&,std::string&)const;
    bool prepare_source_audio_frame_join(const NativeSourceAudioFramePlan&,const NativeSourceAudioFlushPlan&,NativeSourceAudioOutputSnapshot&,std::string&);
    bool release_source_audio_frame_join(std::string&);
    bool execute_source_audio_frame_flush(NativeSourceAudioFramePlan&,const NativeSourceAudioFlushPlan&,std::string&);
    // Discard an isolated returned native world; actual cancellation/destruction,
    // never original keyoff/cleanup completion. Invalidates its continuation.
    bool discard_source_audio_frame(NativeSourceAudioFramePlan&,std::string&);
    bool publish_source_audio_frame(NativeSourceAudioFramePlan&,NativeSourceAudioRuntimeSnapshot&,std::string&);
    bool source_audio_runtime_snapshot(NativeSourceAudioRuntimeSnapshot&,std::string&)const;
    bool enqueue_source_audio_option(const AudioOptionsEntryCall&,AudioOptionsEntryReceipt&,std::string&,const std::filesystem::path& fixture={});
    // Original Main100D4/100E4/100F4/10100, before scene banks/264F4.
    // Requires real returned managers/menu bank and an unplayed current owner.
    bool apply_source_main_audio_options(const std::array<std::uint8_t,3>&,std::uint64_t,std::string&);
    bool enqueue_source_audio_pause(bool paused,AudioGroupPauseReceipt&,std::string&,
        const std::filesystem::path& fixture={});
    bool advance_source_main_audio(float volume,bool mono,bool paused,NativeSourceAudioRuntimeSnapshot&,std::string&,OwnedProcessFrameBudget* current_process=nullptr);
    bool write_source_audio_runtime_observation(const std::filesystem::path&,std::string&,bool stream_data=false)const;
    bool consume_source_runtime_disc_sector(NativeSourceAudioDiscEventSnapshot&,std::string&);
    bool begin_planned_stream_start(NativeStreamDispatchPlan&,std::string&)const;
    bool step_planned_stream_start(NativeStreamDispatchPlan&,AudioStreamReadReceipt&,std::string&)const;
    bool begin_planned_stream_read(NativeStreamDispatchPlan&,std::string&)const;
    bool step_planned_stream_read(NativeStreamDispatchPlan&,AudioStreamReadReceipt&,std::string&)const;
    bool begin_planned_stream_activation(NativeStreamDispatchPlan&,std::string&)const;
    bool step_planned_stream_activation(NativeStreamDispatchPlan&,AudioStreamRefillReceipt&,std::string&)const;
    bool consume_planned_stream_disc_sector(NativeStreamDispatchPlan&,bool& idle,std::string&)const;
    bool plan_disc_file(unsigned manager,std::uint32_t member,NativeDiscQueuePlan&,std::string&)const;
    bool plan_stream_refill(unsigned manager,std::uint32_t member,NativeStreamRefillPlan&,std::string&)const;
    bool step_stream_refill(NativeStreamRefillPlan&,AudioStreamRefillReceipt&,std::string&)const;
    bool transfer_stream_refill(NativeStreamRefillPlan&,std::string&)const;
    bool plan_stream_completion(std::uint64_t sequence,std::uint32_t member,NativeSceneSoundGroupPlan&,std::string&)const;
    bool complete_native_stream_member(std::uint32_t member,std::string&,unsigned manager_index=2);
    // r607 item 123: the stop commands (opcode 4 -> 0x487AC) that the source queues on manager 0 / 2 for SAMPLE members: the
    // start handler 0x48538 after max(1000 * descriptor word0 / member+24, manager+58) ticks (none when member+40 == 0 or no
    // descriptor), ASL 0x98 at once. The native model does not run the manager callbacks (0x496F8), so each published start /
    // stop records its due tick (queue position included) and this per-logic-frame step advances the manager clock by
    // 2 * engine+AC ticks. NATIVE POLICY (calibration point, as the voice timing): 2 audio frames (PAL vsync) per 25 Hz logic
    // frame. A due stop runs stop_audio_sample_member on the published manager (deferred -> re-queued after manager+58).
    bool advance_native_sample_stops(std::string&);
    struct SampleStopCounts{std::uint64_t scheduled=0,released=0,applied=0,inactive=0,held=0,deferred=0,unscheduled=0,drained=0,drain_blocked=0;std::size_t pending=0;};
    SampleStopCounts sample_stop_counts()const;
    bool plan_native_frame_reverb_mask(AudioReverbMaskPlan&,std::string& error) const;
    bool plan_native_frame_keyon(AudioKeyCommandPlan&,std::string& error) const;
    bool plan_native_audio_frame_attributes(NativeFrameAttributePlan&,std::string& error) const;
    // Prepare mono one-shot PCM from actual private copied bank data and current
    // pending-frame parameters. Never starts or consumes source keyon/dirty.
    // ADSR/reverb/clock/sourceflush remain pending before playback admission.
    bool prepare_native_frame_bank_voice(std::string& error);
    // Bind native DSP only; no Start, SDK flush or source keyon receipt.
    bool attach_prepared_native_bank_envelope(std::string& error);
    // Consume current owned mode/preset/depth/write controls into native DSP,
    // without Start, source dirty clear, SDK/frame completion or keyon receipt.
    bool prepare_native_frame_bank_reverb(std::string& error);
    bool prepare_native_frame_clock_voice(std::string& error);
    bool prepared_native_clock_voice_snapshot(NativePreparedClockVoiceSnapshot&,std::string& error) const;
    bool prepared_native_bank_voice_snapshot(NativePreparedBankVoiceSnapshot&,std::string& error) const;
    bool request_native_first_bank_sample(const NativeAudioBankRequest&,std::string& error);
    bool bind_native_bank_group_sample(unsigned bank,std::int32_t index,std::string& error);
    bool upload_native_second_bank(std::string& error);
    const NativeAudioSampleKnownnessReceipt& bank_sample_knownness(unsigned bank) const noexcept;
    bool finish_native_bank_loading(OwnedFrontEndHeap& current_heap,std::string& error);
    // Private source180A8 jump after genuine bank cleanup/no-bank rewind.
    // Same immutable stream, exact savedS5 frontier, and expired upload borrows
    // required. Does not execute unknown next section or original archive IO.
    bool complete_native_bank_stream(OwnedSelectedWadStream&,const OwnedFrontEndHeap&,std::string& error);
    //Read-only proof of completed bank origin on this actual immutable archive
    //and private heap identity. Later genuine heap advancement is permitted.
    bool matches_loaded_scene_stream(const OwnedSelectedWadStream&,const OwnedFrontEndHeap&) const noexcept;
    // Modern lifetime transition only: requires the actual returned loader owner.
    // No original frame callback or MAIN startup acknowledgement is minted.
    bool bind_finished_scene_heap(const OwnedSelectedWadStream&,const OwnedFrontEndHeap&,
        const OwnedSceneFinish&,std::string&);
    const FrontEndHeapSnapshot& loaded_scene_heap()const noexcept;
    bool loaded_scene_finished()const noexcept;

    // Actual retained XSPS header word published by source17F58. Requires the
    // private completed bank on this same archive/heap; no general GP alias.
    // Output remains unchanged on refusal. Does not start or mutate audio.
    // Actual4D69C using the current private headers[2] and genuinely retained
    // DPSX source arguments. Atomic cross-owner publication, no device work.
    bool execute_loaded_scene_group_binding(std::uint64_t generation,std::uint64_t sequence,
        OwnedSelectedWadStream&,const OwnedFrontEndHeap&,OwnedDpsxLoadPrefix&,
        OwnedDpsxGroupPending&,NativeSceneGroupBindingReceipt&,std::string&);
    // Actual private last4D6E8/4D6EC publication, retained when source does
    // not change it. Coordinates are diagnostic; caller must qualify storage.
    const NativeSceneGroupBindingReceipt* live_scene_group_binding()const noexcept;
    bool read_scene_group_globals(std::uint32_t& secondary,std::uint32_t& primary,std::string&)const;
    bool apply_native_scene_environment(const NativeDistance12CProfile&,const SourceAudioListener&,
        const NativeRuntimeGainProfile&,std::uint32_t volume,std::uint64_t sequence,OwnedDpsxLoadPrefix&,
        std::uint32_t& left,std::uint32_t& right,std::string& error);
    bool apply_native_runtime_gain(const NativeRuntimeGainProfile&,std::uint32_t,std::uint32_t,std::string&);
    bool read_loaded_scene_bank_flags(const OwnedSelectedWadStream&,
        const OwnedFrontEndHeap&,std::uint32_t&,std::string&) const;


    // Asset-only mono one-shot decoding from private copied sample storage.
    // Q12 descriptor pitch -> floor nominal Hz is native asset policy here;
    // no physical voice acquisition, key-on, gain or loop admission is implied.
    // loop != nullptr (item 80): a sample whose blocks carry the repeat flag 2 decodes flag-agnostically instead of refusing and
    // reports the loop start (first block with flag 4, else 0) in frames; one-shots keep the strict END profile.
    struct BankLoop{bool looping=false;std::uint32_t begin_frames=0;};
    bool source_frame_effective_reverb_mask(const NativeSourceAudioFramePlan&,const NativeSourceAudioFlushPlan&,std::uint32_t&,std::string&)const;
    bool bind_source_bank_pcm(const NativeSourceAudioFramePlan&,NativeSourceAudioOutputVoice&,NativePcmAudio&,BankLoop&,std::string&)const;
    bool decode_native_bank_one_shot(unsigned bank,unsigned index,NativePcmAudio& out,std::string& error,BankLoop* loop=nullptr) const;
private:
    bool consume_source_runtime_irq(std::string&);
    bool sync_source_runtime_output(float volume,bool mono,bool paused,std::string&);
    bool reconcile_source_runtime_queue(OwnedAudioStreamQueue&,const OwnedAudioServiceTail&,const OwnedAudioSampleBackend&,std::uint64_t,std::string&);
    void reconcile_source_runtime_after_commit()noexcept;
    bool capture_source_audio_world(NativeSourceAudioFramePlan&,std::string&)const;
    void commit_source_audio_world(NativeSourceAudioFramePlan&&,NativeAudioStartupSnapshot&&)noexcept;
    bool current_source_audio_frame(const NativeSourceAudioFramePlan&,std::string&)const;
    bool reconcile_source_audio_frame(NativeSourceAudioFramePlan&,const AudioEngineRegion&,const AudioEngineRegion&,std::string&)const;
    bool reconcile_planned_stream_callback(NativeStreamDispatchPlan&,const AudioEngineRegion&,std::string&)const;
    bool current_stream_dispatch_plan(const NativeStreamDispatchPlan&,std::string&)const;
    bool prepare_scene_fade_commit_impl(const AudioEngineRegion&,const AudioEngineRegion&,std::uint32_t,std::uint32_t,NativeSceneSoundCommit&,std::string&)const;
    bool collect_native_active_envelopes(const OwnedAudioServiceTail&,const OwnedAudioKind1Voice&,bool bank_detached,NativeAudioActiveEnvelopePlan&,std::string&) const;
    bool build_native_clock_pcm(NativePcmAudio&,unsigned& first_chunk,std::string& error) const;
    struct Impl;
    std::unique_ptr<Impl> impl_;
};
}
