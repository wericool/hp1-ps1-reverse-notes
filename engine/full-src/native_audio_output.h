#pragma once
#include "native_audio_decode.h"
#include "native_audio_envelope.h"
#include <array>
#include <cstdint>
#include <memory>
#include <string>
#include <vector>

namespace hp1native {
struct NativeAudioDeviceSnapshot {
    bool initialized=false,group_activation_failed=false;
    std::uint64_t owner=0,voices_ever_submitted=0;
    std::size_t live_voices=0;
    unsigned voice_limit=0; // configured native budget; not a hardware channel count
    unsigned output_channels=0,output_sample_rate=0;
    float master_volume=0;
    float options_mix_volume=0; // GetVolume of the shared stereo submix (set_options_mix)
    bool options_mix_mono=false; // GetOutputMatrix: every output row has equal left/right coefficients
};
enum class NativeAudioState { Submitted, Started, Finished, Failed, Cancelled };
struct NativeAudioVoiceId { std::uint64_t value=0, owner=0; };
struct NativeAudioGraphRetirement {
    bool known=false;
    std::uint64_t owner=0,submitted=0,destroyed=0,observed_passes=0;
};
struct NativeAudioSnapshot {
    bool looping=false,loop_events_exhausted=false;
    std::uint64_t loops_completed=0,loop_frames=0;
    std::uint64_t submitted_loop_begin_frames=0; // owned submission metadata, not backend readback
    bool loop_exit_requested=false; // successful ExitLoop request, not completion
    NativeAudioState state=NativeAudioState::Submitted;
    bool buffer_started=false, buffer_consumed=false, stream_ended=false, paused=false;
    bool stateful_adpcm=false,adpcm_first_repeat_known=false;
    std::uint64_t adpcm_generated_frames=0,adpcm_submitted_buffers=0,adpcm_refills=0;
    std::int16_t adpcm_first_repeat_sample=0;

    bool source_pitch_zero=false; // requested oscillator hold; backend ratio remains positive
    std::uint64_t samples_played=0;
    std::int32_t backend_error=0;
    float requested_volume=0; // GetVolume: latest request, not proof of audibility
    bool playback_admitted=false; // explicit start, distinct from OnBufferStart
    float frequency_ratio=1; // GetFrequencyRatio: current backend value
    float max_frequency_ratio=2; // exact successful CreateSourceVoice limit, owned metadata
    bool reverb_send_attached=false,reverb_matrix_observed=false;
    std::array<float,4> requested_reverb_matrix{}; // actual GetOutputMatrix wet destination
    bool stereo_matrix_observed=false;
    std::array<float,4> requested_stereo_matrix{}; // GetOutputMatrix, not acoustic output
    bool mono_matrix_observed=false;
    std::array<float,2> requested_mono_matrix{}; // mono source -> stereo submix
    std::uint64_t routing_sequence=0;
};
// Native effect callback observations. Metadata and counters are independent
// atomic observations, not an acoustic capture or an ADSR/source SDK receipt.
struct NativeAudioProcessingSnapshot {
    bool attached=false,format_observed=false,counts_exhausted=false,processing_error=false;
    unsigned sample_rate=0,channels=0,bits_per_sample=0;
    std::uint64_t lock_calls=0,process_calls=0,valid_frames=0,silent_frames=0,disabled_calls=0;
    float input_peak=0,output_peak=0;
    // Observation threshold1e-7 normalized float separates FX numerical floor;
    // samples themselves are unchanged, raw nonzero count remains available.
    std::uint64_t nonzero_output_samples=0,significant_output_samples=0;
    bool envelope_enabled=false,envelope_started=false,release_requested=false;
    bool source_pitch_zero_requested=false,source_pitch_zero_processed=false;
    std::uint64_t source_pitch_zero_frames=0;
    unsigned envelope_level=0;
    NativeEnvelopePhase envelope_phase=NativeEnvelopePhase::Idle;
    std::uint64_t envelope_ticks=0,envelope_frames=0;
};
struct NativeReverbSnapshot {
    bool configured=false,format_observed=false,processing_error=false;
    unsigned sample_rate=0,channels=0;
    // Significant means abs(sample)>1e-7; not an acoustic assertion.
    std::uint64_t valid_frames=0,nonzero_output_samples=0,significant_output_samples=0;
    float output_peak=0;
    bool original_filters=false,original_writes_requested=false;
    std::uint64_t original_ticks=0,original_writes=0;
    bool depth_command_known=false,depth_enabled=false;
    std::array<std::uint16_t,2> raw_depth{};
    std::array<float,2> requested_depth{},processed_depth{};
};
struct NativeStereoRoutingReceipt {
    NativeAudioVoiceId voice;
    std::uint64_t source_sequence=0;
    std::array<float,4> requested_matrix{};
    bool accepted=false;
};
struct NativeMonoRoutingReceipt {
    NativeAudioVoiceId voice;
    std::uint64_t source_sequence=0;
    std::array<float,2> requested_matrix{};
    bool accepted=false;
};
// Main-thread owned Windows output service. Callbacks publish atomics; streamed
// ADPCM additionally refills bounded preallocated chunks without allocation/I/O.
// Voice IDs include a unique service owner and are monotonic within that owner.
// Chunk storage stays owned until DestroyVoice; only a returned buffer is reused.
// Natural completion comes from XAudio2 OnStreamEnd, never an actor/frame timer.
// This is a native platform replacement; source group/query/acquire remain separate.
class NativeAudioOutput {
public:
    NativeAudioOutput();
    ~NativeAudioOutput();
    NativeAudioOutput(const NativeAudioOutput&)=delete;
    NativeAudioOutput& operator=(const NativeAudioOutput&)=delete;
    bool initialize(std::string& error,unsigned voice_limit=24);
    // Actual current Windows service state; no source SPU-register claim.
    NativeAudioDeviceSnapshot device_snapshot() const;
    bool voice_budget_full() const noexcept;
    // Prepare owned PCM without starting playback. The stream key-on consumer
    // admits start only after owned data readiness; source command2 reserves
    // the voice and does not itself establish that later transition.
    bool submit(NativePcmAudio pcm,float volume,NativeAudioVoiceId& out,std::string& error);
    // Repeats the whole owned PCM region indefinitely. Does not start playback.
    // OnLoopEnd publishes actual Windows events, not sample-accurate PS1 IRQs.
    bool submit_looping_pcm(NativePcmAudio pcm,float volume,NativeAudioVoiceId& out,std::string& error);
    // Intro followed by an indefinitely repeated PCM frame region. Coordinates
    // count frames across all channels. This is a Windows playback primitive;
    // original ADPCM history/seed/ADSR still require separate source qualification.
    bool submit_loop_region_pcm(NativePcmAudio,float,std::uint32_t begin_frames,
        std::uint32_t length_frames,NativeAudioVoiceId&,std::string&);
    // A bank KEYON at SPU pitch zero starts the envelope with the oscillator at
    // frame zero. Queue this owned PCM and loop extent on its first positive pitch.
    bool submit_zero_pitch_bank_pcm(NativePcmAudio,float,std::uint32_t loop_begin,
        std::uint32_t loop_length,NativeAudioVoiceId&,std::string&);
    // Selected-region submissions only; admit after a genuine OnLoopEnd: ExitLoop before reaching the loop
    // has no effect. Natural completion still comes from actual callbacks.
    // Owned mono ADPCM, decoded into bounded preallocated PCM chunks. Repeat
    // retains predictor history; wraps are observed from actual SamplesPlayed.
    bool submit_looping_adpcm(std::vector<std::uint8_t>,unsigned sample_rate,
        std::uint32_t loop_begin_frames,float volume,NativeAudioVoiceId&,std::string&);
    bool exit_pcm_loop(NativeAudioVoiceId,std::string&);
    // One activation per submission. While paused this records admission only;
    // resume starts it. Pause/resume cannot activate an unstarted submission.
    bool start(NativeAudioVoiceId id,std::string& error);
    // One native operation set for distinct owned voices within the configured budget.
    // Commit admission is distinct from actual callbacks/source SDK effects.
    // Backend queue/commit failure destroys batch voices and poisons activation;
    // no rollback/device silence or retry success is fabricated.
    bool start_group(const std::vector<NativeAudioVoiceId>&,std::string& error);
    bool play(NativePcmAudio pcm,float volume,NativeAudioVoiceId& out,std::string& error);
    bool snapshot(NativeAudioVoiceId id,NativeAudioSnapshot& out) const;
    // Owner-thread query of callback state, also valid before buffer-consumed readback.
    bool naturally_finished(NativeAudioVoiceId id) const noexcept;
    bool pause(NativeAudioVoiceId id,bool paused,std::string& error);
    // Native zero-pitch policy for admitted envelope voices: preserve PCM cursor
    // with Stop(PLAY_TAILS), hold last processed sample, keep actual DSP ADSR.
    // Distinct from platform pause; no buffer replacement or new key-on.
    bool set_source_pitch_zero(NativeAudioVoiceId,bool zero,std::string& error);
    // Native attenuation policy0..1, covering source clamped volume0..128/128.
    // Live owned voices only; paused voices retain the requested level.
    bool set_volume(NativeAudioVoiceId id,float volume,std::string& error);
    bool set_sample_rate(NativeAudioVoiceId id,std::uint32_t rate,std::string& error);
    // Direct native rate ratio avoids integer-Hz rounding of an original pitch.
    // Caller qualifies pitch units and PCM nominal rate; this API only sets the
    // finite backend ratio in its created voice range, without starting it.
    bool set_frequency_ratio(NativeAudioVoiceId,float ratio,std::string& error);
    // Owned stereo PCM ordinal0 -> left, ordinal1 -> right, signed phase gain.
    // Matrix coefficients are a native platform policy, separate from source
    // integer cache arithmetic and source voice/master/user volume.
    bool set_stereo_routing(NativeAudioVoiceId,float left,float right,
        std::uint64_t source_sequence,NativeStereoRoutingReceipt&,std::string&);
    // Native mono PCM -> fixed stereo submix. Signed finite gains -2..2;
    // source register interpretation/ADSR/reverb remain caller obligations.
    // One native operation updates source dry and existing unit wet matrices together.
    bool set_source_mono_routing(NativeAudioVoiceId,float,float,std::uint64_t,NativeMonoRoutingReceipt&,std::string&);
    bool set_mono_routing(NativeAudioVoiceId,float left,float right,
        std::uint64_t source_sequence,NativeMonoRoutingReceipt&,std::string&);
    // Transparent float XAPO observer, once on a live unstarted voice. It does
    // not start or change audio gain/envelope; future DSP requires separate code.
    bool attach_processing_observer(NativeAudioVoiceId,std::string& error);
    // Immutable packed ADSR on native float processing. Starts only after the
    // actual OnBufferStart callback; release is a DSP request, not source SDK.
    bool attach_native_envelope(NativeAudioVoiceId,std::uint16_t adsr1,std::uint16_t adsr2,std::string&);
    // Once after Start admission, including paused/pre-buffer admission. The
    // audio thread waits for the actual buffer-start callback before consuming
    // queued release; this command never starts or advances a voice by itself.
    bool release_native_envelope(NativeAudioVoiceId,std::string&);
    bool release_source_native_envelope(NativeAudioVoiceId,std::string&);
    bool processing_observer_snapshot(NativeAudioVoiceId,NativeAudioProcessingSnapshot&) const;
    // Native diagnostic room policy, separate from original PS1 presets.
    // Fixed stereo 48kHz shared wet bus; no voice starts or source SDK receipts.
    bool configure_native_reverb(std::string& error);
    // Raw original filter configuration hosted as native DSP; custom 44.1kHz
    // core +39tap half-rate filters, distinct from diagnostic Windows room.
    bool configure_native_original_reverb(std::uint32_t workspace,const std::array<std::uint16_t,32>& words,std::string& error);
    // Original write gate preserves output reads/history; not output mute.
    bool set_native_original_reverb_writes(bool enabled,std::string& error);
    // Once on an owned unstarted voice. Wet send copies its current dry matrix
    // times gain0..1. Later dry routing changes do not change this wet matrix.
    bool attach_native_reverb_send(NativeAudioVoiceId,float gain,std::string& error);
    // SDK voice-mask changes on the same live voice; preserve dry matrix,
    // playback position and envelope. An enabled source send follows dry gain.
    bool set_source_reverb_send(NativeAudioVoiceId,bool enabled,std::string& error);
    // Native signed16 /32768 depth policy, independent of room preset mapping.
    // Disabled mutes output while the native room continues its own decay.
    bool set_native_reverb_depth(std::uint16_t left,std::uint16_t right,bool enabled,std::string& error);
    bool native_reverb_snapshot(NativeReverbSnapshot&) const;
    // Tear down a prepared graph only after every source voice has been
    // destroyed. No live send may retain the submix; no source state changes.
    bool release_native_reverb(std::string& error);
    // Bounded cold-preparation barrier: observe two genuine Windows engine
    // pass ends after queued controls. Never starts a voice or delivers a
    // source IRQ/transfer completion. Timeout/device error is explicit failure.
    bool observe_prepared_controls(std::uint64_t& completed_passes,std::string& error);
    // Nonblocking live-loop read: actual callback count/error only. This is
    // not a receipt that newly queued controls have reached the audio thread.
    bool poll_engine_observation(std::uint64_t& completed_passes,std::string& error)const;
    bool set_master_volume(float volume,std::string& error);
    // Native PC options mix (backend policy, not an SPU register): the shared stereo submix volume 0..1 and a Mono
    // downmix of its send to the mastering voice (Stereo / Surround keep the default speaker remap).
    bool set_options_mix(float volume,bool mono,std::string& error);
    bool cancel(NativeAudioVoiceId id);
    bool release(NativeAudioVoiceId id);
    // Terminal host reset: mute, observe genuine engine passes, DestroyVoice
    // every retained voice, then destroy the wet graph. Never publishes EOS.
    bool retire_graph(NativeAudioGraphRetirement&,std::string&);
private:
    bool attach_processing_effect(NativeAudioVoiceId,bool,std::uint16_t,std::uint16_t,std::string&);
    bool submit_owned_pcm(NativePcmAudio,float,NativeAudioVoiceId&,std::string&,bool looping,
        std::uint32_t loop_begin=0,std::uint32_t loop_length=0,bool explicit_region=false,bool held_keyon=false);
    struct Impl;
    std::unique_ptr<Impl> impl_;
};
}
