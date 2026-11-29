#pragma once
#include "native_audio_output.h"
#include "source_audio_queue.h"
#include "source_audio_spatial.h"
#include "actor_audio_tail.h"
#include "stream_child_deletion.h"
#include <memory>

namespace hp1native {
struct SourceAudioAcquireReceipt {
    bool qualified=false,backend_submitted=false,activation_queued=false;
    std::int32_t raw_index=-1;
    SourceAudioGroupId group;
    NativeAudioVoiceId backend;
    unsigned voice_slot=0,stream_slot=0,request_slot=0;
    std::uint32_t request_serial=0,queued_commands=0;
};
struct SourceAudioCheckpointDiscardReceipt {
    bool qualified=false;
    std::uint32_t cancelled_commands=0;
    NativeAudioSnapshot cancelled_backend;
};
struct SourceAudioVolumeRequestReceipt {
    bool qualified=false,queued=false,dropped=false,culling_flag_cleared=false;
    std::uint8_t volume=0;
    SourceAudioGroupId group;
};
struct SourceAudioStopRequestReceipt {
    bool qualified=false,queued=false,dropped=false;
    SourceAudioGroupId group;
};
struct SourceAudioProviderSnapshot {
    bool initialized=false;
    bool manager_installed=false;
    unsigned free_voices=16,reserved_streams=0,reserved_requests=0;
    std::uint32_t next_request_serial=0;
    std::uint32_t service_clock=0,manager_due=0,backend_progress=0;
    std::uint64_t service_visits=0,commands_consumed=0,keyons=0,natural_completions=0;
    std::uint64_t checkpoint_discards=0;
    std::uint64_t stop_commands=0,stop_cleanups=0;
    bool paused=false;
};
// Current finite raw32 provider admits only its qualified source WAD.
// Check the selected level before any provider/backend binding; this is a
// native coverage boundary, not an original map-selection rule.
bool qualify_source_audio_provider_resources(const std::filesystem::path& selected_wad,std::string& error);
// Bounded fresh raw32 provider. CD/DMA/SPU readiness is replaced by owned
// decoded PCM/XAudio2 submission; submission never grants source key-on.
// Main thread only. Source groups survive later assignment failures.
class SourceAudioProvider {
    struct Impl;
    std::unique_ptr<Impl> impl_;
    // Only plans computed here from the current owned manager reach this
    // publication boundary. No public arbitrary-plan commit API.
    bool publish_tail_manager(const AudioTailManager&,SourceAudioQueue&,std::string&);
public:
    SourceAudioProvider();
    ~SourceAudioProvider();
    SourceAudioProvider(const SourceAudioProvider&)=delete;
    SourceAudioProvider& operator=(const SourceAudioProvider&)=delete;
    bool initialize(const std::filesystem::path& root,std::string&);
    // Native frontend enters gameplay mode3. Other modes and nonfresh BC
    // require further source coverage; fail before mutating this boundary.
    bool acquire_fresh_raw32(SourceAudioActorContext&,const SourceAudioRequestScalars&,
        unsigned mode,const SourceAudioQueueProfile&,SourceAudioQueue&,
        SourceAudioAcquireReceipt&,std::string&);
    SourceAudioProviderSnapshot snapshot() const;
    bool backend_snapshot(const SourceAudioAcquireReceipt&,NativeAudioSnapshot&) const;
    // Group release can unlink a voice before queued3 consumes its still-owned
    // stream. This read-only receipt exposes that pending backend separately
    // from source busy/query membership; never grants EOS or cleanup.
    bool pending_group_release_snapshot(const SourceAudioAcquireReceipt&,NativeAudioSnapshot&) const;
    bool query_observation(const SourceAudioActorContext&,SourceAudioQueryObservation&,std::string&) const;
    // Current native manager pool, including free identities and the actual
    // head/group alias. World dispatch and voice lifetimes remain separate.
    bool tail_observation(AudioTailToken,const SourceAudioQueue&,AudioTailManager&,std::string&) const;
    // Actual current manager is copied into the qualified full-frame planner.
    // Publishes its queue/pool/flags only after all native dependencies pass;
    // caller publishes returned actor companions/request/scratch in the same
    // main-thread frame. No output/EOS is generated merely by planning.
    bool frame_tail(const AudioTailProfile&,const AudioTailObservation&,
        const std::vector<AudioTailActor>&,const AudioTailRequest&,const AudioTailScratch&,
        SourceAudioQueue&,AudioTailPlan&,std::string&);
    // Qualified original3515C child transaction. Root supplies the current
    // owned actor/reference/storage observations; manager/queue come from this
    // provider. Root reserves and publishes registry effects after success.
    // Deferral never releases a group. Retirement queues3 but never invents
    // native cleanup, source1 Stop, natural EOS or script B2.
    bool delete_stream_child(const ChildDeletionProfile&,const ActorInstance&,
        const SourceAudioActorContext&,const CutsceneParentCompletionReturnStack&,
        const NormalDeletionDomain&,const ChildStorageObservation&,const AudioTailScratch&,
        const ChildDeletionObservation&,SourceAudioQueue&,ChildDeletionPlan&,std::string&);
    // Bounded original E1 request8 for this provider's actual raw index0.
    // Queues source9 at delay0; unsigned Q12 shift/clamp and silent drop.
    // Descriptor/group survive cleanup. This is not backend application/EOS.
    bool request_volume_index0(const SourceAudioActorContext&,std::int32_t raw_index,
        std::uint32_t volume_q12,const SourceAudioQueueProfile&,SourceAudioQueue&,
        SourceAudioVolumeRequestReceipt&,std::string&);
    // Source98 specific index0 request queues1; it never immediately clears8.
    bool request_stop_index0(const SourceAudioActorContext&,std::int32_t,
        const SourceAudioQueueProfile&,SourceAudioQueue&,
        SourceAudioStopRequestReceipt&,std::string&);
    // Historical backend terminal receipt from actual source1/3 cleanup;
    // Cancelled/Finished race is preserved, distinct from natural heartbeat EOS.
    bool stop_snapshot(const SourceAudioAcquireReceipt&,NativeAudioSnapshot&) const;
    // One explicitly admitted source service visit, not a frame or millisecond.
    // Clock advances by60; cached hardware/progress is consumed before polling.
    bool service(const SourceAudioQueueProfile&,SourceAudioQueue&,std::string&);
    // Full native game pause freezes service visits as well as owned output.
    bool set_paused(bool,std::string&);
    bool set_muted(bool,std::string&);
    // Historical real EOS receipt after reciprocal stream/request release.
    // Distinct from backend_snapshot(), which requires a currently live binding.
    bool completion_snapshot(const SourceAudioAcquireReceipt&,NativeAudioSnapshot&) const;
    // Native supported post-intro checkpoint reconstruction only. Discards
    // its fresh submitted transient before any manager activation/Start.
    // Cancelled is not Finished and does not grant a natural EOS receipt.
    bool discard_checkpoint_transient(const SourceAudioAcquireReceipt&,
        const SourceAudioQueueProfile&,SourceAudioQueue&,
        SourceAudioCheckpointDiscardReceipt&,std::string&);
};
}
