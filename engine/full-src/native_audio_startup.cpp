#include <optional>
#include "native-source-audio-policy.h"
#include "native-stream-seek.h"
#include "native-cancelled-bank-keyon.h"
#include "native-bank-completion-keyon-reuse.h"
#include "native-sound-position.h"
#include <cstdlib>
#include <map>
#include <iostream>
#include "native-scene-spatial.h"
#include "native-scene-sound-stop.h"
#include "native-sound-pitch-factor.h"
#include "native-effect-request-history.h"
#include <tuple>
#include "native_audio_startup.h"
#include "native-audio-room-transfer.h"
#include "native-audio-room-runtime.h"
#include "native-audio-room-asset.h"
#include "process_frame_budget.h"
#include "native-runtime-audio-gain.h"
#include "front_end_heap_identity.h"
#include "selected_wad_stream.h"
#include "dpsx_load_prefix.h"
#include "trop_load.h"
#include <algorithm>
#include <cmath>
#include <chrono>
#include <fstream>
#include <limits>
#include <new>
#include <thread>
#include <iterator>
#include <type_traits>

namespace hp1native {
// Actual owner-thread registry for the compiled47D0C handler. Cold mask/state
// are explicit native replacement policy; coordinates are diagnostic labels.
class NativeClockIRQRegistry {
public:
    using Handler=bool(*)(void*,std::string&);
    NativeClockIRQRegistry(void* owner,Handler handler):owner_(owner),handler_(handler),thread_(std::this_thread::get_id()){}
    bool current_thread()const{return thread_==std::this_thread::get_id();}
    AudioIRQDriverCapture capture()const{
        AudioIRQDriverCapture c;
        c.exclusive_current_observed=c.current_driver_binding_observed=current_thread()&&owner_&&handler_;
        c.callback_known=c.irq9_callback_known=c.active_known=true;
        c.mask_binding_known=c.mask_known=c.cached_mask_known=true;
        c.driver_coordinate=0x6FB20;c.driver_target=0x588F0;c.mask_coordinate=0x1F801074;
        c.callback=bound_?0x47D0C:0;c.irq9_callback=c.callback;c.active=1;
        c.mask=mask_;c.cached_mask=cached_;return c;
    }
    bool adopt(const AudioKind1IRQSnapshot& i){
        if(!current_thread()||bound_||!i.driver_registration_executed||!i.returned||
           i.current.callback!=0x47D0C||i.current.irq9_callback!=0x47D0C||
           i.current.mask!=0x200||i.current.cached_mask!=0x200)return false;
        mask_=i.current.mask;cached_=i.current.cached_mask;bound_=true;return true;
    }
    bool bound()const{return bound_&&owner_&&handler_;}
    bool retire(){if(!current_thread())return false;bound_=false;mask_=cached_=0;voice_={};return true;}
    void begin_voice(NativeAudioVoiceId id,unsigned first_chunk) noexcept{voice_=id;consumed_=0;last_samples_=0;first_chunk_=first_chunk;}
    std::uint64_t available(std::uint64_t samples)const{
        if(!samples)return 0; // Require actual processed data even at threshold0.
        const auto chunks=samples/896;
        return chunks>=first_chunk_?chunks-first_chunk_+1:0;
    }
    bool observe(NativeAudioVoiceId id,std::uint64_t samples,std::string& error){
        if(!current_thread()||!bound()||id.owner!=voice_.owner||id.value!=voice_.value||!id.value){
            error="Native IRQ registry owner/binding/voice/progress unavailable";return false;
        }
        // Retain the highest genuinely observed processed-sample watermark.
        // A later terminal read cannot erase already observed pending events.
        last_samples_=std::max(last_samples_,samples);
        if(available(last_samples_)<consumed_){error="Native IRQ observed accounting inconsistent";return false;}
        error.clear();return true;
    }
    bool dispatch(NativeAudioVoiceId id,std::uint64_t samples,std::string& error){
        if(!observe(id,samples,error))return false;
        const auto observed=available(last_samples_);
        unsigned batch=0;
        while(consumed_<observed&&batch<64){
            if(delivered_==std::numeric_limits<std::uint64_t>::max()){error="Native IRQ delivery identity exhausted";return false;}
            if(!handler_(owner_,error))return false;
            ++consumed_;++delivered_;++batch;
        }
        error.clear();return true;
    }
    std::uint64_t consumed()const{return consumed_;}
    std::uint64_t delivered()const{return delivered_;}
    std::uint64_t pending()const{return available(last_samples_)-consumed_;}
private:
    void* owner_;Handler handler_;std::thread::id thread_;
    bool bound_=false;std::uint16_t mask_=0,cached_=0;
    NativeAudioVoiceId voice_;std::uint64_t consumed_=0,delivered_=0,last_samples_=0;unsigned first_chunk_=1;
};
struct NativeAudioStartupContext::Impl {
    NativeAudioStartupContext* context=nullptr;
    std::string source_fixture_scope;
    std::filesystem::path source_fixture_root(const char* base)const{
        auto path=std::filesystem::path(base);if(!source_fixture_scope.empty())path/=source_fixture_scope;return path;
    }

    bool source_runtime_active=false,source_platform_paused=false;
    bool source_text_mode_qualified=false;
    std::array<std::uint32_t,2> source_text_groups{};
    std::array<bool,2> source_text_requested{};

    std::uint64_t source_runtime_sequence=0,source_runtime_frames=0,source_main_iterations=0;
    unsigned source_entry_fixtures=0; // bounded diagnostic copies, never source state
    std::unique_ptr<NativeSourceAudioFramePlan> source_main_pending;
    NativeSourceAudioOutputSnapshot source_pause_probe_hold;std::uint32_t source_pause_probe_IRQ=0;
    OwnedAudioDiscQueue source_disc;
    std::vector<OwnedAudioDiscFile> source_files;
    OwnedNativeAudioDiscRead source_native_read;
    struct ClosedReadOwner {unsigned manager=3;std::uint32_t service=0,slot=0,identity=0;std::uint64_t start=0,manager_generation=0;} source_closed_read;
    AudioBankPhysicalProfile physical_profile;
    AudioBankActiveGainProfile gain_profile;
    AudioBankActiveRateProfile rate_profile;
    AudioBankChannelLaunchProfile launch_profile;
    AudioKind1ColdDispatchProfile cold_profile;
    AudioFramePrefixProfile frame_profile;
    AudioAttributeLoweringProfile attribute_profile;
    AudioKeyCommandProfile key_command_profile;
    AudioReverbMaskProfile reverb_mask_profile;
    AudioManagerDispatchProfile dispatch_profile;
    AudioBankRequestProfile request_profile;
    NativeAudioOutput output;
    NativeSourceAudioOutputSnapshot source_frame_output;
    std::vector<NativeCancelledBankKeyon> cancelled_bank_keyons;
    AudioEngineRegion source_frame_output_engine,source_frame_output_physical;
    bool source_frame_output_failed=false,source_frame_join_prepared=false;
    NativeSourceAudioOutputSnapshot source_frame_join_before;
    AudioEngineRegion source_frame_join_engine_before,source_frame_join_physical_before;
    std::vector<NativeAudioVoiceId> source_frame_join_voices;
    std::uint64_t source_output_submitted=0,source_output_destroyed=0;
    struct SpeechTrack {
        NativeSpeechVoiceId id;
        std::uint32_t sample=0,rate=0;
        std::uint64_t pcm_frames=0;
    };
    std::array<SpeechTrack,2> speech;
    std::uint64_t speech_submitted=0,speech_destroyed=0;
    bool speech_backend_failed=false;
    NativeAudioOutput music_output;   // separate owner: manager-2 streams never enter the speech voice accounting
    struct StreamTrack {
        std::uint32_t member=0,group=0,start_sector=0;unsigned manager=2;std::int32_t sample=-1;bool stereo=false,looping=false,paused=false;
        NativeAudioVoiceId voice;std::uint32_t rate=0;std::uint64_t frames=0;
        bool routed=false;std::int32_t left=0,right=0;std::uint32_t volume=128;float options_volume=-1;
        bool completed=false;   // item 79: the natural end was published as the member's 49778 / 48450 cleanup
    };
    std::vector<StreamTrack> streams;
    struct SampleStop{unsigned manager=0;std::uint32_t member=0;std::int64_t ticks=0;std::uint64_t generation=0;bool release=false,stream=false;};
    struct SampleSeen{unsigned manager=0;std::uint32_t node=0;};std::vector<SampleSeen> sample_seen;std::uint64_t sample_seen_generation=0;
    std::vector<SampleStop> sample_stops;NativeAudioStartupContext::SampleStopCounts sample_stop_counts;std::string sample_stop_error;
    std::int64_t queue_drain_budget[3]{};std::uint64_t queue_drain_generation=0; // r607 item 217
    bool music_output_ready=false,music_failed=false,music_mono=false;
    struct EffectVoice{std::uint64_t sequence=0;std::uint32_t slot=0,manager=0;std::int32_t raw=0;std::uint64_t revision=0,pitch_revision=0;NativeAudioVoiceId voice;bool paused=false;
        bool stereo=false,routed=false;std::int32_t left=127,right=127;};
    NativeAudioOutput effects_output;bool effects_ready=false,effects_failed=false;float effects_volume=-1;bool effects_mono=false;
    std::vector<EffectVoice> effects;
    NativeEffectRequestHistory effects_seen;
    std::uint64_t effects_generation=0;NativeEffectsSnapshot effects_counts;std::vector<NativeAudioVoiceId> menu_voices;
    void reclaim_menu_voices() {
        for (auto it=menu_voices.begin();it!=menu_voices.end();) {
            NativeAudioSnapshot voice;
            if (!effects_output.snapshot(*it,voice) || voice.state==NativeAudioState::Finished ||
                voice.state==NativeAudioState::Failed || voice.state==NativeAudioState::Cancelled) {
                effects_output.release(*it);
                it=menu_voices.erase(it);
            } else {
                ++it;
            }
        }
    }
    std::uint64_t music_generation=0,music_starts=0,music_routing=0,music_completions=0;float music_volume=1,master_volume=1;std::string music_refusal;
    NativeAudioStartupSnapshot state;
    OwnedAudioEngineBootstrap boot;
    OwnedAudioServiceRecords records;
    OwnedAudioServiceTail tail;
    OwnedAudioAddressArena arena;
    OwnedAudioStreamingServices services;
    OwnedAudioBankHeaders headers;
    OwnedAudioResourceManager first_manager;
    OwnedFrontEndHeap heap;
    AudioResourceManagerProfile manager_profile;
    AudioStreamProgressProfile stream_progress_profile;AudioStreamRefillProfile stream_refill_profile;AudioDiscReadProfile disc_read_profile;AudioStreamStartProfile stream_start_profile;AudioReverbModeProfile reverb_mode_profile;
    OwnedAudioResourceManager second_manager,third_manager;
    OwnedAudioResourceManager& manager(unsigned i){return i==0?first_manager:i==1?second_manager:third_manager;}
    const OwnedAudioResourceManager& manager(unsigned i)const{return i==0?first_manager:i==1?second_manager:third_manager;}

    OwnedAudioCallerReturn caller_return;
    OwnedAudioBankLoadPrefix bank_prefix;
    NativeSceneGroupBindingReceipt scene_group;
    std::shared_ptr<const std::vector<std::uint8_t>> scene_group_image;
    NativeAudioColdResetSnapshot cold_reset;
    AudioEngineShutdownProfile shutdown_profile;
    NativeAudioShutdownReceipt shutdown;
    AudioEngineRegion main_callbacks;
    bool irq_pending_fixture_taken=false;
    bool gain_pending_fixture_taken=false;
    NativeSceneStreamGlobals stream_globals;
    NativeAudioRoomBankProfile room_profile;NativeAudioRoomBankRuntimeReceipt room_bank;
    NativeAudioRoomAsset room_asset;
    bool remap_index_known=false;std::uint32_t remap_index=0; // borrowed 0x7C6EC from the process source view
    NativeSceneEndReceipt scene_end;
    OwnedSceneFinish scene_finish;
    std::shared_ptr<const std::vector<std::uint8_t>> bank_stream_image;
    std::uint64_t bank_stream_generation=0,bank_stream_header=0,bank_stream_read_sequence=0;
    FrontEndHeapSnapshot bank_stream_read_heap;
    OwnedAudioBankGroup bank_group;
    AudioBankLoadPrefixProfile bank_profile;
    AudioMenuBankProfile menu_profile;OwnedAudioMenuBank menu_bank;
    OwnedAudioBankUploadEntry menu_upload;OwnedAudioSampleTransfer menu_transfer;OwnedAudioBankGroup menu_group;
    AudioSoundRequestCapture menu_request;
    AudioAddressArenaProfile arena_profile;
    AudioSampleTransferProfile transfer_profile;
    AudioTransferContinuationProfile continuation_profile;
    AudioTransferCompletionProfile completion_profile;
    OwnedAudioBankUploadEntry first_bank_upload;
    OwnedAudioSampleSource first_bank_source;
    OwnedAudioSampleTransfer first_bank_transfer;
    OwnedAudioBankUploadEntry second_bank_upload;
    OwnedAudioSampleSource second_bank_source;
    OwnedAudioSampleTransfer second_bank_transfer;
    OwnedAudioKind1Prefix kind1;
    OwnedAudioGeneratedStream generated;
    OwnedAudioSampleBackend sample_backend;
    NativeAudioSampleKnownnessReceipt first_bank_knownness,second_bank_knownness,empty_bank_knownness;
    OwnedAudioStreamQueue queue;
    OwnedAudioTransferServices transfer_services;
    OwnedAudioKind1Voice kind1_voice;
    NativeAudioVoiceId clock_voice;
    NativePreparedClockVoiceSnapshot prepared_clock_voice;
    NativePreparedBankVoiceSnapshot prepared_bank_voice;
    bool reverb_binding_failed=false,frame_flush_failed=false;
    OwnedAudioKind1IRQ irq;
    AudioKind1IRQProfile irq_profile;
    AudioStreamEnqueueProfile queue_profile;
    AudioIRQClockEventResult last_event;
    static bool dispatch_irq(void*,std::string&);
    NativeClockIRQRegistry driver{this,&Impl::dispatch_irq};
    const SpeechTrack* speech_track(NativeSpeechVoiceId id)const noexcept{
        if(id.lane>=speech.size()||!id.native.value||!driver.current_thread()||!state.known||
           id.context_generation!=state.generation)return nullptr;
        const auto& track=speech[id.lane];
        return track.id.native.value==id.native.value&&track.id.native.owner==id.native.owner&&
            track.id.context_generation==id.context_generation?&track:nullptr;
    }
    bool renew_queue(OwnedAudioStreamQueue& q,const OwnedAudioServiceTail& t,const OwnedAudioSampleBackend& b,
                     std::uint64_t sequence,std::string& error){
        if(source_runtime_active)return context->reconcile_source_runtime_queue(q,t,b,sequence,error);
        const auto& old=q.snapshot();
        auto word=[&](unsigned at,std::uint32_t& out){
            const auto& r=old.engine;out=0;if(at+4>r.bytes.size()||r.known.size()!=r.bytes.size())return false;
            for(unsigned j=0;j<4;++j){if(!r.known[at+j])return false;out|=std::uint32_t(r.bytes[at+j])<<(8*j);}return true;
        };
        std::uint32_t critical=0,head=0,tail_word=0;
        if(old.pending_transfer||b.snapshot().event_pending||!b.snapshot().event_consumed||
           !word(0x30,critical)||critical||!word(0x38,head)||!word(0x3C,tail_word)||head!=tail_word||
           old.engine.coordinate!=t.snapshot().engine.coordinate||old.ring.bytes!=t.snapshot().ring.bytes||
           old.ring.known!=t.snapshot().ring.known||old.generation==std::numeric_limits<std::uint64_t>::max()){
            error="Native IRQ queue renewal requires genuine idle same-owner transfer state";return false;
        }
        AudioStreamQueueBinding qb;qb.current_tail_binding_observed=qb.exclusive_stable_regions_observed=true;
        qb.generation=old.generation+1;qb.tail_generation=t.snapshot().generation;qb.sequence=sequence;
        return bind_audio_stream_queue(queue_profile,qb,t,q,error);
    }
    NativeAudioStartupSnapshot updated_state(const OwnedAudioServiceTail& t,const OwnedAudioKind1Prefix& k,
        const OwnedAudioKind1Voice& v,const OwnedAudioStreamingServices& s,const OwnedAudioSampleBackend& b,
        const OwnedAudioStreamQueue& q)const{
        auto next=state;next.tail=t.snapshot();next.kind1=k.snapshot();next.kind1_voice=v.snapshot();
        next.services=s.snapshot();next.sample_backend=b.snapshot();next.queue=q.snapshot();return next;
    }
};
bool NativeAudioStartupContext::Impl::dispatch_irq(void* raw,std::string& error){
    auto& self=*static_cast<Impl*>(raw);
    if(self.source_runtime_active)return self.context->consume_source_runtime_irq(error);
    const auto last=std::max({self.irq.snapshot().last_sequence,self.queue.snapshot().last_sequence,
        self.tail.snapshot().last_sequence,self.kind1.snapshot().last_sequence,self.kind1_voice.snapshot().last_sequence,
        self.services.snapshot().last_sequence,self.sample_backend.snapshot().last_sequence});
    if(last>std::numeric_limits<std::uint64_t>::max()-2){error="Native IRQ source sequence exhausted";return false;}
    try {
        auto i=self.irq;auto k=self.kind1;auto v=self.kind1_voice;auto t=self.tail;auto s=self.services;
        auto b=self.sample_backend;auto q=self.queue;AudioIRQClockEventResult result;
        if(!execute_audio_irq_clock_event(self.irq_profile,last+1,i,k,v,t,s,b,result,error)||
           !self.renew_queue(q,t,b,last+2,error))return false;
        auto state=self.updated_state(t,k,v,s,b,q);
        self.irq=std::move(i);self.kind1=std::move(k);self.kind1_voice=std::move(v);self.tail=std::move(t);
        self.services=std::move(s);self.sample_backend=std::move(b);self.queue=std::move(q);
        self.last_event=result;self.state=std::move(state);return true;
    }catch(const std::bad_alloc&){error="Native IRQ event owner allocation refused";return false;}
}
NativeAudioStartupContext::NativeAudioStartupContext():impl_(std::make_unique<Impl>()){impl_->context=this;}
NativeAudioStartupContext::~NativeAudioStartupContext()=default;
bool NativeAudioStartupContext::shutdown_source_main_audio(NativeAudioShutdownReceipt& out,std::string& error){
    if(impl_->shutdown.returned){out=impl_->shutdown;error.clear();return true;}
    if(!impl_->state.known||!impl_->source_runtime_active||!impl_->driver.current_thread()||impl_->source_main_pending||
       impl_->source_frame_output_failed||impl_->frame_flush_failed||impl_->source_frame_join_prepared){
        error="Source audio shutdown needs a coherent completed Main boundary";return false;}
    NativeSourceAudioRuntimeSnapshot runtime;if(!source_audio_runtime_snapshot(runtime,error))return false;
    NativeAudioShutdownReceipt next;
    if(!plan_audio_engine_shutdown(impl_->shutdown_profile,true,impl_->tail.snapshot().engine.coordinate,impl_->tail.snapshot().engine,next.source,error))return false;
    if(!plan_audio_main_callback_detach(impl_->shutdown_profile,next.main_callbacks,error))return false;
    AudioEngineRegion callbacks;callbacks.coordinate=0x70adc;callbacks.bytes.assign(8,0);callbacks.known.assign(8,1);
    next.source_frames=runtime.published_frames;next.source_tick=runtime.tick;next.delivered_IRQ=impl_->driver.delivered();
    if(const char* fixture=std::getenv("HP1_SOURCE_AUDIO_SHUTDOWN_FIXTURE")){
        try{const std::filesystem::path path(fixture);std::filesystem::create_directories(path);
            const auto save=[&](const char* name,const std::vector<std::uint8_t>& bytes){std::ofstream f(path/name,std::ios::binary);f.write(reinterpret_cast<const char*>(bytes.data()),std::streamsize(bytes.size()));return bool(f);};
            if(!save("engine-before.bin",next.source.before_engine.bytes)||!save("engine-known-before.bin",next.source.before_engine.known)){
                error="Shutdown source fixture write failed before native retirement";return false;}
            std::ofstream coordinate(path/"engine-coordinate.txt");coordinate<<next.source.before_engine.coordinate<<'\n';
            if(!coordinate){error="Shutdown source fixture coordinate write failed";return false;}
        }catch(const std::exception& e){error=e.what();return false;}
    }
    // Terminal boundary: never replay SDK teardown or expose old runtime
    // capabilities after a native backend failure. DestroyVoice is cancellation,
    // not a fabricated source stream end or transfer/IRQ completion.
    impl_->state.known=false;impl_->source_runtime_active=false;
    impl_->main_callbacks=std::move(callbacks);
    if(!impl_->driver.retire()||!impl_->output.retire_graph(next.graphs[0],error)||
       !impl_->music_output.retire_graph(next.graphs[1],error)||!impl_->effects_output.retire_graph(next.graphs[2],error)){
        impl_->source_frame_output_failed=true;if(error.empty())error="Source audio shutdown native owner failure";return false;}
    impl_->menu_request.bytes.fill(0);impl_->menu_request.known.fill(1);
    // Publish terminal source writes into every CURRENT engine alias; constructor
    // and earlier return receipts remain historical. No future runtime may use
    // these retired owners or deliver queued completions from them.
    for(auto* engine:{&impl_->tail.state_.engine,&impl_->services.state_.engine,&impl_->kind1_voice.state_.engine,
        &impl_->kind1.state_.storage.engine,&impl_->irq.state_.engine,&impl_->first_manager.state_.engine,
        &impl_->second_manager.state_.engine,&impl_->third_manager.state_.engine,&impl_->queue.state_.engine,&impl_->source_disc.state_.engine}){
        for(const auto& w:next.source.writes)if(w.coordinate>=engine->coordinate&&
            std::uint64_t(w.coordinate)+w.width<=std::uint64_t(engine->coordinate)+engine->bytes.size()){
            const auto at=w.coordinate-engine->coordinate;
            for(unsigned b=0;b<w.width;++b){engine->bytes[at+b]=std::uint8_t(w.value>>(8*b));engine->known[at+b]=1;}
        }
    }
    for(auto* manager:{&impl_->first_manager.state_,&impl_->second_manager.state_,&impl_->third_manager.state_}){manager->published=false;manager->published_value=0;}
    std::fill(impl_->headers.state_.table.bytes.begin(),impl_->headers.state_.table.bytes.end(),0);
    std::fill(impl_->headers.state_.table.known.begin(),impl_->headers.state_.table.known.end(),1);
    impl_->stream_globals.auxiliary=impl_->stream_globals.directory=0;
    impl_->stream_globals.auxiliary_writer=0x4c694;impl_->stream_globals.directory_writer=0x4c698;
    if(impl_->tail.snapshot().engine.bytes!=next.source.after_engine.bytes||impl_->tail.snapshot().engine.known!=next.source.after_engine.known){
        impl_->source_frame_output_failed=true;error="Terminal source shutdown engine publication differs";return false;}
    if(const char* fixture=std::getenv("HP1_SOURCE_AUDIO_SHUTDOWN_FIXTURE")){
        const std::filesystem::path path(fixture);
        const auto save=[&](const char* name,const std::vector<std::uint8_t>& bytes){std::ofstream f(path/name,std::ios::binary);f.write(reinterpret_cast<const char*>(bytes.data()),std::streamsize(bytes.size()));return bool(f);};
        if(!save("engine-after.bin",impl_->tail.snapshot().engine.bytes)||!save("engine-known-after.bin",impl_->tail.snapshot().engine.known)){
            impl_->source_frame_output_failed=true;error="Committed shutdown engine fixture write failed";return false;}
    }
    next.returned=true;impl_->shutdown=std::move(next);out=impl_->shutdown;
    std::cout<<"SOURCE_AUDIO_SHUTDOWN source=4C63C/4A704/47C5C frames="<<out.source_frames<<" tick="<<out.source_tick
             <<" device="<<out.graphs[0].owner<<" destroyed="<<out.graphs[0].destroyed<<" engine_passes="<<out.graphs[0].observed_passes
             <<" live_voices="<<impl_->output.device_snapshot().live_voices<<" driver_bound="<<impl_->driver.bound()
             <<" source_stores="<<out.source.writes.size()<<" clear_regions=3 source_completions_fabricated=0 main_callback_stores=2\n";
    error.clear();return true;
}
bool NativeAudioStartupContext::inspect_source_retirement(NativeSourceRetirementReceipt& out,std::string& error)const{
    if(!impl_->driver.current_thread()||!impl_->shutdown.returned||impl_->state.known||impl_->source_runtime_active||
       impl_->driver.bound()||impl_->source_frame_output_failed||!std::isfinite(impl_->master_volume)||impl_->master_volume<0||impl_->master_volume>1||
       impl_->main_callbacks.coordinate!=0x70adc||impl_->main_callbacks.bytes.size()!=8||impl_->main_callbacks.known.size()!=8){
        error="Source retirement requires actual terminal owner and detached native callbacks";return false;}
    for(unsigned i=0;i<8;++i)if(impl_->main_callbacks.bytes[i]||impl_->main_callbacks.known[i]!=1){error="Source retirement callback slot remains bound";return false;}
    NativeSourceRetirementReceipt next;next.owner_=impl_.get();next.generation_=impl_->state.generation;
    next.source_frames_=impl_->shutdown.source_frames;next.requested_master_=impl_->master_volume;
    const std::array<NativeAudioDeviceSnapshot,3> current{{impl_->output.device_snapshot(),impl_->music_output.device_snapshot(),impl_->effects_output.device_snapshot()}};
    for(unsigned i=0;i<3;++i){const auto& live=current[i];const auto& retired=impl_->shutdown.graphs[i];
        if(!retired.known||retired.owner!=live.owner||retired.submitted!=live.voices_ever_submitted||live.live_voices||live.group_activation_failed||
           (live.initialized&&live.master_volume!=0)){error="Source retirement native graph changed after destruction";return false;}
    }
    if(!current[0].initialized||!current[0].owner){error="Source retirement canonical native device unavailable";return false;}
    next.devices_=current;out=next;error.clear();return true;
}
bool NativeAudioStartupContext::inherit_source_master(const NativeAudioStartupContext& prior,const NativeSourceRetirementReceipt& receipt,std::string& error){
    if(impl_.get()==prior.impl_.get()||receipt.owner_!=prior.impl_.get()){
        error="Source master transfer needs the explicit distinct retired owner and its private receipt";return false;}
    NativeSourceRetirementReceipt old;NativeSpeechRetirementReceipt destination;
    if(!prior.inspect_source_retirement(old,error)||!inspect_native_speech_retirement(destination,error))return false;
    if(old.generation_!=receipt.generation_||old.source_frames_!=receipt.source_frames_||old.requested_master_!=receipt.requested_master_){
        error="Source master transfer receipt is stale";return false;}
    for(unsigned i=0;i<3;++i)if(old.devices_[i].owner!=receipt.devices_[i].owner||old.devices_[i].voices_ever_submitted!=receipt.devices_[i].voices_ever_submitted){
        error="Source master transfer native owner history differs";return false;}
    const auto& source=old.device();const auto& target=destination.device();
    if(target.voices_ever_submitted||target.owner==source.owner||target.output_channels!=source.output_channels||target.output_sample_rate!=source.output_sample_rate){
        error="Source master transfer needs an unused matching native destination";return false;}
    // Later gameplay graphs must not overwrite the opening graph's frame-N
    // evidence when their genuine source iteration counter starts again.
    auto fixtureScope=prior.impl_->scene_finish.snapshot().mode==6?std::string{}:
        std::string("device-")+std::to_string(target.owner);
    if(!set_native_master_volume(old.requested_master_,error))return false;
    const auto actual=impl_->output.device_snapshot();
    if(actual.master_volume!=old.requested_master_||actual.live_voices){error="Source master transfer native publication differs";return false;}
    impl_->source_fixture_scope=std::move(fixtureScope);
    std::cout<<"SOURCE_MASTER_INHERIT old_device="<<source.owner<<" new_device="<<actual.owner<<" old_actual="<<source.master_volume
             <<" requested="<<old.requested_master_<<" actual="<<actual.master_volume<<" old_live=0 new_live=0\n";
    error.clear();return true;
}
const NativeAudioStartupSnapshot& NativeAudioStartupContext::snapshot()const noexcept{return impl_->state;}

bool NativeAudioStartupContext::apply_loaded_scene_audio_control(const SceneAudioControlProfile& profile,
    std::uint32_t a0,std::uint32_t a1,NativeSceneAudioControlReceipt& out,std::string& error){
    error.clear();const auto& original=impl_->tail.snapshot();const auto& engine=original.engine;
    if(!impl_->state.known||!impl_->driver.current_thread()||!impl_->boot.snapshot().known||!original.known||
       engine.coordinate!=impl_->boot.snapshot().engine.coordinate||!engine.coordinate||
       !impl_->caller_return.snapshot().known||!impl_->state.bank_sample_borrows_expired||
       !impl_->first_manager.snapshot().known||!impl_->second_manager.snapshot().known||!impl_->third_manager.snapshot().known||
       !impl_->queue.snapshot().known||impl_->queue.snapshot().pending_transfer||
       impl_->reverb_binding_failed||impl_->frame_flush_failed){
        error="Scene audio needs current loaded-scene manager and owner thread/idle queue";return false;
    }
    auto word=[](const AudioEngineRegion& r,unsigned at,std::uint32_t& value){
        if(r.bytes.size()!=r.known.size()||at>r.bytes.size()||4>r.bytes.size()-at)return false;
        value=0;for(unsigned n=0;n<4;++n){if(!r.known[at+n])return false;value|=std::uint32_t(r.bytes[at+n])<<(8*n);}return true;};
    const auto& queued=impl_->queue.snapshot();const auto& backend=impl_->sample_backend.snapshot();
    std::uint32_t critical=0,head=0,tail_word=0;
    if(backend.event_pending||!backend.event_consumed||
       !word(queued.engine,0x30,critical)||critical||!word(queued.engine,0x38,head)||
       !word(queued.engine,0x3C,tail_word)||head!=tail_word||
       queued.engine.coordinate!=engine.coordinate||queued.engine.bytes!=engine.bytes||queued.engine.known!=engine.known||
       queued.ring.coordinate!=original.ring.coordinate||queued.ring.bytes!=original.ring.bytes||queued.ring.known!=original.ring.known){
        error="Scene audio requires genuine idle coherent queue/backend";return false;
    }
    SceneAudioManagerPreimage before;before.slot_known=true;before.manager_coordinate=engine.coordinate;
    before.field80_known=word(engine,0x80,before.field80);before.field7c_known=word(engine,0x7C,before.field7c);
    SceneAudioControlEffect effect;if(!derive_scene_audio_control(profile,before,a0,a1,effect,error))return false;
    const auto last=std::max({original.last_sequence,impl_->services.snapshot().last_sequence,impl_->kind1.snapshot().last_sequence,
        impl_->kind1_voice.snapshot().last_sequence,impl_->irq.snapshot().last_sequence,impl_->queue.snapshot().last_sequence,
        impl_->first_manager.snapshot().last_sequence,impl_->second_manager.snapshot().last_sequence,
        impl_->third_manager.snapshot().last_sequence,impl_->sample_backend.snapshot().last_sequence,
        impl_->state.last_scene_audio_control.sequence});
    if(last>std::numeric_limits<std::uint64_t>::max()-2){error="Scene audio sequence exhausted";return false;}
    try {
        NativeSceneAudioControlReceipt receipt;receipt.known=receipt.returned=true;
        receipt.generation=impl_->state.generation;receipt.sequence=last+1;receipt.before=before;receipt.effect=effect;
        auto t=impl_->tail;auto services=impl_->services;auto k=impl_->kind1;auto v=impl_->kind1_voice;auto i=impl_->irq;
        auto first=impl_->first_manager;auto second=impl_->second_manager;auto third=impl_->third_manager;auto q=impl_->queue;
        if(effect.writes_field80){
            const auto same_engine=[&](const AudioEngineRegion& r){return r.coordinate==engine.coordinate&&r.bytes.size()==engine.bytes.size()&&r.known.size()==r.bytes.size();};
            if(!same_engine(services.snapshot().engine)||!same_engine(k.snapshot().storage.engine)||
               !same_engine(v.snapshot().engine)||!same_engine(i.snapshot().engine)||!same_engine(first.snapshot().engine)||
               !same_engine(second.snapshot().engine)||!same_engine(third.snapshot().engine)||!same_engine(q.snapshot().engine)){
                error="Scene audio live manager aliases differ";return false;
            }
            const auto patch=[&](AudioEngineRegion& region){
                const auto put=[&](unsigned at,std::uint32_t value){for(unsigned n=0;n<4;++n){region.bytes[at+n]=std::uint8_t(value>>(8*n));region.known[at+n]=1;}};
                put(0x80,effect.field80);put(0x7C,effect.field7c);
            };
            receipt.writes.push_back({0x4A48C,effect.address80,effect.field80,4,false});
            receipt.writes.push_back({0x4A494,effect.address7c,effect.field7c,4,false});
            patch(t.state_.engine);patch(services.state_.engine);patch(v.state_.engine);patch(k.state_.storage.engine);
            patch(i.state_.engine);patch(first.state_.engine);patch(second.state_.engine);patch(third.state_.engine);
            t.state_.last_sequence=services.state_.last_sequence=v.state_.last_sequence=k.state_.last_sequence=i.state_.last_sequence=receipt.sequence;
            k.state_.storage.last_sequence=first.state_.last_sequence=second.state_.last_sequence=third.state_.last_sequence=receipt.sequence;
            if(!impl_->renew_queue(q,t,impl_->sample_backend,receipt.sequence+1,error))return false;
        }
        auto state=impl_->updated_state(t,k,v,services,impl_->sample_backend,q);
        state.first_manager=first.snapshot();state.second_manager=second.snapshot();state.third_manager=third.snapshot();
        state.last_scene_audio_control=receipt;
        static_assert(std::is_nothrow_move_assignable_v<NativeAudioStartupSnapshot>);
        static_assert(std::is_nothrow_move_assignable_v<NativeSceneAudioControlReceipt>);
        impl_->tail=std::move(t);impl_->services=std::move(services);impl_->kind1=std::move(k);impl_->kind1_voice=std::move(v);
        impl_->irq=std::move(i);impl_->first_manager=std::move(first);impl_->second_manager=std::move(second);impl_->third_manager=std::move(third);
        impl_->queue=std::move(q);impl_->state=std::move(state);reconcile_source_runtime_after_commit();out=std::move(receipt);return true;
    }catch(const std::bad_alloc&){error="Scene audio owner allocation refused before publication";return false;}
}

bool NativeAudioStartupContext::apply_native_scene_environment(const NativeDistance12CProfile& profile,
    const SourceAudioListener& listener,const NativeRuntimeGainProfile& gainProfile,std::uint32_t volume,
    std::uint64_t sequence,OwnedDpsxLoadPrefix& out,std::uint32_t& left,std::uint32_t& right,std::string& error){
    if(!impl_||!impl_->state.known||!impl_->scene_group.known||!impl_->scene_group.changed||
       !out.state_.known||out.image_!=impl_->scene_group_image||sequence<=out.state_.last_sequence||sequence<=impl_->scene_group.sequence||
       out.state_.heap_generation!=impl_->headers.snapshot().heap_generation){error="Spatial runtime requires SAME actual bound scene/header/order";return false;}
    std::uint32_t secondary=0,primary=0;if(!read_scene_group_globals(secondary,primary,error))return false;
    if(!secondary||!primary||secondary!=impl_->scene_group.secondary||primary!=impl_->scene_group.primary){error="Spatial runtime current source globals differ";return false;}
    const auto& oldRequest=impl_->state.runtime_request;
    if(oldRequest.coordinate&&(oldRequest.coordinate!=0x7c89c||oldRequest.bytes.size()!=44||oldRequest.known.size()!=44)){error="Spatial canonical request owner extent differs";return false;}
    try{
        NativeSceneEnvironmentPlan plan;if(!native_scene_environment_plan(profile,listener,out.state_,secondary,volume,plan,error))return false;
        auto next=out;for(const auto& write:plan.rows.writes){const auto at=write.coordinate-next.state_.base;
            for(unsigned b=0;b<4;++b){next.state_.bytes[at+b]=std::uint8_t(write.value>>(8*b));next.state_.known_bytes[at+b]=1;}
            next.state_.writes.push_back({write.pc,write.coordinate,write.value,4});
        }
        next.state_.last_sequence=sequence;
        //All allocation precedes gain's own atomic publication; subsequent moves cannot fail.
        if(!apply_native_runtime_gain(gainProfile,plan.left,plan.right,error))return false;
        static_assert(std::is_nothrow_move_assignable_v<OwnedDpsxLoadPrefix>);
        static_assert(std::is_nothrow_move_assignable_v<AudioEngineRegion>);
        out=std::move(next);impl_->state.runtime_request=std::move(plan.request);left=plan.left;right=plan.right;error.clear();return true;
    }catch(const std::bad_alloc&){error="Spatial runtime allocation refused before publication";return false;}
}

bool NativeAudioStartupContext::apply_native_runtime_gain(const NativeRuntimeGainProfile& profile,
    std::uint32_t a0,std::uint32_t a1,std::string& error){
    error.clear();const auto& original=impl_->tail.snapshot();const auto& engine=original.engine;
    if(!impl_->state.known||!impl_->driver.current_thread()||!impl_->boot.snapshot().known||!original.known||
       engine.coordinate!=impl_->boot.snapshot().engine.coordinate||!engine.coordinate||
       !impl_->caller_return.snapshot().known||!impl_->state.bank_sample_borrows_expired||
       !impl_->first_manager.snapshot().known||!impl_->second_manager.snapshot().known||!impl_->third_manager.snapshot().known||
       !impl_->queue.snapshot().known||(!impl_->source_runtime_active&&impl_->queue.snapshot().pending_transfer)||
       impl_->reverb_binding_failed||impl_->frame_flush_failed){
        error="Scene audio needs current loaded-scene manager and owner thread/idle queue";return false;
    }
    auto word=[](const AudioEngineRegion& r,unsigned at,std::uint32_t& value){
        if(r.bytes.size()!=r.known.size()||at>r.bytes.size()||4>r.bytes.size()-at)return false;
        value=0;for(unsigned n=0;n<4;++n){if(!r.known[at+n])return false;value|=std::uint32_t(r.bytes[at+n])<<(8*n);}return true;};
    const auto& queued=impl_->queue.snapshot();const auto& backend=impl_->sample_backend.snapshot();
    std::uint32_t critical=0,head=0,tail_word=0;
    if((!impl_->source_runtime_active&&(backend.event_pending||!backend.event_consumed||
       !word(queued.engine,0x30,critical)||critical||!word(queued.engine,0x38,head)||
       !word(queued.engine,0x3C,tail_word)||head!=tail_word))||
       queued.engine.coordinate!=engine.coordinate||queued.engine.bytes!=engine.bytes||queued.engine.known!=engine.known||
       queued.ring.coordinate!=original.ring.coordinate||queued.ring.bytes!=original.ring.bytes||queued.ring.known!=original.ring.known){
        error="Scene audio requires genuine idle coherent queue/backend";return false;
    }
    NativeRuntimeGainPlan plan;
    if(!native_runtime_audio_gain(profile,true,engine,a0,a1,plan,error)){return false;}
    if(plan.writes.empty()){error.clear();return true;}
    const auto last=std::max({original.last_sequence,impl_->services.snapshot().last_sequence,impl_->kind1.snapshot().last_sequence,
        impl_->kind1_voice.snapshot().last_sequence,impl_->irq.snapshot().last_sequence,impl_->queue.snapshot().last_sequence,
        impl_->first_manager.snapshot().last_sequence,impl_->second_manager.snapshot().last_sequence,
        impl_->third_manager.snapshot().last_sequence,impl_->sample_backend.snapshot().last_sequence,
        impl_->state.last_scene_audio_control.sequence});
    if(last>std::numeric_limits<std::uint64_t>::max()-2){error="Scene audio sequence exhausted";return false;}
    try{
        const auto sequence=last+1;
        std::filesystem::path gainFixture;
        if(impl_->source_runtime_active&&backend.event_pending&&!impl_->gain_pending_fixture_taken)
            if(const char* path=std::getenv("HP1_SOURCE_AUDIO_GAIN_FIXTURE")){
                gainFixture=path;std::filesystem::create_directories(gainFixture);
                if(!write_source_audio_runtime_observation(gainFixture/"before.bin",error,true))return false;
                std::ofstream arguments(gainFixture/"arguments.txt");arguments<<a0<<' '<<a1<<'\n';
                if(!arguments){error="Pending gain source argument fixture write failed";return false;}
            }
        auto t=impl_->tail;auto services=impl_->services;auto k=impl_->kind1;auto v=impl_->kind1_voice;auto i=impl_->irq;
        auto first=impl_->first_manager;auto second=impl_->second_manager;auto third=impl_->third_manager;auto q=impl_->queue;
        const auto same_engine=[&](const AudioEngineRegion& region){
            if(region.coordinate!=engine.coordinate||region.bytes.size()!=engine.bytes.size()||region.known.size()!=region.bytes.size()){return false;}
            for(const unsigned begin:{0x7cu,0x80u,0x84u,0x90u}){for(unsigned b=0;b<4;++b){
                const auto at=begin+b;
                if(region.known[at]!=engine.known[at]||(engine.known[at]&&region.bytes[at]!=engine.bytes[at])){return false;}
            }}
            return true;
        };
        if(!same_engine(services.snapshot().engine)||!same_engine(k.snapshot().storage.engine)||
           !same_engine(v.snapshot().engine)||!same_engine(i.snapshot().engine)||!same_engine(first.snapshot().engine)||
           !same_engine(second.snapshot().engine)||!same_engine(third.snapshot().engine)||!same_engine(q.snapshot().engine)){
            error="Runtime gain consumed engine aliases differ";return false;
        }
        const auto patch=[&](AudioEngineRegion& region){
            for(const auto& write:plan.writes){for(unsigned b=0;b<write.width;++b){
                region.bytes[write.offset+b]=std::uint8_t(write.value>>(8*b));region.known[write.offset+b]=1;
            }}
        };
        patch(t.state_.engine);patch(services.state_.engine);patch(v.state_.engine);patch(k.state_.storage.engine);
        patch(i.state_.engine);patch(first.state_.engine);patch(second.state_.engine);patch(third.state_.engine);
        t.state_.last_sequence=services.state_.last_sequence=v.state_.last_sequence=k.state_.last_sequence=i.state_.last_sequence=sequence;
        k.state_.storage.last_sequence=first.state_.last_sequence=second.state_.last_sequence=third.state_.last_sequence=sequence;
        if(!impl_->renew_queue(q,t,impl_->sample_backend,sequence+1,error)){return false;}
        auto state=impl_->updated_state(t,k,v,services,impl_->sample_backend,q);
        state.first_manager=first.snapshot();state.second_manager=second.snapshot();state.third_manager=third.snapshot();
        static_assert(std::is_nothrow_move_assignable_v<NativeAudioStartupSnapshot>);
        impl_->tail=std::move(t);impl_->services=std::move(services);impl_->kind1=std::move(k);impl_->kind1_voice=std::move(v);
        impl_->irq=std::move(i);impl_->first_manager=std::move(first);impl_->second_manager=std::move(second);impl_->third_manager=std::move(third);
        impl_->queue=std::move(q);impl_->state=std::move(state);reconcile_source_runtime_after_commit();
        if(!gainFixture.empty()){
            if(!write_source_audio_runtime_observation(gainFixture/"after.bin",error,true)){impl_->source_frame_output_failed=true;return false;}
            std::ofstream stores(gainFixture/"stores.txt");for(const auto& w:plan.writes)stores<<w.source_pc<<' '<<engine.coordinate+w.offset<<' '<<w.width<<' '<<w.value<<'\n';
            if(!stores){impl_->source_frame_output_failed=true;error="Pending gain source store fixture write failed";return false;}
            impl_->gain_pending_fixture_taken=true;std::cout<<"SOURCE_GAIN_DURING_TRANSFER event="<<backend.event_identity<<" pending=1 completion_consumed=0 queue_preserved=1\n";
        }
        error.clear();return true;
    }catch(const std::bad_alloc&){error="Runtime gain owner allocation refused before publication";return false;}
}

bool NativeAudioStartupContext::build_native_clock_pcm(NativePcmAudio& out,unsigned& first_chunk,std::string& error) const {
    auto fail=[&](const char* text){error=text;return false;};
    if(!impl_->state.known||impl_->clock_voice.value||impl_->source_frame_output.prepared||impl_->source_frame_output_failed)return fail("Native source clock requires fresh completed producer/voice ownership");
    const auto& v=impl_->kind1_voice.snapshot();const auto& k=impl_->kind1.snapshot();
    const auto& b=impl_->sample_backend.snapshot();const auto& p=impl_->generated.snapshot();
    first_chunk=1;
    if(impl_->driver.bound()){
        const auto& r=impl_->tail.snapshot().engine;std::uint32_t threshold=0;
        if(r.bytes.size()!=r.known.size()||r.bytes.size()<0x48)return fail("Native clock IRQ threshold unknown");
        for(unsigned n=0;n<4;++n){if(!r.known[0x44+n])return fail("Native clock IRQ threshold unknown");threshold|=std::uint32_t(r.bytes[0x44+n])<<(8*n);}
        if(threshold>=2048||threshold%512)return fail("Native clock IRQ threshold outside qualified source loop");
        first_chunk=threshold/512;
    }
    if(!v.known||!v.voice_acquired||!v.keyon_requested||!k.producer_completed||!p.returned||
       p.completed_blocks!=33||b.event_pending||!b.event_consumed||v.physical_index>=24||
       v.engine.coordinate!=impl_->tail.snapshot().engine.coordinate)
        return fail("Native source clock genuine generated/physical voice state unavailable");
    auto read=[&](std::size_t at,unsigned width,std::uint32_t& out){
        const auto& r=v.physical_records;out=0;
        if(at+width>r.bytes.size()||r.known.size()!=r.bytes.size())return false;
        for(unsigned n=0;n<width;++n){if(!r.known[at+n])return false;out|=std::uint32_t(r.bytes[at+n])<<(8*n);}return true;
    };
    const auto at=std::size_t(v.physical_index)*84;
    std::uint32_t start=0,loop=0,pitch=0,left=0,right=0;
    if(!read(at+0x30,4,start)||!read(at+0x34,4,loop)||!read(at+0x28,2,pitch)||
       !read(at+0x1C,2,left)||!read(at+0x1E,2,right)||start!=k.sample_base||loop!=start||
       pitch!=1024||left||right||p.extent!=2048||b.sample_bytes.size()!=b.sample_known.size()||
       std::uint64_t(start)+p.extent>b.sample_bytes.size())
        return fail("Native generated clock needs the actual whole loop, pitch11025 and zero source gains");
    // Fully inspect the private copied data. Filter0/shift12 plus zero nibbles
    // decodes exactly to zero without history dependencies. Current loop address
    // is explicitly start; first LOOP_START|REPEAT6 is retained, intermediate
    // REPEAT2 and final END|REPEAT3 are required. Source submission32 overwrites
    // submission31 at base+1984, never submission0 at base.
    for(unsigned block=0;block<128;++block){
        const auto pos=std::size_t(start)+block*16;
        for(unsigned n=0;n<16;++n)if(!b.sample_known[pos+n])return fail("Native clock sample byte unknown");
        if(b.sample_bytes[pos]!=0x0C||b.sample_bytes[pos+1]!=(block==0?6:block==127?3:2)){
            error="Native clock ADPCM header block="+std::to_string(block)+" byte0="+std::to_string(b.sample_bytes[pos])+" flags="+std::to_string(b.sample_bytes[pos+1]);return false;
        }
        for(unsigned n=2;n<16;++n)if(b.sample_bytes[pos+n])return fail("Native clock ADPCM payload is not the source silent pattern");
    }
    try {
        NativePcmAudio pcm;pcm.channels=1;pcm.sample_rate=11025;
        pcm.decoded_blocks_per_channel=128;pcm.samples.resize(128*28,0);
        out=std::move(pcm);error.clear();return true;
    }catch(const std::bad_alloc&){return fail("Native source clock PCM allocation refused");}
}
bool NativeAudioStartupContext::start_native_clock_probe(std::string& error){
    NativePcmAudio pcm;unsigned first_chunk=0;
    if(!build_native_clock_pcm(pcm,first_chunk,error))return false;
    NativeAudioVoiceId voice;
    if(!impl_->output.submit_looping_pcm(std::move(pcm),0,voice,error))return false;
        if(!impl_->output.start(voice,error)){impl_->output.release(voice);return false;}
    impl_->clock_voice=voice;impl_->driver.begin_voice(voice,first_chunk);error.clear();return true;
}
bool NativeAudioStartupContext::prepare_native_frame_clock_voice(std::string& error){
    error.clear();const auto& bank=impl_->prepared_bank_voice;
    if(!impl_->driver.current_thread()||impl_->clock_voice.value||impl_->prepared_clock_voice.prepared||
       !bank.prepared||bank.adsr_pending||bank.reverb_pending||!bank.reverb.prepared||bank.source_keyon_consumed||
       bank.generation!=impl_->state.generation||bank.frame_sequence!=impl_->state.frame_prefix.last_sequence) {
        error="Clock renderer requires current unstarted bank/envelope/reverb frame";return false;
    }
    NativeFrameAttributePlan plan;if(!plan_native_audio_frame_attributes(plan,error))return false;
    const auto& source=impl_->kind1_voice.snapshot();
    const AudioAttributeLoweringResult* clock=nullptr;
    for(const auto& node:plan.nodes)if(node.physical_coordinate==source.physical_coordinate)clock=&node;
    if(!clock||!clock->lowering_returned||clock->requests.size()!=3||source.physical_index!=23||
       (bank.reverb.voice_mask&source.physical_mask)) {
        error="Current clock three-field plan/role/mask not qualified";return false;
    }
    const auto& requests=clock->requests;
    if(requests[0].kind!=AudioAttributeKind::Pitch||requests[0].value!=1024||
       requests[1].kind!=AudioAttributeKind::StartAddress||requests[2].kind!=AudioAttributeKind::LoopAddress||
       requests[1].adjusted_byte_address!=impl_->kind1.snapshot().sample_base||
       requests[2].adjusted_byte_address!=requests[1].adjusted_byte_address) {
        error="Clock original pitch/loop/start plan mismatch";return false;
    }
    const auto offset=std::size_t(source.physical_index)*84;
    const auto half=[&](std::size_t at,std::uint16_t& value){const auto& pool=source.physical_records;
        if(pool.bytes.size()!=pool.known.size()||at>pool.bytes.size()||2>pool.bytes.size()-at||!pool.known[at]||!pool.known[at+1])return false;
        value=std::uint16_t(pool.bytes[at])|(std::uint16_t(pool.bytes[at+1])<<8);return true;};
    NativePreparedClockVoiceSnapshot next;next.generation=bank.generation;next.frame_sequence=plan.frame_sequence;
    next.physical_coordinate=clock->physical_coordinate;next.physical_index=source.physical_index;
    next.raw_pitch=requests[0].value;next.start_byte_address=requests[1].adjusted_byte_address;next.loop_byte_address=requests[2].adjusted_byte_address;
    if(!half(offset+0x4E,next.adsr1)||!half(offset+0x50,next.adsr2)){error="Current clock packed envelope unknown";return false;}
    NativePcmAudio pcm;if(!build_native_clock_pcm(pcm,next.first_source_chunk,error))return false;
    NativeAudioVoiceId voice;
    if(!impl_->output.submit_looping_pcm(std::move(pcm),1,voice,error))return false;
    NativeMonoRoutingReceipt routing;
    if(!impl_->output.set_mono_routing(voice,0,0,plan.frame_sequence,routing,error)||
       !impl_->output.set_frequency_ratio(voice,1,error)||
       !impl_->output.attach_native_envelope(voice,next.adsr1,next.adsr2,error)) {
        impl_->output.release(voice);return false;
    }
    // No Start or registry begin_voice: source keyon remains pending. PCM zeros
    // are mathematically decoded from every verified resident filter0 block,
    // not a synthetic placeholder or a receipt for original SDK execution.
    impl_->clock_voice=voice;next.prepared=true;impl_->prepared_clock_voice=next;return true;
}
bool NativeAudioStartupContext::prepared_native_clock_voice_snapshot(NativePreparedClockVoiceSnapshot& out,std::string& error)const{
    if(!impl_->driver.current_thread()||!impl_->prepared_clock_voice.prepared){error="Current clock preparation unavailable";return false;}
    auto next=impl_->prepared_clock_voice;
    if(!native_clock_snapshot(next.clock,error)||!impl_->output.processing_observer_snapshot(impl_->clock_voice,next.processing))return false;
    out=next;error.clear();return true;
}
bool NativeAudioStartupContext::native_clock_snapshot(NativeSourceClockSnapshot& out,std::string& error)const{
    NativeAudioSnapshot native;
    if(!impl_->clock_voice.value||!impl_->output.snapshot(impl_->clock_voice,native)){
        error="Native source clock owned Windows voice unavailable";return false;
    }
    NativeSourceClockSnapshot s;s.known=true;s.physical_index=impl_->kind1_voice.snapshot().physical_index;
    s.irq9_bound=impl_->driver.bound();
    s.native_voice=impl_->clock_voice;s.native=native;s.device=impl_->output.device_snapshot();s.pcm_loop_frames=128*28;
    // Explicit native observation policy: decoded source-frame progress, not
    // elapsed time and not a promise of exact original chip IRQ read timing.
    s.frames_per_source_chunk=32*28;s.observed_source_chunks=native.samples_played/s.frames_per_source_chunk;
    out=s;error.clear();return true;
}
bool NativeAudioStartupContext::pause_native_clock(bool paused,std::string& error){
    if(!impl_->clock_voice.value){error="Native source clock not started";return false;}
    return impl_->output.pause(impl_->clock_voice,paused,error);
}
bool NativeAudioStartupContext::stop_native_clock(std::string& error){
    if(impl_->source_runtime_active){error="Canonical source clock belongs to the live runtime world; standalone stop is unavailable";return false;}
    if(!impl_->clock_voice.value){error="Native source clock not started";return false;}
    const bool prepared_unstarted=impl_->prepared_clock_voice.prepared&&
        !impl_->prepared_clock_voice.source_keyon_consumed;
    if(prepared_unstarted){
        if(!impl_->driver.current_thread()){error="Prepared clock cancellation requires context owner thread";return false;}
        NativeAudioSnapshot native;
        if(!impl_->output.snapshot(impl_->clock_voice,native)||native.playback_admitted||
           native.buffer_started||native.samples_played){
            error="Prepared clock cancellation requires genuinely unadmitted voice";return false;
        }
        // No begin_voice identity exists before source keyon. Cancel the owned
        // native submission without observing or changing source IRQ accounting.
    }
    if(impl_->driver.bound()&&!prepared_unstarted){
        if(!impl_->driver.current_thread()){error="Native IRQ stop requires context owner thread";return false;}
        NativeAudioSnapshot native;
        if(!impl_->output.snapshot(impl_->clock_voice,native)){error="Native IRQ stop needs current observed voice state";return false;}
        if(!impl_->driver.observe(impl_->clock_voice,native.samples_played,error))return false;
        if(native.state==NativeAudioState::Started||native.state==NativeAudioState::Submitted){
            if(!impl_->output.pause(impl_->clock_voice,true,error))return false;
        }
        if(!impl_->output.snapshot(impl_->clock_voice,native)||
           !impl_->driver.observe(impl_->clock_voice,native.samples_played,error)){
            if(error.empty())error="Native IRQ stop final observation unavailable";
            return false;
        }
        if(impl_->driver.pending()){
            error="Native IRQ stop retains paused voice: dispatch pending observed events and retry";return false;
        }
    }
    const bool cancelled=impl_->output.cancel(impl_->clock_voice);
    // DestroyVoice owns cleanup even if a Windows error/terminal transition
    // prevents cancellation. Never retain a dead voice merely to report failure.
    const bool released=impl_->output.release(impl_->clock_voice);
    if(released){impl_->clock_voice={};if(prepared_unstarted)impl_->prepared_clock_voice={};}
    if(!cancelled||!released){
        error="Native source clock cancellation failed or owned release unavailable";return false;
    }
    error.clear();return true;
}
bool NativeAudioStartupContext::complete_native_irq_binding(std::string& error){
    if(impl_->state.frame_prefix.known){error="Outstanding source frame requires real callback/flush continuation before other audio mutations";return false;}
    if(!impl_->state.known||!impl_->driver.current_thread()||impl_->driver.bound()||impl_->clock_voice.value){
        error="Native IRQ registration needs fresh completed context before native playback";return false;
    }
    const auto last=std::max({impl_->queue.snapshot().last_sequence,impl_->tail.snapshot().last_sequence,
        impl_->kind1.snapshot().last_sequence,impl_->kind1_voice.snapshot().last_sequence,
        impl_->services.snapshot().last_sequence,impl_->sample_backend.snapshot().last_sequence});
    if(last>std::numeric_limits<std::uint64_t>::max()-2){error="Native IRQ registration sequence exhausted";return false;}
    try {
        auto i=impl_->irq;auto k=impl_->kind1;auto v=impl_->kind1_voice;auto t=impl_->tail;auto s=impl_->services;
        auto b=impl_->sample_backend;auto q=impl_->queue;
        AudioKind1IRQCall call;call.generation=impl_->state.generation;call.sequence=last+1;call.current=impl_->driver.capture();
        if(!execute_audio_kind1_irq(impl_->irq_profile,call,v,k,t,s,b,i,error)||
           !impl_->renew_queue(q,t,b,last+2,error))return false;
        auto state=impl_->updated_state(t,k,v,s,b,q);
        if(!impl_->driver.adopt(i.snapshot())){error="Native IRQ real registry rejected source registration effects";return false;}
        impl_->irq=std::move(i);impl_->kind1=std::move(k);impl_->kind1_voice=std::move(v);impl_->tail=std::move(t);
        impl_->services=std::move(s);impl_->sample_backend=std::move(b);impl_->queue=std::move(q);impl_->state=std::move(state);reconcile_source_runtime_after_commit();
        error.clear();return true;
    }catch(const std::bad_alloc&){error="Native IRQ registration allocation refused";return false;}
}
bool NativeAudioStartupContext::dispatch_native_clock_events(NativeSourceIRQProgress& out,std::string& error){
    if(!impl_->driver.current_thread()){error="Native IRQ dispatch requires context owner thread";return false;}
    NativeSourceClockSnapshot clock;
    if(!native_clock_snapshot(clock,error)||!impl_->driver.dispatch(clock.native_voice,clock.native.samples_played,error))return false;
    NativeSourceIRQProgress result;result.bound=impl_->driver.bound();result.delivered=impl_->driver.delivered();
    result.consumed_voice_events=impl_->driver.consumed();result.pending_voice_events=impl_->driver.pending();
    result.last_event=impl_->last_event;
    const auto& engine=impl_->tail.snapshot().engine;
    auto word=[&](unsigned at){std::uint32_t n=0;for(unsigned j=0;j<4;++j)n|=std::uint32_t(engine.bytes[at+j])<<(8*j);return n;};
    result.position=word(0x44);result.counter=word(0x48);out=result;error.clear();return true;
}
bool NativeAudioStartupContext::complete_native_resource_managers(OwnedFrontEndHeap& heap,std::string& error){
    if(impl_->state.frame_prefix.known){error="Outstanding source frame requires real callback/flush continuation before other audio mutations";return false;}
    const auto& h=heap.snapshot();const auto& own=impl_->heap.snapshot();
    if(!impl_->state.known||!impl_->driver.current_thread()||!impl_->driver.bound()||impl_->caller_return.snapshot().known||
       impl_->output.device_snapshot().voices_ever_submitted||!shares_front_end_heap_identity(heap,impl_->heap)||
       !h.known||h.execution_stopped||h.generation!=own.generation||h.last_sequence!=own.last_sequence||
       h.lower!=own.lower||h.upper!=own.upper||h.frontier!=own.frontier){
        error="Native resource completion requires same current heap identity, genuine IRQ return and fresh unplayed owners";return false;
    }
    auto last=std::max({impl_->queue.snapshot().last_sequence,impl_->irq.snapshot().last_sequence,
        impl_->tail.snapshot().last_sequence,impl_->services.snapshot().last_sequence,h.last_sequence});
    if(last>std::numeric_limits<std::uint64_t>::max()-64){error="Native resource completion sequence exhausted";return false;}
    try {
        auto nh=impl_->heap;auto i=impl_->irq;auto k=impl_->kind1;auto v=impl_->kind1_voice;
        auto t=impl_->tail;auto s=impl_->services;auto q=impl_->queue;
        auto second=impl_->second_manager;auto third=impl_->third_manager;auto caller=impl_->caller_return;
        if(!finish_second_audio_resource_manager(impl_->manager_profile,impl_->state.generation,last+1,
            impl_->first_manager,nh,i,k,v,t,s,second,error))return false;
        last=std::max({second.snapshot().last_sequence,i.snapshot().last_sequence,t.snapshot().last_sequence,nh.snapshot().last_sequence});
        if(!execute_third_audio_resource_manager(impl_->manager_profile,impl_->state.generation,last+1,
            impl_->first_manager,second,nh,i,k,v,t,s,third,error))return false;
        last=std::max({third.snapshot().last_sequence,i.snapshot().last_sequence,t.snapshot().last_sequence,nh.snapshot().last_sequence});
        if(!finish_audio_resource_caller(impl_->manager_profile,impl_->state.generation,last+1,
            impl_->first_manager,second,third,nh,i,k,v,t,s,caller,error))return false;
        last=std::max({caller.snapshot().last_sequence,t.snapshot().last_sequence,nh.snapshot().last_sequence});
        if(!impl_->renew_queue(q,t,impl_->sample_backend,last+1,error))return false;
        auto state=impl_->updated_state(t,k,v,s,impl_->sample_backend,q);
        state.second_manager=second.snapshot();state.third_manager=third.snapshot();state.caller_return=caller.snapshot();
        impl_->heap=nh;heap=nh;impl_->irq=std::move(i);impl_->kind1=std::move(k);impl_->kind1_voice=std::move(v);
        impl_->tail=std::move(t);impl_->services=std::move(s);impl_->queue=std::move(q);
        impl_->second_manager=std::move(second);impl_->third_manager=std::move(third);impl_->caller_return=std::move(caller);
        impl_->state=std::move(state);reconcile_source_runtime_after_commit();error.clear();return true;
    }catch(const std::bad_alloc&){error="Native resource completion allocation refused";return false;}
}
const AudioMenuBankSnapshot& NativeAudioStartupContext::menu_bank_snapshot()const noexcept{return impl_->menu_bank.snapshot();}
const AudioBankUploadEntrySnapshot& NativeAudioStartupContext::menu_bank_upload_snapshot()const noexcept{return impl_->menu_upload.snapshot();}
const AudioSampleTransferSnapshot& NativeAudioStartupContext::menu_sample_transfer_snapshot()const noexcept{return impl_->menu_transfer.snapshot();}
const AudioSoundRequestCapture& NativeAudioStartupContext::menu_request_snapshot()const noexcept{return impl_->menu_request;}
bool NativeAudioStartupContext::load_native_menu_bank(const std::vector<std::uint8_t>& bytes,OwnedFrontEndHeap& heap,std::string& error){
    if(!impl_||!impl_->state.known||!impl_->driver.current_thread()||!impl_->caller_return.snapshot().returned||impl_->menu_bank.snapshot().known||impl_->bank_prefix.snapshot().known||
       impl_->state.frame_prefix.known||impl_->output.device_snapshot().voices_ever_submitted||!shares_front_end_heap_identity(heap,impl_->heap)||
       heap.snapshot().generation!=impl_->heap.snapshot().generation||heap.snapshot().last_sequence!=impl_->heap.snapshot().last_sequence||heap.snapshot().frontier!=impl_->heap.snapshot().frontier){error="Menu startup requires genuine returned managers/current shared heap before scene banks or playback";return false;}
    try{auto nh=heap;auto h=impl_->headers;auto a=impl_->arena;auto q=impl_->queue;auto t=impl_->tail;auto s=impl_->services;auto b=impl_->sample_backend;auto tr=impl_->transfer_services;
        auto i=impl_->irq;auto k=impl_->kind1;auto v=impl_->kind1_voice;auto first=impl_->first_manager;auto second=impl_->second_manager;auto third=impl_->third_manager;
        OwnedAudioMenuBank menu;OwnedAudioBankUploadEntry upload;OwnedAudioSampleSource source;OwnedAudioSampleTransfer transfer;OwnedAudioBankGroup group;
        const auto step=[&](){return std::max({nh.snapshot().last_sequence,h.snapshot().last_sequence,a.snapshot().last_sequence,q.snapshot().last_sequence,t.snapshot().last_sequence,s.snapshot().last_sequence,b.snapshot().last_sequence,tr.snapshot().last_sequence,
            i.snapshot().last_sequence,k.snapshot().last_sequence,v.snapshot().last_sequence,first.snapshot().last_sequence,second.snapshot().last_sequence,third.snapshot().last_sequence,menu.snapshot().last_sequence,upload.snapshot().last_sequence,source.snapshot().sequence,transfer.snapshot().sequence});};
        if(step()>UINT64_MAX-128){error="Menu startup sequence exhausted";return false;}
        AudioMenuBankEntryCall entry;entry.current_file_bytes_observed=entry.exclusive_heap_and_headers_observed=true;entry.generation=impl_->state.generation;entry.heap_generation=nh.snapshot().generation;entry.headers_generation=h.snapshot().generation;entry.sequence=step()+1;
        if(!begin_audio_menu_bank(impl_->menu_profile,entry,bytes,nh,h,menu,error)||
           !begin_audio_menu_bank_upload(impl_->menu_profile,impl_->state.generation,step()+1,t,s,nh,h,menu,upload,error)||
           !advance_audio_bank_first_wait(impl_->completion_profile,step()+1,upload,t,s,q,b,tr,error)||
           !reserve_and_enqueue_first_audio_bank(impl_->arena_profile,impl_->queue_profile,step()+1,upload,a,q,t,s,error)||
           !borrow_audio_menu_sample_source(impl_->menu_profile,impl_->state.generation,step()+1,menu,upload,q,source,error))return false;
        AudioSampleTransferCall c;c.current_queue_and_source_observed=c.exclusive_source_observed=true;c.generation=impl_->state.generation;c.queue_generation=q.snapshot().generation;c.queue_sequence=q.snapshot().last_sequence;c.source_generation=source.snapshot().generation;c.backend_generation=b.snapshot().generation;c.sequence=step()+1;NativeAudioSampleKnownnessReceipt known;
        if(!transfer_audio_sample_preserving_knownness(impl_->transfer_profile,c,q,source,upload.snapshot().length,b,transfer,known,error)||
           !resume_and_mutate_audio_menu_table(impl_->continuation_profile,step()+1,transfer,b,q,h,menu,upload,t,s,error)||
           !finish_audio_menu_postwait(impl_->completion_profile,step()+1,upload,menu,q,b,tr,t,s,error))return false;
        if(known.unknown_bytes||known.known_bytes_copied!=menu.snapshot().sample_bytes||b.snapshot().copied_bytes!=menu.snapshot().sample_bytes){error="Menu startup sample source/copied-byte coverage differs";return false;}
        if(!rewind_completed_audio_menu_bank(impl_->menu_profile,step()+1,upload,q,b,nh,menu,error))return false;
        if(source.currently_valid()||upload.currently_valid()){error="Menu heap rewind failed to invalidate sample-phase borrows";return false;}
        const auto sequence=step()+1;
        if(!synchronize_audio_irq_engine_views(sequence,i,k,v,t,s,b,error)||!impl_->renew_queue(q,t,b,sequence+1,error))return false;
        first.state_.engine=second.state_.engine=third.state_.engine=t.snapshot().engine;
        first.state_.last_sequence=second.state_.last_sequence=third.state_.last_sequence=sequence+2;
        if(!allocate_audio_bank_group(impl_->manager_profile,impl_->state.generation,sequence+3,2,t,first,group,error))return false;
        if(!group.snapshot().allocated||group.snapshot().completed_channels!=2){error="Original menu two-channel group return unavailable";return false;}
        auto request=impl_->menu_request;for(unsigned n=0;n<4;++n){request.bytes[8+n]=std::uint8_t(group.snapshot().return_value>>(8*n));request.known[8+n]=1;}
        menu.state_.group_root=group.snapshot().return_value;menu.state_.loader_returned=true;menu.state_.next_source_address=0;menu.state_.last_sequence=sequence+3;
        menu.state_.writes.push_back({0x4d7c0,0x7b5c8,menu.state_.group_root,4});
        menu.state_.return_audio_sequence=t.snapshot().last_sequence;menu.state_.return_tail_generation=t.snapshot().generation;
        menu.state_.completed_heap_frontier=nh.snapshot().frontier;menu.state_.completed_sample_frontier=a.snapshot().head;
        menu.state_.returned_engine=t.snapshot().engine;menu.state_.returned_ring=t.snapshot().ring;
        menu.state_.returned_header=h.snapshot().headers[0];menu.return_heap_=nh;
        k.state_.storage=second.snapshot();auto state=impl_->updated_state(t,k,v,s,b,q);state.headers=h.snapshot();state.first_manager=first.snapshot();state.second_manager=second.snapshot();state.third_manager=third.snapshot();
        impl_->heap=nh;heap=nh;impl_->headers=std::move(h);impl_->arena=std::move(a);impl_->queue=std::move(q);impl_->tail=std::move(t);impl_->services=std::move(s);impl_->sample_backend=std::move(b);impl_->transfer_services=std::move(tr);
        impl_->irq=std::move(i);impl_->kind1=std::move(k);impl_->kind1_voice=std::move(v);impl_->first_manager=std::move(first);impl_->second_manager=std::move(second);impl_->third_manager=std::move(third);
        impl_->menu_bank=std::move(menu);impl_->menu_upload=std::move(upload);impl_->menu_transfer=std::move(transfer);impl_->menu_group=std::move(group);impl_->menu_request=request;impl_->state=std::move(state);error.clear();return true;
    }catch(const std::exception& x){error=x.what();return false;}
}
bool NativeAudioStartupContext::load_native_bank_metadata(const std::filesystem::path& wad,OwnedFrontEndHeap& heap,std::string& error){
    if(impl_->state.frame_prefix.known){error="Outstanding source frame requires real callback/flush continuation before other audio mutations";return false;}
    const auto& h=heap.snapshot();const auto& own=impl_->heap.snapshot();
    if(!impl_->state.known||!impl_->driver.current_thread()||!impl_->caller_return.snapshot().returned||
       impl_->bank_prefix.snapshot().known||impl_->output.device_snapshot().voices_ever_submitted||
       !shares_front_end_heap_identity(heap,impl_->heap)||!h.known||h.execution_stopped||
       h.generation!=own.generation||h.last_sequence!=own.last_sequence||h.lower!=own.lower||h.upper!=own.upper||h.frontier!=own.frontier){
        error="Native bank selection needs genuine whole caller and same current unplayed heap";return false;
    }
    const auto last=std::max({h.last_sequence,impl_->queue.snapshot().last_sequence,impl_->headers.snapshot().last_sequence,impl_->menu_bank.snapshot().last_sequence});
    if(last==std::numeric_limits<std::uint64_t>::max()){error="Native bank selection sequence exhausted";return false;}
    try {
        // Native selected-file receipt: actually open/read/parse this request.
        // Original10CDC archive-cursor history is not asserted by this adapter.
        std::ifstream selected(wad,std::ios::binary);
        if(!selected){error="Native selected bank WAD unavailable";return false;}
        const std::vector<std::uint8_t> bytes((std::istreambuf_iterator<char>(selected)),{});
        if(selected.bad()){error="Native selected bank WAD read failed";return false;}
        AudioBankLayout layout;if(!parse_audio_bank_layout(bytes.data(),bytes.size(),layout,error))return false;
        std::uint64_t hash=14695981039346656037ULL;for(auto byte:bytes)hash=(hash^byte)*1099511628211ULL;
        auto nh=impl_->heap;auto headers=impl_->headers;auto prefix=impl_->bank_prefix;
        AudioBankLoadPrefixCall call;
        call.actual17F30_entry_observed=call.current_selected_archive_read_observed=true;
        call.current_engine_binding_observed=call.exclusive_heap_and_headers_observed=true;
        call.generation=impl_->state.generation;call.heap_generation=nh.snapshot().generation;
        call.headers_generation=headers.snapshot().generation;call.engine_generation=impl_->caller_return.snapshot().generation;
        call.sequence=last+1;call.engine_coordinate=impl_->tail.snapshot().engine.coordinate;
        if(impl_->menu_bank.snapshot().loader_returned){
            if(!execute_audio_bank_load_prefix_after_menu_bytes(impl_->bank_profile,call,bytes,impl_->menu_bank,
                impl_->tail,impl_->services,nh,headers,prefix,error))return false;
        }else if(!execute_audio_bank_load_prefix_after_caller_bytes(impl_->bank_profile,call,bytes,impl_->caller_return,
            impl_->tail,impl_->services,nh,headers,prefix,error))return false;
        // Bind the recovered metadata to the same immutable native read.
        if(prefix.snapshot().original_layout.declared_chunk!=layout.declared_chunk||
           prefix.snapshot().original_layout.wad_payload_offset!=layout.wad_payload_offset){
            error="Native selected bank WAD changed between selection and recovered read";return false;
        }
        auto globals=impl_->stream_globals;const auto& actualPrefix=prefix.snapshot();
        if(!impl_->cold_reset.returned||!globals.known||globals.generation!=impl_->state.generation)
            {error="Native metadata requires actual cold reset stream globals";return false;}
        if(actualPrefix.auxiliary_coordinate_known){globals.auxiliary=actualPrefix.auxiliary_coordinate;globals.auxiliary_writer=0x4C99C;}
        if(actualPrefix.directory_coordinate_known){globals.directory=actualPrefix.directory_coordinate;globals.directory_writer=0x4CC94;}
        globals.last_sequence=actualPrefix.last_sequence;
        auto state=impl_->state;state.headers=headers.snapshot();state.bank_prefix=prefix.snapshot();
        state.selected_wad_bytes=bytes.size();state.selected_wad_fnv1a=hash;
        impl_->stream_globals=globals;
        impl_->heap=nh;heap=nh;impl_->headers=std::move(headers);impl_->bank_prefix=std::move(prefix);
        impl_->state=std::move(state);reconcile_source_runtime_after_commit();error.clear();return true;
    }catch(const std::bad_alloc&){error="Native selected bank metadata allocation refused";return false;}
}
bool NativeAudioStartupContext::load_native_bank_metadata(OwnedSelectedWadStream& archive,OwnedFrontEndHeap& heap,std::string& error){
    error.clear();const auto& ar=archive.snapshot();const auto& h=heap.snapshot();const auto& own=impl_->heap.snapshot();
    const auto& witness=archive.heap_witness_.snapshot();const auto& caller=impl_->caller_return.snapshot();
    const auto& bytes=archive.image_;
    if(!impl_->state.known||!impl_->driver.current_thread()||impl_->state.frame_prefix.known||
       !caller.returned||impl_->bank_prefix.snapshot().known||impl_->output.device_snapshot().voices_ever_submitted||
       !ar.known||!ar.pending||ar.payload_read||ar.tag_word!=0x53505358||ar.next_source_address!=0x17F30||
       ar.cursor!=ar.payload_offset||!bytes||!h.known||h.execution_stopped||h.generation!=own.generation||
       h.last_sequence<own.last_sequence||h.frontier<caller.completed_heap_frontier||
       !shares_front_end_heap_identity(heap,impl_->heap)||!shares_front_end_heap_identity(heap,archive.heap_witness_)||
       h.generation!=witness.generation||h.last_sequence!=witness.last_sequence||h.frontier!=witness.frontier||
       h.lower!=witness.lower||h.upper!=witness.upper||ar.payload_offset>bytes->size()||
       ar.payload_bytes>bytes->size()-ar.payload_offset)
        {error="Native XSPS requires current immutable stream/shared heap/unplayed caller";return false;}
    const auto last=std::max({h.last_sequence,ar.last_sequence,impl_->queue.snapshot().last_sequence,
        impl_->headers.snapshot().last_sequence,caller.last_sequence,impl_->menu_bank.snapshot().last_sequence});
    if(last>=std::numeric_limits<std::uint64_t>::max()-1){error="Native streamed metadata sequence exhausted";return false;}
    try {
        AudioBankLayout layout;if(!parse_audio_bank_layout(bytes->data(),bytes->size(),layout,error))return false;
        if(layout.wad_payload_offset!=ar.payload_offset||layout.declared_chunk_bytes!=ar.payload_bytes)
            {error="Native XSPS layout differs from current pending header";return false;}
        auto nh=heap;auto headers=impl_->headers;auto prefix=impl_->bank_prefix;auto next_archive=archive;
        AudioBankLoadPrefixCall call;
        call.actual17F30_entry_observed=call.current_selected_archive_read_observed=true;
        call.current_engine_binding_observed=call.exclusive_heap_and_headers_observed=true;
        call.generation=impl_->state.generation;call.heap_generation=nh.snapshot().generation;
        call.headers_generation=headers.snapshot().generation;call.engine_generation=caller.generation;
        call.sequence=last+1;call.engine_coordinate=impl_->tail.snapshot().engine.coordinate;
        if(impl_->menu_bank.snapshot().loader_returned){
            if(!execute_audio_bank_load_prefix_after_menu_bytes(impl_->bank_profile,call,*bytes,impl_->menu_bank,
                impl_->tail,impl_->services,nh,headers,prefix,error))return false;
        }else if(!execute_audio_bank_load_prefix_after_caller_bytes(impl_->bank_profile,call,*bytes,impl_->caller_return,
            impl_->tail,impl_->services,nh,headers,prefix,error))return false;
        if(prefix.snapshot().original_layout.wad_payload_offset!=ar.payload_offset||
           prefix.snapshot().original_layout.declared_chunk!=layout.declared_chunk)
            {error="Native streamed XSPS read differs from immutable input";return false;}
        auto globals=impl_->stream_globals;const auto& actualPrefix=prefix.snapshot();
        if(!impl_->cold_reset.returned||!globals.known||globals.generation!=impl_->state.generation)
            {error="Native metadata requires actual cold reset stream globals";return false;}
        if(actualPrefix.auxiliary_coordinate_known){globals.auxiliary=actualPrefix.auxiliary_coordinate;globals.auxiliary_writer=0x4C99C;}
        if(actualPrefix.directory_coordinate_known){globals.directory=actualPrefix.directory_coordinate;globals.directory_writer=0x4CC94;}
        globals.last_sequence=actualPrefix.last_sequence;
        auto state=impl_->state;state.headers=headers.snapshot();state.bank_prefix=prefix.snapshot();
        std::uint64_t hash=14695981039346656037ULL;for(auto byte:*bytes)hash=(hash^byte)*1099511628211ULL;
        state.selected_wad_bytes=bytes->size();state.selected_wad_fnv1a=hash;
        next_archive.state_.cursor=ar.payload_offset+ar.payload_bytes;next_archive.state_.payload_read=true;
        next_archive.state_.last_sequence=prefix.snapshot().last_sequence;next_archive.heap_witness_=nh;
        // The archive stays pending at17F30. Upload/180A8->17A1C is NOT implied.
        static_assert(std::is_nothrow_move_assignable<NativeAudioStartupSnapshot>::value,"Stream state must not allocate at commit");
        static_assert(std::is_nothrow_move_assignable<OwnedAudioBankLoadPrefix>::value,"Stream prefix must not allocate at commit");
        static_assert(std::is_nothrow_move_assignable<OwnedSelectedWadStream>::value,"Stream owner must not allocate at commit");
        impl_->stream_globals=globals;
        impl_->heap=nh;heap=nh;impl_->headers=std::move(headers);impl_->bank_prefix=std::move(prefix);
        impl_->bank_stream_image=bytes;impl_->bank_stream_generation=ar.generation;
        impl_->bank_stream_header=ar.header_offset;impl_->bank_stream_read_sequence=next_archive.state_.last_sequence;
        impl_->bank_stream_read_heap=nh.snapshot();
        impl_->state=std::move(state);reconcile_source_runtime_after_commit();archive=std::move(next_archive);return true;
    }catch(const std::bad_alloc&){error="Native streamed XSPS metadata allocation refused";return false;}
}
bool NativeAudioStartupContext::upload_native_first_bank(std::string& error){
    if(impl_->state.frame_prefix.known){error="Outstanding source frame requires real callback/flush continuation before other audio mutations";return false;}
    if(!impl_->state.known||!impl_->driver.current_thread()||!impl_->bank_prefix.snapshot().pending_upload||
       impl_->first_bank_upload.snapshot().known||impl_->output.device_snapshot().voices_ever_submitted){
        error="Native bank upload requires genuine selected pending metadata before playback";return false;
    }
    try {
        auto p=impl_->bank_prefix;auto h=impl_->headers;auto a=impl_->arena;auto q=impl_->queue;
        auto t=impl_->tail;auto s=impl_->services;auto b=impl_->sample_backend;auto services=impl_->transfer_services;
        auto i=impl_->irq;auto k=impl_->kind1;auto v=impl_->kind1_voice;
        OwnedAudioBankUploadEntry upload;OwnedAudioSampleSource source;OwnedAudioSampleTransfer transfer;
        auto step=[&](){return std::max({p.snapshot().last_sequence,h.snapshot().last_sequence,a.snapshot().last_sequence,
            q.snapshot().last_sequence,t.snapshot().last_sequence,s.snapshot().last_sequence,b.snapshot().last_sequence,
            services.snapshot().last_sequence,upload.snapshot().last_sequence,source.snapshot().sequence,transfer.snapshot().sequence});};
        if(step()>std::numeric_limits<std::uint64_t>::max()-64){error="Native bank upload sequence exhausted";return false;}
        const bool admitted=impl_->menu_bank.snapshot().loader_returned?
            begin_audio_bank_upload_after_menu(impl_->bank_profile,impl_->state.generation,step()+1,impl_->menu_bank,t,s,impl_->heap,h,p,upload,error):
            begin_audio_bank_upload(impl_->bank_profile,impl_->state.generation,step()+1,impl_->caller_return,t,s,impl_->heap,h,p,upload,error);
        if(!admitted||!advance_audio_bank_first_wait(impl_->completion_profile,step()+1,upload,t,s,q,b,services,error)||
           !reserve_and_enqueue_first_audio_bank(impl_->arena_profile,impl_->queue_profile,step()+1,upload,a,q,t,s,error)||
           !borrow_audio_bank_sample_source(impl_->bank_profile,impl_->state.generation,step()+1,p,upload,q,source,error))return false;
        AudioSampleTransferCall call;call.current_queue_and_source_observed=call.exclusive_source_observed=true;
        call.generation=impl_->state.generation;call.queue_generation=q.snapshot().generation;
        call.queue_sequence=q.snapshot().last_sequence;call.source_generation=source.snapshot().generation;
        call.backend_generation=b.snapshot().generation;call.sequence=step()+1;
        NativeAudioSampleKnownnessReceipt knownness;
        if(!transfer_audio_sample_preserving_knownness(impl_->transfer_profile,call,q,source,upload.snapshot().length,b,transfer,knownness,error)||
           !resume_and_mutate_audio_bank_table(impl_->continuation_profile,step()+1,transfer,b,q,h,p,upload,t,s,error)||
           !finish_audio_bank_postwait(impl_->completion_profile,step()+1,upload,p,q,b,services,t,s,error))return false;
        const auto sequence=step()+1;
        if(!synchronize_audio_irq_engine_views(sequence,i,k,v,t,s,b,error)||!impl_->renew_queue(q,t,b,sequence+1,error))return false;
        auto state=impl_->updated_state(t,k,v,s,b,q);state.headers=h.snapshot();state.bank_prefix=p.snapshot();state.first_bank_upload=upload.snapshot();
        impl_->bank_prefix=std::move(p);impl_->headers=std::move(h);impl_->arena=std::move(a);impl_->queue=std::move(q);
        impl_->tail=std::move(t);impl_->services=std::move(s);impl_->sample_backend=std::move(b);impl_->transfer_services=std::move(services);
        impl_->irq=std::move(i);impl_->kind1=std::move(k);impl_->kind1_voice=std::move(v);
        impl_->first_bank_upload=std::move(upload);impl_->first_bank_source=std::move(source);impl_->first_bank_transfer=std::move(transfer);impl_->first_bank_knownness=knownness;
        impl_->state=std::move(state);reconcile_source_runtime_after_commit();error.clear();return true;
    }catch(const std::bad_alloc&){error="Native bank upload allocation refused";return false;}
}
bool NativeAudioStartupContext::upload_native_second_bank(std::string& error){
    if(impl_->state.frame_prefix.known){error="Outstanding source frame requires real callback/flush continuation before other audio mutations";return false;}
    if(!impl_->state.known||!impl_->driver.current_thread()||!impl_->first_bank_upload.snapshot().postwait_finished||
       impl_->second_bank_upload.snapshot().known||impl_->output.device_snapshot().voices_ever_submitted){
        error="Native second bank requires genuine first returned bank before playback";return false;
    }
    try {
        auto p=impl_->bank_prefix;auto h=impl_->headers;auto a=impl_->arena;auto q=impl_->queue;
        auto t=impl_->tail;auto s=impl_->services;auto b=impl_->sample_backend;auto services=impl_->transfer_services;
        auto i=impl_->irq;auto k=impl_->kind1;auto v=impl_->kind1_voice;
        OwnedAudioBankUploadEntry upload;OwnedAudioSampleSource source;OwnedAudioSampleTransfer transfer;
        auto step=[&](){return std::max({p.snapshot().last_sequence,h.snapshot().last_sequence,a.snapshot().last_sequence,
            q.snapshot().last_sequence,t.snapshot().last_sequence,s.snapshot().last_sequence,b.snapshot().last_sequence,
            services.snapshot().last_sequence,impl_->first_bank_upload.snapshot().last_sequence,upload.snapshot().last_sequence,source.snapshot().sequence,transfer.snapshot().sequence});};
        if(step()>std::numeric_limits<std::uint64_t>::max()-64){error="Native bank upload sequence exhausted";return false;}
        if(!begin_second_audio_bank(impl_->bank_profile,impl_->state.generation,step()+1,impl_->first_bank_upload,t,s,a,impl_->heap,h,p,upload,error)||
           !advance_audio_bank_first_wait(impl_->completion_profile,step()+1,upload,t,s,q,b,services,error)||
           !reserve_and_enqueue_first_audio_bank(impl_->arena_profile,impl_->queue_profile,step()+1,upload,a,q,t,s,error)||
           !borrow_audio_bank_sample_source(impl_->bank_profile,impl_->state.generation,step()+1,p,upload,q,source,error))return false;
        AudioSampleTransferCall call;call.current_queue_and_source_observed=call.exclusive_source_observed=true;
        call.generation=impl_->state.generation;call.queue_generation=q.snapshot().generation;
        call.queue_sequence=q.snapshot().last_sequence;call.source_generation=source.snapshot().generation;
        call.backend_generation=b.snapshot().generation;call.sequence=step()+1;
        NativeAudioSampleKnownnessReceipt knownness;
        if(!transfer_audio_sample_preserving_knownness(impl_->transfer_profile,call,q,source,upload.snapshot().length,b,transfer,knownness,error)||
           !resume_and_mutate_audio_bank_table(impl_->continuation_profile,step()+1,transfer,b,q,h,p,upload,t,s,error)||
           !finish_audio_bank_postwait(impl_->completion_profile,step()+1,upload,p,q,b,services,t,s,error))return false;
        const auto sequence=step()+1;
        if(!synchronize_audio_irq_engine_views(sequence,i,k,v,t,s,b,error)||!impl_->renew_queue(q,t,b,sequence+1,error))return false;
        auto state=impl_->updated_state(t,k,v,s,b,q);state.headers=h.snapshot();state.bank_prefix=p.snapshot();state.second_bank_upload=upload.snapshot();
        impl_->bank_prefix=std::move(p);impl_->headers=std::move(h);impl_->arena=std::move(a);impl_->queue=std::move(q);
        impl_->tail=std::move(t);impl_->services=std::move(s);impl_->sample_backend=std::move(b);impl_->transfer_services=std::move(services);
        impl_->irq=std::move(i);impl_->kind1=std::move(k);impl_->kind1_voice=std::move(v);
        impl_->second_bank_upload=std::move(upload);impl_->second_bank_source=std::move(source);impl_->second_bank_transfer=std::move(transfer);impl_->second_bank_knownness=knownness;
        impl_->state=std::move(state);reconcile_source_runtime_after_commit();error.clear();return true;
    }catch(const std::bad_alloc&){error="Native bank upload allocation refused";return false;}
}
bool NativeAudioStartupContext::finish_native_bank_loading(OwnedFrontEndHeap& heap,std::string& error){
    if(impl_->state.frame_prefix.known){error="Outstanding source frame requires real callback/flush continuation before other audio mutations";return false;}
    const auto& own=impl_->heap.snapshot();const auto& external=heap.snapshot();
    const auto& prefix=impl_->bank_prefix.snapshot();
    if(!impl_->state.known||!impl_->driver.current_thread()||impl_->output.device_snapshot().voices_ever_submitted||
       !prefix.known||prefix.heap_rewind_performed||!shares_front_end_heap_identity(heap,impl_->heap)||
       !external.known||external.execution_stopped||external.generation!=own.generation||
       external.last_sequence!=own.last_sequence||external.lower!=own.lower||external.upper!=own.upper||external.frontier!=own.frontier){
        error="Native bank cleanup requires same current unplayed private heap and completed banks";return false;
    }
    const bool second_owner=impl_->second_bank_upload.snapshot().known;
    const auto& last=second_owner?impl_->second_bank_upload:impl_->first_bank_upload;
    const auto sequence=std::max({prefix.last_sequence,own.last_sequence,last.snapshot().last_sequence,
        impl_->queue.snapshot().last_sequence,impl_->sample_backend.snapshot().last_sequence});
    if(sequence==std::numeric_limits<std::uint64_t>::max()){
        error="Native bank cleanup sequence exhausted";return false;
    }
    try {
        auto nh=impl_->heap;auto np=impl_->bank_prefix;
        auto first=impl_->first_bank_source;auto second=impl_->second_bank_source;
        std::vector<OwnedAudioSampleSource*> sources;
        if(impl_->first_bank_upload.snapshot().known)sources.push_back(&first);
        if(second_owner)sources.push_back(&second);
        // All allocating public bookkeeping must precede shared marker expiry.
        // This is a closed owner-thread final phase, not rollback of expiry.
        auto state=impl_->state;
        const auto retained=std::size_t(prefix.original_layout.rewind_relative_offset);
        if(retained>state.bank_prefix.chunk.bytes.size()||retained>state.bank_prefix.chunk.known.size()){
            error="Native cleanup retained metadata outside original chunk";return false;
        }
        state.bank_prefix.chunk.bytes.resize(retained);state.bank_prefix.chunk.known.resize(retained);
        state.bank_prefix.heap_rewind_performed=true;state.bank_prefix.next_source_address=0x180A8;
        state.bank_prefix.last_sequence=sequence+1;
        static_assert(std::is_nothrow_move_assignable<OwnedAudioBankLoadPrefix>::value,"prefix commit must not allocate");
        static_assert(std::is_nothrow_move_assignable<OwnedAudioSampleSource>::value,"source commit must not allocate");
        static_assert(std::is_nothrow_move_assignable<NativeAudioStartupSnapshot>::value,"snapshot commit must not allocate");
        static_assert(std::is_nothrow_copy_assignable<OwnedFrontEndHeap>::value,"heap commit must not allocate");
        if(!rewind_completed_audio_bank_loader(impl_->bank_profile,sequence+1,last,impl_->queue,impl_->sample_backend,nh,np,sources,error))return false;
        // Irreversible shared expiry has succeeded: only scalar/noexcept moves remain.
        state.bank_sample_borrows_expired=!first.currently_valid()&&(!second_owner||!second.currently_valid());
        heap=nh;impl_->heap=nh;impl_->bank_prefix=std::move(np);
        impl_->first_bank_source=std::move(first);impl_->second_bank_source=std::move(second);
        impl_->state=std::move(state);reconcile_source_runtime_after_commit();error.clear();return true;
    }catch(const std::bad_alloc&){error="Native bank cleanup allocation refused before shared expiry";return false;}
}
bool NativeAudioStartupContext::matches_loaded_scene_stream(const OwnedSelectedWadStream& archive,
    const OwnedFrontEndHeap& heap)const noexcept{
    const auto& ar=archive.snapshot();const auto& h=heap.snapshot();const auto& own=impl_->heap.snapshot();
    const auto& f=impl_->bank_prefix.snapshot();
    return impl_->state.known&&impl_->driver.current_thread()&&!impl_->state.frame_prefix.known&&
        impl_->caller_return.snapshot().returned&&impl_->state.bank_sample_borrows_expired&&
        impl_->bank_stream_image&&archive.image_==impl_->bank_stream_image&&ar.known&&
        ar.generation==impl_->bank_stream_generation&&f.known&&f.next_source_address==0x17A1C&&
        f.generation==impl_->state.generation&&f.heap_generation==h.generation&&
        f.heap_rewind_performed&&!f.pending_upload&&h.known&&own.known&&!h.execution_stopped&&!own.execution_stopped&&
        h.generation==own.generation&&h.lower==own.lower&&h.upper==own.upper&&h.frontier>=own.frontier&&
        h.last_sequence>=own.last_sequence&&shares_front_end_heap_identity(heap,impl_->heap)&&
        shares_front_end_heap_identity(heap,archive.heap_witness_);
}
bool NativeAudioStartupContext::execute_loaded_scene_group_binding(std::uint64_t generation,std::uint64_t sequence,
    OwnedSelectedWadStream& archive,const OwnedFrontEndHeap& heap,OwnedDpsxLoadPrefix& out,
    OwnedDpsxGroupPending& pending,NativeSceneGroupBindingReceipt& receipt,std::string& error){
    error.clear();const auto& s=out.state_;const auto& ar=archive.snapshot();const auto& p=pending.state_;
    const auto& call=p.stream;const auto& h=heap.snapshot();
    auto sameHeap=[&](const OwnedFrontEndHeap& witness){const auto& w=witness.snapshot();return
        shares_front_end_heap_identity(heap,witness)&&w.known&&!w.execution_stopped&&w.generation==h.generation&&
        w.lower==h.lower&&w.upper==h.upper&&w.frontier==h.frontier&&w.last_sequence==h.last_sequence;};
    if(!matches_loaded_scene_stream(archive,heap)||!s.known||s.next_source_address!=0x4D69C||
       !call.known||!call.callee_pending||call.next_source_address!=0x4D69C||call.caller!=0x19128||
       call.return_address!=0x19130||p.returned||call.generation!=s.generation||call.sequence!=s.last_sequence||
       call.end_cursor!=s.cursor||out.image_!=archive.image_||pending.image_!=archive.image_||
       !sameHeap(out.heap_witness_)||!sameHeap(pending.heap_witness_)||!sameHeap(archive.heap_witness_)||
       !ar.pending||!ar.payload_read||ar.tag_word!=0x44505358||ar.next_source_address!=0x183D8||
       ar.payload_offset!=s.payload_offset||ar.payload_bytes!=s.declared_bytes||ar.cursor!=ar.payload_offset+ar.payload_bytes||
       !generation||generation<=s.generation||!sequence||sequence<=s.last_sequence||sequence<=ar.last_sequence||
       sequence<=h.last_sequence||sequence<=receipt.sequence)
        {error="Scene group requires actual private4D69C arguments/current bank archive/heap/order";return false;}
    const auto& bs=impl_->headers.snapshot();const auto& header=bs.headers[2];
    auto known=[](const AudioEngineRegion& region,std::size_t at,std::size_t size){return
        at<=region.bytes.size()&&size<=region.bytes.size()-at&&region.bytes.size()==region.known.size()&&
        std::all_of(region.known.begin()+at,region.known.begin()+at+size,[](std::uint8_t v){return v!=0;});};
    auto word=[](const std::vector<std::uint8_t>& bytes,std::size_t at){return std::uint32_t(bytes[at])|
        std::uint32_t(bytes[at+1])<<8|std::uint32_t(bytes[at+2])<<16|std::uint32_t(bytes[at+3])<<24;};
    if(!bs.known||bs.generation!=impl_->bank_prefix.snapshot().headers_generation||sequence<=bs.last_sequence||bs.heap_generation!=h.generation||bs.table.coordinate!=0x78884||!known(bs.table,8,4)||
       word(bs.table.bytes,8)!=header.coordinate||!header.coordinate||!known(header,0,16))
        {error="Scene group actual7888C table/header knownness unavailable";return false;}
    NativeSceneGroupBindingReceipt nr;nr.generation=generation;nr.sequence=sequence;
    nr.header=header.coordinate;nr.count=word(header.bytes,0);nr.primary=call.a1;nr.secondary=call.a0;
    // Read header+0 BEFORE the A0/A1 gates, exactly like4D69C. Table reset/NULL
    // is not fabricated: this interface requires the actual retained owner.
    if(nr.count){const auto& first=impl_->first_bank_upload.snapshot();
        const auto& u=(first.known&&first.index==2)?first:impl_->second_bank_upload.snapshot();
        if(!u.known||u.index!=2||u.header_coordinate!=header.coordinate||u.headers_generation!=bs.generation||
           u.count!=nr.count||!u.table_mutated||!u.postwait_finished||!u.event_delivered){
            error="Scene group nonzero header lacks genuine completed second-bank publication";return false;
        }
    }
    const bool change=nr.count&&nr.secondary&&nr.primary;
    std::size_t primaryOffset=0;
    if(change){
        if(nr.primary<s.base){error="Scene group primary precedes owned DPSX";return false;}
        primaryOffset=nr.primary-s.base;
        if(primaryOffset>s.bytes.size()||4>s.bytes.size()-primaryOffset||s.bytes.size()!=s.known_bytes.size()||
           !std::all_of(s.known_bytes.begin()+primaryOffset,s.known_bytes.begin()+primaryOffset+4,[](std::uint8_t v){return v!=0;}))
            {error="Scene group primary length unknown/truncated";return false;}
        nr.denominator=nr.count<<4;
        if(!nr.denominator){error="Scene group source BREAK7 at4D6E0: native atomic refusal";return false;}
        nr.quotient=word(s.bytes,primaryOffset)/nr.denominator;
    }
    try{
        auto next=out;auto na=archive;auto np=pending;auto nh=impl_->headers;auto ns=impl_->state;
        auto& st=next.state_;
        auto put=[](std::vector<std::uint8_t>& bytes,std::size_t at,std::uint32_t value){
            for(unsigned i=0;i<4;++i)bytes[at+i]=std::uint8_t(value>>(8*i));};
        if(change){
            st.writes.push_back({0x4D6E8,0x78898,nr.secondary,4});st.writes.push_back({0x4D6EC,0x7889C,nr.primary,4});
            st.writes.push_back({0x4D6F4,nr.primary,nr.quotient,4});
            put(st.bytes,primaryOffset,nr.quotient);
            put(nh.state_.headers[2].bytes,8,nr.primary);put(nh.state_.headers[2].bytes,4,1);
            st.writes.push_back({0x4D6F8,header.coordinate+8,nr.primary,4});
            st.writes.push_back({0x4D6FC,header.coordinate+4,1,4});
            nh.state_.last_sequence=std::max(nh.state_.last_sequence,sequence);
            ns.headers=nh.snapshot();
        }
        // Real JR4D700 returns19130; J19130 plus its NOP reaches19170.
        st.generation=generation;st.last_sequence=sequence;st.next_source_address=0x19170;
        na.state_.last_sequence=sequence;na.heap_witness_=heap;np.state_.returned=true;nr.known=true;nr.changed=change;
        static_assert(std::is_nothrow_move_assignable_v<OwnedDpsxLoadPrefix>);
        static_assert(std::is_nothrow_move_assignable_v<OwnedSelectedWadStream>);
        static_assert(std::is_nothrow_move_assignable_v<OwnedDpsxGroupPending>);
        static_assert(std::is_nothrow_move_assignable_v<OwnedAudioBankHeaders>);
        static_assert(std::is_nothrow_move_assignable_v<NativeAudioStartupSnapshot>);
        static_assert(std::is_nothrow_copy_assignable_v<NativeSceneGroupBindingReceipt>);
        if(change){impl_->headers=std::move(nh);impl_->state=std::move(ns);impl_->scene_group=nr;impl_->scene_group_image=out.image_;}
        out=std::move(next);archive=std::move(na);pending=std::move(np);receipt=nr;return true;
    }catch(const std::bad_alloc&){error="Scene group allocation refused before cross-owner publication";return false;}
}
const NativeSceneGroupBindingReceipt* NativeAudioStartupContext::live_scene_group_binding()const noexcept{
    return impl_&&impl_->scene_group.known?&impl_->scene_group:nullptr;
}
bool NativeAudioStartupContext::read_scene_group_globals(std::uint32_t& secondary,std::uint32_t& primary,std::string& error)const{
    if(!impl_||!impl_->state.known||!impl_->cold_reset.returned){error="Scene audio group globals actual reset unavailable";return false;}
    std::uint32_t s=0,p=0;bool sk=false,pk=false;
    for(const auto& write:impl_->cold_reset.writes){
        if(write.pc==0x4c68c&&write.coordinate==0x78898&&write.width==4&&!write.native_control){s=write.value;sk=true;}
        if(write.pc==0x4c690&&write.coordinate==0x7889c&&write.width==4&&!write.native_control){p=write.value;pk=true;}
    }
    if(!sk||!pk){error="Scene audio group reset field receipts missing";return false;}
    if(impl_->scene_group.known&&impl_->scene_group.changed){s=impl_->scene_group.secondary;p=impl_->scene_group.primary;}
    secondary=s;primary=p;error.clear();return true;
}
bool NativeAudioStartupContext::read_loaded_scene_bank_flags(const OwnedSelectedWadStream& archive,
    const OwnedFrontEndHeap& heap,std::uint32_t& out,std::string& error)const{
    error.clear();
    if(!matches_loaded_scene_stream(archive,heap)){
        error="Scene bank flags require the actual completed bank archive/heap origin";return false;
    }
    const auto& f=impl_->bank_prefix.snapshot();
    if(f.chunk.bytes.size()<4||f.chunk.known.size()<4||
       std::any_of(f.chunk.known.begin(),f.chunk.known.begin()+4,[](std::uint8_t v){return v==0;})){
        error="Scene bank flags retained header is unavailable";return false;
    }
    const auto value=std::uint32_t(f.chunk.bytes[0])|std::uint32_t(f.chunk.bytes[1])<<8|
        std::uint32_t(f.chunk.bytes[2])<<16|std::uint32_t(f.chunk.bytes[3])<<24;
    bool published=false;
    for(const auto& w:f.writes)if(w.source_address==0x17F58&&w.coordinate==0x79180&&w.width==4){
        if(published||w.value!=value||w.value!=f.original_layout.flags){
            error="Scene bank flags source publication is inconsistent";return false;
        }
        published=true;
    }
    if(!published){error="Scene bank flags lack actual source17F58 publication";return false;}
    out=value;return true;
}
bool NativeAudioStartupContext::complete_native_bank_stream(OwnedSelectedWadStream& archive,const OwnedFrontEndHeap& heap,std::string& error){
    error.clear();const auto& ar=archive.snapshot();const auto& h=heap.snapshot();const auto& own=impl_->heap.snapshot();
    const auto& f=impl_->bank_prefix.snapshot();const auto& bytes=archive.image_;
    const auto& w=archive.heap_witness_.snapshot();const auto& saved=impl_->bank_stream_read_heap;
    const auto same_numbers=[](const FrontEndHeapSnapshot& a,const FrontEndHeapSnapshot& b){
        return a.known&&b.known&&!a.execution_stopped&&!b.execution_stopped&&a.generation==b.generation&&
            a.last_sequence==b.last_sequence&&a.lower==b.lower&&a.upper==b.upper&&a.frontier==b.frontier;
    };
    if(!impl_->state.known||!impl_->driver.current_thread()||impl_->state.frame_prefix.known||
       impl_->output.device_snapshot().voices_ever_submitted||!impl_->caller_return.snapshot().returned||
       !bytes||bytes!=impl_->bank_stream_image||!ar.known||!ar.pending||!ar.payload_read||
       ar.generation!=impl_->bank_stream_generation||ar.header_offset!=impl_->bank_stream_header||
       ar.last_sequence!=impl_->bank_stream_read_sequence||ar.tag_word!=0x53505358||ar.next_source_address!=0x17F30||
       !f.known||f.generation!=impl_->state.generation||f.heap_generation!=h.generation||
       f.completed_caller_generation!=impl_->caller_return.snapshot().generation||
       !f.heap_rewind_performed||f.pending_upload||f.next_source_address!=0x180A8||
       !same_numbers(h,own)||!same_numbers(w,saved)||
       !shares_front_end_heap_identity(heap,impl_->heap)||!shares_front_end_heap_identity(heap,archive.heap_witness_)||
       h.frontier!=f.chunk.coordinate+f.original_layout.rewind_relative_offset||
       ar.payload_offset!=f.original_layout.wad_payload_offset||ar.payload_bytes!=f.original_layout.declared_chunk_bytes||
       ar.payload_offset>bytes->size()||ar.payload_bytes>bytes->size()-ar.payload_offset||
       ar.cursor!=ar.payload_offset+ar.payload_bytes||f.original_layout.declared_chunk.size()!=ar.payload_bytes||
       !std::equal(f.original_layout.declared_chunk.begin(),f.original_layout.declared_chunk.end(),
                   bytes->begin()+static_cast<std::size_t>(ar.payload_offset))) {
        error="Native XSPS completion requires genuine same-stream cleanup/savedS5/current heap";return false;
    }
    unsigned expected=0,completed=0;
    const OwnedAudioBankUploadEntry* uploads[]={&impl_->first_bank_upload,&impl_->second_bank_upload};
    for(const auto& bank:f.original_layout.banks)if(bank.source_upload_called){
        ++expected;unsigned matches=0;
        for(const auto* owner:uploads){const auto& u=owner->snapshot();
            if(u.known&&u.index==bank.index&&u.prefix_generation==f.generation&&u.heap_generation==h.generation&&
               u.postwait_finished&&u.event_delivered&&!owner->currently_valid())++matches;
        }
        if(matches!=1){error="Native XSPS selected bank return/expired owner unavailable";return false;}
    }
    for(const auto* owner:uploads)if(owner->snapshot().known)++completed;
    if(completed!=expected||impl_->first_bank_source.currently_valid()||impl_->second_bank_source.currently_valid()||
       (expected&&!impl_->state.bank_sample_borrows_expired)||impl_->queue.snapshot().pending_transfer||
       impl_->sample_backend.snapshot().event_pending){error="Native XSPS live sample/queue phase not complete";return false;}
    const auto last=std::max({ar.last_sequence,f.last_sequence,h.last_sequence,impl_->queue.snapshot().last_sequence,
        impl_->sample_backend.snapshot().last_sequence,impl_->headers.snapshot().last_sequence});
    if(last==std::numeric_limits<std::uint64_t>::max()){error="Native XSPS completion sequence exhausted";return false;}
    try {
        auto prefix=impl_->bank_prefix;auto next_archive=archive;auto state=impl_->state;
        // Original180A8 J17A1C and180AC NOP. Exact-frontier admission above is
        // modern owner policy; the original ignores the raw1082C return.
        prefix.state_.next_source_address=0x17A1C;prefix.state_.last_sequence=last+1;
        state.bank_prefix=prefix.snapshot();next_archive.state_.pending=false;
        next_archive.state_.next_source_address=0x17A1C;next_archive.state_.last_sequence=last+1;
        next_archive.heap_witness_=heap;
        static_assert(std::is_nothrow_move_assignable<OwnedAudioBankLoadPrefix>::value,"Jump prefix must not allocate at commit");
        static_assert(std::is_nothrow_move_assignable<NativeAudioStartupSnapshot>::value,"Jump context must not allocate at commit");
        static_assert(std::is_nothrow_move_assignable<OwnedSelectedWadStream>::value,"Jump archive must not allocate at commit");
        impl_->bank_prefix=std::move(prefix);impl_->state=std::move(state);reconcile_source_runtime_after_commit();archive=std::move(next_archive);return true;
    }catch(const std::bad_alloc&){error="Native XSPS completion allocation refused before publication";return false;}
}
const NativeAudioSampleKnownnessReceipt& NativeAudioStartupContext::bank_sample_knownness(unsigned bank)const noexcept{
    if(bank>=1&&bank<=2){
        if(impl_->first_bank_upload.snapshot().known&&impl_->first_bank_upload.snapshot().index==bank)return impl_->first_bank_knownness;
        if(impl_->second_bank_upload.snapshot().known&&impl_->second_bank_upload.snapshot().index==bank)return impl_->second_bank_knownness;
    }
    return impl_->empty_bank_knownness;
}
bool NativeAudioStartupContext::decode_native_bank_one_shot(unsigned bank,unsigned index,NativePcmAudio& out,std::string& error,BankLoop* loop)const{
    auto fail=[&](const char* text){error=text;return false;};
    if(!impl_->state.known||!impl_->driver.current_thread()||bank>3)
        return fail("Native sample asset requires current owned bank0/1/2/3");
    if(bank==3){
        NativeAudioRoomSample sample;
        if(!impl_->room_bank.known||!impl_->room_bank.returned)return fail("Native room sample requires actual returned room loader");
        if(!select_native_audio_room_sample(impl_->room_asset,impl_->bank_prefix.snapshot(),impl_->headers.snapshot().headers[3],
               impl_->headers.snapshot().generation,impl_->bank_stream_generation,impl_->room_bank.mask_after,
               impl_->sample_backend.snapshot(),index,sample,error))return false;
        try{
            const auto& source=impl_->sample_backend.snapshot().sample_bytes;
            std::vector<std::uint8_t> bytes(source.begin()+sample.target,source.begin()+sample.target+sample.length);
            if(loop){
                *loop={};
                for(std::size_t block=0;block<bytes.size()/16;++block){const auto flags=bytes[16*block+1];
                    if(flags&2)loop->looping=true;
                    if((flags&4)&&!loop->begin_frames&&block)loop->begin_frames=std::uint32_t(block*28);
                }
                if(loop->looping)return decode_ps_adpcm_stream(bytes,1,sample.rate,0,out,error);
            }
            return decode_ps_adpcm_one_shot(bytes,1,sample.rate,0,out,error);
        }catch(const std::bad_alloc&){return fail("Native room sample PCM allocation refused");}
    }
    const auto& f=impl_->bank_prefix.snapshot();const auto& headers=impl_->headers.snapshot();
    const auto& backend=impl_->sample_backend.snapshot();const auto& menu=impl_->menu_bank.snapshot();
    const auto& chunk=bank==0?menu.chunk:f.chunk;
    const auto& first=impl_->first_bank_upload.snapshot();const auto& second=impl_->second_bank_upload.snapshot();
    const auto& upload=bank==0?impl_->menu_upload.snapshot():(first.known&&first.index==bank?first:second);
    if((bank==0?(!menu.known||!menu.loader_returned||!menu.heap_rewound):(!f.known||!f.heap_rewind_performed||!impl_->state.bank_sample_borrows_expired))||!headers.known||!backend.known||
       !upload.known||upload.index!=bank||!upload.table_mutated||!upload.postwait_finished||!upload.event_delivered||
       upload.prefix_generation!=(bank==0?menu.generation:f.generation)||upload.headers_generation!=headers.generation||
       backend.sample_bytes.size()!=backend.sample_known.size())
        return fail("Native sample asset requires genuine completed copied bank and retained metadata");
    const auto& layout=bank==0?menu.sample_layout:f.original_layout.banks[bank-1];const auto& header=headers.headers[bank];
    if(!layout.source_upload_called||index>=layout.count||layout.descriptors.size()!=layout.count||
       upload.count!=layout.count||header.coordinate!=upload.header_coordinate)
        return fail("Native sample ID outside own original bank");
    auto known=[](const AudioEngineRegion& v,std::size_t at,std::size_t n){
        if(v.bytes.size()!=v.known.size()||at>v.bytes.size()||n>v.bytes.size()-at)return false;
        for(std::size_t j=0;j<n;++j)if(!v.known[at+j])return false;
        return true;
    };
    auto word=[](const std::uint8_t* v){return std::uint32_t(v[0])|(std::uint32_t(v[1])<<8)|(std::uint32_t(v[2])<<16)|(std::uint32_t(v[3])<<24);};
    if(!known(header,0,16)||word(header.bytes.data())!=layout.count||word(header.bytes.data()+12)!=upload.table_coordinate||
       upload.table_coordinate<chunk.coordinate||upload.table_coordinate-chunk.coordinate!=layout.table.offset)
        return fail("Native sample retained header/table binding differs");
    const auto at=std::size_t(layout.table.offset)+std::size_t(index)*20;
    if(!known(chunk,at,20))return fail("Native sample mutated descriptor unknown");
    std::uint64_t cumulative=0;
    for(unsigned n=0;n<index;++n)cumulative+=word(layout.descriptors[n].data()+16)&0xFFFFFu;
    const auto& raw=layout.descriptors[index];const auto length=word(raw.data()+16)&0xFFFFFu;
    const auto target=std::uint64_t(upload.sample_target)+cumulative;
    const auto frames=(length>>4)*28u;
    const unsigned pitch=std::uint32_t(raw[4])|(std::uint32_t(raw[5])<<8);
    const unsigned rate=(std::uint64_t(pitch)*44100u)>>12;
    if(!length||length%16||cumulative+length>layout.declared_bytes||
       target+length>std::uint64_t(upload.sample_target)+upload.rounded_length||target+length>backend.sample_bytes.size()||
       word(chunk.bytes.data()+at)!=frames||word(chunk.bytes.data()+at+16)!=target||
       chunk.bytes[at+4]!=raw[4]||chunk.bytes[at+5]!=raw[5])
        return fail("Native sample mutated length/address/pitch or actual copied extent differs");
    for(unsigned n=0;n<length;++n)if(!backend.sample_known[std::size_t(target)+n])return fail("Native sample actual copied byte unknown");
    try {
        std::vector<std::uint8_t> bytes(backend.sample_bytes.begin()+std::size_t(target),backend.sample_bytes.begin()+std::size_t(target)+length);
        // Existing codec rejects loops and malformed blocks atomically. Asset
        // rate is not evidence of an original physical voice pitch command.
        if(loop){
            *loop={};
            for(std::size_t block=0;block<bytes.size()/16;++block){
                const auto flags=bytes[block*16+1];
                if(flags&2)loop->looping=true;
                if((flags&4)&&!loop->begin_frames&&block)loop->begin_frames=std::uint32_t(block*28);
            }
            if(loop->looping)return decode_ps_adpcm_stream(bytes,1,rate,0,out,error);
        }
        return decode_ps_adpcm_one_shot(bytes,1,rate,0,out,error);
    }catch(const std::bad_alloc&){return fail("Native sample asset PCM allocation refused");}
}
bool NativeAudioStartupContext::allocate_native_bank_group(unsigned channels,std::string& error){
    if(impl_->state.frame_prefix.known){error="Outstanding source frame requires real callback/flush continuation before other audio mutations";return false;}
    if(!impl_->state.known||!impl_->driver.current_thread()||impl_->output.device_snapshot().voices_ever_submitted){
        error="Native logical group requires current private pre-playback context";return false;
    }
    const auto last=std::max(impl_->first_manager.snapshot().last_sequence,impl_->tail.snapshot().last_sequence);
    if(last==std::numeric_limits<std::uint64_t>::max()){error="Native logical group sequence exhausted";return false;}
    try {
        auto manager=impl_->first_manager;auto group=impl_->bank_group;
        if(!allocate_audio_bank_group(impl_->manager_profile,impl_->state.generation,last+1,channels,impl_->tail,manager,group,error))return false;
        auto state=impl_->state;state.first_manager=manager.snapshot();state.bank_group=group.snapshot();
        impl_->first_manager=std::move(manager);impl_->bank_group=std::move(group);impl_->state=std::move(state);reconcile_source_runtime_after_commit();
        error.clear();return true;
    }catch(const std::bad_alloc&){error="Native logical group snapshot allocation refused";return false;}
}
bool NativeAudioStartupContext::bind_native_bank_group_sample(unsigned bank,std::int32_t index,std::string& error){
    if(impl_->state.frame_prefix.known){error="Outstanding source frame requires real callback/flush continuation before other audio mutations";return false;}
    if(!impl_->state.known||!impl_->driver.current_thread()||impl_->output.device_snapshot().voices_ever_submitted){
        error="Native sample20 binding requires current private pre-playback context";return false;
    }
    const auto last=std::max({impl_->first_manager.snapshot().last_sequence,impl_->bank_group.snapshot().last_sequence,
        impl_->tail.snapshot().last_sequence,impl_->bank_prefix.snapshot().last_sequence,impl_->headers.snapshot().last_sequence,
        impl_->sample_backend.snapshot().last_sequence});
    if(last==std::numeric_limits<std::uint64_t>::max()){error="Native sample20 binding sequence exhausted";return false;}
    try {
        auto manager=impl_->first_manager;auto group=impl_->bank_group;
        const auto& upload=impl_->first_bank_upload.snapshot().index==bank?impl_->first_bank_upload:impl_->second_bank_upload;
        if(!bind_audio_bank_group_sample(impl_->manager_profile,last+1,bank,index,impl_->bank_prefix,impl_->headers,
            impl_->sample_backend,upload,impl_->tail,manager,group,error))return false;
        auto state=impl_->state;state.first_manager=manager.snapshot();state.bank_group=group.snapshot();
        impl_->first_manager=std::move(manager);impl_->bank_group=std::move(group);impl_->state=std::move(state);reconcile_source_runtime_after_commit();
        error.clear();return true;
    }catch(const std::bad_alloc&){error="Native sample20 binding snapshot allocation refused";return false;}
}
bool NativeAudioStartupContext::enqueue_native_manager_command(const NativeAudioCommandCapture& command,std::uint32_t delay,std::string& error){
    if(impl_->state.frame_prefix.known){error="Outstanding source frame requires real callback/flush continuation before other audio mutations";return false;}
    if(impl_->state.bank_physical.known){error="Diagnostic manager enqueue blocked by outstanding native command2 continuation";return false;}
    if(!impl_->state.known||!impl_->driver.current_thread()||impl_->output.device_snapshot().voices_ever_submitted){error="Manager command transport requires current pre-playback native context";return false;}
    const auto sequence=impl_->first_manager.snapshot().last_sequence;
    if(sequence==std::numeric_limits<std::uint64_t>::max()){error="Manager queue sequence exhausted";return false;}
    try {
        auto manager=impl_->first_manager;AudioManagerQueueReceipt receipt;
        if(!enqueue_audio_manager_command(impl_->manager_profile,sequence+1,command,delay,manager,receipt,error))return false;
        auto state=impl_->state;state.first_manager=manager.snapshot();state.manager_queue_event=receipt;
        impl_->first_manager=std::move(manager);impl_->state=std::move(state);reconcile_source_runtime_after_commit();error.clear();return true;
    }catch(const std::bad_alloc&){error="Native manager enqueue snapshot allocation refused";return false;}
}
bool NativeAudioStartupContext::pop_native_manager_command(std::string& error){
    if(impl_->state.frame_prefix.known){error="Outstanding source frame requires real callback/flush continuation before other audio mutations";return false;}
    if(impl_->state.bank_physical.known){error="Diagnostic manager pop blocked by outstanding native command2 continuation";return false;}
    if(!impl_->state.known||!impl_->driver.current_thread()||impl_->output.device_snapshot().voices_ever_submitted){error="Manager command pop requires current pre-playback native context";return false;}
    const auto sequence=impl_->first_manager.snapshot().last_sequence;
    if(sequence==std::numeric_limits<std::uint64_t>::max()){error="Manager queue sequence exhausted";return false;}
    try {
        auto manager=impl_->first_manager;AudioManagerQueueReceipt receipt;
        if(!pop_audio_manager_command(impl_->manager_profile,sequence+1,manager,receipt,error))return false;
        auto state=impl_->state;state.first_manager=manager.snapshot();state.manager_queue_event=receipt;
        impl_->first_manager=std::move(manager);impl_->state=std::move(state);reconcile_source_runtime_after_commit();error.clear();return true;
    }catch(const std::bad_alloc&){error="Native manager pop snapshot allocation refused";return false;}
}

bool NativeAudioStartupContext::request_native_first_bank_sample(const NativeAudioBankRequest& request,std::string& error){
    if(impl_->state.frame_prefix.known){error="Outstanding source frame requires real callback/flush continuation before other audio mutations";return false;}
    if(!impl_->state.known||!impl_->driver.current_thread()||impl_->output.device_snapshot().voices_ever_submitted){error="Native bank request requires current private preplayback context";return false;}
    const auto last=std::max({impl_->first_manager.snapshot().last_sequence,impl_->bank_group.snapshot().last_sequence,
        impl_->tail.snapshot().last_sequence,impl_->bank_prefix.snapshot().last_sequence,impl_->headers.snapshot().last_sequence,
        impl_->sample_backend.snapshot().last_sequence,impl_->services.snapshot().last_sequence});
    if(last>std::numeric_limits<std::uint64_t>::max()-16){error="Native bank request sequence exhausted";return false;}
    try {
        auto manager=impl_->first_manager;auto group=impl_->bank_group;auto tail=impl_->tail;auto services=impl_->services;auto irq=impl_->irq;auto kind1=impl_->kind1;
        auto voice=impl_->kind1_voice;auto backend=impl_->sample_backend;auto queue=impl_->queue;AudioBankRequestReceipt receipt;
        const auto& upload=impl_->first_bank_upload.snapshot().index==request.bank?impl_->first_bank_upload:impl_->second_bank_upload;
        if(!execute_first_audio_bank_request(impl_->request_profile,impl_->manager_profile,last+1,request,impl_->bank_prefix,impl_->headers,
             backend,upload,tail,services,manager,group,receipt,error))return false;
        if((request.flags&0x20)&&!receipt.source_refused){
            const auto current=std::max({irq.snapshot().last_sequence,kind1.snapshot().last_sequence,voice.snapshot().last_sequence,
                tail.snapshot().last_sequence,services.snapshot().last_sequence,backend.snapshot().last_sequence,queue.snapshot().last_sequence});
            if(current>std::numeric_limits<std::uint64_t>::max()-2){error="Native request engine renewal sequence exhausted";return false;}
            if(!synchronize_audio_irq_engine_views(current+1,irq,kind1,voice,tail,services,backend,error)||
               !impl_->renew_queue(queue,tail,backend,current+2,error))return false;
        }
        auto state=impl_->updated_state(tail,kind1,voice,services,backend,queue);state.first_manager=manager.snapshot();state.bank_group=group.snapshot();state.bank_request=receipt;state.tail=tail.snapshot();
        impl_->first_manager=std::move(manager);impl_->bank_group=std::move(group);impl_->tail=std::move(tail);impl_->services=std::move(services);impl_->irq=std::move(irq);
        impl_->kind1=std::move(kind1);impl_->kind1_voice=std::move(voice);impl_->sample_backend=std::move(backend);
        impl_->queue=std::move(queue);impl_->state=std::move(state);reconcile_source_runtime_after_commit();error.clear();return true;
    }catch(const std::bad_alloc&){error="Native bank request snapshot allocation refused";return false;}
}


bool NativeAudioStartupContext::dispatch_native_first_manager_prefix(std::string& error){
    if(impl_->state.frame_prefix.known){error="Outstanding source frame requires real callback/flush continuation before other audio mutations";return false;}
    if(!impl_->state.known||!impl_->driver.current_thread()||impl_->output.device_snapshot().voices_ever_submitted||impl_->state.bank_physical.known){error="Native manager dispatch requires current private preplayback context";return false;}
    const auto last=impl_->first_manager.snapshot().last_sequence;
    if(last>std::numeric_limits<std::uint64_t>::max()-1025){error="Native dispatcher sequence exhausted";return false;}
    try {
        auto manager=impl_->first_manager;AudioManagerDispatchReceipt receipt;
        if(!dispatch_audio_manager_prefix(impl_->dispatch_profile,impl_->manager_profile,last+1,impl_->bank_group,manager,receipt,error))return false;
        auto state=impl_->state;state.first_manager=manager.snapshot();state.manager_dispatch=receipt;
        impl_->first_manager=std::move(manager);impl_->state=std::move(state);reconcile_source_runtime_after_commit();error.clear();return true;
    }catch(const std::bad_alloc&){error="Native dispatcher public snapshot allocation refused";return false;}
}


bool NativeAudioStartupContext::prepare_native_first_bank_physical(std::string& error){
    if(impl_->state.frame_prefix.known){error="Outstanding source frame requires real callback/flush continuation before other audio mutations";return false;}
    if(!impl_->state.known||!impl_->driver.current_thread()||impl_->output.device_snapshot().voices_ever_submitted||impl_->state.bank_physical.known||
       !impl_->state.manager_dispatch.handler_pending||impl_->state.manager_dispatch.next_handler!=0x48538){error="Native bank physical requires private pending command2 first phase";return false;}
    const auto last=std::max({impl_->first_manager.snapshot().last_sequence,impl_->bank_group.snapshot().last_sequence,
        impl_->tail.snapshot().last_sequence,impl_->services.snapshot().last_sequence,impl_->kind1_voice.snapshot().last_sequence,
        impl_->kind1.snapshot().last_sequence,impl_->irq.snapshot().last_sequence,impl_->queue.snapshot().last_sequence,impl_->sample_backend.snapshot().last_sequence});
    if(last>std::numeric_limits<std::uint64_t>::max()-2){error="Native bank physical sequence exhausted";return false;}
    try {
        auto manager=impl_->first_manager;auto tail=impl_->tail;auto services=impl_->services;auto voice=impl_->kind1_voice;
        auto prefix=impl_->kind1;auto irq=impl_->irq;auto queue=impl_->queue;AudioBankPhysicalReceipt receipt;
        if(!prepare_first_audio_bank_physical(impl_->physical_profile,last+1,manager,impl_->bank_group,tail,services,voice,prefix,irq,receipt,error)||
           !impl_->renew_queue(queue,tail,impl_->sample_backend,last+2,error))return false;
        auto state=impl_->updated_state(tail,prefix,voice,services,impl_->sample_backend,queue);
        state.first_manager=manager.snapshot();state.bank_physical=receipt;
        impl_->first_manager=std::move(manager);impl_->tail=std::move(tail);impl_->services=std::move(services);
        impl_->kind1_voice=std::move(voice);impl_->kind1=std::move(prefix);impl_->irq=std::move(irq);impl_->queue=std::move(queue);
        impl_->state=std::move(state);reconcile_source_runtime_after_commit();error.clear();return true;
    }catch(const std::bad_alloc&){error="Native bank physical public snapshot allocation refused";return false;}
}
bool NativeAudioStartupContext::apply_native_first_bank_gain(std::string& error){
    if(impl_->state.frame_prefix.known){error="Outstanding source frame requires real callback/flush continuation before other audio mutations";return false;}
    if(!impl_->state.known||!impl_->driver.current_thread()||impl_->output.device_snapshot().voices_ever_submitted||impl_->state.bank_gain.known||!impl_->state.bank_physical.acquired||impl_->state.bank_physical.next_source_address!=0x488C4||
       !impl_->state.manager_dispatch.handler_pending||impl_->state.manager_dispatch.next_handler!=0x48538){error="Native bank gain requires private pending command2 first phase";return false;}
    const auto last=std::max({impl_->first_manager.snapshot().last_sequence,impl_->bank_group.snapshot().last_sequence,
        impl_->tail.snapshot().last_sequence,impl_->services.snapshot().last_sequence,impl_->kind1_voice.snapshot().last_sequence,
        impl_->kind1.snapshot().last_sequence,impl_->irq.snapshot().last_sequence,impl_->queue.snapshot().last_sequence,impl_->sample_backend.snapshot().last_sequence});
    if(last>std::numeric_limits<std::uint64_t>::max()-2){error="Native bank gain sequence exhausted";return false;}
    try {
        auto manager=impl_->first_manager;auto tail=impl_->tail;auto services=impl_->services;auto voice=impl_->kind1_voice;
        auto prefix=impl_->kind1;auto irq=impl_->irq;auto queue=impl_->queue;AudioBankActiveGainReceipt receipt;
        if(!apply_first_audio_bank_active_gain(impl_->gain_profile,last+1,impl_->state.bank_physical,impl_->bank_prefix,manager,impl_->bank_group,tail,services,voice,prefix,irq,receipt,error)||
           !impl_->renew_queue(queue,tail,impl_->sample_backend,last+2,error))return false;
        auto state=impl_->updated_state(tail,prefix,voice,services,impl_->sample_backend,queue);
        state.first_manager=manager.snapshot();state.bank_gain=receipt;
        impl_->first_manager=std::move(manager);impl_->tail=std::move(tail);impl_->services=std::move(services);
        impl_->kind1_voice=std::move(voice);impl_->kind1=std::move(prefix);impl_->irq=std::move(irq);impl_->queue=std::move(queue);
        impl_->state=std::move(state);reconcile_source_runtime_after_commit();error.clear();return true;
    }catch(const std::bad_alloc&){error="Native bank gain public snapshot allocation refused";return false;}
}
bool NativeAudioStartupContext::apply_native_first_bank_rate(std::string& error){
    if(impl_->state.frame_prefix.known){error="Outstanding source frame requires real callback/flush continuation before other audio mutations";return false;}
    if(!impl_->state.known||!impl_->driver.current_thread()||impl_->output.device_snapshot().voices_ever_submitted||impl_->state.bank_rate.known||!impl_->state.bank_gain.gain_returned||impl_->state.bank_gain.next_source_address!=0x48820||!impl_->state.bank_physical.acquired||impl_->state.bank_physical.next_source_address!=0x488C4||
       !impl_->state.manager_dispatch.handler_pending||impl_->state.manager_dispatch.next_handler!=0x48538){error="Native bank rate requires private pending command2 first phase";return false;}
    const auto last=std::max({impl_->first_manager.snapshot().last_sequence,impl_->bank_group.snapshot().last_sequence,
        impl_->tail.snapshot().last_sequence,impl_->services.snapshot().last_sequence,impl_->kind1_voice.snapshot().last_sequence,
        impl_->kind1.snapshot().last_sequence,impl_->irq.snapshot().last_sequence,impl_->queue.snapshot().last_sequence,impl_->sample_backend.snapshot().last_sequence});
    if(last>std::numeric_limits<std::uint64_t>::max()-2){error="Native bank rate sequence exhausted";return false;}
    try {
        auto manager=impl_->first_manager;auto tail=impl_->tail;auto services=impl_->services;auto voice=impl_->kind1_voice;
        auto prefix=impl_->kind1;auto irq=impl_->irq;auto queue=impl_->queue;AudioBankActiveRateReceipt receipt;
        if(!apply_first_audio_bank_active_rate(impl_->rate_profile,last+1,impl_->state.bank_physical,impl_->state.bank_gain,manager,impl_->bank_group,tail,services,voice,prefix,irq,receipt,error)||
           !impl_->renew_queue(queue,tail,impl_->sample_backend,last+2,error))return false;
        auto state=impl_->updated_state(tail,prefix,voice,services,impl_->sample_backend,queue);
        state.first_manager=manager.snapshot();state.bank_rate=receipt;
        impl_->first_manager=std::move(manager);impl_->tail=std::move(tail);impl_->services=std::move(services);
        impl_->kind1_voice=std::move(voice);impl_->kind1=std::move(prefix);impl_->irq=std::move(irq);impl_->queue=std::move(queue);
        impl_->state=std::move(state);reconcile_source_runtime_after_commit();error.clear();return true;
    }catch(const std::bad_alloc&){error="Native bank rate public snapshot allocation refused";return false;}
}
bool NativeAudioStartupContext::launch_native_first_bank_channel(std::string& error){
    if(impl_->state.frame_prefix.known){error="Outstanding source frame requires real callback/flush continuation before other audio mutations";return false;}
    if(!impl_->state.known||!impl_->driver.current_thread()||impl_->output.device_snapshot().voices_ever_submitted||impl_->state.bank_launch.known||!impl_->state.bank_rate.rate_returned||impl_->state.bank_rate.next_source_address!=0x48628||!impl_->state.bank_gain.gain_returned||impl_->state.bank_gain.next_source_address!=0x48820||!impl_->state.bank_physical.acquired||impl_->state.bank_physical.next_source_address!=0x488C4||
       !impl_->state.manager_dispatch.handler_pending||impl_->state.manager_dispatch.next_handler!=0x48538){error="Native bank channel launch requires private pending command2 first phase";return false;}
    const auto last=std::max({impl_->first_manager.snapshot().last_sequence,impl_->bank_group.snapshot().last_sequence,
        impl_->tail.snapshot().last_sequence,impl_->services.snapshot().last_sequence,impl_->kind1_voice.snapshot().last_sequence,
        impl_->kind1.snapshot().last_sequence,impl_->irq.snapshot().last_sequence,impl_->queue.snapshot().last_sequence,impl_->sample_backend.snapshot().last_sequence});
    if(last>std::numeric_limits<std::uint64_t>::max()-3){error="Native bank channel launch sequence exhausted";return false;}
    try {
        auto manager=impl_->first_manager;auto tail=impl_->tail;auto services=impl_->services;auto voice=impl_->kind1_voice;
        auto prefix=impl_->kind1;auto irq=impl_->irq;auto queue=impl_->queue;AudioBankChannelLaunchReceipt receipt;
        if(!launch_first_audio_bank_channel(impl_->launch_profile,impl_->manager_profile,last+1,impl_->state.bank_physical,impl_->state.bank_rate,impl_->bank_prefix,manager,impl_->bank_group,tail,services,voice,prefix,irq,receipt,error)||
           !impl_->renew_queue(queue,tail,impl_->sample_backend,last+3,error))return false;
        auto state=impl_->updated_state(tail,prefix,voice,services,impl_->sample_backend,queue);
        state.first_manager=manager.snapshot();state.bank_launch=receipt;
        impl_->first_manager=std::move(manager);impl_->tail=std::move(tail);impl_->services=std::move(services);
        impl_->kind1_voice=std::move(voice);impl_->kind1=std::move(prefix);impl_->irq=std::move(irq);impl_->queue=std::move(queue);
        impl_->state=std::move(state);reconcile_source_runtime_after_commit();error.clear();return true;
    }catch(const std::bad_alloc&){error="Native bank channel launch public snapshot allocation refused";return false;}
}

bool NativeAudioStartupContext::resume_native_first_manager_after_bank(std::string& error){
    if(impl_->state.frame_prefix.known){error="Outstanding source frame requires real callback/flush continuation before other audio mutations";return false;}
    if(!impl_->state.known||!impl_->driver.current_thread()||impl_->output.device_snapshot().voices_ever_submitted||
       impl_->state.manager_child_return.known||!impl_->state.bank_launch.handler_returned||impl_->state.bank_launch.next_source_address!=0x4974C||
       !impl_->state.manager_dispatch.handler_pending||impl_->state.manager_dispatch.next_handler!=0x48538){error="Native parent resume requires private completed bank child before4974C";return false;}
    const auto last=std::max(impl_->first_manager.snapshot().last_sequence,impl_->bank_group.snapshot().last_sequence);
    if(last==std::numeric_limits<std::uint64_t>::max()){error="Native parent resume sequence exhausted";return false;}
    try {
        auto manager=impl_->first_manager;AudioManagerChildReturnReceipt receipt;
        if(!resume_first_audio_manager_after_child(impl_->dispatch_profile,impl_->manager_profile,last+1,impl_->state.bank_launch,impl_->bank_group,manager,receipt,error))return false;
        auto state=impl_->state;state.first_manager=manager.snapshot();state.manager_child_return=receipt;
        state.manager_dispatch.cached_opcode=receipt.cached_opcode;state.manager_dispatch.returned=receipt.callback_returned;
        state.manager_dispatch.callback_delay=receipt.callback_delay;state.manager_dispatch.handler_pending=false;state.manager_dispatch.next_handler=0;
        ++state.manager_dispatch.commands_popped;++state.manager_dispatch.handlers_executed;
        impl_->first_manager=std::move(manager);impl_->state=std::move(state);reconcile_source_runtime_after_commit();error.clear();return true;
    }catch(const std::bad_alloc&){error="Native parent resume snapshot allocation refused";return false;}
}

bool NativeAudioStartupContext::dispatch_native_idle_stream_managers(std::string& error){
    if(impl_->state.frame_prefix.known){error="Outstanding source frame requires real callback/flush continuation before other audio mutations";return false;}
    if(!impl_->state.known||!impl_->driver.current_thread()||!impl_->caller_return.snapshot().returned){error="Cold kind1 dispatch requires current completed private constructor";return false;}
    const auto last=std::max({impl_->second_manager.snapshot().last_sequence,impl_->third_manager.snapshot().last_sequence,
        impl_->kind1.snapshot().last_sequence,impl_->tail.snapshot().last_sequence});
    if(last>std::numeric_limits<std::uint64_t>::max()-4096){error="Cold kind1 dispatcher sequence exhausted";return false;}
    try {
        auto second=impl_->second_manager;auto third=impl_->third_manager;auto prefix=impl_->kind1;
        std::array<AudioKind1ColdDispatchReceipt,2> receipts{};
        // Current source frame list is third -> second -> first, not publication order.
        if(second.snapshot().auxiliary.bytes.empty()&&!bind_cold_audio_kind1_auxiliary(prefix,second,error))return false;
        if(!dispatch_cold_audio_kind1_manager(impl_->cold_profile,last+1,impl_->tail,third,receipts[0],error))return false;
        if(receipts[0].callback_returned){
            if(!dispatch_cold_audio_kind1_manager(impl_->cold_profile,receipts[0].last_sequence+1,impl_->tail,second,receipts[1],error))return false;
        }
        if(!reconcile_cold_audio_kind1_prefix(second,impl_->tail,prefix,error))return false;
        auto state=impl_->state;state.second_manager=second.snapshot();state.third_manager=third.snapshot();
        state.kind1=prefix.snapshot();state.cold_stream_dispatch=receipts;
        impl_->second_manager=std::move(second);impl_->third_manager=std::move(third);impl_->kind1=std::move(prefix);
        impl_->state=std::move(state);reconcile_source_runtime_after_commit();error.clear();return true;
    }catch(const std::bad_alloc&){error="Cold kind1 dispatcher public snapshot allocation refused";return false;}
}

namespace {
bool derive_current_frame_attributes(const AudioAttributeLoweringProfile& profile,std::uint64_t frame_sequence,
    const AudioServiceTailSnapshot& tail,const AudioKind1VoiceSnapshot& voice,const AudioSampleBackendSnapshot& backend,
    NativeFrameAttributePlan& out,std::string& error,bool keyoff_supported=false){
    const auto read=[](const AudioEngineRegion& r,std::size_t off,unsigned width,std::uint32_t& value){
        if(r.bytes.size()!=r.known.size()||off>r.bytes.size()||width>r.bytes.size()-off)return false;
        value=0;for(unsigned j=0;j<width;++j){if(!r.known[off+j])return false;value|=std::uint32_t(r.bytes[off+j])<<(8*j);}return true;
    };
    std::uint32_t pending=0,keyoff=0,head=0;
    // Selected real46D08 count-zero branch and608A8 keyoff skip. A pending pump
    // or keyoff could affect later ownership; do not forecast through it.
    if(!read(tail.engine,0x34,4,pending)||pending||!read(tail.engine,0x28,4,keyoff)||(keyoff&&!keyoff_supported)||!read(tail.engine,0x18,4,head)) {
        error="Frame attribute preflight needs current zero deferred/keyoff prefixes";return false;
    }
    const auto& pool=voice.physical_records;
    if(pool.bytes.size()!=24*84||pool.known.size()!=pool.bytes.size()) {error="Frame physical pool extent unavailable";return false;}
    try {
        NativeFrameAttributePlan plan;plan.generation=tail.generation;plan.frame_sequence=frame_sequence;plan.engine_coordinate=tail.engine.coordinate;
        AudioAttributeAddressControls c;c.alignment_known=backend.known;c.alignment=backend.alignment_enabled;
        c.unit_known=backend.alignment_unit_known;c.unit=backend.alignment_unit;c.mask_known=backend.alignment_mask_known;
        c.mask=backend.alignment_mask;c.shift_known=backend.controls.shift_known;c.shift=backend.controls.shift;
        std::array<bool,24> seen{};
        while(head){
            if(head<pool.coordinate||(head-pool.coordinate)%84||(head-pool.coordinate)/84>=24) {error="Current active physical link outside owned pool";return false;}
            const auto index=(head-pool.coordinate)/84;if(seen[index]){error="Current active physical cycle refused";return false;}seen[index]=true;
            const auto off=std::size_t(index)*84;std::uint32_t next=0,dirty=0,source_index=0,mask=0;
            if(!read(pool,off,4,next)||!read(pool,off+0x18,4,dirty)){error="Current active physical link/dirty unknown";return false;}
            if(dirty){
                // Native owned-pool consistency policy, beyond612E8's mask scan.
                if(!read(pool,off+0xC,4,source_index)||source_index!=index||!read(pool,off+0x14,4,mask)||mask!=(1u<<index)) {
                    error="Current physical index/mask inconsistent with owned pool";return false;
                }
                AudioEngineRegion node;node.coordinate=head;
                node.bytes.assign(pool.bytes.begin()+off,pool.bytes.begin()+off+84);node.known.assign(pool.known.begin()+off,pool.known.begin()+off+84);
                AudioAttributeLoweringResult result;
                if(!lower_audio_physical_attributes(profile,node,c,result,error))return false;
                plan.nodes.push_back(std::move(result));
                if(plan.nodes.back().address_division_break){error="Current frame address lowering would stop at source BREAK";return false;}
            }
            head=next;
        }
        plan.known=true;out=std::move(plan);return true;
    }catch(const std::bad_alloc&){error="Frame attribute plan allocation refused";return false;}
}
}
bool NativeAudioStartupContext::plan_native_audio_frame_attributes(NativeFrameAttributePlan& out,std::string& error) const {
    error.clear();const auto& frame=impl_->state.frame_prefix;
    const auto& tail=impl_->tail.snapshot();const auto& voice=impl_->kind1_voice.snapshot();const auto& backend=impl_->sample_backend.snapshot();
    if(!impl_->state.known||!impl_->driver.current_thread()||!frame.known||!frame.callbacks_completed||
       !frame.flush_pending||frame.native_yield||frame.next_source_address!=0x47D78||
       !tail.known||!voice.known||!backend.known||tail.generation!=impl_->state.generation||
       voice.generation!=tail.generation||backend.tail_generation!=tail.generation||
       tail.engine.coordinate!=voice.engine.coordinate||tail.engine.bytes!=voice.engine.bytes||tail.engine.known!=voice.engine.known) {
        error="Frame attribute plan requires genuine current pending47D78 owner";return false;
    }
    return derive_current_frame_attributes(impl_->attribute_profile,frame.last_sequence,tail,voice,backend,out,error);
}

bool NativeAudioStartupContext::set_native_master_volume(float volume,std::string& error){
    if(!impl_->driver.current_thread()||!impl_->state.known){error="Native user volume requires initialized owner thread";return false;}
    if(!std::isfinite(volume)||volume<0||volume>1){error="Native user volume must be finite0..1";return false;}
    if(!impl_->output.set_master_volume(impl_->source_platform_paused?0.0f:volume,error))return false;
    impl_->master_volume=volume;return !impl_->music_output_ready||impl_->music_output.set_master_volume(volume,error);
}
bool NativeAudioStartupContext::set_native_options_mix(float volume,bool mono,std::string& error){
    if(!impl_->driver.current_thread()||!impl_->state.known){error="Native options mix requires initialized owner thread";return false;}
    return impl_->output.set_options_mix(volume,mono,error);
}
NativeAudioDeviceSnapshot NativeAudioStartupContext::native_output_device()const{return impl_->output.device_snapshot();}
bool NativeAudioStartupContext::active_scene_streams(std::vector<ActiveStream>& out,std::string& error)const{
    out.clear();error.clear();
    if(!impl_||!impl_->state.known||!impl_->scene_finish.snapshot().returned||!impl_->stream_globals.native_owner)return true;
    for(unsigned managerIndex:{1u,2u}){
    const auto& m=impl_->manager(managerIndex).snapshot();
    if(!m.known||!m.returned||!m.published)continue;
    if(m.published_coordinate!=0x78878u+4*managerIndex||m.manager.bytes.size()!=100){error="Stream query needs the current third manager";return false;}
    const auto word=[](const AudioEngineRegion& r,std::uint32_t coordinate,unsigned width,std::uint32_t& value){
        if(coordinate<r.coordinate||r.bytes.size()!=r.known.size())return false;
        const auto at=std::size_t(coordinate-r.coordinate);
        if(at>r.bytes.size()||width>r.bytes.size()-at)return false;
        value=0;for(unsigned b=0;b<width;++b){if(r.known[at+b]!=1)return false;value|=std::uint32_t(r.bytes[at+b])<<(8*b);}
        return true;
    };
    std::uint32_t kind=0,node=0;
    if(!word(m.manager,m.manager.coordinate+0x4C,4,kind)||!word(m.manager,m.manager.coordinate+0x18,4,node)){error="Stream query manager kind/list unknown";return false;}
    if(kind!=1){error="Stream query on a non-kind1 third manager";return false;}
    NativeSoundDescriptorSelection first;
    if(!select_native_sound_descriptor(impl_->headers.snapshot(),impl_->bank_prefix.snapshot(),4,1,0,first,error))return false;
    if(!first.coordinate||first.stride!=16)return true;   // no bank 4 in this scene
    const auto& rec=m.logical_records;
    try{
        for(unsigned steps=0;node;){
            if(++steps>(managerIndex==1?32u:16u)||node<rec.coordinate||(node-rec.coordinate)%76||std::uint64_t(node-rec.coordinate)+76>rec.bytes.size()){error="Stream query member list invalid/cyclic";return false;}
            std::uint32_t next=0,flags=0,d=0,group=0;
            if(!word(rec,node,4,next)||!word(rec,node+0x1C,4,flags)){error="Stream query member header unknown";return false;}
            if(flags&8u){
                std::uint32_t service=0;if(!word(rec,node+0x18,4,service)){error="Stream query service lifetime unknown";return false;}
                // Original49778 can close a state0 member while retaining its
                // active flag, descriptor and busy membership. A known NULL
                // service is terminal (source121 returns-1), not a live file.
                if(!service){node=next;continue;}
            }
            if((flags&8u)&&word(rec,node+0x44,4,d)&&word(rec,node+0x0C,4,group)&&d>=first.coordinate&&!((d-first.coordinate)%16)&&(d-first.coordinate)/16<first.count){
                NativeSoundDescriptorSelection e;const auto index=std::int32_t((d-first.coordinate)/16);
                if(!select_native_sound_descriptor(impl_->headers.snapshot(),impl_->bank_prefix.snapshot(),4,1,index,e,error))return false;
                if(e.coordinate==d&&e.known[6]==1){
                    std::uint32_t sector=0;if(!word(rec,node+0x48,4,sector)){error="Stream start sector unknown";return false;}
                    out.push_back({node,group,index,(e.bytes[6]&1u)!=0,sector,managerIndex});
                }
            }
            node=next;
        }
    }catch(const std::bad_alloc&){error="Stream query allocation refused";return false;}
    }
    return true;
}
bool NativeAudioStartupContext::sync_native_streams(const std::vector<NativeStreamGain>& gains,float volume,bool mono,bool paused,std::string& error,float effectsVolume){
    if(!impl_||!impl_->driver.current_thread()||!impl_->state.known||!std::isfinite(volume)||volume<0||volume>1||!std::isfinite(effectsVolume)||effectsVolume<0||effectsVolume>1){error="Native streams need the initialized owner thread and volume 0..1";return false;}
    auto& s=*impl_;
    if(s.source_runtime_active)return sync_source_runtime_output(effectsVolume,mono,paused,error);
    if(s.music_failed){error=s.music_refusal;return false;}
    const auto fail=[&](const std::string& why){s.music_failed=true;s.music_refusal=why;error=why;return false;};
    try{
        std::vector<ActiveStream> active;if(!active_scene_streams(active,error))return fail(error);
        const auto generation=s.state.generation;
        // Members that went away (or changed sample / scene generation) lose their voice.
        for(auto it=s.streams.begin();it!=s.streams.end();){
            bool keep=generation==s.music_generation;
            if(keep){keep=false;for(const auto& a:active)if(a.member==it->member&&a.sample==it->sample&&a.group==it->group&&a.start_sector==it->start_sector&&a.manager==it->manager)keep=true;}
            if(!keep){if(it->voice.value)s.music_output.release(it->voice);it=s.streams.erase(it);}else ++it;
        }
        s.music_generation=generation;
        if(!s.music_output_ready&&!active.empty()){
            if(!s.music_output.initialize(error)||!s.music_output.set_master_volume(s.master_volume,error))return fail("Stream output: "+error);
            s.music_output_ready=true;s.music_volume=-1;
        }
        if(s.music_output_ready&&(volume!=s.music_volume||mono!=s.music_mono)){
            if(!s.music_output.set_options_mix(1,mono,error))return fail("Stream mix: "+error);
            s.music_volume=volume;s.music_mono=mono;
        }
        for(const auto& a:active){
            bool tracked=false;for(const auto& t:s.streams)if(t.member==a.member)tracked=true;
            if(tracked)continue;
            NativeSpeechAsset asset;if(!copy_native_speech_asset(unsigned(a.sample),asset,error))return fail("Stream asset: "+error);
            const auto at=[&](unsigned i){return std::uint32_t(asset.descriptor[i])|(std::uint32_t(asset.descriptor[i+1])<<8)|(std::uint32_t(asset.descriptor[i+2])<<16)|(std::uint32_t(asset.descriptor[i+3])<<24);};
            if(asset.channels!=(a.stereo?2u:1u))return fail("Stream asset channel count changed");
            const bool looping=(asset.descriptor_flags&4u)!=0;
            NativePcmAudio pcm;
            // r607 item 164: stereo scene streams carry SPU streaming-buffer flags (T1L1M003: flag 2 from block 0), which are
            // refill marks, not sample data; decode them like the item 77 T1L1M007 stereo stream (filter/shift still checked). A
            // one-shot still ends at the asset end. Before this one refusal latched music_failed for the whole session, so later
            // one-shot music (T1L1M006 SwapableOneShotMusicStream, s24 word 25 waits for it) never started.
            if(!(a.stereo?decode_ps_adpcm_stream(asset.encoded,2,asset.nominal_rate,0x400,pcm,error):
                          decode_ps_adpcm_stream(asset.encoded,1,asset.nominal_rate,0,pcm,error)))return fail("Stream decode: "+error);
            auto frames=std::uint64_t(pcm.samples.size()/pcm.channels);
            auto loopBegin=std::uint64_t(at(8))*(a.stereo?0x400u/16u*28u:0x800u/16u*28u);   // word8 sectors
            if(looping&&loopBegin>=frames)return fail("Stream loop start outside the stream");
            if(!seek_native_stream_pcm(pcm,a.start_sector,looping,loopBegin,error))return fail("Stream seek: "+error);
            frames=pcm.samples.size()/pcm.channels;
            NativeAudioVoiceId voice;
            if(!(looping?s.music_output.submit_loop_region_pcm(std::move(pcm),1,std::uint32_t(loopBegin),std::uint32_t(frames-loopBegin),voice,error):
                         s.music_output.submit(std::move(pcm),1,voice,error)))return fail("Stream submit: "+error);
            Impl::StreamTrack t;t.member=a.member;t.group=a.group;t.start_sector=a.start_sector;t.manager=a.manager;t.sample=a.sample;t.stereo=a.stereo;t.looping=looping;
            t.voice=voice;t.rate=asset.nominal_rate;t.frames=frames;
            s.streams.push_back(t);
            if(!s.music_output.start(voice,error)){s.music_output.release(voice);s.streams.pop_back();return fail("Stream start: "+error);}
            ++s.music_starts;
            if(std::getenv("HP1_STREAM_MANAGER_CHECK"))std::cout<<"STREAM_PCM_START manager="<<a.manager<<" member="<<a.member<<" sample="<<a.sample<<" raw_sector="<<a.start_sector<<" frames="<<frames<<" channels="<<asset.channels<<" looping="<<looping<<" native_voice="<<voice.value<<"\n";
        }
        for(auto& t:s.streams){
            NativeAudioSnapshot v;
            const bool known=t.voice.value&&s.music_output.snapshot(t.voice,v);
            // Item 79 (NATIVE POLICY for the SPU envelope poll 49E5C -> 49FF0): the actual natural end of a one-shot stream voice
            // is the member's terminal cleanup 49778 / 48450, published like any scene sound commit; the member then drops out
            // of the active list (its voice is released next sync) and 0x121 answers -1, so the scene's music script can chain
            // or restart its cue.
            if(known&&!t.looping&&!t.completed&&v.state==NativeAudioState::Finished&&v.stream_ended&&v.buffer_consumed){
                if(!complete_native_stream_member(t.member,error,t.manager))return fail("Stream completion: "+error);
                t.completed=true;++s.music_completions;continue;
            }
            const bool live=known&&(v.state==NativeAudioState::Started||v.state==NativeAudioState::Submitted);
            if(!live)continue;
            // NATIVE POLICY: a mono stream's group 3684C pair (/127) is its L / R routing; a group without a pair this frame
            // (no actor pass yet, or no owning actor) keeps full level. Stereo streams (music) keep full level: how the engine
            // splits one pair over the two channel voices is not recovered, and the pair of the music actor (at the
            // listener) jitters per frame incl. one-frame rear inversions.
            // The group's request volume (99 start / E1, /128) scales both, stereo included.
            std::int32_t left=127,right=127;std::uint32_t level=128;
            for(const auto& g:gains)if(g.group==t.group){level=g.volume;if(!t.stereo){left=g.left;right=g.right;}}
            const float optionsVolume=t.manager==1?effectsVolume:volume;
            if(!t.routed||left!=t.left||right!=t.right||level!=t.volume||optionsVolume!=t.options_volume){
                const float scale=float(level)/128.0f*optionsVolume,l=float(left)/127.0f*scale,r=float(right)/127.0f*scale;
                if(t.stereo){NativeStereoRoutingReceipt receipt;if(!s.music_output.set_stereo_routing(t.voice,l,r,++s.music_routing,receipt,error))return fail("Stream routing: "+error);}
                else{NativeMonoRoutingReceipt receipt;if(!s.music_output.set_mono_routing(t.voice,l,r,++s.music_routing,receipt,error))return fail("Stream routing: "+error);}
                t.routed=true;t.left=left;t.right=right;t.volume=level;t.options_volume=optionsVolume;
            }
            if(paused!=t.paused){if(!s.music_output.pause(t.voice,paused,error))return fail("Stream pause: "+error);t.paused=paused;}
        }
    }catch(const std::bad_alloc&){return fail("Stream sync allocation refused");}
    error.clear();return true;
}
bool NativeAudioStartupContext::sync_native_effects(const std::vector<NativeFrontEndSoundRequest>& requests,const std::vector<std::pair<std::uint32_t,NativeStreamGain>>& gains,
    float volume,bool mono,bool paused,std::string& error,std::vector<std::tuple<std::uint64_t,std::uint32_t,std::uint32_t,std::int32_t>>* ended){
    if(ended)ended->clear();
    if(!impl_||!impl_->driver.current_thread()||!impl_->state.known||!std::isfinite(volume)||volume<0||volume>1){error="Native effects need the initialized owner thread and volume 0..1";return false;}
    auto& s=*impl_;auto& c=s.effects_counts;
    if(s.source_runtime_active)return sync_source_runtime_output(volume,mono,paused,error);
    if(s.effects_failed){error=c.refusal;return false;}
    const auto fail=[&](const std::string& why){s.effects_failed=c.failed=true;c.refusal=why;error=why;return false;};
    try{
        const auto release=[&](Impl::EffectVoice& v){if(v.voice.value){s.effects_output.cancel(v.voice);s.effects_output.release(v.voice);}v.voice={};};
        // The callback can finish a voice between inspection and a mutation.
        // Recheck only after a refusal. Completion and release stay in the
        // normal sweep, which also requires buffer-consumed readback.
        const auto finished_after_refusal=[&](NativeAudioVoiceId id){
            if(!s.effects_output.naturally_finished(id))return false;
            error.clear();
            return true;
        };
        const auto live=[&](const Impl::EffectVoice& v){
            NativeAudioSnapshot state;
            return v.voice.value&&s.effects_output.snapshot(v.voice,state)&&!state.stream_ended&&!state.backend_error;
        };
        if(s.state.generation!=s.effects_generation){
            for(auto& v:s.effects)release(v);
            s.effects.clear();s.effects_seen.clear();s.effects_generation=s.state.generation;
        }
        s.reclaim_menu_voices();
        s.effects_seen.retain_published(requests);
        // Voices whose request was erased (0x98 stop) or that ended naturally.
        for(auto it=s.effects.begin();it!=s.effects.end();){
            bool listed=false;for(const auto& r:requests)if(r.quantum_sequence==it->sequence&&r.slot==it->slot&&r.manager==it->manager&&r.raw_id==it->raw)listed=true;
            NativeAudioSnapshot v;const bool known=it->voice.value&&s.effects_output.snapshot(it->voice,v);
            const bool finished=known&&v.state==NativeAudioState::Finished&&v.stream_ended&&v.buffer_consumed;
            if(finished&&listed&&ended)ended->push_back(std::make_tuple(it->sequence,it->slot,it->manager,it->raw));
            if(!listed||finished||!known){if(!listed&&!finished)++c.stops;else if(finished)++c.ends;release(*it);it=s.effects.erase(it);}else ++it;
        }
        for(const auto& r:requests){
            if(s.effects_seen.contains(r)){
                for(auto& v:s.effects)if(v.sequence==r.quantum_sequence&&v.slot==r.slot&&v.manager==r.manager&&v.raw==r.raw_id&&v.revision!=r.volume_revision){
                    if(!live(v))continue; // item 165
                    if(!s.effects_output.set_volume(v.voice,float(std::min(r.volume,128u))/128.0f,error)) {
                        if(finished_after_refusal(v.voice))continue;
                        return fail("Effect volume: "+error);
                    }
                    v.revision=r.volume_revision;
                }
                for(auto& v:s.effects)if(v.sequence==r.quantum_sequence&&v.slot==r.slot&&v.manager==r.manager&&v.raw==r.raw_id&&v.pitch_revision!=r.pitch_revision){
                    if(!live(v))continue; // item 165
                    std::uint32_t factor=4096;if(!native_sound_pitch_factor(r.pitch_word,factor))return fail("Effect pitch word outside 4D7CC");
                    if(!s.effects_output.set_frequency_ratio(v.voice,std::max(std::min(2.0f,float(factor)/4096.0f),1.0f/1024.0f),error)) {
                        if(finished_after_refusal(v.voice))continue;
                        return fail("Effect pitch: "+error);
                    }
                    if(std::getenv("HP1_LOG_EFFECT_PITCH")){NativeAudioSnapshot observed;const bool known=s.effects_output.snapshot(v.voice,observed);std::cout<<"NATIVE_EFFECT_PITCH update slot="<<r.slot<<" sequence="<<r.quantum_sequence<<" revision="<<r.pitch_revision<<" pitch="<<r.pitch_word<<" observed="<<(known?observed.frequency_ratio:-1)<<" admitted="<<(known&&observed.playback_admitted)<<'\n';}
                    v.pitch_revision=r.pitch_revision;
                }
                continue;
            }
            // A replacement can release its existing voice. Other requests stay
            // unseen while the budget is full and can be reconsidered on the next sync.
            const auto replaces_voice=std::any_of(s.effects.begin(),s.effects.end(),[&](const auto& voice){
                return voice.slot==r.slot&&voice.manager==r.manager;
            });
            if(s.effects_output.voice_budget_full()&&!replaces_voice)continue;
            s.effects_seen.record(r);
            const auto skip=[&](const std::string& why){++c.skipped;c.last_skip=why;};
            if(!((r.manager==0&&r.bank==1)||(r.manager==1&&r.bank==4))){skip("manager "+std::to_string(r.manager)+" bank "+std::to_string(r.bank)+" sample "+std::to_string(r.raw_id));continue;}
            std::uint32_t factor=4096;
            if(!native_sound_pitch_factor(r.pitch_word,factor)){skip("pitch word outside 3879C clamp");continue;}
            NativePcmAudio pcm;std::string why;BankLoop loop;
            if(r.bank==4){
                // ASL 0x9D (manager 1): a scene-WAD (bank 4) descriptor, decoded like speech; flags & 4 loops from word8 sectors.
                NativeSpeechAsset asset;
                if(!copy_native_speech_asset(unsigned(r.raw_id&0xffff),asset,why)){skip("bank 4 sample "+std::to_string(r.raw_id&0xffff)+": "+why);continue;}
                const bool looping=(asset.descriptor_flags&4u)!=0,stereo=asset.channels==2;
                if(!(stereo?decode_ps_adpcm_stream(asset.encoded,2,asset.nominal_rate,0x400,pcm,why): // item 164
                     looping?decode_ps_adpcm_stream(asset.encoded,1,asset.nominal_rate,0,pcm,why):
                             decode_ps_adpcm_one_shot(asset.encoded,1,asset.nominal_rate,0,pcm,why))){skip("bank 4 sample "+std::to_string(r.raw_id&0xffff)+": "+why);continue;}
                if(looping){
                    const auto w8=std::uint32_t(asset.descriptor[8])|(std::uint32_t(asset.descriptor[9])<<8)|(std::uint32_t(asset.descriptor[10])<<16)|(std::uint32_t(asset.descriptor[11])<<24);
                    loop.looping=true;loop.begin_frames=w8*(stereo?0x400u/16u*28u:0x800u/16u*28u);
                }
            }else if(!decode_native_bank_one_shot(r.bank,unsigned(r.raw_id&0xffff),pcm,why,&loop)){skip("bank sample "+std::to_string(r.raw_id&0xffff)+": "+why);continue;}
            const auto frames=std::uint32_t(pcm.samples.size()/std::max(1u,pcm.channels));
            if(loop.looping&&loop.begin_frames>=frames){skip("bank sample loop start outside the sample");continue;}
            if(!s.effects_ready){
                if(!s.effects_output.initialize(error,128)||!s.effects_output.set_master_volume(s.master_volume,error))return fail("Effects output: "+error);
                s.effects_ready=c.output=true;s.effects_volume=-1;
            }
            if(volume!=s.effects_volume||mono!=s.effects_mono){
                if(!s.effects_output.set_options_mix(volume,mono,error))return fail("Effects mix: "+error);
                s.effects_volume=volume;s.effects_mono=mono;
            }
            // 3879C existing-group branch: the actor's group restarts on its channel.
            for(auto it=s.effects.begin();it!=s.effects.end();){
                if(it->slot==r.slot&&it->manager==r.manager){release(*it);it=s.effects.erase(it);++c.restarts;}else ++it;
            }
            Impl::EffectVoice v;v.sequence=r.quantum_sequence;v.slot=r.slot;v.manager=r.manager;v.raw=r.raw_id;v.revision=r.volume_revision;v.pitch_revision=r.pitch_revision;v.stereo=pcm.channels==2;
            // A looping sample (block repeat flag) loops from its flag-4 block until the request is stopped (0x98) or replaced.
            if(!(loop.looping?s.effects_output.submit_loop_region_pcm(std::move(pcm),float(std::min(r.volume,128u))/128.0f,loop.begin_frames,frames-loop.begin_frames,v.voice,error):
                              s.effects_output.submit(std::move(pcm),float(std::min(r.volume,128u))/128.0f,v.voice,error)))return fail("Effect submit: "+error);
            if(loop.looping)++c.loops;
            const float ratio=std::min(2.0f,float(factor)/4096.0f);
            if(factor!=4096&&!s.effects_output.set_frequency_ratio(v.voice,std::max(ratio,1.0f/1024.0f),error)){s.effects_output.release(v.voice);return fail("Effect pitch: "+error);}
            if(!s.effects_output.start(v.voice,error)){s.effects_output.release(v.voice);return fail("Effect start: "+error);}
            if(r.pitch_revision&&std::getenv("HP1_LOG_EFFECT_PITCH")){NativeAudioSnapshot observed;const bool known=s.effects_output.snapshot(v.voice,observed);std::cout<<"NATIVE_EFFECT_PITCH start slot="<<r.slot<<" sequence="<<r.quantum_sequence<<" revision="<<r.pitch_revision<<" pitch="<<r.pitch_word<<" observed="<<(known?observed.frequency_ratio:-1)<<" admitted="<<(known&&observed.playback_admitted)<<'\n';}
            s.effects.push_back(v);++c.starts;
        }
        for(auto& v:s.effects){
            std::int32_t left=127,right=127;
            for(const auto& g:gains)if(g.first==v.slot){left=g.second.left;right=g.second.right;}
            if(!live(v))continue; // item 165: ended between the end check and this command; released next sync
            if(!v.routed||left!=v.left||right!=v.right){
                const float l=float(left)/127.0f,r=float(right)/127.0f;
                bool routed=false;
                if(v.stereo){
                    const float gain=(std::fabs(l)+std::fabs(r))*0.5f;
                    NativeStereoRoutingReceipt receipt;
                    routed=s.effects_output.set_stereo_routing(v.voice,gain,gain,++s.music_routing,receipt,error);
                }else{
                    NativeMonoRoutingReceipt receipt;
                    routed=s.effects_output.set_mono_routing(v.voice,l,r,++s.music_routing,receipt,error);
                }
                if(!routed){
                    if(finished_after_refusal(v.voice))continue;
                    return fail("Effect routing: "+error);
                }
                v.routed=true;v.left=left;v.right=right;++c.routings;if(left!=127||right!=127)++c.attenuated;
            }
            if(v.paused!=paused){
                if(!s.effects_output.pause(v.voice,paused,error)){
                    if(finished_after_refusal(v.voice))continue;
                    return fail("Effect pause: "+error);
                }
                v.paused=paused;
            }
        }
        c.live=unsigned(s.effects.size());
    }catch(const std::bad_alloc&){return fail("Effects sync allocation refused");}
    error.clear();return true;
}
bool NativeAudioStartupContext::play_native_menu_effect(unsigned kind,float gain,float volume,bool mono,std::string& error){
    if(!impl_||!impl_->driver.current_thread()||!impl_->state.known||!std::isfinite(volume)||volume<0||volume>1||!std::isfinite(gain)||gain<0){error="Menu effect needs the initialized owner thread";return false;}
    auto& s=*impl_;auto& c=s.effects_counts;
    if(s.source_runtime_active){
        if(gain!=1.0f){error="Original menu request has source volume127, no separate native gain";return false;}
        std::filesystem::path fixture;if(const char* base=std::getenv("HP1_SOURCE_AUDIO_UI_FIXTURES"))fixture=std::filesystem::path(base)/((impl_->scene_finish.snapshot().mode==6?"front-sound-":"sound-")+std::to_string(c.menu));
        AudioMenuSoundReceipt receipt;if(!enqueue_source_menu_sound(kind,receipt,error,fixture))return false;
        ++c.menu;std::cout<<"SOURCE_AUDIO_MENU_UI kind="<<kind<<" channel="<<receipt.raw_return<<" source_queue=1 separate_output=0\n";
        return true;
    }
    if(s.effects_failed){error=c.refusal;return false;}
    s.reclaim_menu_voices();
    // At most 8 menu voices (a held slider sounds every frame): the oldest is cut, as the SPU's free-voice search would steal one.
    while(s.menu_voices.size()>=8){s.effects_output.cancel(s.menu_voices.front());s.effects_output.release(s.menu_voices.front());s.menu_voices.erase(s.menu_voices.begin());}
    if(s.effects_output.voice_budget_full()){
        ++c.skipped;c.last_skip="menu effect: voice budget full";error.clear();return true;
    }
    NativePcmAudio pcm;std::string why;
    if(!decode_native_bank_one_shot(1,kind,pcm,why)){++c.skipped;c.last_skip="menu sample "+std::to_string(kind)+": "+why;error.clear();return true;}
    const auto fail=[&](const std::string& text){s.effects_failed=c.failed=true;c.refusal=text;error=text;return false;};
    if(!s.effects_ready){
        if(!s.effects_output.initialize(error,128)||!s.effects_output.set_master_volume(s.master_volume,error))return fail("Effects output: "+error);
        s.effects_ready=c.output=true;s.effects_volume=-1;
    }
    if(volume!=s.effects_volume||mono!=s.effects_mono){
        if(!s.effects_output.set_options_mix(volume,mono,error))return fail("Effects mix: "+error);
        s.effects_volume=volume;s.effects_mono=mono;
    }
    NativeAudioVoiceId voice;
    if(!s.effects_output.submit(std::move(pcm),std::min(gain,1.0f),voice,error))return fail("Menu effect submit: "+error);
    if(!s.effects_output.start(voice,error)){s.effects_output.release(voice);return fail("Menu effect start: "+error);}
    s.menu_voices.push_back(voice);++c.menu;error.clear();return true;
}
NativeEffectsSnapshot NativeAudioStartupContext::native_effects()const{return impl_?impl_->effects_counts:NativeEffectsSnapshot{};}
bool NativeAudioStartupContext::plan_stream_progress(std::uint64_t sequence,std::uint32_t member,std::uint32_t audioDelta,
    NativeSceneSoundGroupPlan& plan,AudioStreamProgressReceipt& out,std::string& error)const{
    if(!impl_||!impl_->driver.current_thread()||(plan.manager_index_!=1&&plan.manager_index_!=2)||plan.owner_!=impl_.get()||plan.committed_||plan.expected_sequence_!=impl_->manager(plan.manager_index_).snapshot().last_sequence){error="Stream progress needs actual current manager1/2 plan";return false;}
    try{
        auto next=plan;if(!next.services_.snapshot().known)next.services_=impl_->services;
        AudioStreamProgressReceipt receipt;
        if(!advance_audio_stream_progress(impl_->stream_progress_profile,sequence,member,audioDelta,impl_->kind1_voice.snapshot().physical_records,next.manager_,next.services_,receipt,error))return false;
        next.member_=member;next.indexed_request_complete_=true;plan=std::move(next);out=receipt;return true;
    }catch(const std::bad_alloc&){error="Stream progress owner allocation refused";return false;}
}
bool NativeAudioStartupContext::plan_stream_tick(std::uint64_t sequence,NativeSceneSoundGroupPlan& plan,AudioStreamTickReceipt& out,std::string& error)const{
    if(!impl_||!impl_->driver.current_thread()||(plan.manager_index_!=1&&plan.manager_index_!=2)||plan.owner_!=impl_.get()||plan.committed_||plan.expected_sequence_!=impl_->manager(plan.manager_index_).snapshot().last_sequence){error="Stream command0 needs current canonical manager1/2 plan";return false;}
    try{
        auto next=plan;if(!next.services_.snapshot().known)next.services_=impl_->services;
        if(next.manager_index_==1&&next.manager_.snapshot().auxiliary.bytes.empty()&&!bind_cold_audio_kind1_auxiliary(impl_->kind1,next.manager_,error))return false;
        AudioStreamTickReceipt receipt;
        if(!tick_audio_stream_manager(impl_->stream_progress_profile,impl_->manager_profile,sequence,impl_->kind1_voice.snapshot().physical_records,next.manager_,next.services_,receipt,error))return false;
        next.indexed_request_complete_=true;plan=std::move(next);out=receipt;return true;
    }catch(const std::bad_alloc&){error="Stream command0 owner allocation refused";return false;}
}
namespace {
std::uint32_t source_frame_word(const AudioEngineRegion& r,std::uint32_t at){
    if(r.bytes.size()!=r.known.size()||at<r.coordinate||std::uint64_t(at-r.coordinate)+4>r.bytes.size())throw std::logic_error("Source frame word outside actual owned region");
    std::uint32_t v=0;for(unsigned b=0;b<4;++b){const auto offset=at-r.coordinate+b;if(r.known.at(offset)!=1)throw std::logic_error("Source frame required word unknown at "+std::to_string(at));v|=std::uint32_t(r.bytes.at(offset))<<(8*b);}return v;
}
bool same_source_frame_region(const AudioEngineRegion& a,const AudioEngineRegion& b){return a.coordinate==b.coordinate&&a.bytes==b.bytes&&a.known==b.known;}
}
namespace {
// Original47EB0 /4774C: keep the OLD free-tail fixed across every insertion.
// The same lowering serves the old repeated preview and canonical full frames.
void migrate_source_inactive(AudioEngineRegion& engine,AudioEngineRegion& pool,std::vector<NativeAudioFlushWrite>& writes,std::vector<std::uint32_t>& migrated,std::uint32_t& raw_return){
    const auto read=[&](unsigned at){for(const auto* r:{&engine,&pool})if(at>=r->coordinate&&std::uint64_t(at-r->coordinate)+4<=r->bytes.size())return source_frame_word(*r,at);throw std::logic_error("Source inactive link outside owned regions");};
    const auto write=[&](unsigned pc,unsigned at,unsigned value){for(auto* r:{&engine,&pool})if(at>=r->coordinate&&std::uint64_t(at-r->coordinate)+4<=r->bytes.size()){
        const auto off=at-r->coordinate;for(unsigned j=0;j<4;++j){r->bytes[off+j]=std::uint8_t(value>>(8*j));r->known[off+j]=1;}writes.push_back({pc,at,value,4,false});return;}
        throw std::logic_error("Source inactive store outside owned regions");};
    const auto valid=[&](unsigned at){return at>=pool.coordinate&&(at-pool.coordinate)%84==0&&(at-pool.coordinate)/84<24;};
    auto inactive=read(engine.coordinate+0x10);raw_return=inactive;if(!inactive)return;
    auto anchor=read(engine.coordinate+8);if(!anchor)anchor=engine.coordinate+8;
    else{std::array<bool,24> seen{};for(;;){if(!valid(anchor)||seen[(anchor-pool.coordinate)/84])throw std::logic_error("Source free list outside pool/cycle");seen[(anchor-pool.coordinate)/84]=true;const auto next=read(anchor);if(!next)break;anchor=next;}}
    std::array<bool,24> seen{};
    while(inactive){if(!valid(inactive)||seen[(inactive-pool.coordinate)/84])throw std::logic_error("Source inactive list outside pool/cycle");seen[(inactive-pool.coordinate)/84]=true;
        const auto next=read(inactive),prev=read(inactive+4);
        if(next)write(0x4778C,next+4,prev);
        if(prev)write(0x477A8,prev,next);
        const auto old=read(anchor);write(0x47750,inactive+4,anchor);write(0x47754,inactive,old);
        if(old)write(0x47768,old+4,inactive);
        write(0x47770,anchor,inactive);migrated.push_back(inactive);raw_return=old;inactive=read(engine.coordinate+0x10);
    }
}
}
void NativeAudioStartupContext::commit_source_audio_world(NativeSourceAudioFramePlan&& p,NativeAudioStartupSnapshot&& state)noexcept{
        impl_->tail=std::move(p.tail_);impl_->services=std::move(p.services_);impl_->kind1_voice=std::move(p.voice_);impl_->kind1=std::move(p.prefix_);impl_->irq=std::move(p.irq_);
        impl_->queue=std::move(p.sample_);impl_->sample_backend=std::move(p.backend_);impl_->arena=std::move(p.arena_);impl_->transfer_services=std::move(p.transfer_services_);
        impl_->first_manager=std::move(p.managers_[0]);impl_->second_manager=std::move(p.managers_[1]);impl_->third_manager=std::move(p.managers_[2]);impl_->bank_group=std::move(p.bank_group_);
        impl_->source_disc=std::move(p.disc_);impl_->source_files=std::move(p.files_);impl_->source_native_read=std::move(p.native_read_);impl_->state=std::move(state);reconcile_source_runtime_after_commit();
}
bool NativeAudioStartupContext::consume_source_runtime_disc_sector(NativeSourceAudioDiscEventSnapshot& out,std::string& error){
    NativeSourceAudioRuntimeSnapshot current;if(!source_audio_runtime_snapshot(current,error))return false;
    if(out.known){error="Native source sector receipt must be fresh";return false;}
    try{NativeSourceAudioFramePlan p;if(!capture_source_audio_world(p,error))return false;
        const auto initial=p.native_read_.snapshot();
        if(!initial.known||!initial.active||!initial.native_file_policy){error="Canonical disc has no active native file read";return false;}
        const OwnedAudioDiscFile* file=nullptr;
        for(const auto& f:p.files_){const auto& v=f.snapshot();if(v.slot==initial.slot&&v.identity==initial.identity&&v.native_owner==initial.native_owner&&v.image_generation==initial.image_generation&&v.image==initial.image){if(file){error="Canonical disc file binding ambiguous";return false;}file=&f;}}
        if(!file){error="Canonical disc active file identity unavailable";return false;}
        std::vector<ActiveStream> streams;if(!active_scene_streams(streams,error))return false;
        unsigned manager=3;for(const auto& stream:streams){
            if(stream.manager>=3)throw std::logic_error("Canonical disc stream manager outside owner");
            const auto& m=p.managers_[stream.manager].snapshot();
            if(source_frame_word(m.logical_records,stream.member+0x18)==initial.service){if(manager!=3)throw std::logic_error("Canonical disc service has ambiguous stream owner");manager=stream.manager;}
        }
        const auto& owned_services=p.services_.snapshot();
        const bool room_read=audio_room_transfer_owned(owned_services)&&initial.service==owned_services.room_record.coordinate&&
            source_frame_word(owned_services.room_record,initial.service)==initial.slot&&
            source_frame_word(owned_services.room_record,initial.service+0x5c)==initial.identity;
        if(room_read){if(manager!=3)throw std::logic_error("Room read incorrectly aliases an actor stream");manager=1;}
        if(manager==3){const auto& closed=impl_->source_closed_read;
            if(closed.manager>=3||closed.service!=initial.service||closed.slot!=initial.slot||closed.identity!=initial.identity||closed.start!=initial.active_start_sequence||
               closed.manager_generation!=p.managers_[closed.manager].snapshot().generation||source_frame_word(p.services_.snapshot().records,closed.service)!=0||
               source_frame_word(p.tail_.snapshot().engine,closed.slot+4)!=0||source_frame_word(p.tail_.snapshot().engine,closed.slot+0x20)!=0){error="Canonical disc read has no current or genuinely source-closed stream owner";return false;}
            manager=closed.manager;
        }
        const auto before=p.tail_.snapshot().engine;const auto order=p.state_.last_sequence;
        if(!consume_native_audio_disc_sector(impl_->disc_read_profile,order+1,*file,p.services_,p.disc_,p.native_read_,error)||
           !reconcile_manager_after_native_disc_read(order+2,p.disc_,p.native_read_,p.managers_[manager],p.services_,error,&p.sample_)||
           !reconcile_source_audio_frame(p,before,p.disc_.snapshot().engine,error))return false;
        if(!current_source_audio_frame(p,error))return false;
        const auto sequence=order+2;
        p.tail_.state_.last_sequence=p.voice_.state_.last_sequence=p.prefix_.state_.last_sequence=p.irq_.state_.last_sequence=sequence;
        for(auto& m:p.managers_)m.state_.last_sequence=sequence;
        p.prefix_.state_.storage=p.managers_[1].snapshot();p.state_.last_sequence=sequence;
        auto state=impl_->updated_state(p.tail_,p.prefix_,p.voice_,p.services_,p.backend_,p.sample_);
        state.first_manager=p.managers_[0].snapshot();state.second_manager=p.managers_[1].snapshot();state.third_manager=p.managers_[2].snapshot();
        const auto& actual=p.native_read_.snapshot();NativeSourceAudioDiscEventSnapshot receipt;
        receipt.known=true;receipt.active=actual.active;receipt.sequence=sequence;receipt.manager=manager;receipt.service=actual.service;receipt.slot=actual.slot;receipt.identity=actual.identity;
        receipt.sectors_before=initial.sectors_copied;receipt.sectors_after=actual.sectors_copied;receipt.bytes_copied=2048u*(actual.sectors_copied-initial.sectors_copied);
        receipt.active_start_sequence=actual.active_start_sequence;receipt.disc_generation=p.disc_.snapshot().generation;
        receipt.tick=source_frame_word(p.tail_.snapshot().engine,p.tail_.snapshot().engine.coordinate+0xA8);receipt.irq_counter=source_frame_word(p.tail_.snapshot().engine,p.tail_.snapshot().engine.coordinate+0x48);
        if(receipt.tick!=current.tick||receipt.irq_counter!=current.irq_counter)throw std::logic_error("Native file event changed source clocks");
        commit_source_audio_world(std::move(p),std::move(state));if(!receipt.active)impl_->source_closed_read={};impl_->source_runtime_sequence=sequence;out=receipt;error.clear();return true;
    }catch(const std::exception& e){error=e.what();return false;}
}
bool NativeAudioStartupContext::publish_source_audio_frame(NativeSourceAudioFramePlan& frame,NativeSourceAudioRuntimeSnapshot& out,std::string& error){
    if(!current_source_audio_frame(frame,error))return false;
    const bool continuing=impl_->source_runtime_active;
    if((!continuing&&impl_->clock_voice.value)||!impl_->driver.bound()||impl_->music_output.device_snapshot().live_voices||impl_->effects_output.device_snapshot().live_voices||frame.state_.phase!=NativeSourceAudioFramePhase::Returned||
       !frame.flush_.returned||!frame.flush_.native_keyon_admitted||!impl_->source_frame_output.prepared||impl_->source_frame_output.execution_pending||
       impl_->source_frame_output.frame_sequence!=frame.flush_.frame_sequence){error="Source publication needs sole genuine returned native world and current bound registry";return false;}
    try{
        NativeSourceAudioOutputSnapshot native;if(!source_audio_frame_output_snapshot(native,error))return false;
        NativeAudioVoiceId clock;unsigned clocks=0;for(const auto& voice:native.voices)if(voice.clock){clock=voice.prepared.native_voice;++clocks;}
        if(clocks!=1||clock.owner!=frame.device_||!clock.value||(continuing&&((clock.value!=impl_->clock_voice.value||clock.owner!=impl_->clock_voice.owner)||impl_->source_runtime_frames==UINT64_MAX))){error="Source publication lost unique actual admitted clock voice";return false;}
        auto p=frame;const auto& engine=p.tail_.snapshot().engine;
        auto closedRead=impl_->source_closed_read;const auto& reading=p.native_read_.snapshot();
        if(!reading.active||closedRead.start!=reading.active_start_sequence)closedRead={};
        for(const auto& completed:p.stream_completions_)if(reading.active&&reading.service==completed.service){
            if(!completed.closed_command||completed.command!=reading.slot||source_frame_word(p.services_.snapshot().records,completed.service)!=0||source_frame_word(engine,reading.slot+4)!=0||source_frame_word(engine,reading.slot+0x20)!=0)throw std::logic_error("Stream close lacks actual source row/service cancellation proof");
            unsigned owner=3;for(unsigned index=1;index<3;++index){const auto& records=p.managers_[index].snapshot().logical_records;if(completed.member>=records.coordinate&&std::uint64_t(completed.member-records.coordinate)+76<=records.bytes.size()&&(completed.member-records.coordinate)%76==0)owner=index;}
            if(owner==3)throw std::logic_error("Closed stream read lacks current manager owner");
            closedRead.manager=owner;closedRead.service=reading.service;closedRead.slot=reading.slot;closedRead.identity=reading.identity;closedRead.start=reading.active_start_sequence;closedRead.manager_generation=p.managers_[owner].snapshot().generation;
        }

        if(!reconcile_source_audio_frame(p,engine,engine,error))return false;
        if(p.tail_.snapshot().backend.registers!=p.backend_.snapshot().controls.registers||p.tail_.snapshot().backend.register_known!=p.backend_.snapshot().controls.register_known||
           p.irq_.snapshot().controls.registers!=p.backend_.snapshot().controls.registers||p.irq_.snapshot().controls.register_known!=p.backend_.snapshot().controls.register_known){error="Source publication backend aliases differ";return false;}
        auto state=impl_->updated_state(p.tail_,p.prefix_,p.voice_,p.services_,p.backend_,p.sample_);
        state.first_manager=p.managers_[0].snapshot();state.second_manager=p.managers_[1].snapshot();state.third_manager=p.managers_[2].snapshot();
        state.key_commands=p.commands_;state.frame_flush=p.flush_;state.bank_group=p.bank_group_.snapshot();
        NativeSourceAudioRuntimeSnapshot receipt;receipt.active=receipt.engine_aliases_coherent=true;receipt.published_frames=continuing?impl_->source_runtime_frames+1:1;receipt.last_sequence=p.state_.last_sequence;
        receipt.tick=source_frame_word(engine,engine.coordinate+0xA8);receipt.irq_position=source_frame_word(engine,engine.coordinate+0x44);receipt.irq_counter=source_frame_word(engine,engine.coordinate+0x48);
        for(unsigned i=0;i<3;++i)receipt.manager_delays[i]=source_frame_word(p.managers_[i].snapshot().manager,p.managers_[i].snapshot().manager.coordinate+0x54);
        receipt.disc_generation=p.disc_.snapshot().generation;receipt.sample_generation=p.sample_.snapshot().generation;receipt.retained_files=p.files_.size();receipt.clock_voice=clock;
        receipt.disc_start_sequence=p.disc_.snapshot().active_start_sequence;receipt.read_start_sequence=p.native_read_.snapshot().active_start_sequence;receipt.disc_read_active=p.native_read_.snapshot().active;
        static_assert(std::is_nothrow_move_assignable_v<NativeAudioStartupSnapshot>&&std::is_nothrow_move_assignable_v<OwnedAudioDiscQueue>&&
            std::is_nothrow_move_assignable_v<OwnedNativeAudioDiscRead>&&std::is_nothrow_move_assignable_v<OwnedAudioAddressArena>);
        // Publish the entire closed world, never just a clock handle referring
        // to still-old engine/manager/sample/disc aliases. No allocation follows.
        commit_source_audio_world(std::move(p),std::move(state));
        impl_->source_closed_read=closedRead;
        impl_->clock_voice=clock;if(!continuing)impl_->driver.begin_voice(clock,native.first_clock_chunk);impl_->source_runtime_sequence=receipt.last_sequence;impl_->source_runtime_frames=receipt.published_frames;impl_->source_runtime_active=true;
        frame.owner_=nullptr;out=receipt;error.clear();return true;
    }catch(const std::exception& e){error=e.what();return false;}
}
bool NativeAudioStartupContext::stage_source_title_menu_store(std::uint32_t pc,std::uint32_t address,unsigned width,std::uint32_t value,std::string& error){
    if(!impl_||!impl_->driver.current_thread()||impl_->source_main_pending||impl_->source_frame_output_failed||!impl_->menu_bank.snapshot().loader_returned){error="Title menu descriptor needs current returned bank0 and closed Main audio";return false;}
    const bool flags=(pc==0x244e4||pc==0x24690||pc==0x24728||pc==0x33738||pc==0x337a0||pc==0x25624||pc==0x256a4)&&address==0x7b5c0&&width==4&&value==9;
    const bool channel=(pc==0x244f0||pc==0x2469c||pc==0x24734||pc==0x33740||pc==0x337ac||pc==0x25630||pc==0x256b0)&&address==0x7b5ce&&width==2&&(value&0xffff)==0xffff;
    const bool volume=(pc==0x244fc||pc==0x246a8||pc==0x24740||pc==0x337b8||pc==0x2563c||pc==0x256bc)&&address==0x7b5d0&&width==4&&value==127;
    if(!flags&&!channel&&!volume){error="Title menu descriptor source store differs";return false;}
    for(unsigned b=0;b<width;++b){impl_->menu_request.bytes[address-0x7b5c0+b]=std::uint8_t(value>>(8*b));impl_->menu_request.known[address-0x7b5c0+b]=1;}
    error.clear();return true;
}
bool NativeAudioStartupContext::select_source_title_menu_sound(unsigned kind,std::string& error){
    if(!impl_||!impl_->driver.current_thread()||impl_->source_main_pending||impl_->source_frame_output_failed||!impl_->menu_bank.snapshot().loader_returned){error="Title4CDD0 needs current returned bank0";return false;}
    const auto& current=impl_->menu_request;
    const auto read=[&](unsigned at,unsigned width,std::uint32_t expected){for(unsigned b=0;b<width;++b)if(!current.known[at+b]||current.bytes[at+b]!=std::uint8_t(expected>>(8*b)))return false;return true;};
    if(!read(0,4,9)||!read(14,2,0xffff)||!read(16,4,127)){error="Title4CDD0 lacks actual preceding descriptor stores";return false;}
    AudioSoundRequestCapture packet;std::uint32_t count=0;std::vector<AudioBankMetadataWrite> recipe;
    if(!build_audio_menu_request(impl_->menu_profile,impl_->headers,kind,current,packet,count,recipe,error)||count!=3){if(error.empty())error="Title bank0 count differs";return false;}
    // The three caller stores already happened. Only4CDD0/4CE54/4CE5C
    // publishes descriptor/kind now;source4CD3C remains a separate call.
    impl_->menu_request=packet;error.clear();return true;
}
bool NativeAudioStartupContext::enqueue_source_menu_sound(unsigned kind,AudioMenuSoundReceipt& out,std::string& error,const std::filesystem::path& fixture,bool prepared){
    if(!impl_||!impl_->driver.current_thread()||impl_->source_main_pending||impl_->source_frame_output_failed||out.known||
       !impl_->menu_bank.snapshot().loader_returned){error="Menu source request needs current bank0 owner/fresh receipt and no pending Main frame";return false;}
    try{NativeSourceAudioFramePlan p;if(!capture_source_audio_world(p,error))return false;
        const auto scratch=p.managers_[0].snapshot().scratch;
        for(const auto& manager:p.managers_)if(!same_source_frame_region(manager.snapshot().scratch,scratch)){error="Menu source shared scratch aliases disagree";return false;}
        AudioSoundRequestCapture packet;std::uint32_t bankCount=0;std::vector<AudioBankMetadataWrite> recipe;
        if(!build_audio_menu_request(impl_->menu_profile,impl_->headers,kind,impl_->menu_request,packet,bankCount,recipe,error))return false;
        if(bankCount!=3){error="Menu source real bank0 header count differs";return false;}
        if(prepared){
            if(packet.bytes!=impl_->menu_request.bytes||packet.known!=impl_->menu_request.known){error="Title4CD3C lacks actual prepared4CDD0 request";return false;}
            packet=impl_->menu_request;
        }
        const auto packetBefore=packet;const auto before=p.tail_.snapshot().engine;
        const auto oldWrites=p.managers_[0].snapshot().writes.size();AudioMenuSoundReceipt receipt;
        if(!enqueue_audio_menu_sound(impl_->manager_profile,p.state_.last_sequence+1,impl_->menu_bank,impl_->headers,impl_->menu_upload,
            p.tail_,p.services_,p.managers_[0],packet,receipt,error))return false;
        // The source wrote ONE shared scratch. Close the other two views on it.
        p.managers_[1].state_.scratch=p.managers_[2].state_.scratch=p.managers_[0].snapshot().scratch;
        if(!reconcile_source_audio_frame(p,before,p.managers_[0].snapshot().engine,error))return false;
        const auto sequence=receipt.last_sequence;p.state_.last_sequence=sequence;
        p.tail_.state_.last_sequence=p.voice_.state_.last_sequence=p.prefix_.state_.last_sequence=p.irq_.state_.last_sequence=p.services_.state_.last_sequence=
            p.sample_.state_.last_sequence=p.disc_.state_.last_sequence=sequence;
        for(auto& manager:p.managers_)manager.state_.last_sequence=sequence;
        p.prefix_.state_.storage=p.managers_[1].snapshot();
        if(source_frame_word(p.tail_.snapshot().engine,before.coordinate+0xa8)!=source_frame_word(before,before.coordinate+0xa8)||
           source_frame_word(p.tail_.snapshot().engine,before.coordinate+0x48)!=source_frame_word(before,before.coordinate+0x48))throw std::logic_error("Menu request changed source clocks");
        if(!fixture.empty()){
            if(!write_source_audio_frame_fixture(p,fixture,error,false,0,true))return false;
            const auto savePacket=[&](const char* name,const AudioSoundRequestCapture& value){std::ofstream file(fixture/name,std::ios::binary);file.write(reinterpret_cast<const char*>(value.bytes.data()),44);file.write(reinterpret_cast<const char*>(value.known.data()),44);if(!file)throw std::logic_error("Menu packet fixture write failed");};
            savePacket("menu-request-before.bin",packetBefore);savePacket("menu-request-after.bin",packet);
            std::ofstream entry(fixture/"source-entry.txt");entry<<"4CD3C "<<receipt.raw_return<<'\n';
            std::ofstream writes(fixture/"entry-stores.txt");const auto& values=p.managers_[0].snapshot().writes;
            for(std::size_t n=oldWrites;n<=values.size();++n){
                if(n==oldWrites+receipt.channel_selection_writes)for(const auto& w:receipt.request_writes)writes<<w.source_address<<' '<<w.coordinate<<' '<<unsigned(w.width)<<' '<<w.value<<'\n';
                if(n<values.size()){const auto& w=values[n];writes<<w.source_address<<' '<<w.coordinate<<' '<<unsigned(w.width)<<' '<<w.value<<'\n';}
            }
            if(!entry||!writes)throw std::logic_error("Menu entry fixture write failed");
        }
        if(!current_source_audio_frame(p,error))return false;
        auto state=impl_->updated_state(p.tail_,p.prefix_,p.voice_,p.services_,p.backend_,p.sample_);
        state.first_manager=p.managers_[0].snapshot();state.second_manager=p.managers_[1].snapshot();state.third_manager=p.managers_[2].snapshot();
        commit_source_audio_world(std::move(p),std::move(state));impl_->source_runtime_sequence=sequence;impl_->menu_request=packet;out=std::move(receipt);
        std::cout<<"SOURCE_AUDIO_MENU_ENTRY kind="<<kind<<" channel="<<out.raw_return<<" member="<<out.member<<" parameters_queued="<<out.parameters.queued<<" start_queued="<<out.start.queue.queued<<" canonical_published=1 native_output_applied=0 source_fields_forced=0\n";
        error.clear();return true;
    }catch(const std::exception& e){error=e.what();return false;}
}
bool NativeAudioStartupContext::apply_source_main_audio_options(const std::array<std::uint8_t,3>& raw,
    std::uint64_t minimum_sequence,std::string& error){
    if(!impl_||!impl_->state.known||!impl_->driver.current_thread()||!impl_->driver.bound()||
       !impl_->caller_return.snapshot().returned||!impl_->menu_bank.snapshot().loader_returned||
       impl_->bank_prefix.snapshot().known||impl_->scene_finish.snapshot().returned||impl_->source_runtime_active||
       impl_->source_main_pending||impl_->state.main_options.known||impl_->output.device_snapshot().voices_ever_submitted||!minimum_sequence){
        error="Main audio options require fresh returned menu/managers before WAD and source playback";return false;
    }
    try{
        auto t=impl_->tail;auto s=impl_->services;auto k=impl_->kind1;auto v=impl_->kind1_voice;
        auto i=impl_->irq;auto b=impl_->sample_backend;auto q=impl_->queue;
        std::array<OwnedAudioResourceManager,3> managers{impl_->first_manager,impl_->second_manager,impl_->third_manager};
        auto scratch=managers[0].snapshot().scratch;
        const auto before=t.snapshot().engine;
        auto menu=impl_->menu_bank;
        if(menu.snapshot().main_options.known||menu.snapshot().return_audio_sequence!=t.snapshot().last_sequence||
           !same_source_frame_region(menu.snapshot().returned_engine,before)){error="Main options have no unchanged genuine menu-return predecessor";return false;}
        std::uint64_t last=std::max({minimum_sequence-1,t.snapshot().last_sequence,s.snapshot().last_sequence,
            k.snapshot().last_sequence,v.snapshot().last_sequence,i.snapshot().last_sequence,b.snapshot().last_sequence,q.snapshot().last_sequence});
        for(auto& manager:managers){
            if(!same_source_frame_region(manager.snapshot().engine,before)||!same_source_frame_region(manager.snapshot().scratch,scratch)){
                error="Main audio options require coherent same-owner manager engine/scratch aliases";return false;
            }
            last=std::max(last,manager.snapshot().last_sequence);
            manager.state_.writes.clear(); // Journal for these four calls only.
        }
        if(last>UINT64_MAX-16390){error="Main audio option epochs exhausted";return false;}
        const auto signedByte=[](std::uint8_t value){return value<128?std::uint32_t(value):(0xffffff00u|value);};
        NativeMainAudioOptionsReceipt receipt;receipt.raw_options=raw;receipt.device=impl_->state.device.owner;
        receipt.arguments={{{0x4c770,0,signedByte(raw[0]),128},{0x4c770,1,signedByte(raw[0]),128},
                            {0x4c770,2,signedByte(raw[1]),128},{0x4c810,0,signedByte(raw[2]),128}}};
        for(unsigned call=0;call<4;++call){
            if(!enqueue_audio_options_entry(impl_->dispatch_profile,impl_->manager_profile,last+1,
               receipt.arguments[call],managers,scratch,receipt.calls[call],error))return false;
            last=receipt.calls[call].last_sequence;
        }
        t.state_.engine=managers[0].snapshot().engine;s.state_.engine=t.snapshot().engine;
        if(!synchronize_audio_irq_engine_views(last+1,i,k,v,t,s,b,error)||!impl_->renew_queue(q,t,b,last+2,error))return false;
        receipt.last_sequence=last+2;receipt.known=true;
        for(auto& manager:managers)manager.state_.last_sequence=receipt.last_sequence;
        k.state_.storage=managers[1].snapshot();k.state_.last_sequence=receipt.last_sequence;
        auto& continuation=menu.state_.main_options;continuation.known=true;
        continuation.source_sequence=receipt.calls[3].last_sequence;continuation.owner_sequence=t.snapshot().last_sequence;
        continuation.sources={0x4c770,0x4c770,0x4c770,0x4c810};
        continuation.before_engine=before;continuation.after_engine=t.snapshot().engine;
        auto state=impl_->updated_state(t,k,v,s,b,q);state.main_options=receipt;
        state.first_manager=managers[0].snapshot();state.second_manager=managers[1].snapshot();state.third_manager=managers[2].snapshot();
        impl_->tail=std::move(t);impl_->services=std::move(s);impl_->kind1=std::move(k);impl_->kind1_voice=std::move(v);
        impl_->irq=std::move(i);impl_->sample_backend=std::move(b);impl_->queue=std::move(q);
        impl_->first_manager=std::move(managers[0]);impl_->second_manager=std::move(managers[1]);impl_->third_manager=std::move(managers[2]);
        impl_->menu_bank=std::move(menu);impl_->state=std::move(state);
        std::cout<<"SOURCE_MAIN_AUDIO_OPTIONS device="<<receipt.device<<" sequence="<<receipt.last_sequence
                 <<" effects="<<unsigned(raw[0])<<" music="<<unsigned(raw[1])<<" mode="<<unsigned(raw[2])
                 <<" source_calls=4 before_WAD=1 scene_ready_forced=0\n";error.clear();return true;
    }catch(const std::exception& failure){error=failure.what();return false;}
}
bool NativeAudioStartupContext::enqueue_source_audio_option(const AudioOptionsEntryCall& call,AudioOptionsEntryReceipt& out,std::string& error,const std::filesystem::path& fixture){
    if(!impl_->driver.current_thread()||impl_->source_main_pending||impl_->source_frame_output_failed||out.known){error="Source options entry requires current closed canonical owner and fresh receipt";return false;}
    try{NativeSourceAudioFramePlan p;if(!capture_source_audio_world(p,error))return false;
        auto scratch=p.managers_[0].snapshot().scratch;for(const auto& manager:p.managers_)if(!same_source_frame_region(manager.snapshot().scratch,scratch)){error="Source options scratch aliases differ";return false;}
        const auto before=p.tail_.snapshot().engine;AudioOptionsEntryReceipt receipt;
        if(!enqueue_audio_options_entry(impl_->dispatch_profile,impl_->manager_profile,p.state_.last_sequence+1,call,p.managers_,scratch,receipt,error)||!reconcile_source_audio_frame(p,before,p.managers_[0].snapshot().engine,error))return false;
        const auto sequence=receipt.last_sequence;p.state_.last_sequence=sequence;
        p.tail_.state_.last_sequence=p.voice_.state_.last_sequence=p.prefix_.state_.last_sequence=p.irq_.state_.last_sequence=p.services_.state_.last_sequence=p.sample_.state_.last_sequence=p.disc_.state_.last_sequence=sequence;
        for(auto& manager:p.managers_)manager.state_.last_sequence=sequence;
        p.prefix_.state_.storage=p.managers_[1].snapshot();
        if(source_frame_word(p.tail_.snapshot().engine,before.coordinate+0xa8)!=source_frame_word(before,before.coordinate+0xa8)||source_frame_word(p.tail_.snapshot().engine,before.coordinate+0x48)!=source_frame_word(before,before.coordinate+0x48))throw std::logic_error("Source options entry changed audio tick/IRQ");
        if(!fixture.empty()){if(!write_source_audio_frame_fixture(p,fixture,error,false,0,true))return false;std::ofstream entry(fixture/"source-entry.txt");entry<<call.source<<' '<<call.channel<<' '<<call.value<<' '<<call.scale<<'\n';if(!entry)throw std::logic_error("Source options fixture write failed");}
        if(!current_source_audio_frame(p,error))return false;
        auto state=impl_->updated_state(p.tail_,p.prefix_,p.voice_,p.services_,p.backend_,p.sample_);state.first_manager=p.managers_[0].snapshot();state.second_manager=p.managers_[1].snapshot();state.third_manager=p.managers_[2].snapshot();
        commit_source_audio_world(std::move(p),std::move(state));if(impl_->source_runtime_active)impl_->source_runtime_sequence=sequence;out=receipt;
        std::cout<<"SOURCE_AUDIO_OPTIONS_ENTRY source="<<call.source<<" channel="<<call.channel<<" value="<<receipt.value<<" attempted="<<receipt.attempted<<" queued="<<receipt.queued<<" dropped="<<receipt.dropped<<" canonical_published=1 source_fields_forced=0\n";error.clear();return true;
    }catch(const std::exception& ex){error=ex.what();return false;}
}
bool NativeAudioStartupContext::enqueue_source_audio_pause(bool paused,AudioGroupPauseReceipt& out,std::string& error,const std::filesystem::path& fixture){
    if(!impl_->source_runtime_active||impl_->source_main_pending||impl_->source_frame_output_failed||out.known){error="Source pause requires current live canonical world, fresh receipt and no pending frame";return false;}
    try{NativeSourceAudioFramePlan p;if(!capture_source_audio_world(p,error))return false;
        auto scratch=p.managers_[0].snapshot().scratch;
        for(const auto& manager:p.managers_)if(!same_source_frame_region(manager.snapshot().scratch,scratch)){error="Source pause current shared scratch aliases disagree";return false;}
        const auto before=p.tail_.snapshot().engine;const auto oldTick=source_frame_word(before,before.coordinate+0xa8),oldIRQ=source_frame_word(before,before.coordinate+0x48);
        std::array<std::size_t,3> oldWrites;for(unsigned i=0;i<3;++i)oldWrites[i]=p.managers_[i].snapshot().writes.size();
        AudioGroupPauseReceipt receipt;if(!enqueue_audio_group_pause(impl_->dispatch_profile,impl_->manager_profile,p.state_.last_sequence+1,paused,
            p.managers_,p.voice_.state_.logical_record,p.voice_.state_.physical_records,scratch,receipt,error))return false;
        if(!reconcile_source_audio_frame(p,before,p.managers_[0].snapshot().engine,error))return false;
        const auto sequence=receipt.last_sequence;p.state_.last_sequence=sequence;
        p.tail_.state_.last_sequence=p.voice_.state_.last_sequence=p.prefix_.state_.last_sequence=p.irq_.state_.last_sequence=p.services_.state_.last_sequence=
            p.sample_.state_.last_sequence=p.disc_.state_.last_sequence=sequence;
        for(auto& manager:p.managers_)manager.state_.last_sequence=sequence;
        p.prefix_.state_.storage=p.managers_[1].snapshot();
        const auto& engine=p.tail_.snapshot().engine;
        if(source_frame_word(engine,engine.coordinate+0xa8)!=oldTick||source_frame_word(engine,engine.coordinate+0x48)!=oldIRQ)throw std::logic_error("Source pause entry changed source frame/IRQ clocks");
        if(!fixture.empty()){
            if(!write_source_audio_frame_fixture(p,fixture,error,false,0,true))return false;
            std::ofstream entry(fixture/"source-entry.txt");entry<<(paused?"4C6AC":"4C6F8")<<'\n';
            std::ofstream writes(fixture/"entry-stores.txt");for(unsigned i=0;i<3;++i){const auto& values=p.managers_[i].snapshot().writes;for(std::size_t n=oldWrites[i];n<values.size();++n){const auto& w=values[n];writes<<w.source_address<<' '<<w.coordinate<<' '<<unsigned(w.width)<<' '<<w.value<<'\n';}}
            if(!entry||!writes)throw std::logic_error("Source pause entry fixture write failed");
        }
        if(!current_source_audio_frame(p,error))return false;
        auto state=impl_->updated_state(p.tail_,p.prefix_,p.voice_,p.services_,p.backend_,p.sample_);
        state.first_manager=p.managers_[0].snapshot();state.second_manager=p.managers_[1].snapshot();state.third_manager=p.managers_[2].snapshot();
        commit_source_audio_world(std::move(p),std::move(state));impl_->source_runtime_sequence=sequence;out=receipt;
        std::cout<<"SOURCE_AUDIO_PAUSE_ENTRY paused="<<paused<<" attempted="<<receipt.attempted<<" queued="<<receipt.queued<<" dropped="<<receipt.dropped<<" tick="<<oldTick<<" IRQ="<<oldIRQ<<" canonical_published=1 aliases_coherent=1 native_output_applied=0 source_fields_forced=0\n";
        error.clear();return true;
    }catch(const std::exception& e){error=e.what();return false;}
}
bool NativeAudioStartupContext::advance_source_main_audio(float volume,bool mono,bool paused,NativeSourceAudioRuntimeSnapshot& out,std::string& error,OwnedProcessFrameBudget* current_process){
    if(!impl_||!impl_->driver.current_thread()||!impl_->scene_finish.snapshot().returned){error="Main source audio requires the current completed scene owner";return false;}
    // Optional wall timings only; do not change source cadence or native fences.
    const bool profile=std::getenv("HP1_PROFILE_SOURCE_AUDIO")!=nullptr;
    using ProfileClock=std::chrono::steady_clock;
    auto profileMark=profile?ProfileClock::now():ProfileClock::time_point{};
    std::array<double,13> profileMs{};
    std::size_t discardedAuditRecords=0;
    const auto profilePhase=[&](unsigned phase){if(profile){const auto now=ProfileClock::now();profileMs[phase]+=std::chrono::duration<double,std::milli>(now-profileMark).count();profileMark=now;}};
    try{unsigned fileBytes=0,steps=0,sampleEvents=0;
        if(!impl_->source_main_pending){
            if(impl_->source_runtime_active){
                if(!sync_source_runtime_output(volume,mono,paused,error))return false;
                profilePhase(0);
                NativeSourceAudioOutputSnapshot observed;if(!observe_source_audio_frame_output(observed,error,false))return false;
                profilePhase(1);
                NativeSourceAudioRuntimeSnapshot runtime;if(!source_audio_runtime_snapshot(runtime,error))return false;
                // Retained-file adapter policy: at most one actual requested
                //2048-byte sector event per completed native mode iteration.
                if(runtime.disc_read_active){NativeSourceAudioDiscEventSnapshot event;if(!consume_source_runtime_disc_sector(event,error))return false;fileBytes=event.bytes_copied;}
                profilePhase(2);
            }
            if(const char* base=std::getenv("HP1_SOURCE_AUDIO_ENTRY_FIXTURES");base&&impl_->scene_finish.snapshot().mode==3&&impl_->source_entry_fixtures<4){
                NativeSourceAudioFramePlan entry;if(!capture_source_audio_world(entry,error))return false;
                const auto path=impl_->source_fixture_root(base)/("entry-"+std::to_string(impl_->source_entry_fixtures+1));
                if(!write_source_audio_frame_fixture(entry,path,error,false,0,true))return false;
                ++impl_->source_entry_fixtures;
            }
            auto pending=std::make_unique<NativeSourceAudioFramePlan>();if(!plan_source_audio_frame(*pending,error))return false;
            if(impl_->source_runtime_active&&impl_->source_main_iterations){
                // A fresh Main frame owns no pending C handler or journal
                // offsets. Previous-frame store journals are diagnostic only:
                // keep all RAM/knownness, SDK controls, queues, native events,
                // file/read continuations and the current tick's own receipt.
                // Trim this private clone before its many handler copies;
                // lower public planning APIs retain their complete journals.
                const auto retire=[&](auto& records){discardedAuditRecords+=records.size();records.clear();};
                for(unsigned i=0;i<3;++i){retire(pending->managers_[i].state_.writes);pending->manager_journal_begin_[i]=0;}
                retire(pending->prefix_.state_.storage.writes);
                retire(pending->services_.state_.writes);
                retire(pending->disc_.state_.writes);
                retire(pending->backend_.state_.writes);
                retire(pending->irq_.state_.writes);
            }
            impl_->source_main_pending=std::move(pending);
        }
        profilePhase(3);
        auto& frame=*impl_->source_main_pending;
        while(frame.snapshot().phase!=NativeSourceAudioFramePhase::FlushPending&&steps<512){
            if(!step_source_audio_frame(frame,error,current_process)){
                if(const char* base=std::getenv("HP1_SOURCE_AUDIO_LIVE_FIXTURES")){
                    const char* name=frame.snapshot().phase==NativeSourceAudioFramePhase::BankChild?"bank-handler-refusal":frame.snapshot().phase==NativeSourceAudioFramePhase::StreamHandler?"stream-handler-refusal":"callback-handler-refusal";
                    std::string fixtureError;if(!write_source_audio_frame_fixture(frame,impl_->source_fixture_root(base)/name,fixtureError,false,frame.snapshot().next_source_address))error+="; refusal fixture: "+fixtureError;
                }
                error="Main audio callback pc="+std::to_string(frame.snapshot().next_source_address)+" phase="+std::to_string(unsigned(frame.snapshot().phase))+": "+error;return false;
            }++steps;
        }
        if(frame.snapshot().phase!=NativeSourceAudioFramePhase::FlushPending){error="Main audio callback budget exhausted; genuine pending frame retained";return false;}
        profilePhase(4);
        if(frame.backend_.snapshot().event_pending){AudioTransferCompletionResult completion;
            if(!deliver_source_audio_frame_sample_event(frame,completion,error)){
                if(const char* base=std::getenv("HP1_SOURCE_AUDIO_LIVE_FIXTURES")){
                    std::string fixtureError;const auto path=impl_->source_fixture_root(base)/"sample-event-refusal";
                    if(!write_source_audio_frame_fixture(frame,path,fixtureError))error+="; refusal fixture: "+fixtureError;
                }
                return false;
            }
            ++sampleEvents;
        }
        profilePhase(5);
        NativeSourceAudioFlushPlan flush;if(!plan_source_audio_frame_flush(frame,flush,error))return false;
        profilePhase(6);
        if(!impl_->source_frame_output.prepared){NativeSourceAudioOutputSnapshot prepared;if(!prepare_source_audio_frame_output(frame,flush,prepared,error)){
            if(const char* base=std::getenv("HP1_SOURCE_AUDIO_LIVE_FIXTURES")){
                std::string fixtureError;if(!write_source_audio_frame_fixture(frame,impl_->source_fixture_root(base)/"source-output-refusal",fixtureError))error+="; refusal fixture: "+fixtureError;
            }
            return false;
        }}
        else if(flush.snapshot().has_keyon&&!impl_->source_frame_join_prepared){NativeSourceAudioOutputSnapshot prepared;
            if(!prepare_source_audio_frame_join(frame,flush,prepared,error)){
                if(const char* base=std::getenv("HP1_SOURCE_AUDIO_LIVE_FIXTURES")){
                    std::string fixtureError;if(!write_source_audio_frame_fixture(frame,impl_->source_fixture_root(base)/"source-join-refusal",fixtureError))error+="; refusal fixture: "+fixtureError;
                }
                return false;
            }
        }
        profilePhase(7);
        if(!execute_source_audio_frame_flush(frame,flush,error)){
            if(const char* base=std::getenv("HP1_SOURCE_AUDIO_LIVE_FIXTURES")){
                std::string fixtureError;
                if(!write_source_audio_frame_fixture(frame,impl_->source_fixture_root(base)/"source-flush-refusal",fixtureError))error+="; refusal fixture: "+fixtureError;
            }
            return false;
        }
        profilePhase(8);
        if(const char* base=std::getenv("HP1_SOURCE_AUDIO_LIVE_FIXTURES");base&&(!frame.stream_completions_.empty()||(flush.snapshot().has_keyon&&(flush.snapshot().has_keyoff||flush.snapshot().has_reverb_attributes||std::any_of(flush.snapshot().attributes.nodes.begin(),flush.snapshot().attributes.nodes.end(),[&](const auto& node){return (node.voice_mask&flush.snapshot().keyon.mask)!=node.voice_mask;})))||(flush.snapshot().has_reverb_mask&&!flush.snapshot().has_keyon)||impl_->source_main_iterations<8||(impl_->source_main_iterations+1)%30==0||(std::getenv("HP1_SOURCE_AUDIO_UI_FIXTURES")&&(flush.snapshot().has_keyon||flush.snapshot().has_keyoff))||(std::getenv("HP1_SOURCE_AUDIO_UI_FIXTURES")&&(impl_->source_main_iterations==30||impl_->source_main_iterations==34||impl_->source_main_iterations==44||impl_->source_main_iterations==49))||(std::getenv("HP1_SOURCE_AUDIO_MENU_FIXTURES")&&impl_->source_main_iterations==30)||(std::getenv("HP1_SOURCE_AUDIO_PAUSE_CYCLE")&&(impl_->source_main_iterations==30||impl_->source_main_iterations==34||impl_->source_main_iterations==54||impl_->source_main_iterations==60)))){const auto path=(impl_->scene_finish.snapshot().mode==6?impl_->source_fixture_root(base)/"front":impl_->source_fixture_root(base))/(std::string("frame-")+std::to_string(impl_->source_main_iterations+1));if(!write_source_audio_frame_fixture(frame,path,error,true))return false;std::ofstream(path/"return.txt")<<frame.flush().raw_return<<'\n';std::ofstream(path/"sample-events-before-flush.txt")<<sampleEvents<<'\n';}
        profilePhase(9);
        if(!publish_source_audio_frame(frame,out,error))return false;
        impl_->source_main_pending.reset();++impl_->source_main_iterations;
        profilePhase(10);
        if(!sync_source_runtime_output(volume,mono,paused,error)||!source_audio_runtime_snapshot(out,error))return false;
        profilePhase(11);
        if(impl_->source_main_iterations<=32||impl_->source_main_iterations%30==0){NativeSourceAudioOutputSnapshot native;if(!source_audio_frame_output_snapshot(native,error))return false;
            std::cout<<"SOURCE_AUDIO_MAIN_FRAME iteration="<<impl_->source_main_iterations<<" published="<<out.published_frames<<" tick="<<out.tick<<" IRQ="<<out.irq_counter<<" file_bytes="<<fileBytes<<" source_steps="<<steps<<" voices="<<native.voices.size()<<" tails="<<native.release_tails.size()<<" live="<<native.device.live_voices<<" original_call=53F68/4C8A8/4A334 forced_source_fields=0 mode="<<impl_->scene_finish.snapshot().mode<<" device="<<impl_->state.device.owner<<"\n";}
        if(const char* directory=std::getenv("HP1_SOURCE_AUDIO_PAUSE_CYCLE")){
            const auto iteration=impl_->source_main_iterations;
            if(iteration==30||iteration==60){AudioGroupPauseReceipt entry;if(!enqueue_source_audio_pause(iteration==30,entry,error,std::filesystem::path(directory)/(iteration==30?"pause":"resume")))return false;}
            if(iteration==35){
                if(!source_audio_frame_output_snapshot(impl_->source_pause_probe_hold,error))return false;
                impl_->source_pause_probe_IRQ=out.irq_counter;
            }
            if(iteration==55||iteration==90){
                NativeSourceAudioOutputSnapshot now;if(!source_audio_frame_output_snapshot(now,error))return false;unsigned zero=0,immune=0;bool clock=false;
                for(const auto& old:impl_->source_pause_probe_hold.voices){
                    const NativeSourceAudioOutputVoice* current=nullptr;for(const auto& v:now.voices)if(v.prepared.native_voice.value==old.prepared.native_voice.value)current=&v;
                    if(!current)throw std::logic_error("Pause cycle lost same native voice owner");
                    const bool held=old.prepared.raw_pitch==0;const auto& actual=current->prepared.native;
                    if(held){++zero;if(old.clock)clock=true;
                        if(iteration==55){if(current->prepared.raw_pitch||!actual.source_pitch_zero||!current->prepared.processing.source_pitch_zero_processed||actual.samples_played!=old.prepared.native.samples_played||current->prepared.processing.envelope_frames<=old.prepared.processing.envelope_frames)throw std::logic_error("Source pause did not retain cursor with progressing actual envelope");}
                        else if(!current->prepared.raw_pitch||actual.source_pitch_zero||actual.samples_played<=old.prepared.native.samples_played)throw std::logic_error("Source resume did not continue same actual PCM cursor");
                    }else{++immune;if(actual.source_pitch_zero||actual.samples_played<=old.prepared.native.samples_played)throw std::logic_error("Source pause immune voice did not keep playing");}
                }
                if(!clock||!zero||(iteration==55?out.irq_counter!=impl_->source_pause_probe_IRQ:out.irq_counter<=impl_->source_pause_probe_IRQ))throw std::logic_error("Source pause clock/IRQ actual freeze/resume differs");
                std::cout<<"SOURCE_AUDIO_PAUSE_CYCLE phase="<<(iteration==55?"held":"resumed")<<" iteration="<<iteration<<" zero_voices="<<zero<<" immune_voices="<<immune<<" same_native_ids=1 envelope_progressed=1 IRQ="<<out.irq_counter<<" native_output_applied=1 test_input_not_game_menu=1\n";
            }
        }
        if(impl_->source_main_iterations==30){if(const char* directory=std::getenv("HP1_SOURCE_AUDIO_MENU_FIXTURES")){for(unsigned kind=0;kind<3;++kind){AudioMenuSoundReceipt entry;if(!enqueue_source_menu_sound(kind,entry,error,std::filesystem::path(directory)/("entry-"+std::to_string(kind))))return false;}}}
        if(impl_->source_main_iterations==120){if(const char* directory=std::getenv("HP1_SOURCE_AUDIO_PAUSE_FIXTURES")){unsigned n=0;for(bool pause:{true,true,false,false}){AudioGroupPauseReceipt entry;if(!enqueue_source_audio_pause(pause,entry,error,std::filesystem::path(directory)/(std::string("entry-")+std::to_string(++n))))return false;}}}
        profilePhase(12);
        if(profile&&impl_->source_main_iterations%60==0){
            static const char* names[]{"sync_before","observe","disc","plan","handlers","completion","flush_plan","prepare","flush","fixtures","publish","sync_after","tail"};
            std::cerr<<"SOURCE_AUDIO_PROFILE device="<<impl_->state.device.owner<<" iteration="<<impl_->source_main_iterations<<" steps="<<steps<<" sample_events="<<sampleEvents<<" audit_records_discarded="<<discardedAuditRecords;
            for(unsigned i=0;i<profileMs.size();++i)std::cerr<<' '<<names[i]<<"_ms="<<profileMs[i];
            std::cerr<<" source_fields_forced=0\n";
        }
        return true;
    }catch(const std::exception& e){error=e.what();return false;}
}
bool NativeAudioStartupContext::source_audio_runtime_snapshot(NativeSourceAudioRuntimeSnapshot& out,std::string& error)const{
    if(!impl_->source_runtime_active||!impl_->driver.current_thread()||impl_->source_frame_output_failed){error="Canonical source runtime owner unavailable";return false;}
    const auto& engine=impl_->tail.snapshot().engine;
    for(const auto* alias:{&impl_->first_manager.snapshot().engine,&impl_->second_manager.snapshot().engine,&impl_->third_manager.snapshot().engine,
        &impl_->services.snapshot().engine,&impl_->kind1_voice.snapshot().engine,&impl_->kind1.snapshot().storage.engine,&impl_->irq.snapshot().engine,&impl_->queue.snapshot().engine,&impl_->source_disc.snapshot().engine})
        if(!same_source_frame_region(*alias,engine)){error="Canonical runtime engine aliases differ";return false;}
    if(!same_source_frame_region(impl_->tail.snapshot().ring,impl_->queue.snapshot().ring)||
       impl_->kind1.snapshot().storage.manager.bytes!=impl_->second_manager.snapshot().manager.bytes||
       impl_->kind1.snapshot().storage.manager.known!=impl_->second_manager.snapshot().manager.known){error="Canonical runtime ring/prefix-manager aliases differ";return false;}
    try{NativeSourceAudioRuntimeSnapshot r;r.active=r.engine_aliases_coherent=true;r.published_frames=impl_->source_runtime_frames;r.last_sequence=impl_->source_runtime_sequence;
        r.tick=source_frame_word(engine,engine.coordinate+0xA8);r.irq_position=source_frame_word(engine,engine.coordinate+0x44);r.irq_counter=source_frame_word(engine,engine.coordinate+0x48);
        const auto observe=[&](const AudioEngineRegion& region,unsigned offset,std::uint32_t& value,bool& known){known=region.known.size()==region.bytes.size()&&offset<=region.bytes.size()&&4<=region.bytes.size()-offset;for(unsigned j=0;known&&j<4;++j)known=region.known[offset+j]==1;if(known)value=source_frame_word(region,region.coordinate+offset);};
        for(unsigned i=0;i<3;++i){const auto& m=impl_->manager(i).snapshot().manager;r.manager_delays[i]=source_frame_word(m,m.coordinate+0x54);observe(m,0x5c,r.manager_volumes[i],r.manager_volume_known[i]);}observe(engine,0xa4,r.sound_mode,r.sound_mode_known);
        r.retained_files=impl_->source_files.size();r.disc_generation=impl_->source_disc.snapshot().generation;r.sample_generation=impl_->queue.snapshot().generation;r.clock_voice=impl_->clock_voice;
        r.disc_read_active=impl_->source_native_read.snapshot().active;r.disc_start_sequence=impl_->source_disc.snapshot().active_start_sequence;r.read_start_sequence=impl_->source_native_read.snapshot().active_start_sequence;
        out=r;error.clear();return true;
    }catch(const std::exception& e){error=e.what();return false;}
}
bool NativeAudioStartupContext::consume_source_runtime_irq(std::string& error){
    NativeSourceAudioRuntimeSnapshot before;if(!source_audio_runtime_snapshot(before,error))return false;
    try{
        auto i=impl_->irq;auto k=impl_->kind1;auto v=impl_->kind1_voice;auto t=impl_->tail;auto s=impl_->services;auto b=impl_->sample_backend;auto q=impl_->queue;auto disc=impl_->source_disc;
        std::array<OwnedAudioResourceManager,3> managers{{impl_->first_manager,impl_->second_manager,impl_->third_manager}};
        auto last=std::max({before.last_sequence,i.snapshot().last_sequence,k.snapshot().last_sequence,v.snapshot().last_sequence,t.snapshot().last_sequence,s.snapshot().last_sequence,b.snapshot().last_sequence,q.snapshot().last_sequence,disc.snapshot().last_sequence});
        for(const auto& m:managers)last=std::max(last,m.snapshot().last_sequence);
        if(last==UINT64_MAX){error="Canonical IRQ event sequence exhausted";return false;}
        const auto sequence=last+1;AudioIRQClockEventResult event;
        const bool pending=b.snapshot().event_pending;
        const auto beforeWrites=i.snapshot().writes.size();
        std::filesystem::path irqFixture;
        if(pending&&!impl_->irq_pending_fixture_taken)if(const char* path=std::getenv("HP1_SOURCE_AUDIO_IRQ_FIXTURE")){
            irqFixture=path;std::filesystem::create_directories(irqFixture);
            if(!write_source_audio_runtime_observation(irqFixture/"before.bin",error,true))return false;
        }
        if(!execute_audio_irq_clock_event(impl_->irq_profile,sequence,i,k,v,t,s,b,event,error))return false;
        if(pending){const auto& previous=impl_->sample_backend.snapshot();const auto& current=b.snapshot();
            if(!current.event_pending||current.event_consumed!=previous.event_consumed||current.event_identity!=previous.event_identity||
               current.queue_generation!=previous.queue_generation||current.queue_sequence!=previous.queue_sequence||current.queue_node!=previous.queue_node||
               current.sample_target!=previous.sample_target||current.copied_bytes!=previous.copied_bytes||current.sdk_pending!=previous.sdk_pending||
               current.transfer_address!=previous.transfer_address||current.sample_bytes!=previous.sample_bytes||current.sample_known!=previous.sample_known){
                error="IRQ clock changed an independent pending sample-transfer receipt";return false;}
        }
        // IRQ changes canonical engine/control views only. Preserve queue/file
        // generations, pending requests, actual rings and active read identity.
        const auto& engine=t.snapshot().engine;
        for(auto& m:managers){m.state_.engine=engine;m.state_.last_sequence=sequence;}
        q.state_.engine=engine;q.state_.last_sequence=sequence;disc.state_.engine=engine;disc.state_.last_sequence=sequence;k.state_.storage=managers[1].snapshot();
        auto state=impl_->updated_state(t,k,v,s,b,q);state.first_manager=managers[0].snapshot();state.second_manager=managers[1].snapshot();state.third_manager=managers[2].snapshot();
        impl_->irq=std::move(i);impl_->kind1=std::move(k);impl_->kind1_voice=std::move(v);impl_->tail=std::move(t);impl_->services=std::move(s);impl_->sample_backend=std::move(b);impl_->queue=std::move(q);
        impl_->source_disc=std::move(disc);impl_->first_manager=std::move(managers[0]);impl_->second_manager=std::move(managers[1]);impl_->third_manager=std::move(managers[2]);
        impl_->state=std::move(state);reconcile_source_runtime_after_commit();impl_->last_event=event;impl_->source_runtime_sequence=sequence;
        if(pending){
            std::cout<<"SOURCE_IRQ_DURING_TRANSFER event="<<impl_->sample_backend.snapshot().event_identity<<" counter="<<event.counter<<" pending=1 completion_consumed=0 same_payload=1\n";
            if(!irqFixture.empty()){
                if(!write_source_audio_runtime_observation(irqFixture/"after.bin",error,true)){impl_->source_frame_output_failed=true;return false;}
                std::ofstream stores(irqFixture/"stores.txt");const auto& writes=impl_->irq.snapshot().writes;
                for(auto n=beforeWrites;n<writes.size();++n){const auto& w=writes[n];stores<<w.pc<<' '<<(w.control?0x1c0000+w.coordinate:w.coordinate)<<' '<<unsigned(w.width)<<' '<<w.value<<'\n';}
                if(!stores){impl_->source_frame_output_failed=true;error="IRQ source store fixture write failed";return false;}
                impl_->irq_pending_fixture_taken=true;
            }
        }
        error.clear();return true;
    }catch(const std::exception& e){error=e.what();return false;}
}
bool NativeAudioStartupContext::write_source_audio_runtime_observation(const std::filesystem::path& path,std::string& error,bool stream_data)const{
    NativeSourceAudioRuntimeSnapshot current;if(!source_audio_runtime_snapshot(current,error))return false;
    try{
        AudioEngineRegion controls;controls.coordinate=0x1C0000;controls.bytes.resize(512);controls.known.resize(512);const auto& backend=impl_->sample_backend.snapshot();const auto& b=backend.controls;
        for(unsigned j=0;j<256;++j)for(unsigned k=0;k<2;++k){controls.bytes[2*j+k]=std::uint8_t(b.registers[j]>>(8*k));controls.known[2*j+k]=b.register_known[j];}
        AudioEngineRegion policy;policy.coordinate=0x75960;policy.bytes.resize(16);policy.known.resize(16);
        const std::array<unsigned,4> values{{backend.alignment_enabled,b.shift,backend.alignment_unit,backend.alignment_mask}};
        const std::array<bool,4> known{{backend.known,b.shift_known,backend.alignment_unit_known,backend.alignment_mask_known}};
        for(unsigned j=0;j<4;++j)for(unsigned k=0;k<4;++k){policy.bytes[4*j+k]=std::uint8_t(values[j]>>(8*k));policy.known[4*j+k]=known[j]?1:0;}
        std::vector<std::pair<std::string,const AudioEngineRegion*>> regions{{"engine",&impl_->tail.snapshot().engine},{"manager0",&impl_->first_manager.snapshot().manager},
            {"manager1",&impl_->second_manager.snapshot().manager},{"manager2",&impl_->third_manager.snapshot().manager},{"physical",&impl_->kind1_voice.snapshot().physical_records},
            {"sample_ring",&impl_->queue.snapshot().ring},{"disc_ring",&impl_->source_disc.snapshot().ring},{"controls",&controls},{"SDK_address_policy",&policy}};
        if(stream_data){regions.push_back({"services",&impl_->services.snapshot().records});
            for(unsigned i=0;i<impl_->services.snapshot().buffers.size();++i)regions.push_back({"buffer"+std::to_string(i),&impl_->services.snapshot().buffers[i]});
            const auto& services=impl_->services.snapshot();if(audio_room_transfer_owned(services)){
                if(!services.room_record.bytes.empty())regions.push_back({"room_record",&services.room_record});
                if(!services.room_buffer.bytes.empty())regions.push_back({"room_buffer",&services.room_buffer});}}
        std::ofstream file(path,std::ios::binary);if(!file)throw std::logic_error("Runtime observation output unavailable");
        const auto word=[&](unsigned value){for(unsigned j=0;j<4;++j)file.put(char(std::uint8_t(value>>(8*j))));};word(unsigned(regions.size()));
        for(const auto& entry:regions){const auto& r=*entry.second;word(unsigned(entry.first.size()));file.write(entry.first.data(),entry.first.size());word(r.coordinate);word(unsigned(r.bytes.size()));file.write(reinterpret_cast<const char*>(r.bytes.data()),r.bytes.size());file.write(reinterpret_cast<const char*>(r.known.data()),r.known.size());}
        if(!file){throw std::logic_error("Runtime observation output failed");}
        error.clear();return true;
    }catch(const std::exception& e){error=e.what();return false;}
}
bool NativeAudioStartupContext::pause_source_platform_audio(bool paused,std::string& error){
    //During scene preparation the old graph is genuinely terminal. Host focus
    //changes may revalidate that receipt, but must never unmute/restart it.
    if(impl_&&impl_->shutdown.returned){NativeSourceRetirementReceipt retired;return inspect_source_retirement(retired,error);}
    if(!impl_||!impl_->state.known||!impl_->driver.current_thread()||impl_->source_frame_output_failed){error="Platform source pause requires current healthy native owner";return false;}
    if(!impl_->source_runtime_active){error.clear();return true;}
    if(impl_->source_platform_paused==paused){error.clear();return true;}
    // Windows focus policy only: never queue4C6AC/4C6F8, tick4A334, dispatch
    // a synthetic IRQ, replace buffers or change source pitch0/game-pause flags.
    // Room decay continues inaudibly; master mute also suppresses wet tails.
    if(paused&&!impl_->output.set_master_volume(0,error)){impl_->source_frame_output_failed=true;return false;}
    for(const auto* voices:{&impl_->source_frame_output.voices,&impl_->source_frame_output.release_tails,&impl_->source_frame_output.keyon_replacements})for(const auto& voice:*voices){
        if(!impl_->output.pause(voice.prepared.native_voice,paused,error)){impl_->source_frame_output_failed=true;return false;}
    }
    std::uint64_t passes=0;
    if(!impl_->output.observe_prepared_controls(passes,error)||(!paused&&!impl_->output.set_master_volume(impl_->master_volume,error))){impl_->source_frame_output_failed=true;return false;}
    impl_->source_platform_paused=paused;
    std::cout<<"SOURCE_AUDIO_PLATFORM_PAUSE paused="<<paused<<" source_voices="<<impl_->source_frame_output.voices.size()<<" source_state_changed=0 new_keyon=0 retained_buffers=1 observed_passes="<<passes<<'\n';error.clear();return true;
}
bool NativeAudioStartupContext::sync_source_runtime_output(float volume,bool mono,bool paused,std::string& error){
    NativeSourceAudioRuntimeSnapshot current;if(!source_audio_runtime_snapshot(current,error))return false;
    if(!impl_->output.set_options_mix(volume,mono,error))return false;
    if(!pause_source_platform_audio(paused,error))return false;
    if(paused){error.clear();return true;}
    NativeSourceIRQProgress progress;return dispatch_native_clock_events(progress,error);
}
bool NativeAudioStartupContext::reconcile_source_runtime_queue(OwnedAudioStreamQueue& q,const OwnedAudioServiceTail& tail,const OwnedAudioSampleBackend& backend,std::uint64_t sequence,std::string& error){
    const auto& old=q.snapshot();const auto& current=impl_->queue.snapshot();const auto& before=impl_->tail.snapshot().engine;const auto& after=tail.snapshot().engine;
    if(!impl_->source_runtime_active||!old.known||old.generation!=current.generation||old.tail_generation!=tail.snapshot().generation||
       backend.snapshot().generation!=impl_->sample_backend.snapshot().generation||!sequence||sequence<=old.last_sequence||
       !same_source_frame_region(old.engine,before)||!same_source_frame_region(old.ring,current.ring)||!same_source_frame_region(old.ring,tail.snapshot().ring)||
       before.coordinate!=after.coordinate||before.bytes.size()!=after.bytes.size()||before.known.size()!=after.known.size()||before.bytes.size()<0x40){error="Runtime queue reconciliation needs same actual queue/ring and genuine engine preimage";return false;}
    for(unsigned at=0x30;at<0x40;++at)if(before.bytes[at]!=after.bytes[at]||before.known[at]!=after.known[at]){error="Actor engine commit cannot invent source DMA queue changes";return false;}
    q.state_.engine=after;q.state_.last_sequence=sequence;error.clear();return true;
}
void NativeAudioStartupContext::reconcile_source_runtime_after_commit()noexcept{
    if(!impl_->source_runtime_active&&!impl_->room_bank.known)return;
    const auto& actual=impl_->tail.snapshot().engine;auto& alias=impl_->source_disc.state_.engine;
    if(alias.coordinate!=actual.coordinate||alias.bytes.size()!=actual.bytes.size()||alias.known.size()!=actual.known.size()){
        impl_->source_frame_output_failed=true;return;
    }
    // A genuine source producer already committed all normal engine aliases.
    // Close the persistent disc view without allocation, ring reseeding or a
    // fabricated read receipt; pending native-file identity stays untouched.
    std::copy(actual.bytes.begin(),actual.bytes.end(),alias.bytes.begin());std::copy(actual.known.begin(),actual.known.end(),alias.known.begin());
    impl_->source_runtime_sequence=std::max(impl_->source_runtime_sequence,impl_->tail.snapshot().last_sequence);
    impl_->source_disc.state_.last_sequence=std::max(impl_->source_disc.snapshot().last_sequence,impl_->source_runtime_sequence);
}
namespace {
bool observed_initial_zero_pitch(const NativeAudioSnapshot& native,const NativeAudioProcessingSnapshot& processing){
    return native.playback_admitted&&native.source_pitch_zero&&!native.buffer_started&&!native.samples_played&&
        !native.buffer_consumed&&!native.stream_ended&&processing.source_pitch_zero_requested&&
        processing.source_pitch_zero_processed&&processing.source_pitch_zero_frames&&processing.envelope_started&&processing.envelope_frames;
}
bool observe_admitted_native_envelope(const NativeAudioSnapshot& native,const NativeAudioProcessingSnapshot& processing,bool consumed,NativeAudioActiveEnvelopeQuery& query,std::string& error){
                // XAudio2 SamplesPlayed resets at END_OF_STREAM. Genuine
                // terminal callbacks plus completed processed ADSR are another
                // progress witness; preserve the actual zero counter as read.
                const bool completed=!native.looping&&native.stream_ended&&native.buffer_consumed&&
                    native.state==NativeAudioState::Finished&&processing.envelope_phase==NativeEnvelopePhase::Finished&&
                    processing.envelope_level==0;
                const bool progressed=observed_initial_zero_pitch(native,processing)||(native.buffer_started&&(native.samples_played||completed));
                if(!consumed||!native.playback_admitted||native.paused||native.backend_error||!progressed||
                   !processing.attached||!processing.envelope_enabled||!processing.envelope_started||processing.processing_error||
                   processing.counts_exhausted||processing.envelope_level>32767||!processing.envelope_frames){
                    error="Active source envelope read requires real admitted/processed unpaused native effect";return false;
                }
                query.native_observed=true;query.native_stream_completed=completed;query.observed_level=std::uint16_t(processing.envelope_level);
                query.control_offset=(query.physical_index<<4)+0xC;
                //60888 LHU then482F0 LH;47E10/14 signed16 extend again.
                query.raw_return=(query.observed_level&0x8000)?0xFFFF0000u|query.observed_level:query.observed_level;
                query.native_samples=native.samples_played;query.envelope_frames=processing.envelope_frames;
    return true;
}
}
bool NativeAudioStartupContext::plan_source_audio_frame_flush(const NativeSourceAudioFramePlan& frame,NativeSourceAudioFlushPlan& out,std::string& error)const{
    error.clear();
    if(!current_source_audio_frame(frame,error))return false;
    if(out.owner_||!frame.state_.known||frame.state_.phase!=NativeSourceAudioFramePhase::FlushPending||frame.state_.next_source_address!=0x47D78){
        error="Source flush requires fresh plan and genuine pending47D78 frame";return false;
    }
    try{
        NativeSourceAudioFlushPlan p;auto& s=p.state_;const auto& tail=frame.tail_.snapshot();
        const auto& engine=tail.engine;const auto& pool=frame.voice_.snapshot().physical_records;
        auto queue=frame.sample_;auto backend=frame.backend_;auto services=frame.transfer_services_;
        const auto last=std::max({queue.snapshot().last_sequence,backend.snapshot().last_sequence,services.snapshot().last_sequence});
        if(last==std::numeric_limits<std::uint64_t>::max()){error="Source flush pump sequence exhausted";return false;}
        AudioTransferCompletionCall call;call.current_queue_and_backend_observed=call.current_global_engine_observed=call.exclusive_services_observed=true;
        call.queue_generation=queue.snapshot().generation;call.backend_generation=backend.snapshot().generation;call.services_generation=services.snapshot().generation;call.sequence=last+1;
        if(!pump_audio_transfer_completion(impl_->completion_profile,call,backend,queue,services,s.pump,error))return false;
        if(!s.pump.returned||s.pump.return_value!=0xFFFFFFFF||s.pump.started_next||s.pump.deferred||!same_source_frame_region(queue.snapshot().engine,engine)){
            error="Source flush preflight stops at nonempty transfer pump";return false;
        }
        if(!derive_current_frame_attributes(impl_->attribute_profile,frame.state_.last_sequence,tail,frame.voice_.snapshot(),backend.snapshot(),s.attributes,error,true))return false;
        const auto word=[&](unsigned off){return source_frame_word(engine,engine.coordinate+off);};
        const auto keyon=word(0x24);auto head=word(0x18);std::array<bool,24> seen{};
        while(head){
            if(head<pool.coordinate||(head-pool.coordinate)%84||(head-pool.coordinate)/84>=24){error="Source flush query link outside physical owner";return false;}
            const auto index=(head-pool.coordinate)/84;
            if(seen[index]){error="Source flush query cycle refused";return false;}seen[index]=true;
            if(!(keyon&source_frame_word(pool,head+0x14))&&source_frame_word(pool,head+0x10)!=0xFFFFFFFF)s.envelope_queries.push_back(head);
            head=source_frame_word(pool,head);
        }
        // Queries can migrate voices before later commands. Do not forecast
        // that branch from a guessed envelope or a previously sampled voice.
        if(!s.envelope_queries.empty()&&!impl_->source_runtime_active){error="Source flush needs current native envelope observations";return false;}
        const auto flags=word(0x7C);bool apply_attributes=flags!=0;
        if(flags&1){
            if(!plan_audio_reverb_workspace(impl_->reverb_mode_profile,word(0x80),frame.arena_,s.workspace,error))return false;
            apply_attributes=s.workspace.return_value!=0;
        }
        if(apply_attributes){
            AudioEngineRegion attributes;attributes.coordinate=engine.coordinate+0x7C;
            attributes.bytes.assign(engine.bytes.begin()+0x7C,engine.bytes.begin()+0x90);
            attributes.known.assign(engine.known.begin()+0x7C,engine.known.begin()+0x90);
            if(!plan_audio_reverb_mode(impl_->reverb_mode_profile,attributes,backend.snapshot().controls,s.reverb_attributes,error))return false;
            s.has_reverb_attributes=true;
        }
        const auto& commands=frame.commands_;
        if(!commands.known||commands.generation!=frame.generation_||commands.native_owner!=frame.device_){error="Source flush command controls owner differs";return false;}
        if(word(0x28)){if(!plan_audio_key_command(impl_->key_command_profile,0,word(0x28),commands.controls,s.keyoff,error))return false;s.has_keyoff=true;}
        const auto dirty=word(0x2C);
        if(dirty&0x80000000){
            const auto& controls=s.has_reverb_attributes?s.reverb_attributes.backend:backend.snapshot().controls;
            for(unsigned j=0;j<2;++j){const auto slot=0x198/2+j;
                if(!commands.reverb_mask.known[j]||!controls.register_known[slot]||commands.reverb_mask.value[j]!=controls.registers[slot]){
                    error="Source flush retained reverb pair differs";return false;
                }
            }
            if(!plan_audio_reverb_mask(impl_->reverb_mask_profile,8,dirty&0x7FFFFFFF,commands.controls,commands.reverb_mask,s.reverb_mask,error))return false;
            s.has_reverb_mask=true;
        }
        if(keyon){
            if(!plan_audio_key_command(impl_->key_command_profile,1,keyon,s.has_keyoff?s.keyoff.controls:commands.controls,s.keyon,error))return false;
            s.has_keyon=true;
        }
        // Pure lowering only. Do not clear source dirty bits/key masks, mutate
        // the address arena, acknowledge sample clearing, or admit native voices.
        p.owner_=impl_.get();p.generation_=frame.generation_;p.device_=frame.device_;
        p.engine_before_=engine;p.physical_before_=pool;s.frame_sequence=frame.state_.last_sequence;s.known=true;
        out=std::move(p);return true;
    }catch(const std::exception& e){error=e.what();return false;}
}
bool NativeAudioStartupContext::bind_source_bank_pcm(const NativeSourceAudioFramePlan& frame,NativeSourceAudioOutputVoice& voice,NativePcmAudio& pcm,BankLoop& loop,std::string& error)const{
    try{auto& p=voice.prepared;const auto physical=p.physical_coordinate,index=p.physical_index;
        const auto& pool=frame.voice_.snapshot().physical_records;const auto& bank=impl_->bank_prefix.snapshot();const auto& actual_backend=frame.backend_.snapshot();const auto& current_backend=impl_->sample_backend.snapshot();
        const auto read=[&](const AudioEngineRegion& r,unsigned at,unsigned width){if(r.bytes.size()!=r.known.size()||at<r.coordinate||std::uint64_t(at-r.coordinate)+width>r.bytes.size())throw std::logic_error("Bank binding field outside retained owner");std::uint32_t v=0;for(unsigned b=0;b<width;++b){const auto off=at-r.coordinate+b;if(r.known[off]!=1)throw std::logic_error("Bank binding required source field unknown");v|=std::uint32_t(r.bytes[off])<<(8*b);}return v;};
        const auto copied_range=[&](unsigned at,unsigned length){if(current_backend.sample_bytes.size()!=current_backend.sample_known.size()||actual_backend.sample_bytes.size()!=actual_backend.sample_known.size()||std::uint64_t(at)+length>current_backend.sample_bytes.size()||std::uint64_t(at)+length>actual_backend.sample_bytes.size())throw std::logic_error("Bank binding copied sample extent unavailable");for(unsigned j=0;j<length;++j)if(current_backend.sample_known[at+j]!=1||actual_backend.sample_known[at+j]!=1||actual_backend.sample_bytes[at+j]!=current_backend.sample_bytes[at+j])throw std::logic_error("Bank binding changed or unknown copied sample bytes");};
                const auto member=read(pool,physical+8,4);voice.logical_member=member;const auto& m=frame.managers_[0].snapshot();
                if(read(m.logical_records,member+0x10,4)!=physical||read(m.logical_records,member+0x3A,1)!=2)throw std::logic_error("Output kind0 physical/logical backlink differs");
                if(m.last_sequence==std::numeric_limits<std::uint64_t>::max())throw std::logic_error("Output bank capability sequence exhausted");
                OwnedAudioBankGroup group;
                if(!adopt_bound_audio_bank_member(impl_->manager_profile,frame.generation_,m.last_sequence+1,impl_->headers,impl_->bank_prefix,frame.managers_[0],member,group,error,impl_->menu_bank.snapshot().loader_returned?&impl_->menu_bank:nullptr,&pool))return false;
                const auto& g=group.snapshot();p.bank=g.bank;p.sample_index=g.sample_index;
                std::uint32_t length=0;
                if(p.bank==3){
                    NativeAudioRoomSample sample;
                    if(!select_native_audio_room_sample(impl_->room_asset,bank,impl_->headers.snapshot().headers[3],
                        impl_->headers.snapshot().generation,impl_->bank_stream_generation,impl_->room_bank.mask_after,
                        current_backend,p.sample_index,sample,error))return false;
                    if(sample.target!=p.start_byte_address)throw std::logic_error("Output room sample physical start differs");
                    length=sample.length;
                }else{
                    if(p.bank>2)throw std::logic_error("Output bank has no retained sample provenance");
                    const auto& menu=impl_->menu_bank.snapshot();const auto& chunk=p.bank==0?menu.chunk:bank.chunk;
                    const auto& layout=p.bank==0?menu.sample_layout:bank.original_layout.banks[p.bank-1];const auto at=std::uint64_t(layout.table.offset)+20ull*p.sample_index;
                    if(at>std::numeric_limits<unsigned>::max()||p.sample_index>=layout.descriptors.size()||read(chunk,chunk.coordinate+unsigned(at)+16,4)!=p.start_byte_address)throw std::logic_error("Output sample descriptor/start identity differs");
                    const auto& descriptor=layout.descriptors[p.sample_index];length=0;for(unsigned b=0;b<4;++b)length|=std::uint32_t(descriptor[16+b])<<(8*b);length&=0xFFFFF;
                }
                copied_range(p.start_byte_address,length);
                if(std::getenv("HP1_STREAM_MANAGER_CHECK"))std::cout<<"SOURCE_BANK_ADPCM_FLAGS index="<<index<<" sample="<<p.sample_index<<" length="<<length<<" first="<<unsigned(actual_backend.sample_bytes.at(p.start_byte_address+1))<<" last="<<unsigned(actual_backend.sample_bytes.at(p.start_byte_address+length-15))<<"\n";
                if(!decode_native_bank_one_shot(p.bank,p.sample_index,pcm,error,&loop))return false;
                // Only original start-loop or the genuine one-shot silence
                // address is qualified here; never infer an arbitrary loop.
                if((loop.looping&&(p.loop_byte_address!=p.start_byte_address||loop.begin_frames))||
                   (!loop.looping&&p.loop_byte_address!=p.start_byte_address&&p.loop_byte_address!=0x1000))throw std::logic_error("Output loop address/history requires separate decoder binding");
        return true;
    }catch(const std::exception& e){error=e.what();return false;}
}
bool NativeAudioStartupContext::source_frame_effective_reverb_mask(const NativeSourceAudioFramePlan& frame,const NativeSourceAudioFlushPlan& flush,std::uint32_t& out,std::string& error)const{
    const auto& f=flush.state_;
    if(f.has_reverb_mask){if(!f.reverb_mask.returned||f.reverb_mask.buffered_route){error="Effective reverb mask requires actual returned direct SDK plan";return false;}out=f.reverb_mask.return_value&0xffffffu;return true;}
    const auto& engine=frame.tail_.snapshot().engine;const auto dirty=source_frame_word(engine,engine.coordinate+0x2c);
    if(dirty&0x80000000u){error="Unchanged reverb mask still has pending source dirty bit";return false;}
    const auto& pair=frame.commands_.reverb_mask;const auto& current=frame.backend_.snapshot().controls;const auto& tail=frame.tail_.snapshot().backend;
    for(unsigned i=0;i<2;++i){const auto slot=0x198/2+i;if(!pair.known[i]||!current.register_known[slot]||!tail.register_known[slot]||pair.value[i]!=current.registers[slot]||pair.value[i]!=tail.registers[slot]){error="Unchanged reverb mask lacks coherent actual committed controls";return false;}}
    const auto mask=(std::uint32_t(pair.value[0])|(std::uint32_t(pair.value[1])<<16))&0xffffffu;
    if(mask!=(dirty&0xffffffu)){error="Unchanged source/native reverb routing differs";return false;}
    out=mask;return true;
}
bool NativeAudioStartupContext::prepare_source_audio_frame_output(const NativeSourceAudioFramePlan& frame,const NativeSourceAudioFlushPlan& flush,
    NativeSourceAudioOutputSnapshot& out,std::string& error){
    error.clear();if(!current_source_audio_frame(frame,error))return false;
    const auto device=impl_->output.device_snapshot();const auto& f=flush.state_;
    NativeReverbSnapshot previous;
    if(frame.state_.phase!=NativeSourceAudioFramePhase::FlushPending||!f.known||!f.execution_pending||
       flush.owner_!=impl_.get()||flush.generation_!=frame.generation_||flush.device_!=frame.device_||
       f.frame_sequence!=frame.state_.last_sequence||!same_source_frame_region(flush.engine_before_,frame.tail_.snapshot().engine)||
       !same_source_frame_region(flush.physical_before_,frame.voice_.snapshot().physical_records)||
       impl_->source_frame_output.prepared||impl_->source_frame_output_failed||impl_->clock_voice.value||impl_->prepared_bank_voice.prepared||
       impl_->speech_backend_failed||impl_->reverb_binding_failed||impl_->frame_flush_failed||device.owner!=frame.device_||
       device.live_voices||device.group_activation_failed||!device.initialized||impl_->output.native_reverb_snapshot(previous)||
       impl_->source_output_submitted!=impl_->source_output_destroyed||impl_->speech_submitted!=impl_->speech_destroyed||
       device.voices_ever_submitted<impl_->source_output_submitted||device.voices_ever_submitted-impl_->source_output_submitted!=impl_->speech_submitted){
        error="Source output needs fresh current47D78 binding and unused healthy shared native graph"
            " phase="+std::to_string(unsigned(frame.state_.phase))+" known="+std::to_string(f.known)+" pending="+std::to_string(f.execution_pending)+
            " owner="+std::to_string(flush.owner_==impl_.get())+" generation="+std::to_string(flush.generation_==frame.generation_)+
            " flush_device="+std::to_string(flush.device_==frame.device_)+" frame_sequence="+std::to_string(f.frame_sequence==frame.state_.last_sequence)+
            " engine="+std::to_string(same_source_frame_region(flush.engine_before_,frame.tail_.snapshot().engine))+
            " pool="+std::to_string(same_source_frame_region(flush.physical_before_,frame.voice_.snapshot().physical_records))+
            " prepared="+std::to_string(impl_->source_frame_output.prepared)+" output_failed="+std::to_string(impl_->source_frame_output_failed)+
            " clock="+std::to_string(impl_->clock_voice.value)+" bank_prepared="+std::to_string(impl_->prepared_bank_voice.prepared)+
            " speech_failed="+std::to_string(impl_->speech_backend_failed)+" reverb_failed="+std::to_string(impl_->reverb_binding_failed)+" flush_failed="+std::to_string(impl_->frame_flush_failed)+
            " device_owner="+std::to_string(device.owner==frame.device_)+" live="+std::to_string(device.live_voices)+" group_failed="+std::to_string(device.group_activation_failed)+
            " initialized="+std::to_string(device.initialized)+" reverb="+std::to_string(impl_->output.native_reverb_snapshot(previous))+
            " submitted="+std::to_string(impl_->source_output_submitted)+" destroyed="+std::to_string(impl_->source_output_destroyed)+
            " speech_submitted="+std::to_string(impl_->speech_submitted)+" speech_destroyed="+std::to_string(impl_->speech_destroyed)+" ever="+std::to_string(device.voices_ever_submitted);return false;
    }
    if(!f.has_keyon||!f.keyon.returned||(f.has_reverb_mask&&(!f.reverb_mask.returned||f.reverb_mask.buffered_route))||!f.envelope_queries.empty()||
       (f.has_reverb_attributes&&(!f.reverb_attributes.returned||f.reverb_attributes.sample_clear_requested))){
        error="Source output pending key/mask/query/sample-clear domain not qualified keyon="+std::to_string(f.has_keyon)+" keyon_return="+std::to_string(f.keyon.returned)+" mask="+std::to_string(f.has_reverb_mask)+" mask_return="+std::to_string(f.reverb_mask.returned)+" queries="+std::to_string(f.envelope_queries.size())+" attrs="+std::to_string(f.has_reverb_attributes)+" clear="+std::to_string(f.reverb_attributes.sample_clear_requested);return false;
    }
    struct Candidate{NativeSourceAudioOutputVoice voice;NativePcmAudio pcm;BankLoop loop;};
    std::vector<Candidate> candidates;std::vector<NativeAudioVoiceId> submitted;bool graph_changed=false,published=false;
    const auto rollback=[&](){bool healthy=true;for(const auto id:submitted){if(impl_->output.release(id))++impl_->source_output_destroyed;else healthy=false;}
        if(graph_changed){std::string why;healthy=impl_->output.release_native_reverb(why)&&healthy;}
        if(!healthy)impl_->source_frame_output_failed=true;
    };
    try{
        std::uint32_t effectiveMask=0;if(!source_frame_effective_reverb_mask(frame,flush,effectiveMask,error))return false;
        NativeSourceAudioOutputSnapshot next;next.generation=frame.generation_;next.frame_sequence=f.frame_sequence;next.keyon_mask=f.keyon.mask;
        const auto& pool=frame.voice_.snapshot().physical_records;
        const auto& current_backend=impl_->sample_backend.snapshot();const auto& actual_backend=frame.backend_.snapshot();
        const auto read=[&](const AudioEngineRegion& r,unsigned at,unsigned width){
            if(r.bytes.size()!=r.known.size()||at<r.coordinate||std::uint64_t(at-r.coordinate)+width>r.bytes.size())throw std::logic_error("Output binding field outside actual owner");
            std::uint32_t v=0;for(unsigned b=0;b<width;++b){const auto off=at-r.coordinate+b;if(r.known[off]!=1)throw std::logic_error("Output binding consumed unknown field");v|=std::uint32_t(r.bytes[off])<<(8*b);}return v;
        };
        const auto copied_range=[&](unsigned at,unsigned length){
            if(current_backend.sample_bytes.size()!=current_backend.sample_known.size()||actual_backend.sample_bytes.size()!=actual_backend.sample_known.size()||
               std::uint64_t(at)+length>current_backend.sample_bytes.size()||std::uint64_t(at)+length>actual_backend.sample_bytes.size())throw std::logic_error("Output encoded sample extent unavailable");
            for(unsigned j=0;j<length;++j)if(current_backend.sample_known[at+j]!=1||actual_backend.sample_known[at+j]!=1||
                actual_backend.sample_bytes[at+j]!=current_backend.sample_bytes[at+j])throw std::logic_error("Output encoded sample differs from genuine copied bank/clock");
        };
        std::uint32_t bound_mask=0;
        for(const auto& node:f.attributes.nodes){
            const auto physical=node.physical_coordinate,index=read(pool,physical+0xC,4),mask=read(pool,physical+0x14,4);
            if(index>=24||mask!=(1u<<index))throw std::logic_error("Output physical index/mask differs");
            if(!(f.keyon.mask&mask)){next.pending_mask|=mask;continue;}
            if(bound_mask&mask)throw std::logic_error("Output duplicate physical voice");
            bound_mask|=mask;
            Candidate c;auto& p=c.voice.prepared;p.generation=frame.generation_;p.frame_sequence=f.frame_sequence;p.physical_coordinate=physical;p.physical_index=index;
            p.raw_pitch=std::uint16_t(read(pool,physical+0x28,2));p.start_byte_address=read(pool,physical+0x30,4);p.loop_byte_address=read(pool,physical+0x34,4);
            p.adsr1=std::uint16_t(read(pool,physical+0x4E,2));p.adsr2=std::uint16_t(read(pool,physical+0x50,2));
            for(unsigned j=0;j<2;++j){const auto raw=read(pool,physical+0x1C+2*j,2);
                if(raw&0x8000)throw std::logic_error("Output physical volume sweep requires live sweep renderer");
                p.requested_gains[j]=float(raw>=0x4000?std::int32_t(raw)-0x8000:std::int32_t(raw))/16384.0f;
            }
            if(p.raw_pitch>0x3FFF)throw std::logic_error("Output physical pitch outside qualified renderer range");
            c.voice.clock=physical==frame.voice_.snapshot().physical_coordinate;
            if(c.voice.clock){
                if(p.raw_pitch!=1024||p.requested_gains[0]!=0||p.requested_gains[1]!=0||p.loop_byte_address!=p.start_byte_address||
                   p.start_byte_address!=impl_->kind1.snapshot().sample_base||(f.reverb_mask.return_value&mask))throw std::logic_error("Output clock parameters differ from genuine generated loop");
                copied_range(p.start_byte_address,2048);
                if(!build_native_clock_pcm(c.pcm,next.first_clock_chunk,error))return false;
                c.loop.looping=true;c.loop.begin_frames=0;
            }else{
                if(!bind_source_bank_pcm(frame,c.voice,c.pcm,c.loop,error))return false;
            }
            if(c.pcm.channels!=1||!c.pcm.sample_rate||c.pcm.samples.empty())throw std::logic_error("Output mono copied sample PCM unavailable");
            p.pcm_frames=c.pcm.samples.size();p.nominal_pcm_rate=c.pcm.sample_rate;
            p.requested_frequency_ratio=p.raw_pitch?float((44100.0*p.raw_pitch/4096.0)/c.pcm.sample_rate):1.0f;
            p.pcm_fnv1a=14695981039346656037ull;for(auto sample:c.pcm.samples){const auto raw=std::uint16_t(sample);p.pcm_fnv1a=(p.pcm_fnv1a^std::uint8_t(raw))*1099511628211ull;p.pcm_fnv1a=(p.pcm_fnv1a^std::uint8_t(raw>>8))*1099511628211ull;}
            candidates.push_back(std::move(c));
        }
        if(bound_mask!=f.keyon.mask||candidates.empty())throw std::logic_error("Output keyon contains physical voice without current attributes");
        if(candidates.size()>std::numeric_limits<std::uint64_t>::max()-impl_->source_output_submitted)throw std::logic_error("Output native submission ledger exhausted");
        const auto& controls=f.has_reverb_attributes?f.reverb_attributes.backend:actual_backend.controls;
        if(!controls.mode_known||!controls.workspace_known||!controls.volumes_known||!controls.enabled_known)throw std::logic_error("Output effective original reverb state unknown");
        auto& reverb=next.reverb;reverb.mode=controls.mode;reverb.workspace=controls.workspace;reverb.depth={{controls.volume_left,controls.volume_right}};
        reverb.source_writes_enabled=controls.reverb_enabled!=0;reverb.voice_mask=effectiveMask;
        for(unsigned j=0;j<32;++j){const auto slot=0x1C0/2+j;if(!controls.register_known[slot])throw std::logic_error("Output original reverb preset word unknown");reverb.preset[j]=controls.registers[slot];}
        // All source/assets validated before any native mutation. Reserve
        // bookkeeping before submit so even allocation failures release voices.
        submitted.reserve(candidates.size());next.voices.reserve(candidates.size());
        if(!impl_->output.configure_native_original_reverb(reverb.workspace,reverb.preset,error))return false;
        graph_changed=true;
        if(!impl_->output.set_native_reverb_depth(reverb.depth[0],reverb.depth[1],true,error)||!impl_->output.set_native_original_reverb_writes(reverb.source_writes_enabled,error)){rollback();return false;}
        for(auto& c:candidates){auto& p=c.voice.prepared;NativeAudioVoiceId id;
            bool success=false;
            if(!p.raw_pitch){
                const auto begin=c.loop.begin_frames;
                const auto length=c.loop.looping?std::uint32_t(p.pcm_frames-begin):0u;
                success=impl_->output.submit_zero_pitch_bank_pcm(std::move(c.pcm),1,begin,length,id,error);
            }else if(c.loop.looping)success=impl_->output.submit_looping_pcm(std::move(c.pcm),1,id,error);
            else success=impl_->output.submit(std::move(c.pcm),1,id,error);
            if(!success){rollback();return false;}++impl_->source_output_submitted;submitted.push_back(id);p.native_voice=id;
            NativeMonoRoutingReceipt routing;
            if(!impl_->output.set_mono_routing(id,p.requested_gains[0],p.requested_gains[1],f.frame_sequence,routing,error)||
               !impl_->output.set_frequency_ratio(id,p.requested_frequency_ratio,error)||!impl_->output.attach_native_envelope(id,p.adsr1,p.adsr2,error)||
               ((reverb.voice_mask&(1u<<p.physical_index))&&!impl_->output.attach_native_reverb_send(id,1,error))){rollback();return false;}
            p.prepared=true;p.adsr_pending=p.reverb_pending=false;next.voices.push_back(std::move(c.voice));
        }
        reverb.prepared=true;next.prepared=true;
        if(!impl_->output.observe_prepared_controls(next.observed_control_passes,error)){rollback();return false;}
        // Copy before native ownership publication: an allocation failure keeps
        // no half-published batch and rolls back the actual unstarted graph.
        out=next;impl_->source_frame_output_engine=frame.tail_.snapshot().engine;impl_->source_frame_output_physical=pool;
        impl_->source_frame_output=std::move(next);
        published=true;
        if(!source_audio_frame_output_snapshot(out,error)){impl_->source_frame_output_failed=true;return false;}
        return true;
    }catch(const std::exception& e){rollback();if(published){impl_->source_frame_output={};impl_->source_frame_output_failed=true;}error=e.what();return false;}
}
// A source49778/48450 cleanup may free a stream lane and a later bank
// command may acquire it before47D78. Original480C4 cancels that lane's
// KEYOFF when present. State3 cleanup emits no KEYOFF; the following
// KEYON still replaces the hardware owner directly, without an EOF claim.
static bool source_completed_stream_keyon_reuse(const NativeSourceAudioOutputVoice& voice,
    const std::vector<AudioKind1StreamCompletionReceipt>& completions,std::uint32_t keyon,std::uint32_t keyoff){
    const auto& prior=voice.prepared;if(voice.clock||!voice.stream||!prior.source_keyon_consumed||prior.physical_index>=24||
        voice.logical_member!=voice.stream_member||voice.stream_channel>=voice.stream_channels)return false;
    const auto mask=1u<<prior.physical_index;if(!(keyon&mask)||(keyoff&mask))return false;
    unsigned matches=0;
    for(const auto& completed:completions){
        if(std::find(completed.detached_physical.begin(),completed.detached_physical.end(),prior.physical_coordinate)==completed.detached_physical.end())continue;
        if(!completed.known||completed.member!=voice.logical_member||completed.service!=voice.stream_service||
            completed.detach_receipts.size()!=completed.detached_physical.size()||
            std::count(completed.detached_physical.begin(),completed.detached_physical.end(),prior.physical_coordinate)!=1)return false;
        unsigned proofs=0;for(const auto& proof:completed.detach_receipts)if(proof.physical==prior.physical_coordinate){
            if(proof.logical!=voice.logical_member||proof.pending_keyon||proof.source_state==0xFFFFFFFFu)return false;
            ++proofs;
        }
        if(proofs!=1)return false;
        ++matches;
    }
    return matches==1;
}
bool NativeAudioStartupContext::prepare_source_audio_frame_join(const NativeSourceAudioFramePlan& frame,const NativeSourceAudioFlushPlan& flush,NativeSourceAudioOutputSnapshot& out,std::string& error){
    if(!current_source_audio_frame(frame,error))return false;
    const auto& f=flush.state_;
    if(!impl_->source_runtime_active||impl_->source_frame_join_prepared||impl_->source_frame_output.execution_pending||impl_->source_frame_output_failed||
       frame.state_.phase!=NativeSourceAudioFramePhase::FlushPending||!f.known||!f.execution_pending||!f.has_keyon||!f.keyon.returned||f.keyon.buffered_route||
       (f.has_keyoff&&(!f.keyoff.returned||f.keyoff.buffered_route||(f.keyoff.mask&f.keyon.mask)))||(f.has_reverb_mask&&(!f.reverb_mask.returned||f.reverb_mask.buffered_route))||flush.owner_!=impl_.get()||flush.generation_!=frame.generation_||flush.device_!=frame.device_||
       f.frame_sequence!=frame.state_.last_sequence||!same_source_frame_region(flush.engine_before_,frame.tail_.snapshot().engine)||!same_source_frame_region(flush.physical_before_,frame.voice_.snapshot().physical_records)){
        error="Native join needs current source-ready keyon on same healthy live graph; other changed commands remain pending";return false;
    }
    struct Candidate{NativeSourceAudioOutputVoice voice;NativePcmAudio pcm;std::vector<std::uint8_t> loop_encoded;bool looping=false;};
    std::vector<Candidate> candidates;std::vector<NativeAudioVoiceId> created;
    const auto rollback=[&](){for(const auto id:created){if(impl_->output.release(id))++impl_->source_output_destroyed;else impl_->source_frame_output_failed=true;}};
    try{NativeSourceAudioOutputSnapshot before;if(!source_audio_frame_output_snapshot(before,error))return false;
        // Disjoint KEYOFF/KEYON are executed in original47D78 order: release
        // old native envelopes first, configure attributes, then admit new voices.
        // A bank KEYON restarts its own source slot. Retain the old native
        // voice until every new buffer/control is prepared; cancellation only
        // destroys the unstarted replacement, never the still-playing preimage.
        // A new bank/stream keyon can share a flush with reverb depth/writes.
        // execute_source_audio_frame_flush validates the unchanged mode/preset/
        // workspace and applies/readbacks those controls before native keyon.
        // One original flush can start a menu voice AND pause/resume existing
        // voices. Only new voices are prepared here; continuing parameters are
        // applied by the existing exact47D78 path on their SAME native owners.
        const auto unadmitted_control=[&](unsigned physical,unsigned mask){
            const auto& pool=frame.voice_.snapshot().physical_records;
            if(physical<pool.coordinate||(physical-pool.coordinate)%84||(physical-pool.coordinate)/84>=24||
               mask!=(1u<<((physical-pool.coordinate)/84))||
               std::any_of(before.voices.begin(),before.voices.end(),[&](const auto& voice){return voice.prepared.physical_coordinate==physical;}))return false;
            const auto state=source_frame_word(pool,physical+0x10);
            if(state==0xFFFFFFFFu)return true;
            //48EC0 can detach a fresh start before this flush. It retains
            //state1 in the inactive pool but its pending KEYON was cancelled.
            if(f.has_keyoff&&(f.keyoff.mask&mask)&&std::any_of(frame.bank_toggle_detached_.begin(),frame.bank_toggle_detached_.end(),[&](const auto& event){
                return event.physical==physical&&event.pending_keyon&&event.keyoff_queued&&event.source_state==1;
            }))return true;
            const auto& engine=frame.tail_.snapshot().engine;const auto logical=source_frame_word(pool,physical+8);
            if(state!=1||(source_frame_word(engine,engine.coordinate+0x24)&mask))return false;
            if(std::any_of(impl_->cancelled_bank_keyons.begin(),impl_->cancelled_bank_keyons.end(),[&](const auto& proof){return proof.physical==physical&&proof.logical==logical;}))return true;
            // Original start+stop can cancel two fresh allocations while a
            // third voice still reaches KEYON in this SAME flush. Use the
            // existing exact47D78 cancellation proof, never absence alone.
            NativeCancelledBankKeyon proof;const auto& manager=frame.managers_[0].snapshot();
            const bool cancelled=qualify_cancelled_bank_keyon(impl_->tail.snapshot().engine,frame.physical_before_,engine,pool,
                manager.writes,frame.manager_journal_begin_[0],(physical-pool.coordinate)/84,proof);
            if(cancelled)std::cout<<"SOURCE_NATIVE_CANCELLED_JOIN frame_sequence="<<f.frame_sequence<<" physical_index="<<proof.index<<" logical="<<proof.logical<<" original_store_proof=1 prior_free_list_proof=1 host_voice_created=0\n";
            return cancelled;
        };
        for(const auto& node:f.attributes.nodes){
            if(!node.lowering_returned||!node.voice_mask||(node.voice_mask&(node.voice_mask-1)))throw std::logic_error("Native join attribute mask/lowering unavailable");
            if((node.voice_mask&f.keyon.mask)==node.voice_mask)continue;
            unsigned matches=0;for(const auto& voice:before.voices)if(voice.prepared.physical_coordinate==node.physical_coordinate&&
                voice.prepared.physical_index<24&&node.voice_mask==(1u<<voice.prepared.physical_index)&&voice.prepared.source_keyon_consumed&&
                voice.prepared.generation==frame.generation_&&voice.prepared.native_voice.owner==frame.device_)++matches;
            // Original physical allocation/attributes can precede KEYON. A
            // different source bank may key on while that slot remains pending.
            // Same eligibility as the existing exact47D78 pending-node path.
            const bool pending=matches==0&&unadmitted_control(node.physical_coordinate,node.voice_mask);
            if(matches!=1&&!pending)throw std::logic_error("Native join continuing attribute lost exact existing native owner");
        }
        if(f.has_reverb_mask){
            const auto changed=((f.reverb_mask.return_value&0xffffffu)^before.reverb.voice_mask)&~f.keyon.mask;
            const auto& physical=frame.voice_.snapshot().physical_records;
            for(unsigned index=0;index<24;++index)if(changed&(1u<<index)){
                const auto live=std::find_if(before.voices.begin(),before.voices.end(),[&](const auto& v){return v.prepared.physical_index==index&&v.prepared.source_keyon_consumed&&!v.clock;});
                if(live==before.voices.end()&&!unadmitted_control(physical.coordinate+index*84,1u<<index))
                    throw std::logic_error("Native join reverb mask changes an existing voice");
            }
        }
        auto next=before;if(f.has_reverb_mask)next.reverb.voice_mask=f.reverb_mask.return_value&0xffffffu;const auto& pool=frame.voice_.snapshot().physical_records;const auto& backend=frame.backend_.snapshot();
        const auto read=[&](const AudioEngineRegion& r,unsigned at,unsigned width){if(r.bytes.size()!=r.known.size()||at<r.coordinate||std::uint64_t(at-r.coordinate)+width>r.bytes.size())throw std::logic_error("Native join field outside source owner");
            std::uint32_t v=0;for(unsigned b=0;b<width;++b){const auto off=at-r.coordinate+b;if(r.known[off]!=1)throw std::logic_error("Native join consumed unknown source field");v|=std::uint32_t(r.bytes[off])<<(8*b);}return v;};
        auto head=read(frame.tail_.snapshot().engine,frame.tail_.snapshot().engine.coordinate+0x18,4);std::uint32_t matched=0;std::array<bool,24> seen{};
        while(head){if(head<pool.coordinate||(head-pool.coordinate)%84||(head-pool.coordinate)/84>=24)throw std::logic_error("Native join source link outside physical owner");
            const auto index=(head-pool.coordinate)/84;if(seen[index])throw std::logic_error("Native join source physical cycle");seen[index]=true;
            const auto physical=head;head=read(pool,head,4);const auto mask=read(pool,physical+0x14,4);
            if(mask!=(1u<<index)||read(pool,physical+0xC,4)!=index)throw std::logic_error("Native join source physical mask/index mismatch");
            if(!(f.keyon.mask&mask))continue;
            for(const auto& voice:before.voices)if(voice.prepared.physical_coordinate==physical){
                const auto newMember=read(pool,physical+8,4);
                const bool detached=std::any_of(frame.bank_toggle_detached_.begin(),frame.bank_toggle_detached_.end(),[&](const auto& event){return event.physical==physical&&event.logical==voice.logical_member;});
                const bool streamReuse=source_completed_stream_keyon_reuse(voice,frame.stream_completions_,f.keyon.mask,f.has_keyoff?f.keyoff.mask:0);
                const bool bankReuse=source_completed_bank_keyon_reuse(voice,frame.bank_completions_,f.keyon.mask,f.has_keyoff?f.keyoff.mask:0);
                if(voice.clock||(voice.stream&&!streamReuse)||!voice.prepared.source_keyon_consumed||(voice.logical_member!=newMember&&!detached&&!streamReuse&&!bankReuse)||
                   voice.prepared.generation!=frame.generation_||voice.prepared.native_voice.owner!=frame.device_){
                    std::string detail=" stream_member="+std::to_string(voice.stream_member)+" service="+std::to_string(voice.stream_service)+" lane="+std::to_string(voice.stream_channel)+" channels="+std::to_string(voice.stream_channels)+" keyon="+std::to_string(f.keyon.mask)+" keyoff="+std::to_string(f.has_keyoff?f.keyoff.mask:0);
                    for(const auto& c:frame.stream_completions_){detail+=" completion="+std::to_string(c.known)+","+std::to_string(c.member)+","+std::to_string(c.service);for(const auto& r:c.detach_receipts)detail+=" proof="+std::to_string(r.logical)+","+std::to_string(r.physical)+","+std::to_string(r.source_state)+","+std::to_string(r.keyoff_queued)+","+std::to_string(r.pending_keyon);}
                    throw std::logic_error("Native bank restart lost same admitted logical/physical owner physical="+std::to_string(physical)+" old_logical="+std::to_string(voice.logical_member)+" new_logical="+std::to_string(newMember)+" clock="+std::to_string(voice.clock)+" stream="+std::to_string(voice.stream)+" consumed="+std::to_string(voice.prepared.source_keyon_consumed)+" detached="+std::to_string(detached)+" stream_completions="+std::to_string(frame.stream_completions_.size())+" bank_completions="+std::to_string(frame.bank_completions_.size())+detail);}
                const auto& journal=frame.managers_[0].snapshot().writes;bool keyon=false;
                for(std::size_t j=frame.manager_journal_begin_[0];j<journal.size();++j){const auto& w=journal[j];
                    if(w.source_address==0x480c4&&w.coordinate==frame.tail_.snapshot().engine.coordinate+0x24&&w.width==4&&(w.value&mask))keyon=true;
                }
                if(!keyon)throw std::logic_error("Native bank restart lacks original480C4 KEYON provenance");
                next.keyon_replacements.push_back(voice);
            }
            const auto member=read(pool,physical+8,4);const auto& bankManager=frame.managers_[0].snapshot();
            if(member>=bankManager.logical_records.coordinate&&std::uint64_t(member-bankManager.logical_records.coordinate)+76<=bankManager.logical_records.bytes.size()){
                Candidate c;auto& p=c.voice.prepared;p.generation=frame.generation_;p.frame_sequence=f.frame_sequence;p.physical_coordinate=physical;p.physical_index=index;
                p.raw_pitch=std::uint16_t(read(pool,physical+0x28,2));p.start_byte_address=read(pool,physical+0x30,4);p.loop_byte_address=read(pool,physical+0x34,4);p.adsr1=std::uint16_t(read(pool,physical+0x4e,2));p.adsr2=std::uint16_t(read(pool,physical+0x50,2));
                if(p.raw_pitch>0x3fff)throw std::logic_error("Native bank join pitch outside qualified hardware units");
                for(unsigned lane=0;lane<2;++lane){const auto raw=read(pool,physical+0x1c+2*lane,2);if(raw&0x8000u)throw std::logic_error("Native bank join volume sweep is not composed");p.requested_gains[lane]=float(raw>=0x4000?int(raw)-0x8000:int(raw))/16384.0f;}
                BankLoop loop;if(!bind_source_bank_pcm(frame,c.voice,c.pcm,loop,error))return false;
                c.looping=loop.looping;c.voice.loop_begin_frames=loop.begin_frames;
                const auto& controls=backend.controls;const std::array<unsigned,7> values{{read(pool,physical+0x1c,2),read(pool,physical+0x1e,2),p.raw_pitch,p.start_byte_address>>3,p.adsr1,p.adsr2,p.loop_byte_address>>3}};const std::array<unsigned,7> offsets{{0,2,4,6,8,10,14}};
                for(unsigned j=0;j<values.size();++j){const auto reg=16*index+offsets[j];bool known=controls.register_known[reg/2]!=0;unsigned effective=controls.registers[reg/2];for(const auto& node:f.attributes.nodes)if(node.physical_coordinate==physical)for(const auto& request:node.requests)if(request.register_offset==reg){known=true;effective=request.value;}
                    if(!known||effective!=values[j])throw std::logic_error("Native bank join differs from actual SDK cache plus pending source stores");}
                if(c.pcm.channels!=1||c.pcm.samples.empty()||!c.pcm.sample_rate)throw std::logic_error("Native bank join PCM domain unavailable");
                p.pcm_frames=c.pcm.samples.size();p.nominal_pcm_rate=c.pcm.sample_rate;
                // No PCM is queued at pitch zero. Keep the native mixer at its default ratio until unhold.
                p.requested_frequency_ratio=p.raw_pitch?float((44100.0*p.raw_pitch/4096.0)/c.pcm.sample_rate):1.0f;p.pcm_fnv1a=14695981039346656037ull;
                for(const auto sample:c.pcm.samples){const auto raw=std::uint16_t(sample);p.pcm_fnv1a=(p.pcm_fnv1a^std::uint8_t(raw))*1099511628211ull;p.pcm_fnv1a=(p.pcm_fnv1a^std::uint8_t(raw>>8))*1099511628211ull;}
                matched|=mask;candidates.push_back(std::move(c));continue;
            }
            unsigned manager=3;
            for(unsigned i=1;i<3;++i){const auto& m=frame.managers_[i].snapshot();if(member>=m.logical_records.coordinate&&std::uint64_t(member-m.logical_records.coordinate)+76<=m.logical_records.bytes.size())manager=i;}
            if(manager==3)throw std::logic_error("Native join keyon is outside current kind1 stream owners");
            const auto& m=frame.managers_[manager].snapshot();const auto service=read(m.logical_records,member+0x18,4);
            const auto channels=read(m.logical_records,member+0x3e,1);unsigned lane=channels;
            if(read(m.logical_records,member+8,4)!=m.manager.coordinate||(channels!=1&&channels!=2)||read(m.logical_records,member+0x3a,1)!=2||
               !(read(m.logical_records,member+0x1c,4)&8u)||read(m.logical_records,member+0x48,4)!=0)throw std::logic_error("Native join requires activated mono/stereo zero-seek source owner");
            //Original49D8C/4995C uses the two ACTUAL member pointer slots.
            //A missing physical lane stays missing; never manufacture a peer.
            std::uint32_t pairMask=0;
            for(unsigned channel=0;channel<channels;++channel){const auto peer=read(m.logical_records,member+0x10+4*channel,4);
                if(!peer)continue;
                if(peer<pool.coordinate||(peer-pool.coordinate)%84||(peer-pool.coordinate)/84>=24||read(pool,peer+8,4)!=member||read(pool,peer+0x10,4)!=1)
                    throw std::logic_error("Native join stereo physical pair ownership differs");
                const auto peerMask=read(pool,peer+0x14,4),peerIndex=(peer-pool.coordinate)/84;
                if(peerMask!=(1u<<peerIndex)||(pairMask&peerMask)||!(f.keyon.mask&peerMask))throw std::logic_error("Native join pair lacks unique actual source keyon");
                pairMask|=peerMask;if(peer==physical)lane=channel;
            }
            if(lane==channels)throw std::logic_error("Native join physical is absent from actual stream channel slots");
            const auto header=read(m.logical_records,member+0x44,4);NativeSoundDescriptorSelection first;
            if(!select_native_sound_descriptor(impl_->headers.snapshot(),impl_->bank_prefix.snapshot(),4,1,0,first,error))return false;
            if(!first.coordinate||first.stride!=16||header<first.coordinate||(header-first.coordinate)%16||(header-first.coordinate)/16>=first.count)throw std::logic_error("Native join stream descriptor identity unavailable");
            Candidate c;auto& voice=c.voice;auto& p=voice.prepared;p.generation=frame.generation_;p.frame_sequence=f.frame_sequence;p.physical_coordinate=physical;p.physical_index=index;p.bank=4;p.sample_index=(header-first.coordinate)/16;
            NativeSpeechAsset asset;if(!copy_native_speech_asset(p.sample_index,asset,error))return false;
            if(asset.channels!=channels||asset.context_generation!=frame.generation_||asset.output_owner!=frame.device_||asset.archive_generation!=impl_->bank_stream_generation)throw std::logic_error("Native join stream asset owner/channel differs");
            const auto& records=frame.services_.snapshot().records;const auto slot=read(records,service,4),identity=read(records,service+0x5C,4);bool fileBound=false;
            for(const auto& file:frame.files_){const auto& v=file.snapshot();if(v.slot==slot&&v.identity==identity&&v.image==impl_->bank_stream_image&&v.image_generation==asset.archive_generation)fileBound=true;}
            const auto ready=read(records,service+0x34,4),threshold=read(records,service+0x44,4),stride=read(records,service+0x50,4);
            if(!fileBound||!threshold||ready<threshold||!stride||stride%16||ready%channels||std::uint64_t(threshold)>std::uint64_t(stride)*channels)throw std::logic_error("Native join lacks real completed source prefix/file readiness");
            p.raw_pitch=std::uint16_t(read(pool,physical+0x28,2));p.start_byte_address=read(pool,physical+0x30,4);p.loop_byte_address=read(pool,physical+0x34,4);
            p.adsr1=std::uint16_t(read(pool,physical+0x4E,2));p.adsr2=std::uint16_t(read(pool,physical+0x50,2));
            if(!p.raw_pitch||p.raw_pitch>0x3FFF||std::uint64_t(p.start_byte_address)!=std::uint64_t(read(records,service+0x58,4))+std::uint64_t(lane)*stride||p.loop_byte_address!=p.start_byte_address)throw std::logic_error("Native join source stream rate/start/loop identity differs");
            const auto& controls=backend.controls;if(!controls.shift_known||controls.shift!=3||(p.start_byte_address&7u))throw std::logic_error("Native join source typed sample-address units unavailable");
            std::array<unsigned,7> values{{read(pool,physical+0x1C,2),read(pool,physical+0x1E,2),p.raw_pitch,p.start_byte_address>>3,p.adsr1,p.adsr2,p.loop_byte_address>>3}};
            constexpr std::array<unsigned,7> offsets{{0,2,4,6,8,10,14}};
            for(unsigned j=0;j<values.size();++j){const auto reg=16*index+offsets[j];bool known=controls.register_known[reg/2]!=0;unsigned effective=controls.registers[reg/2];
                for(const auto& node:f.attributes.nodes)if(node.physical_coordinate==physical)for(const auto& request:node.requests)if(request.register_offset==reg){known=true;effective=request.value;}
                if(!known||effective!=values[j])throw std::logic_error("Native join stream parameter differs: physical="+std::to_string(index)+" register="+std::to_string(reg)+" expected="+std::to_string(values[j])+" actual="+std::to_string(effective)+" known="+std::to_string(known));}
            //Original49B78 sourceBase+cursor+(lane<<10) deinterleaves1024-byte
            //chunks to separate SPU rings. Decode each actual physical lane.
            std::vector<std::uint8_t> channelEncoded;const std::vector<std::uint8_t>* encoded=&asset.encoded;
            if(channels==2){
                if(asset.encoded.empty()||asset.encoded.size()%0x800)throw std::logic_error("Native join stereo encoded chunk extent unavailable");
                channelEncoded.reserve(asset.encoded.size()/2);
                for(std::size_t at=std::size_t(lane)*0x400;at<asset.encoded.size();at+=0x800)channelEncoded.insert(channelEncoded.end(),asset.encoded.begin()+at,asset.encoded.begin()+at+0x400);
                encoded=&channelEncoded;
            }
            for(unsigned j=0;j<2;++j){const auto raw=values[j];if(raw&0x8000)throw std::logic_error("Native join stream volume sweep requires live sweep renderer");p.requested_gains[j]=float(raw>=0x4000?std::int32_t(raw)-0x8000:std::int32_t(raw))/16384.0f;}
            const auto prefix=std::min(ready/channels,stride);
            if(prefix%16||prefix>encoded->size()||backend.sample_bytes.size()!=backend.sample_known.size()||std::uint64_t(p.start_byte_address)+prefix>backend.sample_bytes.size())throw std::logic_error("Native join completed encoded prefix extent unavailable");
            std::vector<std::uint8_t> copied(prefix);
            for(unsigned n=0;n<prefix;++n){const auto at=p.start_byte_address+n;if(backend.sample_known[at]!=1)throw std::logic_error("Native join attempted decode of unknown sample memory");
                copied[n]=backend.sample_bytes[at];if(n%16==1){if(copied[n]>7||(*encoded)[n]>7)throw std::logic_error("Native join unsupported source transport ADPCM flags");}
                else if(copied[n]!=(*encoded)[n])throw std::logic_error("Native join actual sample prefix differs from retained original stream payload");}
            NativePcmAudio prefixPcm;
            if(!decode_ps_adpcm_stream(*encoded,1,asset.nominal_rate,0,c.pcm,error)||!decode_ps_adpcm_stream(copied,1,asset.nominal_rate,0,prefixPcm,error))return false;
            if(prefixPcm.samples.size()>c.pcm.samples.size()||!std::equal(prefixPcm.samples.begin(),prefixPcm.samples.end(),c.pcm.samples.begin()))throw std::logic_error("Native join source copied-prefix ADPCM history/sample mismatch");
            c.looping=(asset.descriptor_flags&4u)!=0;const auto frames=c.pcm.samples.size();
            const auto loopSectors=std::uint32_t(asset.descriptor[8])|(std::uint32_t(asset.descriptor[9])<<8)|(std::uint32_t(asset.descriptor[10])<<16)|(std::uint32_t(asset.descriptor[11])<<24);
            voice.loop_begin_frames=std::uint64_t(loopSectors)*(3584u/channels);
            voice.loop_history_matches=true;
            if(c.looping){const auto begin=voice.loop_begin_frames;
                if(frames<2||begin>=frames||begin%28)throw std::logic_error("Native stream loop needs actual ADPCM block-aligned extent");
                const auto h1=begin?c.pcm.samples[begin-1]:0,h2=begin?c.pcm.samples[begin-2]:0;
                voice.loop_history_matches=c.pcm.samples[frames-1]==h1&&c.pcm.samples[frames-2]==h2;
                c.loop_encoded=*encoded;voice.loop_history_streamed=true;
                std::cout<<"SOURCE_STATEFUL_ADPCM_JOIN sample="<<p.sample_index<<" channel="<<lane<<" begin="<<begin
                    <<" frames="<<frames<<" copied_prefix_frames="<<prefixPcm.samples.size()<<" static_history_matches="<<voice.loop_history_matches<<"\n";
            }
            if(frames>UINT32_MAX)throw std::logic_error("Native join stream PCM extent exceeds native loop coordinates");
            voice.stream=voice.copied_prefix_matches=true;voice.stream_channel=lane;voice.stream_channels=channels;voice.logical_member=member;voice.stream_member=member;voice.stream_service=service;voice.encoded_asset_bytes=std::uint32_t(asset.encoded.size());voice.ready_sample_bytes=prefix;voice.copied_prefix_frames=prefixPcm.samples.size();
            p.pcm_frames=frames;p.nominal_pcm_rate=asset.nominal_rate;p.requested_frequency_ratio=float((44100.0*p.raw_pitch/4096.0)/asset.nominal_rate);
            p.pcm_fnv1a=14695981039346656037ull;for(const auto sample:c.pcm.samples){const auto raw=std::uint16_t(sample);p.pcm_fnv1a=(p.pcm_fnv1a^std::uint8_t(raw))*1099511628211ull;p.pcm_fnv1a=(p.pcm_fnv1a^std::uint8_t(raw>>8))*1099511628211ull;}
            if(channels==2)std::cout<<"SOURCE_STEREO_JOIN sample="<<p.sample_index<<" member="<<member<<" channel="<<lane<<" physical="<<index
                <<" prefix_bytes="<<prefix<<" prefix_frames="<<prefixPcm.samples.size()<<" full_frames="<<frames<<" pair_mask="<<pairMask<<" known_copy=1\n";
            matched|=mask;candidates.push_back(std::move(c));
        }
        if(matched!=f.keyon.mask||candidates.empty())throw std::logic_error("Native join keyon lacks complete source stream bindings");
        if(candidates.size()>UINT64_MAX-impl_->source_output_submitted)throw std::logic_error("Native join submission ledger exhausted");
        next.voices.erase(std::remove_if(next.voices.begin(),next.voices.end(),[&](const auto& voice){
            return std::any_of(next.keyon_replacements.begin(),next.keyon_replacements.end(),[&](const auto& old){return old.prepared.native_voice.value==voice.prepared.native_voice.value;});
        }),next.voices.end());
        created.reserve(candidates.size());next.voices.reserve(next.voices.size()+candidates.size());
        // Save every rollback allocation before touching the live device.
        auto oldEngine=impl_->source_frame_output_engine,oldPool=impl_->source_frame_output_physical;
        auto newEngine=frame.tail_.snapshot().engine,newPool=pool;
        for(auto& c:candidates){auto& p=c.voice.prepared;NativeAudioVoiceId id;
            bool submitted=false;
            if(!p.raw_pitch&&!c.voice.clock&&!c.voice.stream){
                const auto begin=std::uint32_t(c.voice.loop_begin_frames);
                const auto length=c.looping?std::uint32_t(p.pcm_frames-begin):0u;
                submitted=impl_->output.submit_zero_pitch_bank_pcm(std::move(c.pcm),1,begin,length,id,error);
            }else if(!c.loop_encoded.empty())submitted=impl_->output.submit_looping_adpcm(std::move(c.loop_encoded),p.nominal_pcm_rate,std::uint32_t(c.voice.loop_begin_frames),1,id,error);
            else if(c.looping)submitted=impl_->output.submit_loop_region_pcm(std::move(c.pcm),1,std::uint32_t(c.voice.loop_begin_frames),std::uint32_t(p.pcm_frames-c.voice.loop_begin_frames),id,error);
            else submitted=impl_->output.submit(std::move(c.pcm),1,id,error);
            if(!submitted){rollback();return false;}
            ++impl_->source_output_submitted;created.push_back(id);p.native_voice=id;NativeMonoRoutingReceipt routing;
            if(!impl_->output.set_mono_routing(id,p.requested_gains[0],p.requested_gains[1],f.frame_sequence,routing,error)||!impl_->output.set_frequency_ratio(id,p.requested_frequency_ratio,error)||
               !impl_->output.attach_native_envelope(id,p.adsr1,p.adsr2,error)||((next.reverb.voice_mask&(1u<<p.physical_index))&&!impl_->output.attach_native_reverb_send(id,1,error))){rollback();return false;}
            p.prepared=true;p.adsr_pending=p.reverb_pending=false;next.voices.push_back(std::move(c.voice));
        }
        if(!impl_->output.observe_prepared_controls(next.observed_control_passes,error)){rollback();return false;}
        next.execution_pending=true;next.frame_sequence=f.frame_sequence;next.keyon_mask=f.keyon.mask;out=next;
        impl_->source_frame_join_before=std::move(before);impl_->source_frame_join_engine_before=std::move(oldEngine);impl_->source_frame_join_physical_before=std::move(oldPool);
        static_assert(std::is_nothrow_move_assignable_v<NativeSourceAudioOutputSnapshot>);
        impl_->source_frame_join_voices=std::move(created);created.clear();impl_->source_frame_output=std::move(next);impl_->source_frame_output_engine=std::move(newEngine);impl_->source_frame_output_physical=std::move(newPool);impl_->source_frame_join_prepared=true;
        if(!source_audio_frame_output_snapshot(out,error)){std::string ignored;release_source_audio_frame_join(ignored);return false;}
        return true;
    }catch(const std::exception& e){rollback();if(impl_->source_frame_join_prepared&&impl_->source_frame_output.frame_sequence==f.frame_sequence){std::string ignored;release_source_audio_frame_join(ignored);}error=e.what();if(const char* dir=std::getenv("HP1_SOURCE_AUDIO_JOIN_REFUSAL")){std::string why;if(!write_source_audio_frame_fixture(frame,dir,why,false))error+="; join refusal fixture: "+why;}return false;}
}
bool NativeAudioStartupContext::release_source_audio_frame_join(std::string& error){
    if(!impl_->driver.current_thread()||!impl_->source_frame_join_prepared||impl_->source_frame_output_failed){error="Native source join owner unavailable";return false;}
    for(const auto id:impl_->source_frame_join_voices){NativeAudioSnapshot s;if(!impl_->output.snapshot(id,s)||s.playback_admitted||s.buffer_started){error="Native source join already admitted";return false;}}
    for(const auto id:impl_->source_frame_join_voices){if(!impl_->output.release(id)){impl_->source_frame_output_failed=true;error="Native source join DestroyVoice failed";return false;}++impl_->source_output_destroyed;}
    impl_->source_frame_output=std::move(impl_->source_frame_join_before);impl_->source_frame_output_engine=std::move(impl_->source_frame_join_engine_before);impl_->source_frame_output_physical=std::move(impl_->source_frame_join_physical_before);
    impl_->source_frame_join_voices.clear();impl_->source_frame_join_prepared=false;error.clear();return true;
}
bool NativeAudioStartupContext::deliver_source_audio_frame_sample_event(NativeSourceAudioFramePlan& frame,AudioTransferCompletionResult& out,std::string& error)const{
    if(!current_source_audio_frame(frame,error))return false;
    if(frame.state_.phase!=NativeSourceAudioFramePhase::FlushPending||!frame.backend_.snapshot().event_pending||frame.sample_.snapshot().pending_transfer){error="Source completion needs actual copied-byte event after returned managers";return false;}
    try{auto p=frame;const auto before=p.tail_.snapshot().engine;const auto& q=p.sample_.snapshot();
        const auto service=source_frame_word(q.ring,p.backend_.snapshot().queue_node+0x18);
        //46EF8 owns the engine sample queue and retained service pool. A
        //logical stream may already have closed: source only checks the
        //queued service identity, and even accepts a NULL service. Manager1
        //is an engine alias for the existing bridge, NOT the event owner.
        constexpr unsigned engineAlias=1;
        for(const auto& manager:p.managers_)if(!manager.snapshot().known||
            manager.snapshot().tail_generation!=q.tail_generation||
            !same_source_frame_region(manager.snapshot().engine,q.engine)){
            error="Source sample event current shared engine aliases differ";return false;
        }
        bool detached=true;
        for(unsigned i=1;i<3;++i){const auto& manager=p.managers_[i].snapshot();
            for(unsigned at=0;at+76<=manager.logical_records.bytes.size();at+=76){
                const auto member=manager.logical_records.coordinate+at;
                //Only diagnostics; unused logical records can remain unknown.
                bool known=true;for(unsigned b=0;b<4;++b)if(manager.logical_records.known[at+0x18+b]!=1)known=false;
                if(known&&source_frame_word(manager.logical_records,member+0x18)==service&&service)detached=false;
            }
        }
        std::filesystem::path detachedFixture;
        if(detached)if(const char* base=std::getenv("HP1_SOURCE_AUDIO_LIVE_FIXTURES")){
            detachedFixture=impl_->source_fixture_root(base)/("sample-event-detached-"+std::to_string(p.backend_.snapshot().event_identity));
            if(!write_source_audio_frame_fixture(frame,detachedFixture/"before",error))return false;
        }
        auto seq=std::max({p.state_.last_sequence,p.sample_.snapshot().last_sequence,p.backend_.snapshot().last_sequence,p.transfer_services_.snapshot().last_sequence,p.disc_.snapshot().last_sequence,p.sample_source_.snapshot().sequence,p.sample_transfer_.snapshot().sequence});
        if(seq>UINT64_MAX-8){error="Source sample event sequence exhausted";return false;}++seq;
        AudioTransferCompletionResult result;
        if(!deliver_stream_sample_completion(impl_->completion_profile,seq,p.managers_[engineAlias],p.services_,p.sample_,p.backend_,p.transfer_services_,result,error,&p.disc_))return false;
        seq+=2;
        if(result.started_next){const auto pending=p.sample_.snapshot();
            if(!transfer_pending_stream_sample(impl_->transfer_profile,impl_->continuation_profile,seq,p.managers_[engineAlias],p.services_,p.sample_,p.backend_,p.sample_source_,p.sample_transfer_,error,&p.disc_))return false;
            const auto& copied=p.sample_transfer_.snapshot();p.sample_copies_.push_back({pending.pending_spu_coordinate,pending.pending_source_coordinate,pending.pending_length,copied.address_return,copied.size_return,copied.copied_bytes,copied.event_identity,copied.sequence});seq+=3;}
        const auto after=p.sample_.snapshot().engine;
        if(!reconcile_source_audio_frame(p,before,after,error))return false;
        p.tail_.state_.backend=p.backend_.snapshot().controls;p.irq_.state_.controls=p.backend_.snapshot().controls;
        p.tail_.state_.last_sequence=p.voice_.state_.last_sequence=p.prefix_.state_.last_sequence=p.irq_.state_.last_sequence=seq;
        for(auto& m:p.managers_)m.state_.last_sequence=seq;
        p.prefix_.state_.storage=p.managers_[1].snapshot();p.state_.last_sequence=seq;
        if(detached){std::cout<<"SOURCE_SAMPLE_DETACHED_CALLBACK service="<<service<<" event="<<frame.backend_.snapshot().event_identity
            <<" next_started="<<result.started_next<<" source_identity_checked=1 logical_owner_required=0\n";
            if(!detachedFixture.empty()&&!write_source_audio_frame_fixture(p,detachedFixture/"after",error))return false;
        }
        frame=std::move(p);out=result;error.clear();return true;
    }catch(const std::exception& e){error=e.what();return false;}
}
bool NativeAudioStartupContext::execute_source_audio_frame_flush(NativeSourceAudioFramePlan& frame,const NativeSourceAudioFlushPlan& flush,std::string& error){
    error.clear();if(!current_source_audio_frame(frame,error))return false;
    const auto& f=flush.state_;
    const bool continuing=impl_->source_runtime_active;
    // Original streams acquire/configure physical slots before their copied
    // prefix is ready for keyon. SDK reverb bits can therefore precede native
    // voice admission. Only actual unstarted slots may change here.
    bool pendingReverbMask=false;
    if(continuing&&f.has_reverb_mask&&!f.has_keyon){
        const auto changed=(f.reverb_mask.return_value^impl_->source_frame_output.reverb.voice_mask)&0xFFFFFFu;
        pendingReverbMask=true;
        try{for(unsigned index=0;index<24;++index)if(changed&(1u<<index)){
            const auto live=std::find_if(impl_->source_frame_output.voices.begin(),impl_->source_frame_output.voices.end(),[&](const auto& v){return v.prepared.physical_index==index&&v.prepared.source_keyon_consumed&&!v.clock;});
            const auto& pool=frame.voice_.snapshot().physical_records;
            const auto physical=pool.coordinate+index*84;
            const bool cancelled=f.has_keyoff&&(f.keyoff.mask&(1u<<index))&&std::any_of(frame.bank_toggle_detached_.begin(),frame.bank_toggle_detached_.end(),[&](const auto& event){
                return event.physical==physical&&event.pending_keyon&&event.keyoff_queued&&event.source_state==1;
            });
            if(live==impl_->source_frame_output.voices.end()&&!cancelled&&source_frame_word(pool,physical+0x10)!=0xFFFFFFFFu)pendingReverbMask=false;
        }}catch(const std::exception& e){error=e.what();return false;}
    }
    if(continuing&&f.has_reverb_mask&&!f.has_keyon&&!pendingReverbMask){
        std::cout<<"SOURCE_REVERB_MASK_BOUNDARY previous="<<impl_->source_frame_output.reverb.voice_mask<<" requested="<<f.reverb_mask.return_value<<" old_flush="<<impl_->state.frame_flush.frame_sequence;
        const auto changed=(f.reverb_mask.return_value^impl_->source_frame_output.reverb.voice_mask)&0xffffffu;
        for(unsigned i=0;i<24;++i)if(changed&(1u<<i)){const auto& pool=frame.voice_.snapshot().physical_records;std::cout<<" channel="<<i<<" status="<<source_frame_word(pool,pool.coordinate+i*84+0x10)<<" logical="<<source_frame_word(pool,pool.coordinate+i*84+8);}
        std::cout<<'\n';
        if(const auto root=std::getenv("HP1_SOURCE_AUDIO_ALLOCATION_CAPTURE")){
            std::string captureError;
            if(!write_source_audio_frame_fixture(frame,std::filesystem::path(root)/("mask-boundary-"+std::to_string(f.frame_sequence)),captureError))
                std::cout<<"SOURCE_REVERB_MASK_CAPTURE_FAILED "<<captureError<<'\n';
        }
    }
    if(!continuing){std::uint32_t effectiveMask=0;if(!source_frame_effective_reverb_mask(frame,flush,effectiveMask,error))return false;if(effectiveMask!=impl_->source_frame_output.reverb.voice_mask){error="Initial actual reverb mask changed after native preparation";return false;}}
    if(frame.state_.phase!=NativeSourceAudioFramePhase::FlushPending||!f.known||!f.execution_pending||flush.owner_!=impl_.get()||
       flush.generation_!=frame.generation_||flush.device_!=frame.device_||f.frame_sequence!=frame.state_.last_sequence||
       !same_source_frame_region(flush.engine_before_,frame.tail_.snapshot().engine)||!same_source_frame_region(flush.physical_before_,frame.voice_.snapshot().physical_records)||
       !impl_->source_frame_output.prepared||impl_->source_frame_output_failed||
       (!continuing&&(!impl_->source_frame_output.execution_pending||impl_->source_frame_output.frame_sequence!=f.frame_sequence||
         !same_source_frame_region(impl_->source_frame_output_engine,flush.engine_before_)||!same_source_frame_region(impl_->source_frame_output_physical,flush.physical_before_)||
         !f.has_keyon||f.keyon.buffered_route||(f.has_reverb_mask&&f.reverb_mask.buffered_route)||!f.envelope_queries.empty()))||
       (continuing&&((f.has_keyoff&&f.keyoff.buffered_route)||(f.has_reverb_mask&&(!f.reverb_mask.returned||f.reverb_mask.buffered_route||
         (!f.has_keyon&&!pendingReverbMask)))||
         (f.has_keyon?(!impl_->source_frame_join_prepared||!impl_->source_frame_output.execution_pending||impl_->source_frame_output.frame_sequence!=f.frame_sequence||
           !same_source_frame_region(impl_->source_frame_output_engine,flush.engine_before_)||!same_source_frame_region(impl_->source_frame_output_physical,flush.physical_before_)||
           impl_->source_frame_join_before.frame_sequence!=impl_->state.frame_flush.frame_sequence):
          (impl_->source_frame_join_prepared||impl_->source_frame_output.execution_pending||impl_->source_frame_output.frame_sequence!=impl_->state.frame_flush.frame_sequence))))){
        error="Source47D78 matching batch refused continuing="+std::to_string(continuing)+" prepared="+std::to_string(impl_->source_frame_output.prepared)+" pending="+std::to_string(impl_->source_frame_output.execution_pending)+" frame="+std::to_string(frame.state_.last_sequence)+" flush="+std::to_string(f.frame_sequence)+" native="+std::to_string(impl_->source_frame_output.frame_sequence)+" engine="+std::to_string(same_source_frame_region(flush.engine_before_,frame.tail_.snapshot().engine))+" pool="+std::to_string(same_source_frame_region(flush.physical_before_,frame.voice_.snapshot().physical_records))+" native_engine="+std::to_string(same_source_frame_region(impl_->source_frame_output_engine,flush.engine_before_))+" native_pool="+std::to_string(same_source_frame_region(impl_->source_frame_output_physical,flush.physical_before_))+" keyon="+std::to_string(f.has_keyon)+" mask="+std::to_string(f.has_reverb_mask)+" attrs="+std::to_string(f.has_reverb_attributes)+" queries="+std::to_string(f.envelope_queries.size());return false;
    }
    bool native_changed=false,native_done=false;
    struct NativeMutationGuard{bool& changed;bool& done;bool& failed;~NativeMutationGuard(){if(changed&&!done)failed=true;}} native_guard{native_changed,native_done,impl_->source_frame_output_failed};
    try{
        NativeSourceAudioOutputSnapshot output;if(!source_audio_frame_output_snapshot(output,error))return false;
        auto p=frame;const auto before=p.tail_.snapshot().engine;auto engine=before;
        auto& pool=p.voice_.state_.physical_records;
        p.flush_envelopes_={};p.flush_envelopes_.generation=p.generation_;p.flush_envelopes_.source_sequence=p.state_.last_sequence;
        p.flush_envelopes_.queries.reserve(f.envelope_queries.size());
        auto last=std::max({p.state_.last_sequence,p.backend_.snapshot().last_sequence,p.sample_.snapshot().last_sequence,p.transfer_services_.snapshot().last_sequence,p.arena_.snapshot().last_sequence});
        if(last>UINT64_MAX-4){error="Source47D78 owner sequence exhausted";return false;}
        const auto sequence=last+2;NativeAudioFrameFlushReceipt receipt;receipt.generation=p.generation_;receipt.frame_sequence=p.state_.last_sequence;
        receipt.sequence=sequence;receipt.engine_coordinate=engine.coordinate;receipt.keyon_mask=f.keyon.mask;receipt.reverb_mask=f.has_reverb_mask?f.reverb_mask.return_value:source_frame_word(engine,engine.coordinate+0x2C);
        receipt.writes.reserve(128);
        AudioTransferCompletionCall call;call.current_queue_and_backend_observed=call.current_global_engine_observed=call.exclusive_services_observed=true;
        call.queue_generation=p.sample_.snapshot().generation;call.backend_generation=p.backend_.snapshot().generation;call.services_generation=p.transfer_services_.snapshot().generation;call.sequence=last+1;
        if(!pump_audio_transfer_completion(impl_->completion_profile,call,p.backend_,p.sample_,p.transfer_services_,receipt.pump,error))return false;
        if(!receipt.pump.returned||receipt.pump.return_value!=0xFFFFFFFF||receipt.pump.started_next||receipt.pump.deferred||!same_source_frame_region(p.sample_.snapshot().engine,before)){
            error="Source47D78 transfer pump changed before actual execution";return false;
        }
        const auto word=[&](unsigned off){return source_frame_word(engine,engine.coordinate+off);};
        auto cancelled=continuing?impl_->cancelled_bank_keyons:std::vector<NativeCancelledBankKeyon>{};
        std::vector<unsigned> cancelled_retired;std::uint32_t cancelled_bank_mask=0;
        const auto cancelled_owner=[&](unsigned physical,unsigned logical){return std::any_of(cancelled.begin(),cancelled.end(),[&](const auto& c){return c.physical==physical&&c.logical==logical;});};
        if(continuing&&f.has_keyoff)for(unsigned index=0;index<24;++index){const auto mask=1u<<index,physical=pool.coordinate+index*84;
            if(!(f.keyoff.mask&mask)||std::any_of(output.voices.begin(),output.voices.end(),[&](const auto& v){return v.prepared.physical_coordinate==physical;}))continue;
            const auto logical=source_frame_word(pool,physical+8);
            if(!cancelled_owner(physical,logical)){
                NativeCancelledBankKeyon proof;
                if(std::any_of(output.release_tails.begin(),output.release_tails.end(),[&](const auto& v){return v.prepared.physical_coordinate==physical;})||
                   !qualify_cancelled_bank_keyon(impl_->tail.snapshot().engine,p.physical_before_,engine,pool,p.managers_[0].snapshot().writes,p.manager_journal_begin_[0],index,proof))continue;
                cancelled.push_back(proof);
            }
            cancelled_bank_mask|=mask;
        }
        std::vector<unsigned> retired;retired.reserve(p.bank_completions_.size());std::array<bool,24> retirement_seen{};
        for(const auto& event:p.bank_completions_)if(event.detached){
            if(event.previous_envelope||event.physical<pool.coordinate||(event.physical-pool.coordinate)%84||(event.physical-pool.coordinate)/84>=24)throw std::logic_error("Source retirement lacks real completed physical binding");
            const auto index=(event.physical-pool.coordinate)/84;if(retirement_seen[index])throw std::logic_error("Source retirement duplicate physical binding");retirement_seen[index]=true;
            const auto replaced=std::find_if(output.keyon_replacements.begin(),output.keyon_replacements.end(),[&](const auto& old){return old.prepared.physical_coordinate==event.physical&&old.logical_member==event.logical;});
            if(replaced!=output.keyon_replacements.end()){
                if(!source_completed_bank_keyon_reuse(*replaced,p.bank_completions_,f.keyon.mask,f.has_keyoff?f.keyoff.mask:0))throw std::logic_error("Same-frame completed bank reuse lost exact detach/EOF/KEYON");
                continue; // The replacement is active; the old native owner is retained until commit.
            }
            const NativeSourceAudioOutputVoice* bound=nullptr;for(const auto& v:output.voices)if(v.prepared.physical_coordinate==event.physical)bound=&v;
            if(!bound&&cancelled_owner(event.physical,event.logical)){cancelled_retired.push_back(event.physical);continue;}
            if(!bound||bound->clock||bound->stream||!bound->prepared.source_keyon_consumed)throw std::logic_error("Source retirement is not a completed native bank voice");
            const auto& native=bound->prepared.native;const auto& processing=bound->prepared.processing;
            const bool eof=!native.looping&&native.state==NativeAudioState::Finished&&native.stream_ended&&native.buffer_consumed;
            const bool released=bound->source_keyoff_consumed&&processing.release_requested;
            if((!eof&&!released)||processing.envelope_phase!=NativeEnvelopePhase::Finished||processing.envelope_level)throw std::logic_error("Source retirement requires genuine native EOF/release and completed envelope");
            retired.push_back(event.physical);
        }
        std::vector<unsigned> stream_detached;stream_detached.reserve(24);
        std::vector<unsigned> unadmitted_detached;std::uint32_t cancelled_native_keyons=0;
        for(const auto& event:p.bank_toggle_detached_){
            if(event.physical<pool.coordinate||(event.physical-pool.coordinate)%84||(event.physical-pool.coordinate)/84>=24)
                throw std::logic_error("Bank toggle detach outside actual physical pool");
            const auto index=(event.physical-pool.coordinate)/84,mask=1u<<index;
            // Original3/12 can detach then47F28/4808C can reuse the SAME slot
            // in one callback. KEYON cancels that slot's queued KEYOFF. Its
            // preimage is retained separately until the prepared swap commits.
            const auto replaced=std::find_if(output.keyon_replacements.begin(),output.keyon_replacements.end(),[&](const auto& old){return old.prepared.physical_coordinate==event.physical&&old.logical_member==event.logical;});
            const auto bound=std::find_if(output.voices.begin(),output.voices.end(),[&](const auto& v){return v.prepared.physical_coordinate==event.physical;});
            // 480F8 cancels an unsubmitted bank start. A later 480C4 in the
            // same callback can reuse the channel for another member. Only
            // that final KEYON reaches the SPU registers at 47D78.
            if(replaced==output.keyon_replacements.end() && event.pending_keyon && event.keyoff_queued &&
               event.source_state==1 && (f.keyon.mask&mask) && !(f.keyoff.mask&mask) &&
               bound!=output.voices.end() && !bound->clock && !bound->stream &&
               !bound->prepared.source_keyon_consumed && bound->logical_member!=event.logical &&
               source_frame_word(pool,event.physical+8)==bound->logical_member){
                continue;
            }
            if(retirement_seen[index])throw std::logic_error("Bank toggle repeats detached physical slot");
            retirement_seen[index]=true;
            if(replaced!=output.keyon_replacements.end()){
                if(!(f.keyon.mask&mask)||(f.keyoff.mask&mask))throw std::logic_error("Same-frame bank reuse lost original KEYON cancellation of KEYOFF");
                continue;
            }
            if(bound==output.voices.end()){
                // A source KEYON cancelled before native submission never
                // created a host voice. Preserve the actual KEYOFF stores.
                if(event.keyoff_queued&&(!event.pending_keyon||!f.has_keyoff||!(f.keyoff.mask&mask)))
                    throw std::logic_error("Unadmitted bank toggle lacks actual cancelled source KEYON");
                if(!event.keyoff_queued&&event.source_state!=0xFFFFFFFFu)
                    throw std::logic_error("Unadmitted bank toggle lacks actual unstarted physical state");
                if(event.keyoff_queued)cancelled_native_keyons|=mask;
                unadmitted_detached.push_back(event.physical);
            }else{
                if(bound->clock||bound->stream||bound->logical_member!=event.logical||!bound->prepared.source_keyon_consumed||
                   (!bound->source_keyoff_consumed&&(!event.keyoff_queued||!f.has_keyoff||!(f.keyoff.mask&mask))))
                    throw std::logic_error("Bank toggle lost current native bank KEYOFF owner: physical="+std::to_string(index)
                        +" event_logical="+std::to_string(event.logical)+" bound_logical="+std::to_string(bound->logical_member)
                        +" clock="+std::to_string(bound->clock)+" stream="+std::to_string(bound->stream)
                        +" admitted="+std::to_string(bound->prepared.source_keyon_consumed)+" released="+std::to_string(bound->source_keyoff_consumed)
                        +" queued="+std::to_string(event.keyoff_queued)+" pending_on="+std::to_string(event.pending_keyon)
                        +" source_state="+std::to_string(event.source_state)+" keyon="+std::to_string(f.keyon.mask)
                        +" keyoff="+std::to_string(f.has_keyoff?f.keyoff.mask:0));
                stream_detached.push_back(event.physical);
            }
        }
        for(const auto& completed:p.stream_completions_)for(const auto physical:completed.detached_physical){
            if(physical<pool.coordinate||(physical-pool.coordinate)%84||(physical-pool.coordinate)/84>=24)throw std::logic_error("Detached stream physical outside current pool");
            const auto index=(physical-pool.coordinate)/84;if(retirement_seen[index])throw std::logic_error("Duplicate detached stream/native ownership");
            const auto bound=std::find_if(output.voices.begin(),output.voices.end(),[&](const auto& v){return v.prepared.physical_coordinate==physical;});
            const auto proof=std::find_if(completed.detach_receipts.begin(),completed.detach_receipts.end(),[&](const auto& event){return event.physical==physical&&event.logical==completed.member;});
            if(!completed.known||proof==completed.detach_receipts.end()||completed.detach_receipts.size()!=completed.detached_physical.size())throw std::logic_error("Stream detach lacks original physical cleanup receipt");
            retirement_seen[index]=true;
            const auto replaced=std::find_if(output.keyon_replacements.begin(),output.keyon_replacements.end(),[&](const auto& old){return old.prepared.physical_coordinate==physical&&old.logical_member==completed.member;});
            if(replaced!=output.keyon_replacements.end()){
                if(!source_completed_stream_keyon_reuse(*replaced,p.stream_completions_,f.keyon.mask,f.has_keyoff?f.keyoff.mask:0))throw std::logic_error("Same-frame stream reuse lost exact original cleanup/KEYON");
                continue; // Already active under its NEW owner, outside the inactive list.
            }
            if(bound==output.voices.end()){
                if(proof->keyoff_queued&&(!proof->pending_keyon||!f.has_keyoff||!(f.keyoff.mask&(1u<<index))))
                    throw std::logic_error("Unadmitted stream detach lacks actual cancelled source KEYON");
                if(!proof->keyoff_queued&&(proof->pending_keyon||proof->source_state!=0xFFFFFFFFu))
                    throw std::logic_error("Unadmitted stream detach lacks actual unstarted physical state");
                if(proof->keyoff_queued)cancelled_native_keyons|=1u<<index;
                unadmitted_detached.push_back(physical);continue;
            }
            if(bound->clock||!bound->stream||!bound->prepared.source_keyon_consumed||bound->logical_member!=completed.member||bound->stream_service!=completed.service||
               (!bound->source_keyoff_consumed&&(!f.has_keyoff||!(f.keyoff.mask&(1u<<index)))))throw std::logic_error("Stream detach lacks actual owned source cleanup/keyoff");
            stream_detached.push_back(physical);
        }
        auto inactive=word(0x10);std::array<bool,24> inactive_seen{};unsigned inactive_count=0;
        while(inactive){if(inactive<pool.coordinate||(inactive-pool.coordinate)%84||(inactive-pool.coordinate)/84>=24)throw std::logic_error("Source retirement inactive node outside pool");
            const auto index=(inactive-pool.coordinate)/84;if(inactive_seen[index]||!retirement_seen[index])throw std::logic_error("Source inactive node has no exact completed native owner");inactive_seen[index]=true;++inactive_count;inactive=source_frame_word(pool,inactive);}
        if(inactive_count!=retired.size()+stream_detached.size()+unadmitted_detached.size()+cancelled_retired.size())throw std::logic_error("Source retirement receipt/inactive membership differs");
        const auto store=[&](AudioEngineRegion& r,unsigned at,unsigned value,unsigned pc){
            if(r.bytes.size()!=r.known.size()||std::uint64_t(at)+4>r.bytes.size())throw std::logic_error("Source47D78 store outside actual owned region");
            for(unsigned j=0;j<4;++j){r.bytes[at+j]=std::uint8_t(value>>(8*j));r.known[at+j]=1;}receipt.writes.push_back({pc,r.coordinate+at,value,4,false});
        };
        const auto control=[&](unsigned pc,unsigned at,unsigned value){auto& b=p.backend_.state_.controls;
            if(at%2||at/2>=b.registers.size())throw std::logic_error("Source47D78 control outside typed register owner");
            b.registers[at/2]=std::uint16_t(value);b.register_known[at/2]=1;receipt.writes.push_back({pc,at,value,2,true});
        };
        bool reverb_changed=false;
        std::uint32_t unstarted_keyoffs=0;
        for(const auto physical:unadmitted_detached){
            const auto mask=1u<<((physical-pool.coordinate)/84);
            if(!f.has_keyoff||!(f.keyoff.mask&mask)||cancelled_native_keyons&mask)continue;
            // A source stop can also target an allocated stream that never
            // reached KEYON. Its genuine cleanup receipt and FFFFFFFF state
            // prove no host playback exists; preserve the actual SDK KEYOFF
            // without creating a voice or claiming a native completion.
            if(source_frame_word(pool,physical+0x10)!=0xFFFFFFFFu||(f.has_keyon&&(f.keyon.mask&mask)))
                throw std::logic_error("Unadmitted source keyoff lacks actual unstarted/no-keyon cleanup authority");
            unstarted_keyoffs|=mask;
        }
        auto remaining=output;remaining.release_tails.reserve(output.release_tails.size()+stream_detached.size());std::vector<NativeAudioVoiceId> keyoffs;keyoffs.reserve(24);std::uint32_t matched_keyoff=cancelled_native_keyons|unstarted_keyoffs|cancelled_bank_mask;
        for(auto& voice:remaining.voices)if(f.has_keyoff&&(f.keyoff.mask&(1u<<voice.prepared.physical_index))){
            if(voice.clock||!voice.prepared.source_keyon_consumed||!voice.prepared.processing.envelope_enabled||voice.source_keyoff_consumed!=voice.prepared.processing.release_requested)throw std::logic_error("Source keyoff requires matching actual native release state");
            matched_keyoff|=1u<<voice.prepared.physical_index;if(!voice.source_keyoff_consumed)keyoffs.push_back(voice.prepared.native_voice);voice.source_keyoff_consumed=true;
        }
        if(matched_keyoff!=(f.has_keyoff?f.keyoff.mask:0u)){
            std::string detail="Source keyoff mask lacks exact native bindings: source="+std::to_string(f.keyoff.mask)+" matched="+std::to_string(matched_keyoff)+" unadmitted=";
            for(const auto physical:unadmitted_detached)detail+=std::to_string((physical-pool.coordinate)/84)+",";
            detail+=" native=";for(const auto& v:output.voices)detail+=std::to_string(v.prepared.physical_index)+",";
            detail+=" stream_completions="+std::to_string(p.stream_completions_.size())+" toggles="+std::to_string(p.bank_toggle_detached_.size());
            for(unsigned index=0;index<24;++index)if((f.keyoff.mask&~matched_keyoff)&(1u<<index)){
                const auto physical=pool.coordinate+index*84;
                detail+=" prior_active="+std::to_string(source_frame_word(impl_->tail.snapshot().engine,engine.coordinate+0x20)&(1u<<index));
                detail+=" prior_state="+std::to_string(source_frame_word(p.physical_before_,physical+0x10));
                detail+=" manager_stores="+std::to_string(p.manager_journal_begin_[0])+"/"+std::to_string(p.managers_[0].snapshot().writes.size());
                detail+=" matching_tails="+std::to_string(std::count_if(output.release_tails.begin(),output.release_tails.end(),[&](const auto& v){return v.prepared.physical_coordinate==physical;}));
            }
            throw std::logic_error(detail);
        }
        if(unstarted_keyoffs)std::cout<<"SOURCE_KEYOFF_UNSTARTED mask="<<unstarted_keyoffs<<" actual_cleanup_receipt=1 native_voice_created=0 native_completion_fabricated=0\n";
        std::array<bool,24> gain_updates{},pitch_updates{};
        for(const auto& node:f.attributes.nodes)for(const auto& request:node.requests){
            if(!continuing)continue;
            auto voice=std::find_if(remaining.voices.begin(),remaining.voices.end(),[&](const NativeSourceAudioOutputVoice& v){return v.prepared.physical_coordinate==node.physical_coordinate;});
            if(voice==remaining.voices.end()){
                if(cancelled_owner(node.physical_coordinate,source_frame_word(pool,node.physical_coordinate+8)))continue;
                if(!(word(0x24)&node.voice_mask)&&source_frame_word(pool,node.physical_coordinate+0x10)==0xFFFFFFFF)continue;
                throw std::logic_error("Source changed attribute lost native/pending binding");
            }
            auto& bound=voice->prepared;const auto index=bound.physical_index;if(index>=24||index!=request.voice_index)throw std::logic_error("Source changed parameter physical selector differs");
            if(request.kind==AudioAttributeKind::LeftVolume||request.kind==AudioAttributeKind::RightVolume){
                if(request.value&0x8000u)throw std::logic_error("Source native volume sweep is not composed");
                const float gain=float(request.value>=0x4000?int(request.value)-0x8000:int(request.value))/16384.0f;
                const unsigned lane=request.kind==AudioAttributeKind::LeftVolume?0:1;
                if(voice->clock&&gain!=bound.requested_gains[lane])throw std::logic_error("Source clock routing change needs clock qualification");
                gain_updates[index]=gain_updates[index]||gain!=bound.requested_gains[lane];bound.requested_gains[lane]=gain;
            }else if(request.kind==AudioAttributeKind::Pitch){
                const bool held_keyon=!voice->stream&&!voice->clock&&!bound.raw_pitch&&bound.native.source_pitch_zero&&
                    f.has_keyon&&(f.keyon.mask&node.voice_mask);
                if(request.value>0x3FFF||!bound.nominal_pcm_rate||(!request.value&&!bound.source_keyon_consumed&&!held_keyon))
                    throw std::logic_error("Source pitch requires qualified units and a matching oscillator owner");
                if(voice->clock&&request.value&&request.value!=0x400)throw std::logic_error("Source clock only admits original11025Hz or zero pitch");
                pitch_updates[index]=pitch_updates[index]||request.value!=bound.raw_pitch;bound.raw_pitch=request.value;
                if(request.value){const auto ratio=float((44100.0*request.value/4096.0)/bound.nominal_pcm_rate);
                    if(ratio<1.0f/1024||ratio>bound.native.max_frequency_ratio)throw std::logic_error("Source pitch outside actual created voice domain");
                    bound.requested_frequency_ratio=ratio;}
            }else if(!bound.source_keyon_consumed&&((request.kind==AudioAttributeKind::StartAddress&&request.adjusted_byte_address==bound.start_byte_address)||(request.kind==AudioAttributeKind::LoopAddress&&request.adjusted_byte_address==bound.loop_byte_address)||(request.kind==AudioAttributeKind::Adsr1&&request.value==bound.adsr1)||(request.kind==AudioAttributeKind::Adsr2&&request.value==bound.adsr2))){
                // Already prepared from these exact pending source attributes.
            }else if(request.kind==AudioAttributeKind::LoopAddress&&request.adjusted_byte_address==0x1000&&f.has_keyoff&&(f.keyoff.mask&(1u<<index))){bound.loop_byte_address=0x1000;}
            else throw std::logic_error("Source live address/ADSR change remains unqualified");
        }
        for(const auto id:keyoffs){if(!impl_->output.release_source_native_envelope(id,error))return false;native_changed=true;}
        if(f.has_keyoff){for(const auto& w:f.keyoff.writes){if(w.native_control)control(w.pc,w.coordinate,w.value);else receipt.writes.push_back({w.pc,w.coordinate,w.value,w.width,false});}
            p.commands_.controls=f.keyoff.controls;store(engine,0x28,0,0x47DAC);}
        auto head=word(0x18);std::array<bool,24> seen{};unsigned matched_nodes=0;
        while(head){
            if(head<pool.coordinate||(head-pool.coordinate)%84||(head-pool.coordinate)/84>=24)throw std::logic_error("Source47D78 active physical link outside owner");
            const auto index=(head-pool.coordinate)/84;if(seen[index])throw std::logic_error("Source47D78 active physical cycle");seen[index]=true;
            const auto next=source_frame_word(pool,head),mask=source_frame_word(pool,head+0x14),dirty=source_frame_word(pool,head+0x18);
            if(mask!=(1u<<index))throw std::logic_error("Source47D78 physical mask differs");
            if(dirty){const AudioAttributeLoweringResult* attributes=nullptr;for(const auto& node:f.attributes.nodes)if(node.physical_coordinate==head)attributes=&node;
                if(!attributes||!attributes->lowering_returned||attributes->dirty_flags!=dirty)throw std::logic_error("Source47D78 pending attribute owner changed");
                ++matched_nodes;
                if(continuing)for(const auto& v:remaining.voices)if(v.prepared.physical_coordinate==head){const auto& target=v.prepared;
                    if(gain_updates[index]){NativeMonoRoutingReceipt routed;native_changed=true;if(!impl_->output.set_source_mono_routing(target.native_voice,target.requested_gains[0],target.requested_gains[1],sequence,routed,error))return false;}
                    if(pitch_updates[index]){native_changed=true;
                        if(!target.raw_pitch){if(!impl_->output.set_source_pitch_zero(target.native_voice,true,error))return false;}
                        else{
                            if(!impl_->output.set_frequency_ratio(target.native_voice,target.requested_frequency_ratio,error))return false;
                            if(target.native.source_pitch_zero){
                                if(!impl_->output.set_source_pitch_zero(target.native_voice,false,error))return false;
                                // This node reads its envelope immediately below. Wait for deferred PCM
                                // to enter its first real processing pass after the positive pitch store.
                                if(!target.native.buffer_started){
                                    std::uint64_t passes=0;
                                    if(!impl_->output.observe_prepared_controls(passes,error))return false;
                                }
                            }
                        }
                    }
                }
                const NativePreparedBankVoiceSnapshot* bound=nullptr;
                for(const auto& voice:remaining.voices)if(voice.prepared.physical_coordinate==head)bound=&voice.prepared;
                const bool pending=!(word(0x24)&mask)&&(source_frame_word(pool,head+0x10)==0xFFFFFFFF||cancelled_owner(head,source_frame_word(pool,head+8)));
                if(!bound&&!pending)throw std::logic_error("Source47D78 attribute node has no current native or unstarted-control binding");
                for(const auto& request:attributes->requests){
                    if(request.voice_index!=index)throw std::logic_error("Source47D78 attribute selected different voice");
                    bool valid=pending;
                    if(bound){switch(request.kind){
                        case AudioAttributeKind::Pitch:valid=request.value==bound->raw_pitch;break;
                        case AudioAttributeKind::LeftVolume:valid=float((request.value&0x4000)?int(request.value)-0x8000:int(request.value))/16384.0f==bound->requested_gains[0];break;
                        case AudioAttributeKind::RightVolume:valid=float((request.value&0x4000)?int(request.value)-0x8000:int(request.value))/16384.0f==bound->requested_gains[1];break;
                        case AudioAttributeKind::StartAddress:valid=request.adjusted_byte_address==bound->start_byte_address;break;
                        case AudioAttributeKind::LoopAddress:valid=request.adjusted_byte_address==bound->loop_byte_address;break;
                        case AudioAttributeKind::Adsr1:valid=request.value==bound->adsr1;break;
                        case AudioAttributeKind::Adsr2:valid=request.value==bound->adsr2;break;
                    }}
                    if(!valid){throw std::logic_error("Source47D78 native attribute backing differs");}
                    control(request.source_store_pc,request.register_offset,request.value);
                }
                store(pool,head-pool.coordinate+0x18,0,0x47DDC);
            }
            if(!(word(0x24)&mask)&&source_frame_word(pool,head+0x10)!=0xFFFFFFFF){
                const auto source_index=source_frame_word(pool,head+0xC);
                const NativePreparedBankVoiceSnapshot* bound=nullptr;
                for(const auto& voice:remaining.voices)if(voice.prepared.physical_coordinate==head)bound=&voice.prepared;
                if(!bound&&continuing&&source_index==index&&cancelled_owner(head,source_frame_word(pool,head+8))){
                    // This allocation's KEYON was cancelled before submission;
                    // no host voice/tail existed at its free-pool predecessor.
                    // Preserve the source SPU read as zero, not a fake native EOF.
                    store(pool,head-pool.coordinate+0x10,0,0x47E18);++receipt.active_nodes;head=next;continue;
                }
                if(!continuing||!bound||source_index!=index||bound->physical_index!=index||bound->generation!=p.generation_)throw std::logic_error("Source47D78 envelope lost exact current physical/native binding");
                NativeAudioSnapshot native;NativeAudioProcessingSnapshot processing;
                if(!impl_->output.snapshot(bound->native_voice,native)||!impl_->output.processing_observer_snapshot(bound->native_voice,processing))throw std::logic_error("Source47D78 native envelope producer unavailable");
                NativeAudioActiveEnvelopeQuery query;query.physical_coordinate=head;query.physical_index=index;query.previous_value=source_frame_word(pool,head+0x10);
                if(!observe_admitted_native_envelope(native,processing,bound->source_keyon_consumed,query,error))return false;
                store(pool,head-pool.coordinate+0x10,query.raw_return,0x47E18);p.flush_envelopes_.queries.push_back(query);
            }else ++receipt.envelope_queries_skipped;
            ++receipt.active_nodes;head=next;
        }
        if(matched_nodes!=f.attributes.nodes.size())throw std::logic_error("Source47D78 planned attributes outside actual active list");
        const auto flags=word(0x7C);bool apply=flags!=0;
        if(flags&1){AudioReverbWorkspacePlan workspace;
            if(!execute_audio_reverb_workspace(impl_->reverb_mode_profile,word(0x80),sequence,p.arena_,workspace,error))return false;
            if(workspace.next_limit!=f.workspace.next_limit||workspace.return_value!=f.workspace.return_value)throw std::logic_error("Source47D78 actual workspace reservation changed");
            for(const auto& w:workspace.writes){receipt.writes.push_back({w.pc,w.coordinate,w.value,w.width,w.control});}
            apply=workspace.return_value!=0;
        }
        if(apply){AudioEngineRegion attributes;attributes.coordinate=engine.coordinate+0x7C;attributes.bytes.assign(engine.bytes.begin()+0x7C,engine.bytes.begin()+0x90);attributes.known.assign(engine.known.begin()+0x7C,engine.known.begin()+0x90);
            AudioReverbModePlan mode;if(!plan_audio_reverb_mode(impl_->reverb_mode_profile,attributes,p.backend_.snapshot().controls,mode,error))return false;
            if(mode.sample_clear_requested||!mode.returned||!mode.backend.mode_known||mode.backend.mode!=output.reverb.mode||mode.backend.workspace!=output.reverb.workspace)throw std::logic_error("Source47D78 live reverb mode/workspace/clear remains unqualified");
            for(unsigned j=0;j<32;++j){const auto at=0x1c0/2+j;if(!mode.backend.register_known[at]||mode.backend.registers[at]!=output.reverb.preset[j])throw std::logic_error("Source47D78 live reverb preset change remains unqualified");}
            if(mode.backend.volume_left!=remaining.reverb.depth[0]||mode.backend.volume_right!=remaining.reverb.depth[1]){
                native_changed=true;if(!impl_->output.set_native_reverb_depth(mode.backend.volume_left,mode.backend.volume_right,true,error))return false;
                remaining.reverb.depth={{mode.backend.volume_left,mode.backend.volume_right}};reverb_changed=true;
            }
            if((mode.backend.reverb_enabled!=0)!=remaining.reverb.source_writes_enabled){native_changed=true;if(!impl_->output.set_native_original_reverb_writes(mode.backend.reverb_enabled!=0,error))return false;remaining.reverb.source_writes_enabled=mode.backend.reverb_enabled!=0;reverb_changed=true;}
            for(const auto& w:mode.writes){receipt.writes.push_back({w.pc,w.coordinate,w.value,w.width,w.control});}
            p.backend_.state_.controls=std::move(mode.backend);
        }
        if(flags)store(engine,0x7C,0,0x47E6C);
        const auto dirty_mask=word(0x2C);
        if(dirty_mask&0x80000000){store(engine,0x2C,dirty_mask&0x7FFFFFFF,0x47E88);
            for(const auto& w:f.reverb_mask.writes){if(!w.native_control)throw std::logic_error("Source47D78 buffered mask not qualified");control(w.pc,w.coordinate,w.value);}
            p.commands_.reverb_mask=f.reverb_mask.pair;
            remaining.reverb.voice_mask=f.reverb_mask.return_value&0xFFFFFFu;
        }
        bool sends_changed=false;
        const auto applySends=[&](const auto& voices){for(const auto& voice:voices){
            const auto& bound=voice.prepared;const bool enabled=(remaining.reverb.voice_mask&(1u<<bound.physical_index))!=0;
            NativeAudioSnapshot actual;if(!impl_->output.snapshot(bound.native_voice,actual))throw std::logic_error("Source wet mask lost native owner");
            if(actual.reverb_send_attached!=enabled){native_changed=true;if(!impl_->output.set_source_reverb_send(bound.native_voice,enabled,error))return false;sends_changed=true;}
        }return true;};
        if(!applySends(remaining.voices)||!applySends(remaining.release_tails))return false;
        if(sends_changed){std::uint64_t passes=0;if(!impl_->output.observe_prepared_controls(passes,error))return false;
            const auto verifySends=[&](const auto& voices){for(const auto& voice:voices){const auto& b=voice.prepared;NativeAudioSnapshot actual;
                const bool enabled=(remaining.reverb.voice_mask&(1u<<b.physical_index))!=0;
                if(!impl_->output.snapshot(b.native_voice,actual)||actual.reverb_send_attached!=enabled||
                   (enabled&&(!actual.reverb_matrix_observed||actual.requested_reverb_matrix[0]!=b.requested_gains[0]||actual.requested_reverb_matrix[1]!=b.requested_gains[1])))return false;
            }return true;};
            if(!verifySends(remaining.voices)||!verifySends(remaining.release_tails))throw std::logic_error("Source wet mask native matrix readback differs");
            std::cout<<"SOURCE_REVERB_LIVE_MASK mask="<<remaining.reverb.voice_mask<<" same_native_voices=1 playback_reset=0\n";
        }
        if(f.has_keyon){
            for(const auto& w:f.keyon.writes){if(w.native_control)control(w.pc,w.coordinate,w.value);else receipt.writes.push_back({w.pc,w.coordinate,w.value,w.width,false});}
            p.commands_.controls=f.keyon.controls;store(engine,0x24,0,0x47EAC);
        }
        p.flush_envelopes_.known=true;
        std::vector<std::uint32_t> migrated;migrated.reserve(retired.size());
        migrate_source_inactive(engine,pool,receipt.writes,migrated,receipt.raw_return);
        if(migrated.size()!=retired.size()+stream_detached.size()+unadmitted_detached.size()+cancelled_retired.size())throw std::logic_error("Source actual free-list migration differs from owned detached slots");
        receipt.known=receipt.returned=receipt.native_keyon_admitted=true;p.flush_=std::move(receipt);
        if(!reconcile_source_audio_frame(p,before,engine,error))return false;
        p.tail_.state_.backend=p.backend_.snapshot().controls;p.irq_.state_.controls=p.backend_.snapshot().controls;
        p.tail_.state_.last_sequence=p.voice_.state_.last_sequence=p.services_.state_.last_sequence=p.sample_.state_.last_sequence=p.backend_.state_.last_sequence=p.irq_.state_.last_sequence=p.prefix_.state_.last_sequence=sequence;
        for(auto& manager:p.managers_)manager.state_.last_sequence=sequence;
        p.prefix_.state_.storage=p.managers_[1].snapshot();p.state_.last_sequence=sequence;p.state_.phase=NativeSourceAudioFramePhase::Returned;p.state_.next_source_address=0x4A454;
        std::vector<NativeAudioVoiceId> ids;ids.reserve(output.voices.size());std::uint32_t native_keyon=0;
        for(const auto& voice:output.voices)if(!voice.prepared.source_keyon_consumed){ids.push_back(voice.prepared.native_voice);native_keyon|=1u<<voice.prepared.physical_index;}
        if(native_keyon!=p.flush_.keyon_mask)throw std::logic_error("Source47D78 native pending group differs from actual keyon mask");
        if(reverb_changed||std::any_of(gain_updates.begin(),gain_updates.end(),[](bool v){return v;})||std::any_of(pitch_updates.begin(),pitch_updates.end(),[](bool v){return v;})){
            std::uint64_t passes=0;if(!impl_->output.observe_prepared_controls(passes,error))return false;
            if(reverb_changed){NativeReverbSnapshot actual;if(!impl_->output.native_reverb_snapshot(actual)||actual.processing_error||!actual.depth_command_known||actual.raw_depth!=remaining.reverb.depth||actual.original_writes_requested!=remaining.reverb.source_writes_enabled)throw std::logic_error("Source live reverb depth/writes actual readback differs");}
            for(const auto& v:remaining.voices)if(gain_updates[v.prepared.physical_index]||pitch_updates[v.prepared.physical_index]){
                NativeAudioSnapshot actual;NativeAudioProcessingSnapshot processing;
                if(!impl_->output.processing_observer_snapshot(v.prepared.native_voice,processing)||processing.source_pitch_zero_requested!=(v.prepared.raw_pitch==0)||processing.source_pitch_zero_processed!=(v.prepared.raw_pitch==0))throw std::logic_error("Source pitch0 actual DSP hold readback differs");
                if(!impl_->output.snapshot(v.prepared.native_voice,actual)||actual.source_pitch_zero!=(v.prepared.raw_pitch==0)||actual.frequency_ratio!=v.prepared.requested_frequency_ratio||!actual.mono_matrix_observed||actual.requested_mono_matrix!=v.prepared.requested_gains||
                    (actual.reverb_send_attached&&(!actual.reverb_matrix_observed||actual.requested_reverb_matrix[0]!=v.prepared.requested_gains[0]||actual.requested_reverb_matrix[1]!=v.prepared.requested_gains[1])))throw std::logic_error("Source changed gain/pitch dry/wet actual readback differs");
            }
        }
        for(const auto physical:stream_detached){const auto voice=std::find_if(remaining.voices.begin(),remaining.voices.end(),[&](const auto& v){return v.prepared.physical_coordinate==physical;});
            if(voice==remaining.voices.end()||!voice->source_keyoff_consumed)throw std::logic_error("Stream tail lost consumed native keyoff");
            if(!voice->stream){
                const auto toggle=std::find_if(p.bank_toggle_detached_.begin(),p.bank_toggle_detached_.end(),[&](const auto& event){return event.physical==physical&&event.logical==voice->logical_member;});
                if(toggle==p.bank_toggle_detached_.end()||voice->clock)throw std::logic_error("Bank release tail lost original toggle detach provenance");
                voice->bank_toggle_detached=true;
            }
            remaining.release_tails.push_back(*voice);
        }
        std::vector<NativeAudioVoiceId> replaced_tails;replaced_tails.reserve(remaining.release_tails.size());
        for(const auto& tail:remaining.release_tails)if(p.flush_.keyon_mask&(1u<<tail.prepared.physical_index)){
            if((!tail.stream&&!tail.bank_toggle_detached)||tail.clock||!tail.source_keyoff_consumed)throw std::logic_error("Keyon overwrite requires genuine retained release tail");
            const auto fresh=std::find_if(remaining.voices.begin(),remaining.voices.end(),[&](const auto& v){return !v.prepared.source_keyon_consumed&&v.prepared.physical_coordinate==tail.prepared.physical_coordinate;});
            if(fresh==remaining.voices.end()||fresh->prepared.native_voice.value==tail.prepared.native_voice.value)throw std::logic_error("Physical reuse lacks a distinct pending native voice");
            replaced_tails.push_back(tail.prepared.native_voice);
        }
        remaining.voices.erase(std::remove_if(remaining.voices.begin(),remaining.voices.end(),[&](const NativeSourceAudioOutputVoice& voice){return std::find(retired.begin(),retired.end(),voice.prepared.physical_coordinate)!=retired.end()||std::find(stream_detached.begin(),stream_detached.end(),voice.prepared.physical_coordinate)!=stream_detached.end();}),remaining.voices.end());
        for(const auto& old:remaining.keyon_replacements){
            const auto& prior=old.prepared;
            const auto fresh=std::find_if(remaining.voices.begin(),remaining.voices.end(),[&](const auto& v){return !v.prepared.source_keyon_consumed&&v.prepared.physical_coordinate==prior.physical_coordinate;});
            const bool detached=std::any_of(p.bank_toggle_detached_.begin(),p.bank_toggle_detached_.end(),[&](const auto& event){return event.physical==prior.physical_coordinate&&event.logical==old.logical_member;});
            const bool streamReuse=source_completed_stream_keyon_reuse(old,p.stream_completions_,f.keyon.mask,f.has_keyoff?f.keyoff.mask:0);
            const bool bankReuse=source_completed_bank_keyon_reuse(old,p.bank_completions_,f.keyon.mask,f.has_keyoff?f.keyoff.mask:0);
            if(old.clock||(old.stream&&!streamReuse)||!prior.source_keyon_consumed||!(native_keyon&(1u<<prior.physical_index))||
               fresh==remaining.voices.end()||(fresh->logical_member!=old.logical_member&&!detached&&!streamReuse&&!bankReuse)||fresh->prepared.native_voice.value==prior.native_voice.value)
                throw std::logic_error("Native bank restart lost prepared distinct KEYON replacement");
        }
        static_assert(std::is_nothrow_move_assignable_v<NativeSourceAudioFramePlan>);
        // Every source copy/allocation/validation precedes irreversible native
        // admission. On backend failure do not publish/pretend source rollback.
        for(const auto& old:remaining.keyon_replacements){native_changed=true;if(!impl_->output.release(old.prepared.native_voice)){error="Source bank KEYON restart DestroyVoice failed";return false;}++impl_->source_output_destroyed;if(!old.stream)++remaining.restarted_bank_voices;
            else std::cout<<"SOURCE_STREAM_KEYON_REUSED physical="<<old.prepared.physical_index<<" old_member="<<old.logical_member<<" cleanup49778=1 distinct_native_replacement=1 native_eos_claimed=0\n";}
        remaining.keyon_replacements.clear();
        for(const auto id:replaced_tails){native_changed=true;if(!impl_->output.release(id)){impl_->source_frame_output_failed=true;error="Source keyon tail overwrite DestroyVoice failed";return false;}++impl_->source_output_destroyed;++remaining.replaced_release_tails;}
        remaining.release_tails.erase(std::remove_if(remaining.release_tails.begin(),remaining.release_tails.end(),[&](const auto& v){return std::any_of(replaced_tails.begin(),replaced_tails.end(),[&](const auto id){return id.value==v.prepared.native_voice.value&&id.owner==v.prepared.native_voice.owner;});}),remaining.release_tails.end());
        if(!ids.empty()&&!impl_->output.start_group(ids,error)){if(impl_->output.device_snapshot().group_activation_failed)impl_->source_frame_output_failed=true;return false;}
        for(const auto physical:retired){for(const auto& voice:output.voices)if(voice.prepared.physical_coordinate==physical){
            if(!impl_->output.release(voice.prepared.native_voice)){impl_->source_frame_output_failed=true;error="Source completed bank DestroyVoice failed";return false;}++impl_->source_output_destroyed;native_changed=true;}}
        cancelled.erase(std::remove_if(cancelled.begin(),cancelled.end(),[&](const auto& c){return std::find(cancelled_retired.begin(),cancelled_retired.end(),c.physical)!=cancelled_retired.end();}),cancelled.end());
        impl_->cancelled_bank_keyons=std::move(cancelled);
        if(cancelled_bank_mask)std::cout<<"SOURCE_BANK_KEYON_CANCELLED mask="<<cancelled_bank_mask<<" original_ordered_stores=1 native_voice_created=0 native_completion_fabricated=0\n";
        impl_->source_frame_output=std::move(remaining);
        for(auto& voice:impl_->source_frame_output.voices){
            auto& v=voice.prepared;
            if(!v.source_keyon_consumed&&!voice.clock&&!voice.stream&&!v.raw_pitch)
                std::cout<<"SOURCE_BANK_ZERO_PITCH_KEYON frame="<<f.frame_sequence<<" physical="<<v.physical_index
                    <<" bank="<<v.bank<<" sample="<<v.sample_index<<" raw_pitch=0 native_voice="<<v.native_voice.value<<" group_committed=1\n";
            v.source_keyon_consumed=true;
        }
        impl_->source_frame_output.execution_pending=false;impl_->source_frame_output.frame_sequence=f.frame_sequence;impl_->source_frame_output.pending_mask&=~native_keyon;
        impl_->source_frame_join_prepared=false;impl_->source_frame_join_voices.clear();impl_->source_frame_join_before={};impl_->source_frame_join_engine_before={};impl_->source_frame_join_physical_before={};
        frame=std::move(p);native_done=true;return true;
    }catch(const std::exception& e){error=e.what();return false;}
}
#include "native-audio-bank-keyon-check.h"
#include "native-audio-room-output-check.h"
bool NativeAudioStartupContext::discard_source_audio_frame(NativeSourceAudioFramePlan& frame,std::string& error){
    if(!current_source_audio_frame(frame,error))return false;
    if(impl_->source_runtime_active||frame.state_.phase!=NativeSourceAudioFramePhase::Returned||!frame.flush_.native_keyon_admitted||
       !impl_->source_frame_output.prepared||impl_->source_frame_output.execution_pending||impl_->source_frame_output_failed||
       impl_->source_frame_output.frame_sequence!=frame.flush_.frame_sequence){error="Discard needs same returned isolated source/native world";return false;}
    for(const auto& voice:impl_->source_frame_output.voices){
        if(!impl_->output.release(voice.prepared.native_voice)){impl_->source_frame_output_failed=true;error="Returned source world DestroyVoice failed";return false;}
        ++impl_->source_output_destroyed;
    }
    if(!impl_->output.release_native_reverb(error)){impl_->source_frame_output_failed=true;return false;}
    frame.owner_=nullptr;impl_->cancelled_bank_keyons.clear();impl_->source_frame_output={};impl_->source_frame_output_engine={};impl_->source_frame_output_physical={};error.clear();return true;
}
bool NativeAudioStartupContext::source_audio_frame_output_snapshot(NativeSourceAudioOutputSnapshot& out,std::string& error)const{
    if(!impl_->driver.current_thread()||!impl_->source_frame_output.prepared||impl_->source_frame_output_failed){error="Source output prepared owner unavailable";return false;}
    auto next=impl_->source_frame_output;next.device=impl_->output.device_snapshot();
    const auto tracked=next.voices.size()+next.release_tails.size()+next.keyon_replacements.size();
    if(next.device.owner!=impl_->state.device.owner||next.device.live_voices!=tracked||next.device.group_activation_failed||
       impl_->source_output_submitted<impl_->source_output_destroyed||impl_->source_output_submitted-impl_->source_output_destroyed!=tracked||
       next.device.voices_ever_submitted<impl_->source_output_submitted||next.device.voices_ever_submitted-impl_->source_output_submitted!=impl_->speech_submitted){error="Source output shared device ownership/budget changed";return false;}
    const auto observe=[&](NativeSourceAudioOutputVoice& voice,bool tail,bool replaced=false){auto& p=voice.prepared;
        const bool wet=tail||replaced?p.native.reverb_send_attached:(next.reverb.voice_mask&(1u<<p.physical_index))!=0;
        if(!impl_->output.snapshot(p.native_voice,p.native)||!impl_->output.processing_observer_snapshot(p.native_voice,p.processing)){
            error="Source output lost retained native voice or processing effect";return false;
        }

        if(tail&&((!voice.stream&&!voice.bank_toggle_detached)||voice.clock||!voice.source_keyoff_consumed||!p.processing.release_requested)){error="Detached source tail lost native release authority";return false;}
        if(p.native.stateful_adpcm!=voice.loop_history_streamed||(voice.loop_history_streamed&&
           (!voice.stream||voice.clock||!p.native.looping||p.native.buffer_consumed||p.native.stream_ended||
            p.native.adpcm_generated_frames<3*28*72||p.native.adpcm_submitted_buffers<3))){
            error="Source stateful ADPCM output lost its exact admitted loop/owned buffers";return false;
        }
        const bool pending=!p.source_keyon_consumed;
        if((pending&&(p.native.state!=NativeAudioState::Submitted||p.native.playback_admitted||p.native.buffer_started||p.native.samples_played))||
           (!pending&&(!p.native.playback_admitted||p.native.state==NativeAudioState::Failed||p.native.state==NativeAudioState::Cancelled))||
           p.native.backend_error||!p.native.mono_matrix_observed||p.native.requested_mono_matrix!=p.requested_gains||
           p.native.frequency_ratio!=p.requested_frequency_ratio||!p.processing.attached||!p.processing.envelope_enabled||p.processing.processing_error||
           p.native.reverb_send_attached!=wet||(wet&&(!p.native.reverb_matrix_observed||
           p.native.requested_reverb_matrix[0]!=p.requested_gains[0]||p.native.requested_reverb_matrix[1]!=p.requested_gains[1]))){
            error="Source output readback differs index="+std::to_string(p.physical_index)+
                " state="+std::to_string(unsigned(p.native.state))+" admitted="+std::to_string(p.native.playback_admitted)+
                " started="+std::to_string(p.native.buffer_started)+" samples="+std::to_string(p.native.samples_played)+
                " native_error="+std::to_string(p.native.backend_error)+" mono="+std::to_string(p.native.mono_matrix_observed)+
                " left="+std::to_string(p.native.requested_mono_matrix[0])+"/"+std::to_string(p.requested_gains[0])+
                " right="+std::to_string(p.native.requested_mono_matrix[1])+"/"+std::to_string(p.requested_gains[1])+
                " ratio="+std::to_string(p.native.frequency_ratio)+"/"+std::to_string(p.requested_frequency_ratio)+
                " effect="+std::to_string(p.processing.attached)+" envelope="+std::to_string(p.processing.envelope_enabled)+
                " processing_error="+std::to_string(p.processing.processing_error)+" wet="+std::to_string(p.native.reverb_send_attached)+"/"+std::to_string(wet)+
                " wet_left="+std::to_string(p.native.requested_reverb_matrix[0])+" wet_right="+std::to_string(p.native.requested_reverb_matrix[1]);return false;
        }
        return true;};
    for(auto& voice:next.voices)if(!observe(voice,false))return false;
    for(auto& voice:next.release_tails)if(!observe(voice,true))return false;
    for(auto& voice:next.keyon_replacements){
        // Only the private join publishes this list, after the exact source
        // cleanup proof. Keep its old admitted native identity until commit.
        const auto& prior=impl_->source_frame_join_before.voices;
        const bool retained=std::any_of(prior.begin(),prior.end(),[&](const auto& v){return v.prepared.native_voice.value==voice.prepared.native_voice.value&&v.prepared.native_voice.owner==voice.prepared.native_voice.owner&&v.prepared.physical_coordinate==voice.prepared.physical_coordinate&&v.logical_member==voice.logical_member&&v.stream==voice.stream;});
        if(!next.execution_pending||!impl_->source_frame_join_prepared||voice.clock||!voice.prepared.source_keyon_consumed||!retained){error="Native KEYON replacement lost pending admitted owner";return false;}
        if(!observe(voice,false,true))return false;
    }
    if(!impl_->output.native_reverb_snapshot(next.reverb.native)){error="Source output original reverb graph unavailable";return false;}
    if(!next.reverb.native.original_filters||next.reverb.native.processing_error||!next.reverb.native.depth_command_known||
       next.reverb.native.raw_depth!=next.reverb.depth||next.reverb.native.original_writes_requested!=next.reverb.source_writes_enabled){error="Source output original reverb readback differs";return false;}
    out=std::move(next);error.clear();return true;
}
bool NativeAudioStartupContext::observe_source_audio_frame_output(NativeSourceAudioOutputSnapshot& out,std::string& error,bool wait_for_processing){
    if(!impl_->driver.current_thread()||!impl_->source_frame_output.prepared||impl_->source_frame_output.execution_pending||impl_->source_frame_output_failed){error="Source playback observation needs actually admitted current batch";return false;}
    // The live loop reads actual asynchronous native state without waiting
    // for two new device passes on every tick. Cold/control acceptance keeps
    // the explicit barrier; both paths retain the same voice/tail checks.
    std::uint64_t passes=0;
    if(wait_for_processing){if(!impl_->output.observe_prepared_controls(passes,error))return false;}
    else if(!impl_->output.poll_engine_observation(passes,error))return false;
    NativeSourceAudioOutputSnapshot observed;if(!source_audio_frame_output_snapshot(observed,error))return false;
    if(!wait_for_processing&&std::any_of(observed.voices.begin(),observed.voices.end(),[](const auto& voice){
        const auto& p=voice.prepared;
        return p.source_keyon_consumed&&!p.native.paused&&
            ((!p.native.buffer_started&&!observed_initial_zero_pitch(p.native,p.processing))||
             !p.processing.envelope_started||!p.processing.envelope_frames);
    })){
        // A newly admitted voice still needs its first real processing witness
        // before the original envelope query can read it. Wait only at start,
        // never replace a missing callback/envelope with an assumed success.
        if(!impl_->output.observe_prepared_controls(passes,error)||!source_audio_frame_output_snapshot(observed,error))return false;
    }
    std::vector<NativeAudioVoiceId> done;done.reserve(observed.release_tails.size());
    for(const auto& tail:observed.release_tails)if((tail.prepared.native.buffer_started||observed_initial_zero_pitch(tail.prepared.native,tail.prepared.processing))&&
        tail.prepared.processing.envelope_started&&tail.prepared.processing.envelope_phase==NativeEnvelopePhase::Finished&&!tail.prepared.processing.envelope_level)done.push_back(tail.prepared.native_voice);
    for(const auto id:done){if(!impl_->output.release(id)){impl_->source_frame_output_failed=true;error="Completed native stream tail DestroyVoice failed";return false;}++impl_->source_output_destroyed;++impl_->source_frame_output.completed_release_tails;
        auto& tails=impl_->source_frame_output.release_tails;tails.erase(std::remove_if(tails.begin(),tails.end(),[&](const auto& v){return v.prepared.native_voice.value==id.value&&v.prepared.native_voice.owner==id.owner;}),tails.end());}
    return source_audio_frame_output_snapshot(out,error);
}
bool NativeAudioStartupContext::release_source_audio_frame_output(std::string& error){
    if(!impl_->driver.current_thread()||!impl_->source_frame_output.prepared||impl_->source_frame_output_failed){error="Source output release needs healthy prepared owner";return false;}
    for(const auto& voice:impl_->source_frame_output.voices){NativeAudioSnapshot state;
        if(!impl_->output.snapshot(voice.prepared.native_voice,state)||state.playback_admitted||state.buffer_started){error="Prepared source output release cannot discard admitted source voices";return false;}
    }
    for(const auto& voice:impl_->source_frame_output.voices){if(!impl_->output.release(voice.prepared.native_voice)){
        impl_->source_frame_output_failed=true;error="Prepared source output DestroyVoice failed";return false;
    }++impl_->source_output_destroyed;}
    if(!impl_->output.release_native_reverb(error)){impl_->source_frame_output_failed=true;return false;}
    impl_->source_frame_output={};impl_->source_frame_output_engine={};impl_->source_frame_output_physical={};error.clear();return true;
}
bool NativeAudioStartupContext::current_source_audio_frame(const NativeSourceAudioFramePlan& p,std::string& error)const{
    if(!impl_||!impl_->state.known||!impl_->driver.current_thread()||p.owner_!=impl_.get()||p.device_!=impl_->state.device.owner||p.generation_!=impl_->state.generation||
       p.expected_tail_!=impl_->tail.snapshot().last_sequence||p.expected_services_!=impl_->services.snapshot().last_sequence||
       p.expected_sample_!=impl_->queue.snapshot().last_sequence||p.expected_backend_!=impl_->sample_backend.snapshot().last_sequence||
       p.expected_arena_!=impl_->arena.snapshot().last_sequence||p.expected_transfer_!=impl_->transfer_services.snapshot().last_sequence||
       p.expected_voice_!=impl_->kind1_voice.snapshot().last_sequence||p.expected_prefix_!=impl_->kind1.snapshot().last_sequence||p.expected_irq_!=impl_->irq.snapshot().last_sequence||
       !same_source_frame_region(p.physical_before_,impl_->kind1_voice.snapshot().physical_records)){error="Source audio frame owner/epoch/canonical preimages changed";return false;}
    for(unsigned i=0;i<3;++i)if(p.expected_managers_[i]!=impl_->manager(i).snapshot().last_sequence){error="Source audio frame manager changed";return false;}
    for(const auto& file:p.files_)if(file.snapshot().image!=impl_->bank_stream_image||file.snapshot().image_generation!=impl_->bank_stream_generation||file.snapshot().native_owner!=impl_->stream_globals.native_owner){error="Source audio frame retained file changed";return false;}
    return true;
}
bool NativeAudioStartupContext::reconcile_source_audio_frame(NativeSourceAudioFramePlan& p,const AudioEngineRegion& before,const AudioEngineRegion& after,std::string& error)const{
    // Closed same-owner world. Inputs are actual private native source spans;
    // every untouched alias must equal BEFORE, every already-written alias AFTER.
    // No free-form publication/setter exists outside this context.
    std::array<AudioEngineRegion*,10> aliases{{&p.managers_[0].state_.engine,&p.managers_[1].state_.engine,&p.managers_[2].state_.engine,
        &p.tail_.state_.engine,&p.services_.state_.engine,&p.voice_.state_.engine,&p.prefix_.state_.storage.engine,&p.irq_.state_.engine,&p.sample_.state_.engine,&p.disc_.state_.engine}};
    for(const auto* alias:aliases)if(!same_source_frame_region(*alias,before)&&!same_source_frame_region(*alias,after)){error="Source frame canonical alias differs from genuine before/after span";return false;}
    for(auto* alias:aliases)*alias=after;
    const auto prior=p.prefix_.state_.storage.last_sequence;
    p.prefix_.state_.storage=p.managers_[1].snapshot();p.prefix_.state_.storage.last_sequence=std::max(prior,p.managers_[1].snapshot().last_sequence);
    p.prefix_.state_.auxiliary=p.managers_[1].snapshot().auxiliary;
    p.tail_.state_.ring=p.sample_.snapshot().ring;
    return true;
}
bool NativeAudioStartupContext::capture_source_audio_world(NativeSourceAudioFramePlan& out,std::string& error)const{
    if(!impl_||!impl_->state.known||!impl_->driver.current_thread()||!impl_->stream_globals.native_owner||!impl_->scene_finish.snapshot().returned||out.owned()){
        error="Source audio frame needs actual loaded owner and fresh private world";return false;
    }
    try{NativeSourceAudioFramePlan p;p.owner_=impl_.get();p.device_=impl_->state.device.owner;p.generation_=impl_->state.generation;
        p.tail_=impl_->tail;p.services_=impl_->services;p.voice_=impl_->kind1_voice;p.prefix_=impl_->kind1;p.irq_=impl_->irq;p.sample_=impl_->queue;p.backend_=impl_->sample_backend;p.bank_group_=impl_->bank_group;p.commands_=impl_->state.key_commands;
        p.physical_before_=p.voice_.snapshot().physical_records;p.arena_=impl_->arena;p.transfer_services_=impl_->transfer_services;
        p.expected_arena_=impl_->arena.snapshot().last_sequence;p.expected_transfer_=impl_->transfer_services.snapshot().last_sequence;
        p.expected_tail_=impl_->tail.snapshot().last_sequence;p.expected_services_=impl_->services.snapshot().last_sequence;p.expected_sample_=impl_->queue.snapshot().last_sequence;
        p.expected_backend_=impl_->sample_backend.snapshot().last_sequence;p.expected_voice_=impl_->kind1_voice.snapshot().last_sequence;p.expected_prefix_=impl_->kind1.snapshot().last_sequence;p.expected_irq_=impl_->irq.snapshot().last_sequence;
        auto last=std::max({p.expected_tail_,p.expected_services_,p.expected_sample_,p.expected_backend_,p.expected_voice_,p.expected_prefix_,p.expected_irq_});
        for(unsigned i=0;i<3;++i){p.managers_[i]=impl_->manager(i);p.manager_journal_begin_[i]=p.managers_[i].snapshot().writes.size();p.expected_managers_[i]=impl_->manager(i).snapshot().last_sequence;last=std::max(last,p.expected_managers_[i]);
            const auto& m=p.managers_[i].snapshot();if(!m.known||!m.returned||!m.published||m.tail_generation!=p.tail_.snapshot().generation||m.published_coordinate!=0x78878+4*i){error="Source frame requires all THREE current published manager owners";return false;}
            // Same canonical binding used by the existing whole-frame owner.
            p.managers_[i].state_.engine=p.tail_.snapshot().engine;
        }
        if(p.managers_[1].snapshot().auxiliary.bytes.empty()&&!bind_cold_audio_kind1_auxiliary(p.prefix_,p.managers_[1],error))return false;
        const auto& engine=p.tail_.snapshot().engine;
        if(source_frame_word(engine,engine.coordinate)!=p.managers_[2].snapshot().manager.coordinate||
           source_frame_word(p.managers_[2].snapshot().manager,p.managers_[2].snapshot().manager.coordinate)!=p.managers_[1].snapshot().manager.coordinate||
           source_frame_word(p.managers_[1].snapshot().manager,p.managers_[1].snapshot().manager.coordinate)!=p.managers_[0].snapshot().manager.coordinate||
           source_frame_word(p.managers_[0].snapshot().manager,p.managers_[0].snapshot().manager.coordinate)!=0){error="Source frame actual third-second-first list differs";return false;}
        NativeDiscQueuePlan disc;if(!plan_disc_queue(disc,error))return false;p.disc_=disc.queue_;
        if(impl_->source_runtime_active||impl_->room_bank.known){p.files_=impl_->source_files;p.native_read_=impl_->source_native_read;}
        std::vector<ActiveStream> active;if(!active_scene_streams(active,error))return false;
        for(const auto& stream:active){NativeDiscQueuePlan view=disc;
            if(!plan_disc_file(stream.manager,stream.member,view,error))return false;
            bool duplicate=false;for(const auto& f:p.files_)if(f.snapshot().slot==view.file().slot&&f.snapshot().identity==view.file().identity&&f.snapshot().image==view.file().image)duplicate=true;
            if(!duplicate)p.files_.push_back(view.file_);
        }
        last=std::max({last,p.disc_.snapshot().last_sequence,p.native_read_.snapshot().last_sequence,p.arena_.snapshot().last_sequence,p.transfer_services_.snapshot().last_sequence});if(last>UINT64_MAX-4096){error="Source frame capture sequence exhausted";return false;}
        p.state_.known=true;p.state_.phase=NativeSourceAudioFramePhase::Entry;p.state_.tick=source_frame_word(engine,engine.coordinate+0xA8);p.state_.last_sequence=last;
        out=std::move(p);error.clear();return true;
    }catch(const std::exception& e){error=e.what();return false;}
}
bool NativeAudioStartupContext::plan_source_audio_frame(NativeSourceAudioFramePlan& out,std::string& error)const{
    NativeSourceAudioFramePlan p;if(!capture_source_audio_world(p,error))return false;
    if(out.owned()){error="Source frame destination already owns a world";return false;}
    try{const auto sequence=p.state_.last_sequence+1;
        if(!plan_audio_frame_tick(impl_->frame_profile,sequence,p.tail_,p.tick_,error)||
           !reconcile_source_audio_frame(p,p.tick_.snapshot().engine_before,p.tick_.snapshot().engine_after,error))return false;
        p.state_.tick=p.tick_.snapshot().tick;p.state_.last_sequence=sequence;p.state_.phase=NativeSourceAudioFramePhase::Disc;p.state_.next_source_address=0x46fe8;
        out=std::move(p);error.clear();return true;
    }catch(const std::exception& e){error=e.what();return false;}
}
bool NativeAudioStartupContext::step_source_audio_frame(NativeSourceAudioFramePlan& frame,std::string& error,OwnedProcessFrameBudget* current_process)const{
    if(!current_source_audio_frame(frame,error))return false;
    if(frame.snapshot().phase==NativeSourceAudioFramePhase::FlushPending||frame.snapshot().phase==NativeSourceAudioFramePhase::Returned||
       (frame.snapshot().phase==NativeSourceAudioFramePhase::StreamHandler&&frame.stream_.dispatch().cached_opcode!=5&&frame.stream_.dispatch().cached_opcode!=4&&frame.stream_.dispatch().cached_opcode!=2)){error="Source audio frame awaits its genuine flush/handler continuation";return false;}
    try{auto p=frame;OwnedProcessFrameBudget process;if(current_process)process=*current_process;const auto* menu=impl_->menu_bank.snapshot().loader_returned?&impl_->menu_bank:nullptr;
        AudioEngineRegion bankMetadata;if(!build_retained_audio_bank_metadata(impl_->bank_prefix,menu,bankMetadata,error))return false;
        const auto sequence=[&](){auto last=std::max({p.state_.last_sequence,p.tail_.snapshot().last_sequence,p.services_.snapshot().last_sequence,p.sample_.snapshot().last_sequence,p.backend_.snapshot().last_sequence,
                p.voice_.snapshot().last_sequence,p.prefix_.snapshot().last_sequence,p.irq_.snapshot().last_sequence,p.disc_.snapshot().last_sequence,p.native_read_.snapshot().last_sequence,
                p.stream_.dispatch().last_sequence,p.stream_.start().last_sequence,p.stream_.read().last_sequence,p.stream_.disc().last_sequence,p.stream_.native_read().last_sequence,
                p.stream_.activation().last_sequence,p.stream_.refill().last_sequence,p.stream_.manager().last_sequence,p.stream_.services().last_sequence,p.stream_.sample_.snapshot().last_sequence,
                p.stream_.backend_.snapshot().last_sequence,p.stream_.source_.snapshot().sequence,p.stream_.transfer_.snapshot().sequence,p.schedule_.snapshot().last_sequence,p.bank_group_.snapshot().last_sequence});
            for(const auto& m:p.managers_)last=std::max(last,m.snapshot().last_sequence);
            if(last>UINT64_MAX-4096){throw std::logic_error("Source audio frame source sequence exhausted");}
            return last+1;};
        const auto advance_manager=[&](){
            if(!p.schedule_.snapshot().callback_due_again){unsigned index=3;for(unsigned i=0;i<3;++i)if(p.managers_[i].snapshot().manager.coordinate==p.state_.manager)index=i;
                if(index==3)throw std::logic_error("Source frame current manager outside actual list");
                p.state_.manager=source_frame_word(p.managers_[index].snapshot().manager,p.state_.manager);
            }
            p.state_.phase=p.state_.manager?NativeSourceAudioFramePhase::Managers:NativeSourceAudioFramePhase::FlushPending;
            p.state_.next_source_address=p.state_.manager?(p.schedule_.snapshot().callback_due_again?0x4a408:0x4a3ec):0x47d78;p.schedule_={};p.stream_={};
        };
        const auto finish_stream=[&](unsigned index){
            const auto before=p.tail_.snapshot().engine;auto& child=p.stream_;
            p.managers_[index]=child.manager_;p.services_=child.services_;p.sample_=child.sample_;p.disc_=child.disc_;p.native_read_=child.native_read_;
            // A later handler selection may retire activation_ while an
            // earlier child in this SAME callback already copied real bytes.
            // Commit the entire borrowed transport world independently of the
            // last C continuation, including its genuine completion event.
            p.backend_=child.backend_;p.transfer_services_=child.transfer_services_;p.sample_source_=child.source_;p.sample_transfer_=child.transfer_;
            p.sample_copies_.insert(p.sample_copies_.end(),child.sample_copies_.begin(),child.sample_copies_.end());p.tail_.state_.backend=p.backend_.snapshot().controls;p.irq_.state_.controls=p.backend_.snapshot().controls;
            if(!child.activation().known&&!child.sample_copies_.empty()){
                const auto& event=p.backend_.snapshot();
                std::cout<<"SOURCE_STREAM_TRANSPORT_COMMIT manager="<<child.manager().manager.coordinate
                    <<" copies="<<child.sample_copies_.size()<<" event="<<event.event_identity<<" pending="<<event.event_pending
                    <<" node="<<event.queue_node<<" copied_bytes="<<event.copied_bytes<<" last_activation_retired=1 source_fields_forced=0\n";
            }
            p.voice_.state_.physical_records=child.physical_;
            p.stream_completions_.insert(p.stream_completions_.end(),child.dispatch().completions.begin(),child.dispatch().completions.end());
            const auto after=p.managers_[index].snapshot().engine;
            if(!reconcile_source_audio_frame(p,before,after,error))return false;
            if(!resume_audio_manager_schedule_after_stream(impl_->frame_profile,sequence(),child.dispatch_,p.managers_[index],p.schedule_,error))return false;
            //4A424 changed the actual manager control block after the callback.
            // Refresh its prefix-owned mirror as well as the engine aliases.
            if(!reconcile_source_audio_frame(p,after,after,error))return false;
            ++p.state_.callbacks;++p.state_.manager_callbacks[index];p.state_.callback_order.push_back(index);p.state_.last_sequence=p.schedule_.snapshot().last_sequence;
            advance_manager();return true;
        };
        if(p.state_.phase==NativeSourceAudioFramePhase::Disc){
            OwnedAudioDiscTick tick;const auto before=p.tail_.snapshot().engine;
            if(!tick_native_audio_disc_queue(impl_->disc_read_profile,sequence(),p.files_,p.services_,p.disc_,p.native_read_,tick,error)||
               !reconcile_source_audio_frame(p,before,tick.snapshot().engine_after,error))return false;
            p.state_.last_sequence=tick.snapshot().last_sequence;p.state_.manager=source_frame_word(p.tail_.snapshot().engine,p.tail_.snapshot().engine.coordinate);
            p.state_.phase=p.state_.manager?NativeSourceAudioFramePhase::Managers:NativeSourceAudioFramePhase::FlushPending;p.state_.next_source_address=p.state_.manager?0x4a3ec:0x47d78;
        }else if(p.state_.phase==NativeSourceAudioFramePhase::BankChild){
            if(p.state_.next_source_address!=0x48538){error="Source frame bank handler continuation not composed at "+std::to_string(p.state_.next_source_address);return false;}
            auto& manager=p.managers_[0];const auto before=p.tail_.snapshot().engine;
            const auto member=source_frame_word(manager.snapshot().manager,manager.snapshot().manager.coordinate+0x48);
            p.bank_group_={};if(!adopt_bound_audio_bank_member(impl_->manager_profile,p.generation_,sequence(),impl_->headers,impl_->bank_prefix,manager,member,p.bank_group_,error,menu))return false;
            AudioBankPhysicalReceipt physical;AudioBankActiveGainReceipt gain;AudioBankActiveRateReceipt rate;AudioBankChannelLaunchReceipt launch;
            if(!prepare_first_audio_bank_physical(impl_->physical_profile,sequence(),manager,p.bank_group_,p.tail_,p.services_,p.voice_,p.prefix_,p.irq_,physical,error))return false;
            if(!physical.acquired){
                if(!finish_failed_audio_bank_start(impl_->dispatch_profile,impl_->manager_profile,sequence(),physical,manager,launch,error))return false;
                std::cout<<"SOURCE_BANK_ALLOCATION_FAILED member="<<physical.logical_coordinate<<" retry="<<launch.allocation_retry_count
                    <<" retry_attempted="<<launch.allocation_retry_attempted<<" queued="<<launch.allocation_retry_queued
                    <<" cleanup="<<launch.allocation_cleanup<<" removed="<<launch.allocation_removed_commands<<" source_keyon=0\n";
            }else{
            if(!apply_first_audio_bank_active_gain(impl_->gain_profile,sequence(),physical,impl_->bank_prefix,manager,p.bank_group_,p.tail_,p.services_,p.voice_,p.prefix_,p.irq_,gain,error,menu)||
               !apply_first_audio_bank_active_rate(impl_->rate_profile,sequence(),physical,gain,manager,p.bank_group_,p.tail_,p.services_,p.voice_,p.prefix_,p.irq_,rate,error)||
               !launch_first_audio_bank_channel(impl_->launch_profile,impl_->manager_profile,sequence(),physical,rate,impl_->bank_prefix,manager,p.bank_group_,p.tail_,p.services_,p.voice_,p.prefix_,p.irq_,launch,error,menu))return false;
            }
            // The inherited leaves each reconcile their supplied canonical aliases;
            // the disc/sample/other-manager views span the WHOLE real child here.
            if(!reconcile_source_audio_frame(p,before,manager.snapshot().engine,error))return false;
            AudioManagerDispatchReceipt returned;const auto beforeParent=p.tail_.snapshot().engine;
            if(!resume_scheduled_audio_bank_child(impl_->frame_profile,sequence(),launch,p.bank_group_,p.voice_.state_.physical_records,manager,p.schedule_,returned,error,&bankMetadata,current_process?&process:nullptr)||
               !reconcile_source_audio_frame(p,beforeParent,manager.snapshot().engine,error))return false;
            p.bank_completions_.insert(p.bank_completions_.end(),returned.completion_events.begin(),returned.completion_events.end());
            p.bank_toggle_detached_.insert(p.bank_toggle_detached_.end(),returned.toggle_detached.begin(),returned.toggle_detached.end());
            if(returned.returned){++p.state_.callbacks;++p.state_.manager_callbacks[0];p.state_.callback_order.push_back(0);p.state_.last_sequence=p.schedule_.snapshot().last_sequence;advance_manager();}
            else{p.state_.phase=NativeSourceAudioFramePhase::BankChild;p.state_.next_source_address=returned.handler_pending?returned.next_handler:0x4971c;}
        }else if(p.state_.phase==NativeSourceAudioFramePhase::StreamHandler&&p.stream_.dispatch().cached_opcode==4){
            p.stream_.frame_sequence_floor_=sequence()-1;
            if(!begin_planned_stream_activation(p.stream_,error))return false;
            p.state_.phase=NativeSourceAudioFramePhase::StreamActivation;p.state_.next_source_address=0x49B78;
        }else if(p.state_.phase==NativeSourceAudioFramePhase::StreamActivation){
            unsigned index=3;for(unsigned i=1;i<3;++i)if(p.managers_[i].snapshot().manager.coordinate==p.state_.manager)index=i;
            if(index==3)throw std::logic_error("Source frame pending activation manager differs");
            p.stream_.frame_sequence_floor_=sequence()-1;AudioStreamRefillReceipt receipt;
            if(!step_planned_stream_activation(p.stream_,receipt,error))return false;
            if(receipt.complete){
                p.last_activation_=p.stream_.activation();
                if(p.stream_.dispatch().callback_returned){if(!finish_stream(index))return false;}
                else{p.state_.phase=NativeSourceAudioFramePhase::StreamHandler;p.state_.next_source_address=p.stream_.dispatch().next_source_address;}
            }else p.state_.next_source_address=p.stream_.sample_.snapshot().pending_transfer?0x5FDA8:0x49B78;
        }else if(p.state_.phase==NativeSourceAudioFramePhase::StreamHandler&&p.stream_.dispatch().cached_opcode==2){
            auto& child=p.stream_;
            if((child.start().known&&!child.start().returned)||
               (child.read().known&&child.read().phase!=AudioStreamReadPhase::Complete)||
               (child.activation().known&&(!child.activation().returned||!child.activation().engine_reconciled))||
               (child.refill().known&&child.refill().phase!=AudioStreamRefillPhase::Complete))
                throw std::logic_error("Selected stream restart still owns an unreturned child");
            const auto service=source_frame_word(child.manager().logical_records,child.dispatch().member+0x18);
            const auto slot=source_frame_word(child.services().records,service),identity=source_frame_word(child.services().records,service+0x5c);
            unsigned matches=0;for(const auto& file:p.files_)if(file.snapshot().slot==slot&&file.snapshot().identity==identity){child.file_=file;++matches;}
            if(matches!=1)throw std::logic_error("Reselected stream start lacks its exact retained file owner");
            // A dispatcher may select4995C after another child returned in the
            // SAME callback. Start a new C continuation only; every actual
            // queue/backend/event/file/pool and its generation remain owned.
            child.frame_sequence_floor_=sequence()-1;
            child.start_={};child.read_={};child.activation_={};child.refill_={};
            if(!begin_planned_stream_start(child,error))return false;
            p.state_.phase=NativeSourceAudioFramePhase::StreamStart;p.state_.next_source_address=child.start().returned?0x4a308:0x497d4;
            std::cout<<"SOURCE_STREAM_RESELECT_START manager="<<child.manager().manager.coordinate<<" member="<<child.dispatch().member<<" service="<<service<<" same_callback=1 source_state_forced=0\n";
        }else if(p.state_.phase==NativeSourceAudioFramePhase::StreamHandler&&p.stream_.dispatch().cached_opcode==5){
            auto& child=p.stream_;const auto service=source_frame_word(child.manager().logical_records,child.dispatch().member+0x18);
            const auto slot=source_frame_word(child.services().records,service),identity=source_frame_word(child.services().records,service+0x5c);
            unsigned matches=0;for(const auto& file:p.files_)if(file.snapshot().slot==slot&&file.snapshot().identity==identity){child.file_=file;++matches;}
            if(matches!=1)throw std::logic_error("Source frame read handler has no unique genuine retained file");
            child.frame_sequence_floor_=sequence()-1;if(!begin_planned_stream_read(child,error))return false;
            p.state_.phase=NativeSourceAudioFramePhase::StreamRead;p.state_.next_source_address=0x497d4;
        }else if(p.state_.phase==NativeSourceAudioFramePhase::StreamRead){
            unsigned index=3;for(unsigned i=1;i<3;++i)if(p.managers_[i].snapshot().manager.coordinate==p.state_.manager)index=i;
            if(index==3)throw std::logic_error("Source frame pending read manager differs");
            p.stream_.frame_sequence_floor_=sequence()-1;AudioStreamReadReceipt receipt;
            if(!step_planned_stream_read(p.stream_,receipt,error))return false;
            if(receipt.complete){
                p.last_read_=p.stream_.read();p.last_read_parent_=p.stream_.dispatch();
                if(p.stream_.dispatch().callback_returned){if(!finish_stream(index))return false;}
                else{p.state_.phase=NativeSourceAudioFramePhase::StreamHandler;p.state_.next_source_address=p.stream_.dispatch().next_source_address;}
            }else p.state_.next_source_address=receipt.pending_start?0x47358:0x497d4;
        }else if(p.state_.phase==NativeSourceAudioFramePhase::StreamStart){
            unsigned index=3;for(unsigned i=1;i<3;++i)if(p.managers_[i].snapshot().manager.coordinate==p.state_.manager)index=i;
            if(index==3)throw std::logic_error("Source frame pending stream manager differs");
            p.stream_.frame_sequence_floor_=sequence()-1;
            AudioStreamReadReceipt receipt;if(!step_planned_stream_start(p.stream_,receipt,error))return false;
            if(receipt.complete){
                if(p.stream_.dispatch().callback_returned){if(!finish_stream(index))return false;}
                else{p.state_.phase=NativeSourceAudioFramePhase::StreamHandler;p.state_.next_source_address=p.stream_.dispatch().next_source_address;}
            }
        }else{
            unsigned index=3;for(unsigned i=0;i<3;++i)if(p.managers_[i].snapshot().manager.coordinate==p.state_.manager)index=i;
            if(index==3)throw std::logic_error("Source frame manager outside retained THREE owners");
            auto& manager=p.managers_[index];p.schedule_={};if(!capture_audio_manager_schedule(impl_->frame_profile,sequence(),manager,p.schedule_,error))return false;
            if(!p.schedule_.snapshot().eligible){advance_manager();}
            else if(index==0){
                AudioManagerDispatchReceipt returned;const auto before=p.tail_.snapshot().engine;
                if(!dispatch_scheduled_audio_bank(impl_->frame_profile,sequence(),p.bank_group_,p.voice_.state_.physical_records,manager,p.schedule_,returned,error,&bankMetadata,current_process?&process:nullptr)||
                   !reconcile_source_audio_frame(p,before,manager.snapshot().engine,error))return false;
                p.bank_completions_.insert(p.bank_completions_.end(),returned.completion_events.begin(),returned.completion_events.end());
            p.bank_toggle_detached_.insert(p.bank_toggle_detached_.end(),returned.toggle_detached.begin(),returned.toggle_detached.end());
                if(returned.returned){++p.state_.callbacks;++p.state_.manager_callbacks[0];p.state_.callback_order.push_back(0);p.state_.last_sequence=p.schedule_.snapshot().last_sequence;advance_manager();}
                else{p.state_.phase=NativeSourceAudioFramePhase::BankChild;p.state_.next_source_address=returned.handler_pending?returned.next_handler:0x4971c;}
            }else{
                auto& child=p.stream_;child={};child.owner_=impl_.get();child.owner_device_=p.device_;child.generation_=p.generation_;
                child.expected_manager_=p.expected_managers_[index];child.expected_services_=p.expected_services_;child.expected_tail_=p.expected_tail_;child.expected_queue_=p.expected_sample_;
                child.manager_=manager;child.services_=p.services_;child.physical_=p.voice_.snapshot().physical_records;child.physical_before_=p.physical_before_;
                child.disc_=p.disc_;child.sample_=p.sample_;child.native_read_=p.native_read_;child.frame_bound_=true;
                child.backend_=p.backend_;child.transfer_services_=p.transfer_services_;
                child.source_=p.sample_source_;child.transfer_=p.sample_transfer_;
                const auto dispatchBefore=child.manager().engine;
                if(!begin_audio_stream_dispatch(impl_->cold_profile,impl_->dispatch_profile,impl_->stream_start_profile,impl_->stream_progress_profile,impl_->manager_profile,
                    sequence(),child.physical_,child.manager_,child.services_,child.dispatch_,error))return false;
                // Dispatcher parameter/release commands can write the shared
                // engine BEFORE selecting a read/start child. Reconcile that
                // genuine span before the child's narrower before/after proof.
                if(!child.dispatch().callback_returned){
                    if(same_source_frame_region(child.services().engine,dispatchBefore))child.services_.state_.engine=child.manager().engine;
                    if(!reconcile_planned_stream_callback(child,dispatchBefore,error))return false;
                }
                if(child.dispatch().callback_returned){if(!finish_stream(index))return false;}
                else if(child.dispatch().handler_pending&&child.dispatch().cached_opcode==2){
                    const auto service=source_frame_word(child.manager().logical_records,child.dispatch().member+0x18);
                    const auto slot=source_frame_word(child.services().records,service),identity=source_frame_word(child.services().records,service+0x5c);
                    unsigned matches=0;for(const auto& file:p.files_)if(file.snapshot().slot==slot&&file.snapshot().identity==identity){child.file_=file;++matches;}
                    if(matches!=1)throw std::logic_error("Source frame stream handler has no unique genuine retained file");
                    child.frame_sequence_floor_=sequence()-1;
                    if(!begin_planned_stream_start(child,error))return false;
                    p.state_.phase=NativeSourceAudioFramePhase::StreamStart;p.state_.next_source_address=child.start().returned?0x4a308:0x497d4;
                }else{p.state_.phase=NativeSourceAudioFramePhase::StreamHandler;p.state_.next_source_address=child.dispatch().next_source_address;}
            }
        }
        p.state_.last_sequence=sequence();frame=std::move(p);if(current_process)*current_process=std::move(process);error.clear();return true;
    }catch(const std::exception& e){error=e.what();return false;}
}
bool NativeAudioStartupContext::write_source_audio_frame_fixture(const NativeSourceAudioFramePlan& frame,const std::filesystem::path& directory,std::string& error,bool include_flush,std::uint32_t pending_handler_pc,bool include_entry)const{
    if(!current_source_audio_frame(frame,error))return false;
    if(include_entry){
        if(include_flush||pending_handler_pc||frame.snapshot().phase!=NativeSourceAudioFramePhase::Entry||frame.snapshot().next_source_address){error="Source entry fixture requires genuine pre-frame entry plan";return false;}
    }else if(pending_handler_pc){
        if(include_flush||frame.snapshot().next_source_address!=pending_handler_pc||
           (frame.snapshot().phase!=NativeSourceAudioFramePhase::BankChild&&
            (frame.snapshot().phase!=NativeSourceAudioFramePhase::StreamHandler||!frame.stream_.dispatch().handler_pending))){error="Partial frame fixture needs its actual pending handler boundary";return false;}
    }else if(frame.snapshot().phase!=(include_flush?NativeSourceAudioFramePhase::Returned:NativeSourceAudioFramePhase::FlushPending)){error="Whole frame fixture needs its genuine selected source boundary";return false;}
    try{auto observed=frame;auto& p=observed;
        if(pending_handler_pc&&p.snapshot().phase==NativeSourceAudioFramePhase::StreamHandler){
            // The callback has not returned to its frame schedule. Observe the
            // genuine opaque child's CURRENT after-image, not its still-held
            // outer pre-call aliases. This copy is for export only: no return,
            // M54 scheduling store or publication is manufactured.
            unsigned index=3;for(unsigned i=1;i<3;++i)if(p.managers_[i].snapshot().manager.coordinate==p.stream_.manager().manager.coordinate)index=i;
            if(index==3)throw std::logic_error("Pending frame observation has no current owned stream manager");
            const auto before=p.tail_.snapshot().engine;
            p.managers_[index]=p.stream_.manager_;p.services_=p.stream_.services_;p.sample_=p.stream_.sample_;p.disc_=p.stream_.disc_;p.native_read_=p.stream_.native_read_;
            p.voice_.state_.physical_records=p.stream_.physical_;
            if(!reconcile_source_audio_frame(p,before,p.managers_[index].snapshot().engine,error))return false;
        }
        std::filesystem::create_directories(directory);
        const auto save=[&](const std::filesystem::path& path,bool after){
            std::vector<std::pair<std::string,const AudioEngineRegion*>> regions;std::vector<AudioEngineRegion> owned;owned.reserve(32);
            const auto scalar=[&](const std::string& name,unsigned at,unsigned value,bool known,unsigned width=4){AudioEngineRegion r;r.coordinate=at;r.bytes.resize(width);r.known.assign(width,known?1:0);
                for(unsigned j=0;j<width;++j){r.bytes[j]=std::uint8_t(value>>(8*j));}
                owned.push_back(std::move(r));regions.push_back({name,&owned.back()});};
            regions.push_back({"engine",after?&p.tail_.snapshot().engine:&impl_->tail.snapshot().engine});
            for(unsigned i=0;i<3;++i){const auto& m=after?p.managers_[i].snapshot():impl_->manager(i).snapshot();const auto suffix=std::to_string(i);
                regions.push_back({"manager"+suffix,&m.manager});regions.push_back({"commands"+suffix,&m.commands});regions.push_back({"logical"+suffix,&m.logical_records});
                const auto& auxiliary=m.auxiliary.bytes.empty()&&i==1?(after?p.prefix_.snapshot().auxiliary:impl_->kind1.snapshot().auxiliary):m.auxiliary;
                if(!auxiliary.bytes.empty())regions.push_back({"auxiliary"+suffix,&auxiliary});
            }
            const auto& first=after?p.managers_[0].snapshot():impl_->first_manager.snapshot();
            for(unsigned i=1;i<3;++i){const auto& m=after?p.managers_[i].snapshot():impl_->manager(i).snapshot();if(!same_source_frame_region(m.scratch,first.scratch))throw std::logic_error("Whole frame shared scratch aliases differ");}
            regions.push_back({"scratch",&first.scratch});const auto& voice=after?p.voice_.snapshot():impl_->kind1_voice.snapshot();
            regions.push_back({"physical",&voice.physical_records});regions.push_back({"clock_logical",&voice.logical_record});
            const auto& services=after?p.services_.snapshot():impl_->services.snapshot();regions.push_back({"services",&services.records});
            for(unsigned i=0;i<services.buffers.size();++i)regions.push_back({"buffer"+std::to_string(i),&services.buffers[i]});
            if(audio_room_transfer_owned(services)){
                if(!services.room_record.bytes.empty())regions.push_back({"room_record",&services.room_record});
                if(!services.room_buffer.bytes.empty())regions.push_back({"room_buffer",&services.room_buffer});
            }
            regions.push_back({"disc_ring",after?&p.disc_.snapshot().ring:impl_->source_runtime_active?&impl_->source_disc.snapshot().ring:&impl_->boot.snapshot().ring});
            regions.push_back({"sample_ring",after?&p.sample_.snapshot().ring:&impl_->queue.snapshot().ring});
            if(impl_->menu_bank.snapshot().loader_returned)regions.push_back({"menu_payload",&impl_->menu_bank.snapshot().chunk});
            regions.push_back({"bank_payload",&impl_->bank_prefix.snapshot().chunk});regions.push_back({"header_table",&impl_->headers.snapshot().table});
            for(unsigned i=0;i<impl_->headers.snapshot().headers.size();++i)if(!impl_->headers.snapshot().headers[i].bytes.empty())regions.push_back({"header"+std::to_string(i),&impl_->headers.snapshot().headers[i]});
            if(include_flush){
                const auto& a=after?p.arena_.snapshot():impl_->arena.snapshot();
                scalar("arena_lower",a.descriptor_coordinate,a.lower,a.known);scalar("arena_upper",a.descriptor_coordinate+4,a.upper,a.known);
                scalar("arena_head",a.descriptor_coordinate+8,a.head,a.known);scalar("arena_limit",a.descriptor_coordinate+12,a.head_limit,a.known);
                const auto& b=after?p.backend_.snapshot().controls:impl_->sample_backend.snapshot().controls;
                AudioEngineRegion controls;controls.coordinate=0x1C0000;controls.bytes.resize(512);controls.known.resize(512);
                for(unsigned j=0;j<256;++j)for(unsigned k=0;k<2;++k){controls.bytes[2*j+k]=std::uint8_t(b.registers[j]>>(8*k));controls.known[2*j+k]=b.register_known[j];}
                owned.push_back(std::move(controls));regions.push_back({"native_control_RAM_reference",&owned.back()});
                scalar("reverb_workspace",0x70F18,b.workspace,b.workspace_known);scalar("reverb_mode",0x70F20,b.mode,b.mode_known);
                scalar("reverb_depth",0x70F24,unsigned(b.volume_left)|(unsigned(b.volume_right)<<16),b.volumes_known);
                scalar("reverb_delay",0x70F28,b.delay,b.delay_known);scalar("reverb_feedback",0x70F2C,b.feedback,b.feedback_known);
                scalar("SDK_shift",0x75964,b.shift,b.shift_known);scalar("SDK_list",0x75DE4,b.sdk_list_coordinate,b.list_binding_known);
                if(b.sdk_list_coordinate)throw std::logic_error("Full frame fixture currently needs actual null SDK allocator list");
                const auto& c=after?p.commands_:impl_->state.key_commands;
                scalar("key_cache",0x70F08,c.controls.key_cache,c.controls.key_cache_known);scalar("key_route",0x70F68,c.controls.route,c.controls.route_known);
            }
            std::ofstream file(path,std::ios::binary);if(!file)throw std::logic_error("Source frame fixture output unavailable");
            const auto word=[&](std::uint32_t v){for(unsigned b=0;b<4;++b)file.put(char(std::uint8_t(v>>(8*b))));};
            word(std::uint32_t(regions.size()));for(const auto& entry:regions){const auto& r=*entry.second;
                if(r.bytes.size()!=r.known.size()||r.bytes.size()>0x200000||r.coordinate>0x200000||r.bytes.size()>0x200000-r.coordinate)throw std::logic_error("Source frame fixture region extent exceeds original RAM");
                word(std::uint32_t(entry.first.size()));file.write(entry.first.data(),entry.first.size());word(r.coordinate);word(std::uint32_t(r.bytes.size()));file.write(reinterpret_cast<const char*>(r.bytes.data()),r.bytes.size());file.write(reinterpret_cast<const char*>(r.known.data()),r.known.size());
            }
            if(!file)throw std::logic_error("Source frame fixture output failed");
        };
        save(directory/"before.bin",false);save(directory/"after.bin",true);
        {std::ofstream stores(directory/"manager-stores.txt");if(!stores)throw std::logic_error("Source manager store observations unavailable");
            for(unsigned i=0;i<3;++i){const auto first=p.manager_journal_begin_[i];const auto& writes=p.managers_[i].snapshot().writes;
                if(first>writes.size())throw std::logic_error("Source manager store history truncated inside frame");
                for(auto n=first;n<writes.size();++n){const auto& w=writes[n];stores<<i<<' '<<w.source_address<<' '<<w.coordinate<<' '<<unsigned(w.width)<<' '<<w.value<<'\n';}}
            if(!stores)throw std::logic_error("Source manager store observations write failed");}

        {std::ofstream copies(directory/"sample-copies.txt");if(!copies)throw std::logic_error("Actual sample transfer observations output unavailable");
            for(const auto& c:p.sample_copies_)copies<<c.target<<' '<<c.source<<' '<<c.length<<' '<<c.address_return<<' '<<c.size_return<<' '<<c.copied_bytes<<' '<<c.event_identity<<' '<<c.sequence<<'\n';
            if(!copies)throw std::logic_error("Actual sample transfer observations output failed");}
        if(include_flush){std::ofstream trace(directory/"flush-stores.bin",std::ios::binary);if(!trace)throw std::logic_error("Flush trace output unavailable");
            const auto word=[&](unsigned v){for(unsigned b=0;b<4;++b)trace.put(char(std::uint8_t(v>>(8*b))));};word(unsigned(p.flush_.writes.size()));
            for(const auto& w:p.flush_.writes){word(w.pc);word(w.coordinate);word(w.value);word(w.width);word(w.native_control?1:0);}if(!trace)throw std::logic_error("Flush trace output failed");}
        if(include_flush){
            NativeSourceAudioOutputSnapshot native;if(!source_audio_frame_output_snapshot(native,error))return false;
            std::ofstream streamed(directory/"native-adpcm-loops.txt");if(!streamed)throw std::logic_error("Native ADPCM observations output unavailable");
            const auto observe=[&](const NativeSourceAudioOutputVoice& voice,bool tail){const auto& v=voice.prepared.native;
                if(v.stateful_adpcm)streamed<<voice.prepared.physical_index<<' '<<voice.prepared.sample_index<<' '<<voice.prepared.native_voice.owner<<' '<<voice.prepared.native_voice.value
                    <<' '<<v.samples_played<<' '<<v.loops_completed<<' '<<v.adpcm_generated_frames<<' '<<v.adpcm_submitted_buffers<<' '<<v.adpcm_refills
                    <<' '<<v.adpcm_first_repeat_known<<' '<<v.adpcm_first_repeat_sample<<' '<<tail<<'\n';};
            for(const auto& voice:native.voices)observe(voice,false);
            for(const auto& voice:native.release_tails)observe(voice,true);
            if(!streamed)throw std::logic_error("Native ADPCM observations output failed");
        }
        if(include_flush){std::ofstream observations(directory/"native-envelopes.txt");if(!observations)throw std::logic_error("Native envelope observations output unavailable");
            for(const auto& q:p.flush_envelopes_.queries)observations<<q.physical_index<<' '<<q.control_offset<<' '<<q.observed_level<<' '<<q.raw_return<<' '<<q.native_samples<<' '<<q.envelope_frames<<' '<<q.native_stream_completed<<'\n';
            if(!observations)throw std::logic_error("Native envelope observations output failed");}
        error.clear();return true;
    }catch(const std::exception& e){error=e.what();return false;}
}
bool NativeAudioStartupContext::plan_source_audio_frame_tick(OwnedAudioFrameTick& out,std::string& error)const{
    if(!impl_||!impl_->state.known||!impl_->driver.current_thread()||!impl_->stream_globals.native_owner||
       !impl_->scene_finish.snapshot().returned||out.snapshot().known||impl_->tail.snapshot().last_sequence==UINT64_MAX){
        error="Source audio frame tick requires current returned owner/fresh private plan";return false;
    }
    return plan_audio_frame_tick(impl_->frame_profile,impl_->tail.snapshot().last_sequence+1,impl_->tail,out,error);
}
bool NativeAudioStartupContext::plan_stream_dispatch(unsigned index,NativeStreamDispatchPlan& out,std::string& error)const{
    if(!impl_||!impl_->state.known||!impl_->driver.current_thread()||!impl_->stream_globals.native_owner||
       !impl_->scene_finish.snapshot().returned||(index!=1&&index!=2)||out.owned()){
        error="Stream dispatch requires actual returned owner and fresh manager1/2 plan";return false;
    }
    try{
        NativeStreamDispatchPlan next;next.manager_=impl_->manager(index);next.services_=impl_->services;
        next.physical_before_=next.physical_=impl_->kind1_voice.snapshot().physical_records;
        if(index==1&&next.manager_.snapshot().auxiliary.bytes.empty()&&!bind_cold_audio_kind1_auxiliary(impl_->kind1,next.manager_,error))return false;
        next.manager_.state_.engine=next.services_.state_.engine=impl_->tail.snapshot().engine;
        const auto last=std::max({next.manager_.snapshot().last_sequence,next.services_.snapshot().last_sequence,impl_->tail.snapshot().last_sequence});
        if(last==UINT64_MAX){error="Stream dispatch entry sequence exhausted";return false;}
        if(!begin_audio_stream_dispatch(impl_->cold_profile,impl_->dispatch_profile,impl_->stream_start_profile,impl_->stream_progress_profile,impl_->manager_profile,last+1,
            next.physical_,next.manager_,next.services_,next.dispatch_,error))return false;
        next.owner_=impl_.get();next.generation_=impl_->state.generation;next.owner_device_=impl_->state.device.owner;
        next.expected_manager_=impl_->manager(index).snapshot().last_sequence;next.expected_services_=impl_->services.snapshot().last_sequence;
        next.expected_tail_=impl_->tail.snapshot().last_sequence;next.expected_queue_=impl_->queue.snapshot().last_sequence;
        out=std::move(next);error.clear();return true;
    }catch(const std::exception& e){error=e.what();return false;}
}
bool NativeAudioStartupContext::current_stream_dispatch_plan(const NativeStreamDispatchPlan& plan,std::string& error)const{
    if(!impl_||!impl_->state.known||!impl_->driver.current_thread()||plan.owner_!=impl_.get()||plan.owner_device_!=impl_->state.device.owner||
       plan.generation_!=impl_->state.generation||plan.expected_services_!=impl_->services.snapshot().last_sequence||
       plan.expected_tail_!=impl_->tail.snapshot().last_sequence||plan.expected_queue_!=impl_->queue.snapshot().last_sequence){error="Stream dispatch plan owner/services/tail/sample queue changed";return false;}
    const auto index=plan.manager().published_coordinate==0x7887c?1u:plan.manager().published_coordinate==0x78880?2u:3u;
    if(index>=3||plan.expected_manager_!=impl_->manager(index).snapshot().last_sequence){error="Stream start manager changed after dispatch capture";return false;}
    const auto& pool=impl_->kind1_voice.snapshot().physical_records;
    if(pool.coordinate!=plan.physical_before_.coordinate||pool.bytes!=plan.physical_before_.bytes||pool.known!=plan.physical_before_.known){error="Stream dispatch current physical pool changed";return false;}
    if(plan.file_.snapshot().known&&(plan.file_.snapshot().image!=impl_->bank_stream_image||plan.file_.snapshot().image_generation!=impl_->bank_stream_generation||plan.file_.snapshot().native_owner!=impl_->stream_globals.native_owner)){error="Stream dispatch retained file owner changed";return false;}
    return true;
}
bool NativeAudioStartupContext::reconcile_planned_stream_callback(NativeStreamDispatchPlan& plan,const AudioEngineRegion& before,std::string& error)const{
    const auto& actual=plan.manager().engine;
    if(same_source_frame_region(actual,before))return true;
    if(!plan.frame_bound_){error="Changed callback engine requires the whole source frame owner";return false;}
    // Only the source dispatcher ran after the returned child; its manager and
    // services already own AFTER. Transport aliases still hold child BEFORE.
    if(!same_source_frame_region(plan.services().engine,actual)){
        const auto& service=plan.services().engine;
        error="Source callback manager/services engine differs opcode="+std::to_string(plan.dispatch().cached_opcode)+
            " handlers="+std::to_string(plan.dispatch().handlers_executed)+" completions="+std::to_string(plan.dispatch().completions.size());
        if(service.coordinate==actual.coordinate&&service.bytes.size()==actual.bytes.size()&&before.bytes.size()==actual.bytes.size()){
            unsigned count=0;for(unsigned i=0;i<actual.bytes.size();++i)if(actual.bytes[i]!=service.bytes[i]||actual.known[i]!=service.known[i]){
                if(count++<12)error+=" byte"+std::to_string(i)+"="+std::to_string(before.bytes[i])+","+std::to_string(service.bytes[i])+","+std::to_string(actual.bytes[i])+" known="+std::to_string(before.known[i])+","+std::to_string(service.known[i])+","+std::to_string(actual.known[i]);
            }error+=" differences="+std::to_string(count);
        }return false;
    }
    for(const auto* alias:{&plan.disc_.state_.engine,&plan.sample_.state_.engine})if(!same_source_frame_region(*alias,before)&&!same_source_frame_region(*alias,actual)){error="Source callback transport alias is neither genuine child-before nor dispatcher-after";return false;}
    plan.disc_.state_.engine=actual;plan.sample_.state_.engine=actual;return true;
}
bool NativeAudioStartupContext::begin_planned_stream_activation(NativeStreamDispatchPlan& plan,std::string& error)const{
    if(!current_stream_dispatch_plan(plan,error))return false;
    const auto& d=plan.dispatch();
    if(!d.known||!d.handler_pending||d.cached_opcode!=4||d.next_source_address!=0x49D8C||
       (plan.activation().known&&(!plan.activation().returned||plan.activation().last_sequence>=d.last_sequence))){error="Activation needs SAME new dispatcher-selected49D8C";return false;}
    try{auto next=plan;next.activation_={};next.refill_={};
        if(!next.frame_bound_){NativeDiscQueuePlan disc;if(!plan_disc_queue(disc,error))return false;next.disc_=std::move(disc.queue_);next.sample_=impl_->queue;next.backend_=impl_->sample_backend;next.transfer_services_=impl_->transfer_services;}
        if(!next.backend_.snapshot().known||!next.sample_.snapshot().known||!next.disc_.snapshot().known){error="Activation lacks actual frame-bound sample/backend/disc owners";return false;}
        const auto last=std::max({next.manager().last_sequence,next.services().last_sequence,d.last_sequence,next.disc().last_sequence,next.sample_.snapshot().last_sequence,next.backend_.snapshot().last_sequence,next.frame_sequence_floor_});
        if(last==UINT64_MAX){error="Activation entry sequence exhausted";return false;}
        if(!begin_audio_stream_activation(impl_->stream_start_profile,impl_->stream_refill_profile,last+1,next.manager_,next.services_,next.sample_,next.activation_,next.refill_,error))return false;
        plan=std::move(next);error.clear();return true;
    }catch(const std::exception& e){error=e.what();return false;}
}
bool NativeAudioStartupContext::step_planned_stream_activation(NativeStreamDispatchPlan& plan,AudioStreamRefillReceipt& out,std::string& error)const{
    if(!current_stream_dispatch_plan(plan,error))return false;
    if(!plan.activation().known||plan.activation().returned||!plan.dispatch().handler_pending||plan.dispatch().cached_opcode!=4){error="Activation step needs SAME pending whole child";return false;}
    try{auto next=plan;AudioStreamRefillReceipt receipt;
        auto seq=std::max({next.manager().last_sequence,next.services().last_sequence,next.disc().last_sequence,next.sample_.snapshot().last_sequence,next.backend_.snapshot().last_sequence,
            next.activation().last_sequence,next.refill().last_sequence,next.source_.snapshot().sequence,next.transfer_.snapshot().sequence,next.frame_sequence_floor_});
        if(seq>UINT64_MAX-8){error="Activation continuation sequence exhausted";return false;}++seq;
        if(next.refill().phase==AudioStreamRefillPhase::AwaitSdk&&next.sample_.snapshot().pending_transfer){
            // Actual typed copied bytes +46ED4 caller return only. The real
            // completion event remains pending for original46D08/46EF8; never
            // turn a successful memcpy into source service34 readiness here.
            const auto pending=next.sample_.snapshot();
            if(!transfer_pending_stream_sample(impl_->transfer_profile,impl_->continuation_profile,seq,next.manager_,next.services_,next.sample_,next.backend_,next.source_,next.transfer_,error))return false;
            const auto& copied=next.transfer_.snapshot();next.sample_copies_.push_back({pending.pending_spu_coordinate,pending.pending_source_coordinate,pending.pending_length,copied.address_return,copied.size_return,copied.copied_bytes,copied.event_identity,copied.sequence});
            receipt.known=true;receipt.source_pc=0x49CB4;
        }else{
            if(!step_audio_stream_refill(impl_->stream_refill_profile,impl_->queue_profile,seq++,next.manager_,next.services_,next.sample_,next.refill_,receipt,error))return false;
            if(next.refill().phase==AudioStreamRefillPhase::Complete){
                if(!resume_audio_stream_activation(impl_->stream_start_profile,impl_->manager_profile,seq++,next.refill_,next.sample_,next.manager_,next.services_,next.physical_,next.activation_,error)||
                   !reconcile_stream_activation_engines(seq++,next.manager_,next.services_,next.disc_,next.sample_,next.activation_,error)||
                   !resume_audio_stream_dispatch_after_activation(impl_->cold_profile,impl_->dispatch_profile,impl_->stream_start_profile,impl_->stream_progress_profile,impl_->manager_profile,
                       seq,next.activation_,next.physical_,next.manager_,next.services_,next.dispatch_,error))return false;
                if(!reconcile_planned_stream_callback(next,next.activation().engine_after,error))return false;
                receipt.complete=true;
            }
        }
        plan=std::move(next);out=receipt;error.clear();return true;
    }catch(const std::exception& e){error=e.what();return false;}
}
bool NativeAudioStartupContext::begin_planned_stream_read(NativeStreamDispatchPlan& plan,std::string& error)const{
    if(!current_stream_dispatch_plan(plan,error))return false;
    const auto& d=plan.dispatch();const auto& previous=plan.read();
    if(!d.known||!d.handler_pending||d.cached_opcode!=5||d.next_source_address!=0x497d4||
       (previous.known&&(previous.phase!=AudioStreamReadPhase::Complete||previous.last_sequence>=d.last_sequence))){error="Read child needs SAME actual new dispatcher-selected497D4 handler5";return false;}
    try{auto next=plan;next.read_={};
        if(!next.frame_bound_){NativeDiscQueuePlan captured;const auto index=next.manager().published_coordinate==0x7887c?1u:2u;
            if(!plan_disc_queue(captured,error)||!plan_disc_file(index,d.member,captured,error))return false;
            next.disc_=std::move(captured.queue_);next.file_=std::move(captured.file_);next.sample_=impl_->queue;
            if(impl_->source_runtime_active)next.native_read_=impl_->source_native_read;
        }
        if(!next.disc().known||!next.file_.snapshot().known||!next.sample_.snapshot().known){error="Read child lacks current persistent disc/file/sample owners";return false;}
        const auto last=std::max({next.manager().last_sequence,next.services().last_sequence,d.last_sequence,next.disc().last_sequence,next.native_read().last_sequence,next.sample_.snapshot().last_sequence,next.frame_sequence_floor_});
        if(last==UINT64_MAX){error="Read child sequence exhausted";return false;}
        if(!begin_audio_stream_read(impl_->disc_read_profile,last+1,next.manager_,next.services_,next.disc_,next.read_,error))return false;
        plan=std::move(next);error.clear();return true;
    }catch(const std::exception& e){error=e.what();return false;}
}
bool NativeAudioStartupContext::step_planned_stream_read(NativeStreamDispatchPlan& plan,AudioStreamReadReceipt& out,std::string& error)const{
    if(!current_stream_dispatch_plan(plan,error))return false;
    if(!plan.read().known||!plan.dispatch().handler_pending||plan.dispatch().cached_opcode!=5||plan.dispatch().next_source_address!=0x497d4){error="Read step needs SAME actual pending handler5 child";return false;}
    try{auto next=plan;AudioStreamReadReceipt receipt;
        auto seq=std::max({next.manager().last_sequence,next.services().last_sequence,next.disc().last_sequence,next.read().last_sequence,next.native_read().last_sequence,next.sample_.snapshot().last_sequence,next.frame_sequence_floor_});
        if(seq>UINT64_MAX-8){error="Read continuation sequence exhausted";return false;}++seq;
        if(!step_audio_stream_read(impl_->disc_read_profile,impl_->manager_profile,seq++,impl_->bank_prefix,next.manager_,next.services_,next.disc_,next.read_,receipt,error))return false;
        if(receipt.pending_start){
                if(next.native_read().active){error="Next source read cannot replace an active native file request";return false;}
                OwnedNativeAudioDiscRead started;if(!begin_native_audio_disc_read(impl_->disc_read_profile,seq++,next.file_,next.services_,next.disc_,started,error))return false;
                next.native_read_=std::move(started);
            }
        if(next.read().phase==AudioStreamReadPhase::Complete){
            if(!reconcile_stream_read_engines(seq++,next.manager_,next.services_,next.disc_,next.sample_,next.read_,error)){
                if(next.frame_bound_)if(const char* base=std::getenv("HP1_SOURCE_AUDIO_LIVE_FIXTURES")){
                    const auto path=impl_->source_fixture_root(base)/"read-engine-refusal";std::filesystem::create_directories(path);
                    const std::array<std::pair<const char*,const AudioEngineRegion*>,12> regions{{
                        {"manager_engine",&next.manager().engine},{"services_engine",&next.services().engine},
                        {"disc_engine",&next.disc().engine},{"sample_engine",&next.sample_.snapshot().engine},
                        {"read_before",&next.read().engine_before},{"read_after",&next.read().engine_after},
                        {"manager",&next.manager().manager},{"commands",&next.manager().commands},{"logical",&next.manager().logical_records},
                        {"services",&next.services().records},{"disc_ring",&next.disc().ring},{"sample_ring",&next.sample_.snapshot().ring}}};
                    std::ofstream file(path/"aliases.bin",std::ios::binary);const auto word=[&](std::uint32_t v){for(unsigned b=0;b<4;++b)file.put(char(std::uint8_t(v>>(8*b))));};
                    word(unsigned(regions.size()));for(const auto& entry:regions){const std::string name=entry.first;const auto& r=*entry.second;
                        word(unsigned(name.size()));file.write(name.data(),std::streamsize(name.size()));word(r.coordinate);word(unsigned(r.bytes.size()));
                        file.write(reinterpret_cast<const char*>(r.bytes.data()),std::streamsize(r.bytes.size()));file.write(reinterpret_cast<const char*>(r.known.data()),std::streamsize(r.known.size()));}
                    std::ofstream details(path/"receipt.txt");details<<error<<"\nmanager="<<next.read().manager<<" manager_generation="<<next.read().manager_generation
                        <<" services_generation="<<next.read().services_generation<<" queue_generation="<<next.read().queue_generation<<" read_last_sequence="<<next.read().last_sequence
                        <<" disc_last_sequence="<<next.disc().last_sequence<<" sample_last_sequence="<<next.sample_.snapshot().last_sequence<<" before_after_aliases_are_separate=1\n";
                    if(!file||!details)error+="; actual read-engine refusal export failed";
                }
                return false;
            }
            if(!resume_audio_stream_dispatch_after_read(impl_->cold_profile,impl_->dispatch_profile,impl_->stream_start_profile,impl_->stream_progress_profile,impl_->manager_profile,
                   seq,next.read_,next.physical_,next.manager_,next.services_,next.dispatch_,error))return false;
            if(!reconcile_planned_stream_callback(next,next.read().engine_after,error))return false;
            receipt.complete=true;
        }
        plan=std::move(next);out=receipt;error.clear();return true;
    }catch(const std::exception& e){error=e.what();return false;}
}
bool NativeAudioStartupContext::begin_planned_stream_start(NativeStreamDispatchPlan& plan,std::string& error)const{
    if(!current_stream_dispatch_plan(plan,error))return false;
    const auto& d=plan.dispatch();
    if(!d.known||!d.handler_pending||d.cached_opcode!=2||d.next_source_address!=0x4995c||plan.start().known){error="Stream start needs SAME private dispatcher-selected4995C";return false;}
    try{auto next=plan;const auto last=std::max({next.manager().last_sequence,next.services_.snapshot().last_sequence,d.last_sequence,next.frame_sequence_floor_});
        if(last>UINT64_MAX-4){error="Stream start entry sequence exhausted";return false;}
        const auto captureRoot=std::getenv("HP1_SOURCE_AUDIO_ALLOCATION_CAPTURE");
        std::optional<std::tuple<AudioResourceManagerSnapshot,AudioStreamingServicesSnapshot,AudioEngineRegion>> allocationBefore;
        if(captureRoot)allocationBefore.emplace(next.manager(),next.services_.snapshot(),next.physical_);
        if(!begin_audio_stream_start(impl_->stream_start_profile,last+1,next.manager_,next.services_,next.physical_,impl_->bank_prefix,next.start_,error,&impl_->dispatch_profile,&impl_->manager_profile))return false;
        if(next.start().allocation_failed){
            if(!next.frame_bound_){NativeDiscQueuePlan captured;if(!plan_disc_queue(captured,error))return false;
                next.disc_=std::move(captured.queue_);next.sample_=impl_->queue;}
            if(!reconcile_disc_engine_after_stream_start(last+2,next.manager_,next.services_,next.disc_,next.start_,error,&next.sample_))return false;
            std::cout<<"SOURCE_STREAM_ALLOCATION_FAILED member="<<next.start().member<<" service="<<next.start().service
                <<" acquired="<<next.start().acquired_channels<<" cleanup=49778 source_keyon=0 source_fields_forced=0\n";
            if(captureRoot&&allocationBefore){
                const auto path=std::filesystem::path(captureRoot)/(std::to_string(next.start().member)+"-"+std::to_string(last+1));
                if(std::filesystem::exists(path)||!std::filesystem::create_directories(path))throw std::logic_error("Allocation capture requires fresh directory");
                std::ofstream meta(path/"owners.txt");
                const auto region=[&](const std::string& name,const AudioEngineRegion& r){
                    meta<<name<<' '<<r.coordinate<<' '<<r.bytes.size()<<'\n';
                    std::ofstream bytes(path/(name+".bin"),std::ios::binary),known(path/(name+".known"),std::ios::binary);
                    bytes.write(reinterpret_cast<const char*>(r.bytes.data()),std::streamsize(r.bytes.size()));known.write(reinterpret_cast<const char*>(r.known.data()),std::streamsize(r.known.size()));
                    if(!bytes||!known)throw std::logic_error("Allocation capture region write failed");
                };
                const auto manager=[&](const std::string& name,const AudioResourceManagerSnapshot& m){region(name,m.manager);region(name+"-logical",m.logical_records);region(name+"-commands",m.commands);region(name+"-scratch",m.scratch);region(name+"-auxiliary",m.auxiliary);};
                const auto& before=std::get<0>(*allocationBefore);const auto& services=std::get<1>(*allocationBefore);
                region("engine-before",before.engine);region("physical-before",std::get<2>(*allocationBefore));manager("selected-manager-before",before);region("services-before",services.records);
                region("engine-after",next.manager().engine);region("physical-after",next.physical_);manager("selected-manager-after",next.manager());region("services-after",next.services_.snapshot().records);
                manager("published-manager0",impl_->first_manager.snapshot());manager("published-manager1",impl_->second_manager.snapshot());manager("published-manager2",impl_->third_manager.snapshot());
                region("bank-prefix",impl_->bank_prefix.snapshot().chunk);region("bank-table",impl_->headers.snapshot().table);
                for(unsigned i=0;i<5;++i)region(std::string("bank-header")+std::to_string(i),impl_->headers.snapshot().headers[i]);
                meta<<"failure "<<next.start().member<<' '<<next.start().service<<' '<<next.start().acquired_channels<<' '<<next.frame_bound_<<' '<<last+1<<'\n';
                meta<<"previous_published_frame "<<impl_->source_main_iterations<<' '<<impl_->source_frame_output.frame_sequence<<'\n';
                std::ofstream voices(path/"previous-native-bindings.csv");voices<<"role,physical,logical,stream,clock,bank,sample,pcm_frames,rate,raw_pitch,state,looping,paused,samples,ended,consumed,envelope_phase,envelope_level,envelope_frames\n";
                const auto voice=[&](const char* role,const NativeSourceAudioOutputVoice& v){const auto& q=v.prepared;NativeAudioSnapshot n;NativeAudioProcessingSnapshot processing;
                    if(!impl_->output.snapshot(q.native_voice,n)||!impl_->output.processing_observer_snapshot(q.native_voice,processing))throw std::logic_error("Allocation capture native voice read failed");
                    voices<<role<<','<<q.physical_index<<','<<v.logical_member<<','<<v.stream<<','<<v.clock<<','<<q.bank<<','<<q.sample_index<<','<<q.pcm_frames<<','<<q.nominal_pcm_rate<<','<<q.raw_pitch<<','<<unsigned(n.state)<<','<<n.looping<<','<<n.paused<<','<<n.samples_played<<','<<n.stream_ended<<','<<n.buffer_consumed<<','<<unsigned(processing.envelope_phase)<<','<<processing.envelope_level<<','<<processing.envelope_frames<<'\n';
                };
                for(const auto& v:impl_->source_frame_output.voices)voice("live",v);
                for(const auto& v:impl_->source_frame_output.release_tails)voice("release_tail",v);
                if(!meta||!voices)throw std::logic_error("Allocation capture metadata write failed");
                std::ofstream done(path/"capture-complete.txt");done<<"source_fields_forced=0 previous_published_bindings_not_current_private_plan=1\n";
                if(!done)throw std::logic_error("Allocation capture completion write failed");
            }
        }
        if(next.start().awaiting_read_scheduler){
            if(!next.frame_bound_){
                NativeDiscQueuePlan captured;const auto index=next.manager().published_coordinate==0x7887c?1u:2u;
                // Bind from the UNMODIFIED current owner. The opaque start bridge
                // verifies this is exactly its genuine source engine preimage.
                if(!plan_disc_queue(captured,error)||!plan_disc_file(index,d.member,captured,error))return false;
                next.disc_=std::move(captured.queue_);next.file_=std::move(captured.file_);next.sample_=impl_->queue;
            }else if(!next.disc().known||!next.file_.snapshot().known||!next.sample_.snapshot().known){error="Frame-bound stream start lacks actual retained disc/file/sample owners";return false;}
            const auto sequence=std::max({last+1,next.disc().last_sequence,next.sample_.snapshot().last_sequence});
            if(sequence>UINT64_MAX-2){error="Stream start disc binding sequence exhausted";return false;}
            if(!reconcile_disc_engine_after_stream_start(sequence+1,next.manager_,next.services_,next.disc_,next.start_,error)||
               !begin_audio_stream_read(impl_->disc_read_profile,sequence+2,next.manager_,next.services_,next.disc_,next.read_,error))return false;
        }
        plan=std::move(next);error.clear();return true;
    }catch(const std::exception& e){error=e.what();return false;}
}
bool NativeAudioStartupContext::step_planned_stream_start(NativeStreamDispatchPlan& plan,AudioStreamReadReceipt& out,std::string& error)const{
    if(!current_stream_dispatch_plan(plan,error))return false;
    if(!plan.start().known||!plan.dispatch().handler_pending||plan.dispatch().cached_opcode!=2||plan.dispatch().next_source_address!=0x4995c){error="Stream start step requires genuine pending parent/child";return false;}
    try{auto next=plan;AudioStreamReadReceipt receipt;
        auto sequence=std::max({next.manager().last_sequence,next.services_.snapshot().last_sequence,next.disc().last_sequence,
            next.read().last_sequence,next.start().last_sequence,next.native_read().last_sequence,next.sample_.snapshot().last_sequence,next.frame_sequence_floor_});
        if(sequence>UINT64_MAX-8){error="Stream start continuation sequence exhausted";return false;}
        ++sequence;
        if(!next.start().returned&&next.read().phase!=AudioStreamReadPhase::Complete){
            if(!step_audio_stream_read(impl_->disc_read_profile,impl_->manager_profile,sequence++,impl_->bank_prefix,next.manager_,next.services_,next.disc_,next.read_,receipt,error))return false;
            if(receipt.pending_start){
                if(next.native_read().active){error="Next source start cannot replace an active native file request";return false;}
                OwnedNativeAudioDiscRead started;if(!begin_native_audio_disc_read(impl_->disc_read_profile,sequence++,next.file_,next.services_,next.disc_,started,error))return false;
                next.native_read_=std::move(started);
            }
        }
        if(!next.start().returned&&next.read().phase==AudioStreamReadPhase::Complete){
            if(!resume_audio_stream_start(impl_->stream_start_profile,impl_->manager_profile,sequence++,next.read_,next.manager_,next.services_,next.physical_,next.start_,error)||
               !reconcile_disc_engine_after_stream_start(sequence++,next.manager_,next.services_,next.disc_,next.start_,error,&next.sample_))return false;
        }
        if(next.start().returned){
            if(!resume_audio_stream_dispatch_after_start(impl_->cold_profile,impl_->dispatch_profile,impl_->stream_start_profile,impl_->stream_progress_profile,impl_->manager_profile,
                sequence,next.start_,next.physical_,next.manager_,next.services_,next.dispatch_,error))return false;
            if(!reconcile_planned_stream_callback(next,next.start().engine_after,error))return false;
            receipt.complete=true;
        }
        plan=std::move(next);out=receipt;error.clear();return true;
    }catch(const std::exception& e){error=e.what();return false;}
}
bool NativeAudioStartupContext::consume_planned_stream_disc_sector(NativeStreamDispatchPlan& plan,bool& idle,std::string& error)const{
    if(!current_stream_dispatch_plan(plan,error))return false;
    if(!plan.start().returned||!plan.file_.snapshot().known||!plan.disc().known||plan.disc().pending_start||
       plan.read().phase!=AudioStreamReadPhase::Complete){error="Stream sector delivery requires genuine returned file-backed source start";return false;}
    try{auto next=plan;
        const auto last=std::max({next.manager().last_sequence,next.services().last_sequence,next.disc().last_sequence,
            next.native_read().last_sequence,next.sample_.snapshot().last_sequence});
        if(last>UINT64_MAX-134){error="Stream file delivery sequence exhausted";return false;}
        if(next.native_read().active){
            if(!consume_native_audio_disc_sector(impl_->disc_read_profile,last+1,next.file_,next.services_,next.disc_,next.native_read_,error)||
               !reconcile_manager_after_native_disc_read(last+2,next.disc_,next.native_read_,next.manager_,next.services_,error,&next.sample_))return false;
        }else{
            const auto& engine=next.disc().engine;
            const auto word=[&](unsigned at){if(engine.bytes.size()!=engine.known.size()||at>engine.bytes.size()||4>engine.bytes.size()-at)throw std::logic_error("Stream disc head/tail extent differs");std::uint32_t v=0;for(unsigned b=0;b<4;++b){if(engine.known.at(at+b)!=1)throw std::logic_error("Stream disc head/tail unknown");v|=std::uint32_t(engine.bytes.at(at+b))<<(8*b);}return v;};
            if(word(0x158)==word(0x15c)){idle=true;error.clear();return true;}
            OwnedAudioDiscTick tick;std::vector<OwnedAudioDiscFile> files{next.file_};
            if(!tick_native_audio_disc_queue(impl_->disc_read_profile,last+1,files,next.services_,next.disc_,next.native_read_,tick,error)||
               !reconcile_manager_after_native_disc_tick(tick.snapshot().last_sequence+1,next.disc_,tick,next.manager_,next.services_,error,&next.sample_))return false;
        }
        plan=std::move(next);idle=false;error.clear();return true;
    }catch(const std::exception& e){error=e.what();return false;}
}
bool NativeAudioStartupContext::plan_disc_queue(NativeDiscQueuePlan& out,std::string& error)const{
    if(!impl_||!impl_->state.known||!impl_->stream_globals.native_owner||!impl_->driver.current_thread()||!impl_->scene_finish.snapshot().returned||out.owned()){error="Disc ring binding requires actual current returned scene audio owner and fresh private plan";return false;}
    if(impl_->source_runtime_active||impl_->room_bank.known){
        if(impl_->source_runtime_active){NativeSourceAudioRuntimeSnapshot current;if(!source_audio_runtime_snapshot(current,error))return false;}
        if(!impl_->source_disc.snapshot().known||!same_source_frame_region(impl_->source_disc.snapshot().engine,impl_->tail.snapshot().engine)){
            error="Persistent room/source disc owner differs from current engine";return false;
        }
        try{NativeDiscQueuePlan next;next.owner_=impl_.get();next.owner_device_=impl_->state.device.owner;next.generation_=impl_->state.generation;
            next.expected_tail_=impl_->tail.snapshot().last_sequence;next.queue_=impl_->source_disc;out=std::move(next);error.clear();return true;
        }catch(const std::bad_alloc&){error="Persistent disc owner capture allocation refused";return false;}
    }
    const auto last=std::max(impl_->boot.snapshot().last_sequence,impl_->tail.snapshot().last_sequence);
    if(last==UINT64_MAX){error="Disc queue binding sequence exhausted";return false;}
    NativeDiscQueuePlan next;
    if(!bind_audio_disc_queue(impl_->disc_read_profile,1,last+1,impl_->boot,impl_->tail,next.queue_,error))return false;
    next.owner_=impl_.get();next.owner_device_=impl_->state.device.owner;next.generation_=impl_->state.generation;next.expected_tail_=impl_->tail.snapshot().last_sequence;
    out=std::move(next);error.clear();return true;
}
bool NativeAudioStartupContext::plan_disc_file(unsigned index,std::uint32_t member,NativeDiscQueuePlan& plan,std::string& error)const{
    if(!impl_||!impl_->state.known||!impl_->driver.current_thread()||plan.owner_!=impl_.get()||plan.owner_device_!=impl_->state.device.owner||plan.generation_!=impl_->state.generation||plan.expected_tail_!=impl_->tail.snapshot().last_sequence||
       (index!=1&&index!=2)||!impl_->scene_finish.snapshot().returned||!impl_->stream_globals.native_owner||!impl_->bank_stream_image||!impl_->bank_stream_generation||plan.file().known){error="Disc file view requires actual current owner/private queue and retained WAD image";return false;}
    try{
        const auto& manager=impl_->manager(index).snapshot();const auto& services=impl_->services.snapshot();const auto& engine=impl_->tail.snapshot().engine;
        const auto read=[](const AudioEngineRegion& r,std::uint32_t at){if(at<r.coordinate||std::uint64_t(at-r.coordinate)+4>r.bytes.size()||r.bytes.size()!=r.known.size())throw std::logic_error("Disc file source word outside owned region");std::uint32_t value=0;for(unsigned i=0;i<4;++i){if(r.known.at(at-r.coordinate+i)!=1)throw std::logic_error("Disc file source word unknown");value|=std::uint32_t(r.bytes.at(at-r.coordinate+i))<<(8*i);}return value;};
        if(!manager.known||!services.known||!services.returned||services.tail_generation!=impl_->tail.snapshot().generation||member<manager.logical_records.coordinate||(member-manager.logical_records.coordinate)%76||std::uint64_t(member-manager.logical_records.coordinate)+76>manager.logical_records.bytes.size()||read(manager.logical_records,member+8)!=manager.manager.coordinate)throw std::logic_error("Disc file member/manager/services differ");
        const auto service=read(manager.logical_records,member+0x18);
        if(service<services.records.coordinate||(service-services.records.coordinate)%104||std::uint64_t(service-services.records.coordinate)+104>services.records.bytes.size())throw std::logic_error("Disc file service outside current owner");
        const auto slot=read(services.records,service),identity=read(services.records,service+0x5c);
        if(slot<engine.coordinate+0xdc||(slot-engine.coordinate-0xdc)%36||(slot-engine.coordinate-0xdc)/36>=3||read(engine,slot+0x20)!=identity||!(read(engine,slot+4)&1u))throw std::logic_error("Disc file actual active slot/identity differs");
        const auto buffer=read(engine,slot+0x1c),extent=read(engine,slot+0x18);unsigned count=0;for(const auto& owned:services.buffers)if(owned.coordinate==buffer&&owned.bytes.size()==extent&&owned.known.size()==extent)++count;
        if(count!=1)throw std::logic_error("Disc file actual source slot buffer is not uniquely owned");
        OwnedAudioDiscFile file;file.state_.known=true;file.state_.native_owner=impl_->stream_globals.native_owner;file.state_.image_generation=impl_->bank_stream_generation;file.state_.slot=slot;file.state_.identity=identity;file.state_.image=impl_->bank_stream_image;plan.file_=std::move(file);error.clear();return true;
    }catch(const std::exception& e){error=e.what();return false;}
}
bool NativeAudioStartupContext::plan_stream_refill(unsigned index,std::uint32_t member,NativeStreamRefillPlan& out,std::string& error)const{
    if(!impl_||!impl_->state.known||!impl_->stream_globals.native_owner||!impl_->driver.current_thread()||!impl_->scene_finish.snapshot().returned||(index!=1&&index!=2)||out.owned()){error="Refill requires current returned owner and fresh manager1/2 plan";return false;}
    try{
        NativeStreamRefillPlan next;next.manager_index_=index;next.manager_=impl_->manager(index);next.services_=impl_->services;next.queue_=impl_->queue;next.backend_=impl_->sample_backend;
        next.manager_.state_.engine=next.services_.state_.engine=impl_->tail.snapshot().engine;
        const auto last=std::max({next.manager().last_sequence,next.services().last_sequence,next.queue().last_sequence});if(last==UINT64_MAX){error="Refill entry sequence exhausted";return false;}
        if(!begin_audio_stream_refill(impl_->stream_refill_profile,last+1,member,true,next.manager_,next.services_,next.queue_,next.refill_,error))return false;
        next.owner_=impl_.get();next.owner_device_=impl_->state.device.owner;next.generation_=impl_->state.generation;
        next.expected_manager_=impl_->manager(index).snapshot().last_sequence;next.expected_services_=impl_->services.snapshot().last_sequence;next.expected_queue_=impl_->queue.snapshot().last_sequence;
        out=std::move(next);return true;
    }catch(const std::bad_alloc&){error="Refill owner capture allocation refused";return false;}
}
bool NativeAudioStartupContext::step_stream_refill(NativeStreamRefillPlan& plan,AudioStreamRefillReceipt& out,std::string& error)const{
    if(!impl_||!impl_->state.known||!impl_->stream_globals.native_owner||!impl_->driver.current_thread()||plan.owner_!=impl_.get()||plan.owner_device_!=impl_->state.device.owner||plan.generation_!=impl_->state.generation||
       plan.expected_manager_!=impl_->manager(plan.manager_index_).snapshot().last_sequence||plan.expected_services_!=impl_->services.snapshot().last_sequence||plan.expected_queue_!=impl_->queue.snapshot().last_sequence){error="Refill step stale or foreign owner";return false;}
    const auto last=std::max({plan.manager().last_sequence,plan.services().last_sequence,plan.queue().last_sequence,plan.refill().last_sequence});if(last==UINT64_MAX){error="Refill step sequence exhausted";return false;}
    return step_audio_stream_refill(impl_->stream_refill_profile,impl_->queue_profile,last+1,plan.manager_,plan.services_,plan.queue_,plan.refill_,out,error);
}
bool NativeAudioStartupContext::transfer_stream_refill(NativeStreamRefillPlan& plan,std::string& error)const{
    if(!impl_||!impl_->state.known||!impl_->stream_globals.native_owner||!impl_->driver.current_thread()||plan.owner_!=impl_.get()||plan.owner_device_!=impl_->state.device.owner||plan.generation_!=impl_->state.generation||
       plan.expected_manager_!=impl_->manager(plan.manager_index_).snapshot().last_sequence||plan.expected_services_!=impl_->services.snapshot().last_sequence||plan.expected_queue_!=impl_->queue.snapshot().last_sequence||
       plan.refill().phase!=AudioStreamRefillPhase::AwaitSdk||!plan.queue().pending_transfer){error="Refill SDK needs actual pending call/current owner";return false;}
    try{
        auto next=plan;const auto last=std::max({next.manager().last_sequence,next.queue().last_sequence,next.backend_.snapshot().last_sequence,next.services().last_sequence,next.source_.snapshot().sequence,next.transfer().sequence});
        if(last>UINT64_MAX-3){error="Refill SDK sequence exhausted";return false;}
        if(!transfer_pending_stream_sample(impl_->transfer_profile,impl_->continuation_profile,last+1,next.manager_,next.services_,next.queue_,next.backend_,next.source_,next.transfer_,error))return false;
        plan=std::move(next);return true;
    }catch(const std::bad_alloc&){error="Refill SDK capture allocation refused";return false;}
}
bool NativeAudioStartupContext::plan_stream_completion(std::uint64_t sequence,std::uint32_t member,NativeSceneSoundGroupPlan& plan,std::string& error)const{
    if(!impl_||(plan.manager_index_!=1&&plan.manager_index_!=2)||plan.owner_!=impl_.get()||plan.committed_||plan.expected_sequence_!=impl_->manager(plan.manager_index_).snapshot().last_sequence){error="Stream completion needs actual current manager1/2 plan";return false;}
    try{
        auto next=plan;if(!next.services_.snapshot().known)next.services_=impl_->services;
        AudioKind1StreamCompletionReceipt receipt;
        if(!complete_audio_kind1_stream(impl_->manager_profile,sequence,member,next.manager_,next.services_,receipt,error))return false;
        next.member_=member;next.indexed_request_complete_=true;plan=std::move(next);return true;
    }catch(const std::bad_alloc&){error="Stream completion plan allocation refused";return false;}
}
bool NativeAudioStartupContext::complete_native_stream_member(std::uint32_t member,std::string& error,unsigned managerIndex){
    if((managerIndex!=1&&managerIndex!=2)||!impl_||!impl_->scene_finish.snapshot().returned||!impl_->stream_globals.native_owner){error="Stream completion requires the SAME returned scene audio owner";return false;}
    const auto last=std::max(impl_->manager(managerIndex).snapshot().last_sequence,impl_->services.snapshot().last_sequence);
    if(last>UINT64_MAX-4){error="Stream completion sequence exhausted";return false;}
    try{
        NativeSceneSoundGroupPlan plan;plan.manager_index_=managerIndex;plan.manager_=impl_->manager(managerIndex);plan.services_=impl_->services;
        plan.tail_engine_preimage_=impl_->tail.snapshot().engine;plan.manager_.state_.engine=plan.tail_engine_preimage_;plan.services_.state_.engine=plan.tail_engine_preimage_;
        plan.owner_=impl_.get();plan.expected_sequence_=impl_->manager(managerIndex).snapshot().last_sequence;
        if(!plan_stream_completion(last+1,member,plan,error))return false;
        NativeSceneSoundCommit commit;
        if(!prepare_scene_sound_commit(plan,commit,error))return false;
        if(!publish_scene_sound_commit(plan,commit)){error="Stream completion publication refused";return false;}
    }catch(const std::bad_alloc&){error="Stream completion staging allocation refused";return false;}
    error.clear();return true;
}
NativeMusicSnapshot NativeAudioStartupContext::native_music()const{
    NativeMusicSnapshot out;if(!impl_)return out;
    const auto& s=*impl_;
    out.output=s.music_output_ready;out.starts=s.music_starts;out.completions=s.music_completions;out.failed=s.music_failed;out.refusal=s.music_refusal;
    if(s.music_output_ready){const auto d=s.music_output.device_snapshot();out.volume=s.music_volume;out.mono=d.options_mix_mono;}
    for(const auto& t:s.streams){
        ++out.streams;NativeAudioSnapshot v;const bool known=t.voice.value&&s.music_output.snapshot(t.voice,v);
        if(t.stereo){
            if(out.sample>=0)continue;
            out.sample=t.sample;out.rate=t.rate;out.frames=t.frames;out.paused=t.paused;out.looping=t.looping;out.left=t.left;out.right=t.right;
            if(known){out.playing=v.state==NativeAudioState::Started;out.finished=v.state==NativeAudioState::Finished;out.samples_played=v.samples_played;}
        }else{
            ++out.mono_streams;if(known&&v.state==NativeAudioState::Started)++out.mono_playing;
            if(out.mono_sample<0){out.mono_sample=t.sample;out.mono_left=t.left;out.mono_right=t.right;out.mono_looping=t.looping;}
        }
    }
    return out;
}
bool NativeAudioStartupContext::plan_native_active_envelopes(NativeAudioActiveEnvelopePlan& out,std::string& error) const {
    return collect_native_active_envelopes(impl_->tail,impl_->kind1_voice,impl_->state.native_bank_released,out,error);
}
bool NativeAudioStartupContext::collect_native_active_envelopes(const OwnedAudioServiceTail& current_tail,const OwnedAudioKind1Voice& current_voice,bool bank_detached,NativeAudioActiveEnvelopePlan& out,std::string& error) const {
    const auto& state=impl_->state;const auto& tail=current_tail.snapshot();const auto& voice=current_voice.snapshot();
    if(!state.known||!impl_->driver.current_thread()||impl_->frame_flush_failed||
       !state.frame_flush.known||!state.frame_flush.returned||!state.frame_flush.native_keyon_admitted||
       state.frame_prefix.flush_pending||state.frame_prefix.next_source_address!=0x4A454||
       !tail.known||!voice.known||tail.generation!=state.generation||voice.generation!=tail.generation||
       tail.engine.coordinate!=voice.engine.coordinate||tail.engine.bytes!=voice.engine.bytes||tail.engine.known!=voice.engine.known){
        error="Active envelope plan needs genuine completed current firstflush and canonical owners";return false;
    }
    auto read=[](const AudioEngineRegion& r,unsigned at,std::uint32_t& value){
        if(r.bytes.size()!=r.known.size()||at>r.bytes.size()||4>r.bytes.size()-at)return false;
        value=0;for(unsigned j=0;j<4;++j){if(!r.known[at+j])return false;value|=std::uint32_t(r.bytes[at+j])<<(8*j);}return true;
    };
    std::uint32_t keyon=0,head=0;
    if(!read(tail.engine,0x24,keyon)||keyon||!read(tail.engine,0x18,head)||
       voice.physical_records.bytes.size()!=24*84||voice.physical_records.known.size()!=24*84){
        error="Current postkeyon active envelope list unavailable";return false;
    }
    try{
        NativeAudioActiveEnvelopePlan plan;plan.generation=state.generation;plan.source_sequence=tail.last_sequence;
        const auto& pool=voice.physical_records;std::array<bool,24> seen{};unsigned visited=0;
        while(head){
            if(head<pool.coordinate||(head-pool.coordinate)%84||(head-pool.coordinate)/84>=24){error="Active envelope link outside private pool";return false;}
            const auto off=head-pool.coordinate,index=off/84;
            std::uint32_t next=0,stored=0,source_index=0,mask=0,dirty=0;
            if(seen[index]||!read(pool,off,next)||!read(pool,off+0x10,stored)||!read(pool,off+0x0C,source_index)||
               source_index!=index||!read(pool,off+0x14,mask)||mask!=(1u<<index)||!read(pool,off+0x18,dirty)||dirty||
               (index!=22&&index!=23)){
                error="Current envelope plan needs unique clean native22/23 nodes";return false;
            }
            seen[index]=true;visited|=mask;
            NativeAudioActiveEnvelopeQuery query;query.physical_coordinate=head;query.physical_index=index;query.previous_value=stored;
            if(stored==0xFFFFFFFF){
                //47E00 skips482F0 for the actual source sentinel; no zero read.
                query.source_sentinel_skipped=true;query.raw_return=stored;
            }else{
                NativeAudioSnapshot native;NativeAudioProcessingSnapshot processing;bool consumed=false;
                if(index==22){NativePreparedBankVoiceSnapshot bank;if(!prepared_native_bank_voice_snapshot(bank,error))return false;
                    native=bank.native;processing=bank.processing;consumed=bank.source_keyon_consumed;
                }else{NativePreparedClockVoiceSnapshot clock;if(!prepared_native_clock_voice_snapshot(clock,error))return false;
                    native=clock.clock.native;processing=clock.processing;consumed=clock.source_keyon_consumed;
                }
                if(!observe_admitted_native_envelope(native,processing,consumed,query,error))return false;
            }
            plan.queries.push_back(query);head=next;
        }
        if(visited!=(bank_detached?0x800000u:0xC00000u)){error="Current envelope plan needs complete real admitted source membership";return false;}
        plan.known=true;out=std::move(plan);error.clear();return true;
    }catch(const std::bad_alloc&){error="Active envelope plan allocation refused without source mutation";return false;}
}
bool NativeAudioStartupContext::advance_native_repeated_audio_frame(std::string& error){
    if(!impl_->state.known||!impl_->driver.current_thread()||impl_->frame_flush_failed||!impl_->driver.bound()||impl_->driver.pending()||
       !impl_->state.frame_flush.known||!impl_->state.frame_flush.returned||!impl_->state.frame_flush.native_keyon_admitted||
       impl_->state.frame_prefix.flush_pending||impl_->state.frame_prefix.next_source_address!=0x4A454||
       impl_->state.repeated_frames_completed==std::numeric_limits<std::uint64_t>::max()){
        error="Repeated frame requires completed genuine firstflush/current owner and drained observed IRQ events";return false;
    }
    try{
        auto first=impl_->first_manager;auto second=impl_->second_manager;auto third=impl_->third_manager;
        auto t=impl_->tail;auto services=impl_->services;auto v=impl_->kind1_voice;auto k=impl_->kind1;auto i=impl_->irq;
        auto b=impl_->sample_backend;auto q=impl_->queue;auto ts=impl_->transfer_services;
        const auto last=std::max({first.snapshot().last_sequence,second.snapshot().last_sequence,third.snapshot().last_sequence,
            t.snapshot().last_sequence,services.snapshot().last_sequence,v.snapshot().last_sequence,k.snapshot().last_sequence,
            i.snapshot().last_sequence,b.snapshot().last_sequence,q.snapshot().last_sequence,ts.snapshot().last_sequence});
        if(last>std::numeric_limits<std::uint64_t>::max()-0x400010ull){error="Repeated source frame sequence exhausted";return false;}
        // Manager engine regions are historical mirrors. Bind the current same
        // owned canonical region before executing any callback, never stale IRQ48.
        first.state_.engine=second.state_.engine=third.state_.engine=t.snapshot().engine;
        NativeAudioRepeatedFrameReceipt receipt;receipt.ordinal=impl_->state.repeated_frames_completed+1;
        if(!execute_audio_frame_prefix(impl_->frame_profile,last+1,impl_->bank_prefix,impl_->bank_group,first,second,third,
            t,services,v,k,i,receipt.prefix,error))return false;
        unsigned detach_count=0;std::uint32_t detached_physical=0;
        for(const auto& event:receipt.prefix.completion_events)if(event.detached){++detach_count;detached_physical=event.physical;}
        if(detach_count>1||(detach_count&&impl_->state.native_bank_released)){
            error="Current native lifecycle only owns one bank release";return false;
        }
        const bool bank_detached=impl_->state.native_bank_released||detach_count;
        if(detach_count){
            NativePreparedBankVoiceSnapshot terminal;
            if(!prepared_native_bank_voice_snapshot(terminal,error))return false;
            if(detached_physical!=terminal.physical_coordinate||!terminal.source_keyon_consumed||
               !terminal.native.stream_ended||!terminal.native.buffer_consumed||terminal.native.state!=NativeAudioState::Finished||
               terminal.processing.envelope_phase!=NativeEnvelopePhase::Finished||terminal.processing.envelope_level){
                error="Bank source detach needs genuine finite native completion before release";return false;
            }
        }
        if(!receipt.prefix.callbacks_completed||!receipt.prefix.flush_pending||receipt.prefix.native_yield||
           receipt.prefix.next_source_address!=0x47D78||receipt.prefix.physical.known||
           v.snapshot().physical_records.coordinate!=impl_->kind1_voice.snapshot().physical_records.coordinate||
           (!detach_count&&(v.snapshot().physical_records.bytes!=impl_->kind1_voice.snapshot().physical_records.bytes||
           v.snapshot().physical_records.known!=impl_->kind1_voice.snapshot().physical_records.known))){
            error="Repeated frame changed voice attributes or awaits unsupported callback continuation";return false;
        }
        auto read=[](const AudioEngineRegion& r,unsigned at,std::uint32_t& value){
            if(r.bytes.size()!=r.known.size()||at>r.bytes.size()||4>r.bytes.size()-at)return false;
            value=0;for(unsigned j=0;j<4;++j){if(!r.known[at+j])return false;value|=std::uint32_t(r.bytes[at+j])<<(8*j);}return true;
        };
        auto engine=t.snapshot().engine;
        std::uint32_t inactive=0,head=0,keyon=0,keyoff=0,deferred=0,reverb=0,mask=0;
        if(!read(engine,0x10,inactive)||inactive!=(detach_count?detached_physical:0u)||!read(engine,0x18,head)||!read(engine,0x24,keyon)||keyon||
           !read(engine,0x28,keyoff)||keyoff||!read(engine,0x34,deferred)||deferred||!read(engine,0x7C,reverb)||reverb||
           !read(engine,0x2C,mask)||(mask&0x80000000u)){
            error="Repeated currentflush needs real inactive0/deferred0/keyon0/keyoff0/unchanged clean reverb";return false;
        }
        // Mandatory47D8C pump sees the prefix's current canonical engine.
        if(!impl_->renew_queue(q,t,b,receipt.prefix.last_sequence+1,error))return false;
        const auto pump_last=std::max({q.snapshot().last_sequence,b.snapshot().last_sequence,ts.snapshot().last_sequence});
        AudioTransferCompletionCall call;
        call.current_queue_and_backend_observed=call.current_global_engine_observed=call.exclusive_services_observed=true;
        call.queue_generation=q.snapshot().generation;call.backend_generation=b.snapshot().generation;
        call.services_generation=ts.snapshot().generation;call.sequence=pump_last+1;
        if(!pump_audio_transfer_completion(impl_->completion_profile,call,b,q,ts,receipt.flush.pump,error))return false;
        if(!receipt.flush.pump.returned||receipt.flush.pump.return_value!=0xFFFFFFFF||receipt.flush.pump.deferred||receipt.flush.pump.started_next||
           q.snapshot().engine.bytes!=engine.bytes||q.snapshot().engine.known!=engine.known){error="Repeated native pump changed source outside supported idle branch";return false;}
        // Prefix/pump proved the physical preimage unchanged. Observe native
        // envelopes NOW, in actual47DF8 order, on this same owned physical list.
        if(!collect_native_active_envelopes(t,v,bank_detached,receipt.envelopes,error))return false;
        receipt.envelopes.source_sequence=receipt.prefix.last_sequence;
        auto pool=v.snapshot().physical_records;receipt.flush.writes.reserve(16);
        for(const auto& query:receipt.envelopes.queries){
            if(head!=query.physical_coordinate){error="Repeated envelope/source active order differs";return false;}
            const auto off=head-pool.coordinate;std::uint32_t next=0,dirty=0,stored=0;
            if(!read(pool,off,next)||!read(pool,off+0x18,dirty)||dirty||!read(pool,off+0x10,stored)||stored!=query.previous_value){
                error="Repeated source node changed before envelope store";return false;
            }
            ++receipt.flush.active_nodes;
            if(query.source_sentinel_skipped)++receipt.flush.envelope_queries_skipped;
            else{
                if(!query.native_observed){error="Repeated envelope read has no native producer";return false;}
                for(unsigned j=0;j<4;++j){pool.bytes[off+0x10+j]=std::uint8_t(query.raw_return>>(8*j));pool.known[off+0x10+j]=1;}
                receipt.flush.writes.push_back({0x47E18,head+0x10,query.raw_return,4,false});
            }
            head=next;
        }
        if(head){error="Repeated flush active list not fully handled";return false;}
        std::uint32_t raw_return=0;std::vector<std::uint32_t> migrated;
        migrate_source_inactive(engine,pool,receipt.flush.writes,migrated,raw_return);

        const auto sequence=std::max({q.snapshot().last_sequence,b.snapshot().last_sequence,ts.snapshot().last_sequence,receipt.prefix.last_sequence})+1;
        receipt.flush.known=receipt.flush.returned=true;receipt.flush.generation=impl_->state.generation;receipt.flush.sequence=sequence;
        receipt.flush.frame_sequence=receipt.prefix.last_sequence;receipt.flush.engine_coordinate=engine.coordinate;
        receipt.flush.raw_return=raw_return;receipt.flush.reverb_mask=mask;
        v.state_.physical_records=std::move(pool);
        t.state_.engine=services.state_.engine=v.state_.engine=k.state_.storage.engine=i.state_.engine=engine;
        t.state_.last_sequence=services.state_.last_sequence=v.state_.last_sequence=k.state_.last_sequence=i.state_.last_sequence=sequence;
        k.state_.storage.last_sequence=sequence;b.state_.last_sequence=sequence;
        first.state_.last_sequence=second.state_.last_sequence=third.state_.last_sequence=sequence;
        first.state_.engine=second.state_.engine=third.state_.engine=engine;
        if(!impl_->renew_queue(q,t,b,sequence+1,error))return false;
        receipt.prefix.flush_pending=false;receipt.prefix.next_source_address=0x4A454;
        receipt.known=receipt.returned=true;
        auto state=impl_->updated_state(t,k,v,services,b,q);
        state.first_manager=first.snapshot();state.second_manager=second.snapshot();state.third_manager=third.snapshot();
        state.repeated_frames_completed=receipt.ordinal;state.last_repeated_frame=std::move(receipt);
        state.native_bank_released=bank_detached;
        static_assert(std::is_nothrow_move_assignable_v<NativeAudioStartupSnapshot>);
        if(detach_count&&!impl_->output.release(impl_->prepared_bank_voice.native_voice)){
            impl_->frame_flush_failed=true;error="Native bank release failed; source preimages retained/lifecycle poisoned";return false;
        }
        if(detach_count)impl_->prepared_bank_voice={};
        // First prefix/keyon receipts stay historical. No native Start/keyon or
        // command-cache update on this keyon0 path; only current source commits.
        impl_->first_manager=std::move(first);impl_->second_manager=std::move(second);impl_->third_manager=std::move(third);
        impl_->tail=std::move(t);impl_->services=std::move(services);impl_->kind1_voice=std::move(v);impl_->kind1=std::move(k);
        impl_->irq=std::move(i);impl_->sample_backend=std::move(b);impl_->queue=std::move(q);impl_->transfer_services=std::move(ts);
        impl_->state=std::move(state);reconcile_source_runtime_after_commit();error.clear();return true;
    }catch(const std::bad_alloc&){error="Repeated source frame allocation refused before publication";return false;}
}
bool NativeAudioStartupContext::flush_native_audio_frame(std::string& error){
    error.clear();
    if(impl_->frame_flush_failed||impl_->state.frame_flush.known||!impl_->driver.current_thread()||
       !impl_->driver.bound()||impl_->driver.pending()){
        error="Current flush requires pending owned frame/no prior completion or undelivered clock events";return false;
    }
    try{
        NativeFrameAttributePlan attrs;AudioKeyCommandPlan keyon;AudioReverbMaskPlan mask;
        NativePreparedBankVoiceSnapshot bank;NativePreparedClockVoiceSnapshot clock;
        if(!plan_native_audio_frame_attributes(attrs,error)||!plan_native_frame_keyon(keyon,error)||
           !plan_native_frame_reverb_mask(mask,error)||!prepared_native_bank_voice_snapshot(bank,error)||
           !prepared_native_clock_voice_snapshot(clock,error))return false;
        if(keyon.buffered_route||mask.buffered_route||attrs.nodes.size()!=2||
           bank.physical_index!=22||clock.physical_index!=23||!bank.processing.envelope_enabled||
           !clock.processing.envelope_enabled||bank.processing.processing_error||clock.processing.processing_error||
           !bank.native.mono_matrix_observed||!clock.clock.native.mono_matrix_observed||
           bank.native.requested_mono_matrix!=bank.requested_gains||
           clock.clock.native.requested_mono_matrix!=std::array<float,2>{{0,0}}||
           std::abs(bank.native.frequency_ratio-bank.requested_frequency_ratio)>0.000001f||
           clock.clock.native.frequency_ratio!=1||!bank.native.reverb_send_attached||
           !bank.native.reverb_matrix_observed||clock.clock.native.reverb_send_attached||
           bank.native.requested_reverb_matrix[0]!=bank.requested_gains[0]||
           bank.native.requested_reverb_matrix[1]!=bank.requested_gains[1]||
           bank.reverb.native.processing_error||!bank.reverb.native.original_filters){
            error="Current flush requires exact prepared22/23 native attribute/envelope/rate/wet effects";return false;
        }
        auto read=[](const AudioEngineRegion& r,unsigned off,std::uint32_t& value){
            if(r.bytes.size()!=r.known.size()||off>r.bytes.size()||4>r.bytes.size()-off)return false;
            value=0;for(unsigned j=0;j<4;++j){if(!r.known[off+j])return false;value|=std::uint32_t(r.bytes[off+j])<<(8*j);}return true;
        };
        const auto& original=impl_->tail.snapshot().engine;
        std::uint32_t inactive=0,head=0,dirty_mask=0;
        if(!read(original,0x10,inactive)||inactive||!read(original,0x18,head)||!read(original,0x2C,dirty_mask)){
            error="Current native flush needs genuine known empty inactive list";return false;
        }
        auto t=impl_->tail;auto v=impl_->kind1_voice;auto b=impl_->sample_backend;
        auto k=impl_->kind1;auto i=impl_->irq;auto services=impl_->services;auto q=impl_->queue;
        auto first=impl_->first_manager;auto second=impl_->second_manager;auto third=impl_->third_manager;
        auto transfer_services=impl_->transfer_services;
        const auto pump_last=std::max({q.snapshot().last_sequence,b.snapshot().last_sequence,transfer_services.snapshot().last_sequence});
        if(pump_last>std::numeric_limits<std::uint64_t>::max()-4){error="Native flush pump sequence exhausted";return false;}
        AudioTransferCompletionCall pump_call;
        pump_call.current_queue_and_backend_observed=pump_call.current_global_engine_observed=pump_call.exclusive_services_observed=true;
        pump_call.queue_generation=q.snapshot().generation;pump_call.backend_generation=b.snapshot().generation;
        pump_call.services_generation=transfer_services.snapshot().generation;pump_call.sequence=pump_last+1;
        AudioTransferCompletionResult pump;
        if(!pump_audio_transfer_completion(impl_->completion_profile,pump_call,b,q,transfer_services,pump,error))return false;
        if(!pump.returned||pump.return_value!=0xFFFFFFFF||pump.started_next||pump.deferred||
           q.snapshot().engine.bytes!=original.bytes||q.snapshot().engine.known!=original.known){
            error="Current flush pump requires genuine zero-deferred original branch";return false;
        }
        auto engine=original;auto pool=v.snapshot().physical_records;
        if(pool.bytes.size()!=24*84||pool.known.size()!=pool.bytes.size()){
            error="Current flush physical pool extent differs";return false;
        }
        NativeAudioFrameFlushReceipt receipt;receipt.generation=impl_->state.generation;
        receipt.frame_sequence=impl_->state.frame_prefix.last_sequence;receipt.engine_coordinate=engine.coordinate;
        receipt.keyon_mask=keyon.mask;receipt.reverb_mask=mask.return_value;
        receipt.pump=pump;receipt.writes.reserve(24);
        auto store=[&](AudioEngineRegion& r,unsigned off,std::uint32_t value,unsigned pc){
            for(unsigned j=0;j<4;++j){r.bytes[off+j]=std::uint8_t(value>>(8*j));r.known[off+j]=1;}
            receipt.writes.push_back({pc,r.coordinate+off,value,4,false});
        };
        auto control=[&](unsigned pc,unsigned at,unsigned value){
            if(at%2||at/2>=b.state_.controls.registers.size())return false;
            b.state_.controls.registers[at/2]=std::uint16_t(value);b.state_.controls.register_known[at/2]=1;
            receipt.writes.push_back({pc,at,value,2,true});return true;
        };
        std::array<bool,24> seen{};std::uint32_t visited_mask=0;
        for(const auto& node:attrs.nodes){
            if(head!=node.physical_coordinate||head<pool.coordinate||(head-pool.coordinate)%84){error="Current flush active order differs";return false;}
            const auto off=head-pool.coordinate,index=off/84;
            std::uint32_t node_mask=0,next=0,flags=0;
            if(index>=24||seen[index]||!read(pool,off,next)||!read(pool,off+0x14,node_mask)||
               !read(pool,off+0x18,flags)||flags!=node.dirty_flags||node_mask!=(1u<<index)||
               !(node_mask&keyon.mask)||!node.lowering_returned||node.address_division_break){
                error="Current flush needs unique dirty keyon nodes and genuine envelope-query skip";return false;
            }
            seen[index]=true;visited_mask|=node_mask;++receipt.active_nodes;++receipt.envelope_queries_skipped;
            for(const auto& request:node.requests){
                bool bound=false;
                if(index==bank.physical_index){
                    switch(request.kind){
                    case AudioAttributeKind::Pitch:bound=request.value==bank.raw_pitch;break;
                    case AudioAttributeKind::LeftVolume:bound=float((request.value&0x4000)?int(request.value)-0x8000:int(request.value))/16384.0f==bank.requested_gains[0];break;
                    case AudioAttributeKind::RightVolume:bound=float((request.value&0x4000)?int(request.value)-0x8000:int(request.value))/16384.0f==bank.requested_gains[1];break;
                    case AudioAttributeKind::StartAddress:bound=request.adjusted_byte_address==bank.start_byte_address;break;
                    case AudioAttributeKind::LoopAddress:bound=request.adjusted_byte_address==bank.loop_byte_address;break;
                    case AudioAttributeKind::Adsr1:bound=request.value==bank.adsr1;break;
                    case AudioAttributeKind::Adsr2:bound=request.value==bank.adsr2;break;
                    }
                }else if(index==clock.physical_index){
                    if(request.kind==AudioAttributeKind::Pitch)bound=request.value==clock.raw_pitch;
                    if(request.kind==AudioAttributeKind::StartAddress)bound=request.adjusted_byte_address==clock.start_byte_address;
                    if(request.kind==AudioAttributeKind::LoopAddress)bound=request.adjusted_byte_address==clock.loop_byte_address;
                }
                if(!bound||!control(request.source_store_pc,request.register_offset,request.value)){
                    error="Current source attribute lacks exact real renderer backing";return false;
                }
            }
            store(pool,off+0x18,0,0x47DDC);head=next;
        }
        if(head||visited_mask!=keyon.mask){error="Current flush active list contains unhandled nodes";return false;}
        // Preserve original ordering in the staged receipt: pre-clear reverb
        // dirty before its native-backed mask effect, keyon clear after activation.
        store(engine,0x2C,dirty_mask&0x7FFFFFFF,0x47E88);
        for(const auto& write:mask.writes)if(!write.native_control||!control(write.pc,write.coordinate,write.value)){
            error="Current source mask write binding differs";return false;
        }
        for(const auto& write:keyon.writes){
            if(write.native_control){if(!control(write.pc,write.coordinate,write.value)){error="Current native keyon control extent differs";return false;}}
            else receipt.writes.push_back({write.pc,write.coordinate,write.value,write.width,false});
        }
        store(engine,0x24,0,0x47EAC);
        const auto last=std::max({t.snapshot().last_sequence,v.snapshot().last_sequence,b.snapshot().last_sequence,
            k.snapshot().last_sequence,i.snapshot().last_sequence,services.snapshot().last_sequence,q.snapshot().last_sequence,
            first.snapshot().last_sequence,second.snapshot().last_sequence,third.snapshot().last_sequence});
        if(last>std::numeric_limits<std::uint64_t>::max()-2){error="Native flush sequence exhausted";return false;}
        const auto sequence=last+1;receipt.sequence=sequence;receipt.known=receipt.returned=receipt.native_keyon_admitted=true;
        // RawV0=0 is the genuine known inactivehead10 load, not a default success.
        receipt.raw_return=inactive;
        t.state_.engine=engine;t.state_.backend=b.state_.controls;t.state_.last_sequence=sequence;
        v.state_.engine=engine;v.state_.physical_records=std::move(pool);v.state_.last_sequence=sequence;
        k.state_.storage.engine=engine;k.state_.storage.last_sequence=k.state_.last_sequence=sequence;
        i.state_.engine=engine;i.state_.controls=b.state_.controls;i.state_.last_sequence=sequence;
        services.state_.engine=engine;services.state_.last_sequence=sequence;b.state_.last_sequence=sequence;
        first.state_.engine=second.state_.engine=third.state_.engine=engine;
        first.state_.last_sequence=second.state_.last_sequence=third.state_.last_sequence=sequence;
        if(!impl_->renew_queue(q,t,b,last+2,error))return false;
        auto state=impl_->updated_state(t,k,v,services,b,q);
        state.first_manager=first.snapshot();state.second_manager=second.snapshot();state.third_manager=third.snapshot();
        state.key_commands.controls=keyon.controls;state.key_commands.reverb_mask=mask.pair;
        state.frame_flush=std::move(receipt);state.frame_prefix.flush_pending=false;
        state.frame_prefix.next_source_address=0x4A454; // real caller continuation after JAL47D78
        const std::vector<NativeAudioVoiceId> ids{bank.native_voice,clock.clock.native_voice};
        static_assert(std::is_nothrow_move_assignable_v<NativeAudioStartupSnapshot>);
        static_assert(std::is_nothrow_move_assignable_v<OwnedAudioServiceTail>&&std::is_nothrow_move_assignable_v<OwnedAudioKind1Voice>&&
            std::is_nothrow_move_assignable_v<OwnedAudioSampleBackend>&&std::is_nothrow_move_assignable_v<OwnedAudioKind1Prefix>&&
            std::is_nothrow_move_assignable_v<OwnedAudioKind1IRQ>&&std::is_nothrow_move_assignable_v<OwnedAudioStreamingServices>&&
            std::is_nothrow_move_assignable_v<OwnedAudioStreamQueue>&&std::is_nothrow_move_assignable_v<OwnedAudioResourceManager>&&
            std::is_nothrow_move_assignable_v<OwnedAudioTransferServices>);
        // All staged memory, snapshots and registry preparation are ready before
        // the irreversible audio commit. Refusal preserves source preimages;
        // backend error poisons activation and destroys batch voices (native policy).
        if(!impl_->output.start_group(ids,error)){if(impl_->output.device_snapshot().group_activation_failed)impl_->frame_flush_failed=true;return false;}
        impl_->driver.begin_voice(impl_->clock_voice,clock.first_source_chunk);
        impl_->prepared_bank_voice.source_keyon_consumed=true;impl_->prepared_clock_voice.source_keyon_consumed=true;
        impl_->transfer_services=std::move(transfer_services);
        impl_->tail=std::move(t);impl_->kind1_voice=std::move(v);impl_->sample_backend=std::move(b);
        impl_->kind1=std::move(k);impl_->irq=std::move(i);impl_->services=std::move(services);impl_->queue=std::move(q);
        impl_->first_manager=std::move(first);impl_->second_manager=std::move(second);impl_->third_manager=std::move(third);
        impl_->state=std::move(state);reconcile_source_runtime_after_commit();error.clear();return true;
    }catch(const std::bad_alloc&){
        if(impl_->output.device_snapshot().group_activation_failed){impl_->frame_flush_failed=true;error="Native activation backend failed/poisoned; source preimages retained";}
        else error="Native flush preflight allocation refused; source state unchanged";
        return false;
    }
}
bool NativeAudioStartupContext::plan_native_frame_reverb_mask(AudioReverbMaskPlan& out,std::string& error) const {
    AudioKeyCommandPlan keyon;if(!plan_native_frame_keyon(keyon,error))return false;
    const auto& commands=impl_->state.key_commands;const auto& tail=impl_->tail.snapshot();
    const auto& backend=impl_->sample_backend.snapshot().controls;
    const auto& engine=tail.engine;
    if(engine.bytes.size()!=engine.known.size()||engine.bytes.size()<0x80){error="Reverb mask current engine extent unavailable";return false;}
    auto read=[&](unsigned offset,std::uint32_t& word){word=0;for(unsigned j=0;j<4;++j){if(!engine.known[offset+j])return false;word|=std::uint32_t(engine.bytes[offset+j])<<(8*j);}return true;};
    std::uint32_t dirty=0,attributes=0;
    if(!read(0x7C,attributes)||attributes||!read(0x2C,dirty)||!(dirty&0x80000000)){
        error="Reverb mask plan needs genuine skipped reverb attrs and pending dirty mask";return false;
    }
    for(unsigned i=0;i<2;++i){const unsigned slot=0x198/2+i;
        if(!commands.reverb_mask.known[i]||!tail.backend.register_known[slot]||!backend.register_known[slot]||
           commands.reverb_mask.value[i]!=tail.backend.registers[slot]||commands.reverb_mask.value[i]!=backend.registers[slot]){
            error="Current original reverb mask pair not retained coherently";return false;
        }
    }
    if((dirty&0xFFFFFF)!=impl_->prepared_bank_voice.reverb.voice_mask){error="Reverb mask differs from current native prepared routing";return false;}
    return plan_audio_reverb_mask(impl_->reverb_mask_profile,8,dirty&0x7FFFFFFF,commands.controls,commands.reverb_mask,out,error);
}
bool NativeAudioStartupContext::plan_native_frame_keyon(AudioKeyCommandPlan& out,std::string& error) const {
    const auto& commands=impl_->state.key_commands;
    const auto& bank=impl_->prepared_bank_voice;const auto& clock=impl_->prepared_clock_voice;
    const auto device=impl_->output.device_snapshot();
    if(!impl_->driver.current_thread()||!commands.known||!commands.initial_idle_keyoff_admitted||
       commands.generation!=impl_->state.generation||commands.native_owner!=device.owner||device.group_activation_failed||
       !bank.prepared||bank.adsr_pending||bank.reverb_pending||bank.source_keyon_consumed||
       !clock.prepared||clock.source_keyon_consumed||bank.generation!=commands.generation||clock.generation!=commands.generation||
       bank.frame_sequence!=impl_->state.frame_prefix.last_sequence||clock.frame_sequence!=bank.frame_sequence){
        error="Current frame keyon plan needs live current source controls and both prepared renderers";return false;
    }
    NativeFrameAttributePlan attributes;if(!plan_native_audio_frame_attributes(attributes,error))return false;
    const auto& engine=impl_->tail.snapshot().engine;std::uint32_t mask=0;
    if(engine.bytes.size()!=engine.known.size()||engine.bytes.size()<0x28){error="Current source keyon mask extent unavailable";return false;}
    for(unsigned i=0;i<4;++i){if(!engine.known[0x24+i]){error="Current source keyon mask unknown";return false;}
        mask|=std::uint32_t(engine.bytes[0x24+i])<<(8*i);}
    if(bank.physical_index>=24||clock.physical_index>=24||bank.physical_index==clock.physical_index||
       mask!=((1u<<bank.physical_index)|(1u<<clock.physical_index))){
        error="Current keyon mask contains unbound or missing prepared voice";return false;
    }
    NativeAudioSnapshot bank_native,clock_native;
    if(bank.native_voice.owner!=device.owner||!impl_->clock_voice.value||impl_->clock_voice.owner!=device.owner||
       !impl_->output.snapshot(bank.native_voice,bank_native)||!impl_->output.snapshot(impl_->clock_voice,clock_native)||
       bank_native.playback_admitted||clock_native.playback_admitted||bank_native.buffer_started||clock_native.buffer_started||
       bank_native.samples_played||clock_native.samples_played){
        error="Current keyon plan requires genuinely unadmitted live native submissions";return false;
    }
    return plan_audio_key_command(impl_->key_command_profile,1,mask,commands.controls,out,error);
}
bool NativeAudioStartupContext::prepared_native_bank_voice_snapshot(NativePreparedBankVoiceSnapshot& out,std::string& error) const {
    if(!impl_->driver.current_thread()||!impl_->prepared_bank_voice.prepared) {
        error="Native bank voice has no current owned preparation";return false;
    }
    auto next=impl_->prepared_bank_voice;
    if(!impl_->output.snapshot(next.native_voice,next.native)){error="Prepared native voice unavailable";return false;}
    if(!next.adsr_pending && !impl_->output.processing_observer_snapshot(next.native_voice,next.processing)) {
        error="Prepared native envelope unavailable";return false;
    }
    if(next.reverb.prepared&&!impl_->output.native_reverb_snapshot(next.reverb.native)) {
        error="Prepared native reverb unavailable";return false;
    }
    next.device=impl_->output.device_snapshot();out=next;error.clear();return true;
}
bool NativeAudioStartupContext::attach_prepared_native_bank_envelope(std::string& error) {
    error.clear();auto& prepared=impl_->prepared_bank_voice;
    if(!impl_->driver.current_thread()||!prepared.prepared||!prepared.adsr_pending||
       prepared.generation!=impl_->state.generation||prepared.frame_sequence!=impl_->state.frame_prefix.last_sequence||
       !impl_->state.frame_prefix.flush_pending) {
        error="Native bank envelope requires current unconsumed prepared frame";return false;
    }
    if(!impl_->output.attach_native_envelope(prepared.native_voice,prepared.adsr1,prepared.adsr2,error))return false;
    prepared.adsr_pending=false;return true;
}
bool NativeAudioStartupContext::prepare_native_frame_bank_reverb(std::string& error) {
    error.clear();auto& prepared=impl_->prepared_bank_voice;
    if(!impl_->driver.current_thread()||!prepared.prepared||prepared.adsr_pending||!prepared.reverb_pending||
       impl_->reverb_binding_failed||prepared.source_keyon_consumed||prepared.reverb.prepared||
       prepared.generation!=impl_->state.generation||prepared.frame_sequence!=impl_->state.frame_prefix.last_sequence) {
        error="Bank reverb requires current unconsumed prepared/enveloped frame";return false;
    }
    NativeFrameAttributePlan plan;if(!plan_native_audio_frame_attributes(plan,error))return false;
    const auto& tail=impl_->tail.snapshot();const auto& b=tail.backend;
    const auto& current=impl_->sample_backend.snapshot().controls;
    const auto read=[](const AudioEngineRegion& region,std::size_t at,unsigned width,std::uint32_t& value){
        if(region.bytes.size()!=region.known.size()||at>region.bytes.size()||width>region.bytes.size()-at)return false;
        value=0;for(unsigned j=0;j<width;++j){if(!region.known[at+j])return false;value|=std::uint32_t(region.bytes[at+j])<<(8*j);}return true;
    };
    std::uint32_t flags=0,mode=0,left=0,right=0,mask=0;
    constexpr unsigned control=0x1AA/2;
    if(!b.mode_known||!b.workspace_known||!b.volumes_known||!b.enabled_known||b.reverb_enabled>1||
       !read(tail.engine,0x7C,4,flags)||flags||!read(tail.engine,0x80,4,mode)||mode!=1||mode!=b.mode||
       b.workspace!=0xFB28||!read(tail.engine,0x84,2,left)||left!=b.volume_left||
       !read(tail.engine,0x86,2,right)||right!=b.volume_right||
       !read(tail.engine,0x2C,4,mask)||!(mask&0x80000000u)||
       (mask&0xFFFFFFu&~impl_->state.bank_physical.physical_mask)||
       !b.register_known[control]||!current.register_known[control]||
       ((b.registers[control]>>7)&1)!=b.reverb_enabled||
       ((current.registers[control]>>7)&1)!=b.reverb_enabled) {
        error="Current Room/depth/write-control/mask binding not qualified";return false;
    }
    NativePreparedBankReverbSnapshot next;next.mode=mode;next.workspace=b.workspace;
    next.voice_mask=mask&0xFFFFFFu;next.depth={{std::uint16_t(left),std::uint16_t(right)}};
    next.source_writes_enabled=b.reverb_enabled!=0;
    for(unsigned j=0;j<32;++j){const unsigned index=0x1C0/2+j;
        if(!b.register_known[index]||!current.register_known[index]||b.registers[index]!=current.registers[index]) {
            error="Current original preset has unknown or divergent control words";return false;
        }
        next.preset[j]=current.registers[index];
    }
    if(next.preset[2]==0x8000){error="Original reverb hardware-IIR quirk unsupported";return false;}
    NativeAudioSnapshot voice;
    if(!impl_->output.snapshot(prepared.native_voice,voice)||voice.playback_admitted||voice.buffer_started) {
        error="Original bank reverb cannot bind a started native voice";return false;
    }
    if(!impl_->output.configure_native_original_reverb(next.workspace,next.preset,error))return false;
    if(!impl_->output.set_native_reverb_depth(next.depth[0],next.depth[1],true,error)||
       !impl_->output.set_native_original_reverb_writes(next.source_writes_enabled,error)||
       !impl_->output.attach_native_reverb_send(prepared.native_voice,
           (next.voice_mask&impl_->state.bank_physical.physical_mask)?1.0f:0.0f,error)) {
        // Native graph may be partial after a backend routing failure. Keep
        // original source state pending and refuse retries on this context;
        // its destructor owns complete native cleanup. No success is forged.
        impl_->reverb_binding_failed=true;return false;
    }
    next.prepared=true;prepared.reverb=next;prepared.reverb_pending=false;return true;
}
bool NativeAudioStartupContext::prepare_native_frame_bank_voice(std::string& error) {
    error.clear();const auto& group=impl_->bank_group.snapshot();const auto& source=impl_->state;
    if(impl_->prepared_bank_voice.prepared||impl_->source_frame_output.prepared||impl_->source_frame_output_failed||impl_->clock_voice.value||impl_->output.device_snapshot().live_voices||
       !group.known||!group.allocated||!group.sample_bound||group.completed_channels!=1||
       group.generation!=source.generation||group.manager_generation!=impl_->first_manager.snapshot().generation||
       !source.bank_physical.known||!source.bank_physical.acquired||!source.bank_launch.known||
       !source.bank_launch.source_keyon_requested||source.bank_physical.logical_coordinate!=group.root_coordinate) {
        error="Bank voice preparation requires current singleton physical/frame binding and unused native output";return false;
    }
    NativeFrameAttributePlan plan;if(!plan_native_audio_frame_attributes(plan,error))return false;
    const AudioAttributeLoweringResult* node=nullptr;
    for(const auto& entry:plan.nodes)if(entry.physical_coordinate==source.bank_physical.physical_coordinate)node=&entry;
    if(!node||!node->lowering_returned||node->requests.size()!=7||source.bank_physical.physical_index>=24) {
        error="Bank voice selected seven-field current plan unavailable";return false;
    }
    const auto known_word=[](const AudioEngineRegion& r,std::size_t at,std::uint32_t& v){
        if(r.bytes.size()!=r.known.size()||at>r.bytes.size()||4>r.bytes.size()-at)return false;
        v=0;for(unsigned j=0;j<4;++j){if(!r.known[at+j])return false;v|=std::uint32_t(r.bytes[at+j])<<(8*j);}return true;
    };
    std::uint32_t keyon=0;
    if(!known_word(impl_->tail.snapshot().engine,0x24,keyon)||!(keyon&source.bank_physical.physical_mask)) {
        error="Bank voice source keyon request missing from current engine";return false;
    }
    const std::array<AudioAttributeKind,7> order{{AudioAttributeKind::Pitch,AudioAttributeKind::LeftVolume,
        AudioAttributeKind::RightVolume,AudioAttributeKind::StartAddress,AudioAttributeKind::LoopAddress,
        AudioAttributeKind::Adsr1,AudioAttributeKind::Adsr2}};
    for(unsigned j=0;j<7;++j)if(node->requests[j].kind!=order[j]||node->requests[j].voice_index!=source.bank_physical.physical_index) {
        error="Bank voice plan order/index inconsistent";return false;
    }
    const auto& a=node->requests;
    if((a[1].value&0x8000)||(a[2].value&0x8000)||a[0].value==0||a[0].value>0x3FFF||
       a[0].value!=source.bank_rate.pitch||a[3].adjusted_byte_address!=source.bank_launch.start||
       a[4].adjusted_byte_address!=source.bank_launch.loop||a[5].value!=source.bank_launch.adsr1||a[6].value!=source.bank_launch.adsr2) {
        error="Bank voice sweep/zero/high pitch or launch fields require a different renderer";return false;
    }
    const auto& prefix=impl_->bank_prefix.snapshot();
    if(group.bank<1||group.bank>2){error="Bank voice retained bank outside supported source domain";return false;}
    const auto& layout=prefix.original_layout.banks[group.bank-1];
    const auto at=std::uint64_t(layout.table.offset)+std::uint64_t(group.sample_index)*20;
    std::uint32_t start=0;
    if(group.sample_index>=layout.count||at>std::numeric_limits<std::size_t>::max()||
       std::uint64_t(prefix.chunk.coordinate)+at!=group.descriptor_coordinate||
       !known_word(prefix.chunk,std::size_t(at)+16,start)||start!=a[3].adjusted_byte_address) {
        error="Bank voice physical start not bound to current mutated sample descriptor";return false;
    }
    NativeAudioVoiceId submitted;
    try {
        NativePcmAudio pcm;if(!decode_native_bank_one_shot(group.bank,group.sample_index,pcm,error))return false;
        NativePreparedBankVoiceSnapshot prepared;prepared.generation=source.generation;prepared.frame_sequence=plan.frame_sequence;
        prepared.physical_coordinate=node->physical_coordinate;prepared.physical_index=source.bank_physical.physical_index;
        prepared.bank=group.bank;prepared.sample_index=group.sample_index;prepared.pcm_frames=pcm.samples.size()/pcm.channels;
        prepared.nominal_pcm_rate=pcm.sample_rate;prepared.start_byte_address=a[3].adjusted_byte_address;prepared.loop_byte_address=a[4].adjusted_byte_address;
        prepared.raw_pitch=a[0].value;prepared.adsr1=a[5].value;prepared.adsr2=a[6].value;
        // Explicit native flat-phase gain policy: signed15 /16384. Sweep and
        // envelope rendering are separate; no baked envelope is fabricated.
        for(unsigned j=0;j<2;++j){const auto raw=a[1+j].value;const auto signed15=raw>=0x4000?std::int32_t(raw)-0x8000:std::int32_t(raw);prepared.requested_gains[j]=float(signed15)/16384.0f;}
        prepared.requested_frequency_ratio=float((44100.0*prepared.raw_pitch/4096.0)/pcm.sample_rate);
        prepared.pcm_fnv1a=14695981039346656037ULL;
        for(auto sample:pcm.samples){const auto u=std::uint16_t(sample);prepared.pcm_fnv1a=(prepared.pcm_fnv1a^std::uint8_t(u))*1099511628211ULL;prepared.pcm_fnv1a=(prepared.pcm_fnv1a^std::uint8_t(u>>8))*1099511628211ULL;}
        if(!impl_->output.submit(std::move(pcm),1,submitted,error))return false;
        NativeMonoRoutingReceipt routing;
        if(!impl_->output.set_mono_routing(submitted,prepared.requested_gains[0],prepared.requested_gains[1],plan.frame_sequence,routing,error)||
           !impl_->output.set_frequency_ratio(submitted,prepared.requested_frequency_ratio,error)) {
            impl_->output.release(submitted);return false;
        }
        prepared.native_voice=submitted;prepared.prepared=true;impl_->prepared_bank_voice=prepared;return true;
    }catch(const std::bad_alloc&){if(submitted.value)impl_->output.release(submitted);error="Bank voice preparation allocation refused";return false;}
}

bool NativeAudioStartupContext::advance_native_audio_frame_prefix(std::string& error){
    if(!impl_->state.known||!impl_->driver.current_thread()||!impl_->caller_return.snapshot().returned||
       impl_->state.frame_prefix.known||impl_->state.bank_physical.known||impl_->state.manager_dispatch.known||impl_->state.cold_stream_dispatch[0].known){
        error="Frame prefix requires private fresh callback phase; previous frame awaits real flush";return false;
    }
    const auto last=std::max({impl_->first_manager.snapshot().last_sequence,impl_->second_manager.snapshot().last_sequence,
        impl_->third_manager.snapshot().last_sequence,impl_->tail.snapshot().last_sequence,impl_->services.snapshot().last_sequence,
        impl_->kind1_voice.snapshot().last_sequence,impl_->kind1.snapshot().last_sequence,impl_->irq.snapshot().last_sequence,
        impl_->queue.snapshot().last_sequence});
    if(last>std::numeric_limits<std::uint64_t>::max()-0x400002ull){error="Frame sequence exhausted";return false;}
    try {
        auto first=impl_->first_manager;auto second=impl_->second_manager;auto third=impl_->third_manager;
        auto tail=impl_->tail;auto services=impl_->services;auto voice=impl_->kind1_voice;auto prefix=impl_->kind1;
        auto irq=impl_->irq;auto queue=impl_->queue;AudioFramePrefixReceipt receipt;
        if(!execute_audio_frame_prefix(impl_->frame_profile,last+1,impl_->bank_prefix,impl_->bank_group,first,second,third,
            tail,services,voice,prefix,irq,receipt,error)||!impl_->renew_queue(queue,tail,impl_->sample_backend,receipt.last_sequence+1,error))return false;
        auto state=impl_->updated_state(tail,prefix,voice,services,impl_->sample_backend,queue);
        state.first_manager=first.snapshot();state.second_manager=second.snapshot();state.third_manager=third.snapshot();state.frame_prefix=receipt;
        if(receipt.physical.known){state.bank_physical=receipt.physical;state.bank_gain=receipt.gain;state.bank_rate=receipt.rate;
            state.bank_launch=receipt.launch;state.manager_child_return=receipt.parent;}
        impl_->first_manager=std::move(first);impl_->second_manager=std::move(second);impl_->third_manager=std::move(third);
        impl_->tail=std::move(tail);impl_->services=std::move(services);impl_->kind1_voice=std::move(voice);
        impl_->kind1=std::move(prefix);impl_->irq=std::move(irq);impl_->queue=std::move(queue);impl_->state=std::move(state);reconcile_source_runtime_after_commit();
        error.clear();return true;
    }catch(const std::bad_alloc&){error="Frame public snapshot allocation refused before publication";return false;}
}

bool NativeAudioStartupContext::initialize(const std::filesystem::path& gam,OwnedFrontEndHeap& heap,
    std::uint64_t generation,std::uint64_t sequence,std::string& error){
    auto fail=[&](const char* text){error=text;return false;};
    if(impl_->state.known||!generation||generation==std::numeric_limits<std::uint64_t>::max()||!heap.snapshot().known||heap.snapshot().execution_stopped||
       sequence<=heap.snapshot().last_sequence||sequence>std::numeric_limits<std::uint64_t>::max()-512)
        return fail("Native audio startup requires a fresh context and current owned heap/order");
    try {
        AudioEngineBootstrapProfile bp;AudioServiceRecordsProfile rp;
        AudioServiceTailProfile tp;AudioAddressArenaProfile ap;
        AudioStreamingServicesProfile sp;AudioBankHeadersProfile fp;
        AudioResourceManagerProfile mp;AudioStreamProgressProfile streamProgressProfile;AudioStreamRefillProfile streamRefillProfile;AudioDiscReadProfile discReadProfile;
        AudioKind1PrefixProfile kp;AudioGeneratedStreamProfile gp;AudioKind1VoiceProfile vp;
        if(!prepare_audio_engine_bootstrap(gam,bp,error)||!prepare_audio_service_records(gam,rp,error)||
           !prepare_audio_service_tail(gam,tp,error)||!prepare_audio_address_arena(gam,ap,error)||
           !prepare_audio_streaming_services(gam,sp,error)||!prepare_audio_bank_headers(gam,fp,error)||
           !prepare_audio_resource_manager(gam,mp,error)||!prepare_audio_stream_progress(gam,streamProgressProfile,error)||!prepare_audio_stream_refill(gam,streamRefillProfile,error)||!prepare_audio_disc_read(gam,discReadProfile,error)||!prepare_audio_kind1_prefix(gam,kp,error)||
           !prepare_audio_generated_stream(gam,gp,error)||!prepare_audio_kind1_voice(gam,vp,error))return false;
        std::ifstream file(gam,std::ios::binary);
        std::vector<std::uint8_t> bytes((std::istreambuf_iterator<char>(file)),{});
        std::uint64_t hash=14695981039346656037ull;
        for(auto b:bytes)hash=(hash^b)*1099511628211ull;
        if(bytes.size()!=432128||hash!=0x01AC5FBD8197D1C9ull)
            return fail("Native startup original source changed between profile and data reads");
        auto word=[&](unsigned pc){const auto o=pc-0xF800;
            return std::uint32_t(bytes[o])|(std::uint32_t(bytes[o+1])<<8)|
                (std::uint32_t(bytes[o+2])<<16)|(std::uint32_t(bytes[o+3])<<24);};
        // Exact r142 source producers, rather than unity pitch or fixture values.
        if(word(0x691D4)!=0x24063FFF||word(0x691D8)!=0x24050200||
           word(0x66E24)!=0x3404C000||word(0x69204)!=0x28820018)
            return fail("Native startup voice producer differs");
        // 24 original physical slots, plus retained release and unstarted
        // replacement owners. Temporary host objects do not allocate PS1 slots.
        if(!impl_->output.initialize(error,72))return false;
        const auto device=impl_->output.device_snapshot();
        if(!device.initialized||!device.owner||device.live_voices||device.voices_ever_submitted||
           !device.output_channels||!device.output_sample_rate)
            return fail("Native startup device is not an actual fresh empty Windows output");
        AudioKeyCommandProfile key_profile;if(!prepare_audio_key_command(gam,key_profile,error))return false;
        AudioReverbMaskProfile mask_profile;if(!prepare_audio_reverb_mask(gam,mask_profile,error))return false;
        // Adapt exact fresh66E04 software stores to this exclusive native owner.
        // These are executed assignments, not arbitrary BSS/default observations.
        if(word(0x66EC0)!=0xAC200F08||word(0x66EC8)!=0xAC200F34||
           word(0x66ED0)!=0xAC200F30||word(0x66ED8)!=0xAC200F68||word(0x7593C)!=0x1F801C00||
           word(0x69168)!=0xA4400198||word(0x6916C)!=0xA440019A)
            return fail("Fresh audio command producers/current control binding differ");
        NativeAudioCommandState commands;commands.generation=generation;commands.native_owner=device.owner;
        commands.controls.key_cache=0;commands.controls.key_cache_known=true; //66EC0
        commands.controls.pending_flags=0;commands.controls.pending_flags_known=true; //66EC8
        commands.controls.pending_key_mask=0;commands.controls.pending_key_mask_known=true; //66ED0
        commands.controls.route=0;commands.controls.route_known=true; //66ED8
        commands.reset_last_source_address=0x66ED8;
        // Exact fresh69038 SHzero producers for typed native mask controls.
        commands.reverb_mask.value={0,0};commands.reverb_mask.known={true,true};
        commands.mask_init_last_source_address=0x6916C;
        // Diagnostic source coordinate identifies typed native controls; no MMIO.
        commands.controls.sdk_base=word(0x7593C);commands.controls.sdk_base_known=true;
        if(!plan_audio_key_command(key_profile,0,0xFFFFFF,commands.controls,commands.initial_keyoff,error))return false;
        if(commands.initial_keyoff.buffered_route||commands.initial_keyoff.writes.size()!=3||
           commands.initial_keyoff.return_value!=0)return fail("Fresh idle keyoff plan differs");
        // Actual fresh output has no native submissions; all24 native idle slots
        // need no fabricated playback end. Preserve exact software/control effects.
        commands.controls=commands.initial_keyoff.controls;commands.initial_idle_keyoff_admitted=true;commands.known=true;
        // No XAudio2 voice has ever existed in this owned device. Its source-facing
        // 24 idle slots are initialized here: current gains/envelope and loop are
        // an explicit native policy. These are not PS1 hardware observations.
        NativeAudioStartupSnapshot s;s.generation=generation;s.device=device;
        s.native_idle_read_policy=true;s.key_commands=commands;
        for(unsigned v=0;v<24;++v){auto& read=s.voices[v];read.voice=v;
            read.ordered_reads_observed=true;read.shift_known=true;read.address_shift=3;
            read.known.fill(1);
            read.values={0,0,0,0,0x3FFF,0xC000,0xC000,0,0x0200,0,0,0};
            read.conversion.current_tables_match_shipped_observed=true;
        }
        std::copy_n(bytes.begin()+(0x7597C-0xF800),16,s.initial_sample.begin());
        // Actual fresh69038 voice-register initialization (691D0..6920C).
        // Qualify the complete 24-slot loop, including its stride and bound;
        // do not infer unwritten registers from native idle observations.
        // Original startup5B2D0 clears [78AD4,88744), including7CB3C.
        // This never-written mode word selects speech request flags45 at526A4.
        const std::uint32_t bssInit[]={0x3C020008,0x24428AD4,0x3C030009,0x24638744,
            0xAC400000,0x24420004,0x0043082B,0x1420FFFC,0};
        for(unsigned i=0;i<9;++i)if(word(0x5B2D0+4*i)!=bssInit[i])
            return fail("Original text speech mode initialization producer differs");
        if(word(0x52690)!=0x8C63CB3C||word(0x526A4)!=0x2402002D||
           word(0x526B0)!=0x2402007F||word(0x526BC)!=0x24021000)
            return fail("Original text speech request constants differ");
        impl_->source_text_mode_qualified=true;
        const std::uint32_t voiceInit[]={0x00002021,0x24063FFF,0x24050200,0x3C030007,
            0x8C63593C,0x00000000,0xA4600000,0xA4600002,0xA4660004,0xA4650006,
            0xA4600008,0xA460000A,0x24840001,0x28820018,0x1440FFF7,0x24630010};
        for(unsigned i=0;i<16;++i)if(word(0x691D0+4*i)!=voiceInit[i])
            return fail("Fresh SDK voice-register initialization producer differs");
        // Fresh source software producers: shift3, SDK listNULL, gate0,
        // current workspace table0, callbackNULL and final init controlC000.
        AudioTailBackendState controls;controls.shift=3;controls.shift_known=true;
        controls.list_binding_known=true;controls.sdk_list_coordinate=0;
        controls.gate_known=true;controls.reverb_gate=0;
        controls.workspace_known=true;controls.workspace=word(0x7599C);
        controls.callback_known=true;controls.callback=0;
        const std::uint16_t initialVoiceRegisters[]={0,0,0x3FFF,0x0200,0,0};
        for(unsigned voice=0;voice<24;++voice)for(unsigned reg=0;reg<6;++reg){
            const auto index=voice*8+reg;
            controls.registers[index]=initialVoiceRegisters[reg];
            controls.register_known[index]=1;
        }
        controls.register_known[0x1AA/2]=1;controls.registers[0x1AA/2]=0xC000;
        controls.register_known[0x198/2]=controls.register_known[0x19A/2]=1;
        controls.registers[0x198/2]=controls.registers[0x19A/2]=0;
        for(const auto& write:commands.initial_keyoff.writes)if(write.native_control){
            controls.register_known[write.coordinate/2]=1;
            controls.registers[write.coordinate/2]=std::uint16_t(write.value);
        }
        // Fresh native context has no owned engine. This is a typed native
        // cold-domain condition, not a fabricated observation of PS1 RAM.
        if(impl_->boot.snapshot().known||impl_->tail.snapshot().known||impl_->headers.snapshot().known||
           impl_->caller_return.snapshot().known||impl_->bank_prefix.snapshot().known)
            return fail("Cold frontend reset requires no previous private native engine");
        if(word(0x4C558)!=0x0C01318F||word(0x4A70C)!=0x10800008||
           word(0x4C694)!=0xAF8012A8||word(0x4C698)!=0xAF8012AC)
            return fail("Frontend cold reset source producer differs");
        NativeAudioColdResetSnapshot reset;reset.generation=generation;reset.sequence=sequence;
        reset.native_owner=device.owner;reset.caller=0x4C558;reset.source_return=0x4C6A4;
        reset.native_fresh_engine_policy=true;
        reset.clear_callers={0x4C658,0x4C66C,0x4C680};
        const std::uint32_t resetBases[]={0x78878,0x78884,0x7B5C0};
        const unsigned resetSizes[]={12,20,44};
        for(unsigned i=0;i<3;++i){reset.cleared[i].coordinate=resetBases[i];
            reset.cleared[i].bytes.assign(resetSizes[i],0);reset.cleared[i].known.assign(resetSizes[i],1);}
        reset.writes={{0x4C68C,0x78898,0,4,false},{0x4C690,0x7889C,0,4,false},
            {0x4C694,0x788A0,0,4,false},{0x4C698,0x788A4,0,4,false},
            {0x4C69C,0x78874,0,4,false},{0x4C6A0,0x788A8,0,4,false}};
        reset.known=reset.returned=true;
        NativeSceneStreamGlobals globals;globals.known=true;globals.generation=generation;
        globals.last_sequence=sequence;globals.native_owner=device.owner;
        globals.auxiliary=globals.directory=0;globals.auxiliary_writer=0x4C694;globals.directory_writer=0x4C698;
        auto next_heap=heap;OwnedAudioEngineBootstrap boot;OwnedAudioServiceRecords records;
        OwnedAudioAddressArena arena;OwnedAudioServiceTail tail;
        AudioEngineBootstrapCall bc;bc.observed=true;bc.platform_return_observed=true;
        bc.engine_slot_null_observed=reset.returned&&reset.native_fresh_engine_policy;bc.caller_config_producer_observed=true;
        bc.source_address=0x4A5F0;bc.caller_address=0x4C580;bc.generation=generation;
        bc.heap_generation=heap.snapshot().generation;bc.sequence=sequence;
        if(!execute_audio_engine_bootstrap(bp,bc,next_heap,boot,error))return false;
        AudioAddressArenaInitializeCall ac;ac.observed=true;ac.source_address=0x46B6C;
        ac.descriptor_coordinate=0x7879C;ac.lower=0x1010;ac.upper=0x80000;
        ac.generation=generation;ac.sequence=sequence+2;AudioAddressArenaResult ar;
        if(!initialize_audio_address_arena(ap,ac,arena,ar,error))return false;
        AudioServiceRecordsInput ri;ri.current_engine_binding_observed=true;ri.config24_observed=true;
        // Native keyoff/wait admission: no native voice has ever been submitted,
        // so no voice completion is invented and no display wait is emulated.
        ri.keyoff608A8_return_observed=commands.initial_idle_keyoff_admitted;ri.wait5B5F8_return_observed=true;
        ri.stable_engine_storage_observed=true;ri.generation=generation;
        ri.heap_generation=heap.snapshot().generation;ri.sequence=sequence+2;
        ri.engine=boot.snapshot().engine;ri.voice_reads=s.voices;
        if(!execute_audio_service_records(rp,ri,next_heap,records,error))return false;
        AudioServiceTailInput ti;ti.current_prefix_observed=true;ti.exclusive_stable_backend_observed=true;
        ti.current_tables_match_shipped_observed=true;ti.current_arena_binding_observed=true;
        ti.generation=generation;ti.prefix_generation=generation;ti.heap_generation=heap.snapshot().generation;
        ti.arena_generation=generation;ti.sequence=sequence+3;ti.backend=std::move(controls);
        if(!execute_audio_service_tail(tp,ti,records,next_heap,arena,tail,error))return false;
        // Continue the same private native engine at the actual selected caller,
        // using its produced count2. No public snapshot is used to mint ownership.
        OwnedAudioStreamingServices services;OwnedAudioBankHeaders headers;
        AudioStreamingServicesCall sc;
        sc.actual4A4A0_entry_observed=sc.current_global_engine_binding_observed=
            sc.exclusive_current_heap_arena_engine_observed=true;
        sc.generation=generation;sc.tail_generation=tail.snapshot().generation;
        sc.heap_generation=next_heap.snapshot().generation;sc.arena_generation=arena.snapshot().generation;
        sc.count=2;sc.caller_address=0x4A6DC;sc.outer_caller_address=0x4C580;
        sc.sequence=std::max({tail.snapshot().last_sequence,next_heap.snapshot().last_sequence,
                              arena.snapshot().last_sequence})+1;
        if(!execute_audio_streaming_services(sp,sc,tail,next_heap,arena,services,error))return false;
        if(services.snapshot().source_allocation_failed||services.snapshot().completed_services!=2)
            return fail("Native startup two streaming services could not be allocated");
        // Genuine private whole-helper receipt establishes the recovered return;
        // this is not the tail-only47C58 receipt used by the earlier prototype.
        auto step=std::max({services.snapshot().last_sequence,tail.snapshot().last_sequence,
                            next_heap.snapshot().last_sequence,arena.snapshot().last_sequence})+1;
        if(!resume_audio_engine_after_streaming_services(sp,step,tail,next_heap,arena,services,error))return false;
        ++step;
        if(!execute_audio_bank_headers_after_engine(fp,generation,step,tail,next_heap,services,headers,error))return false;
        // This context owns the fresh shared command scratch. No prior source
        // writer is claimed: only the actual SH/SW producer will mark bytes known.
        AudioEngineRegion scratch;scratch.coordinate=0x79484;
        scratch.bytes.resize(16);scratch.known.resize(16);
        OwnedAudioResourceManager first_manager;
        step=std::max({services.snapshot().last_sequence,tail.snapshot().last_sequence,
                       next_heap.snapshot().last_sequence})+1;
        if(!execute_first_audio_resource_manager(mp,generation,step,scratch,tail,next_heap,services,first_manager,error))return false;
        if(first_manager.snapshot().source_allocation_failed||!first_manager.snapshot().return_value)
            return fail("Native startup first resource manager allocation failed");
        s.first_manager=first_manager.snapshot();
        OwnedAudioKind1Prefix kind1;
        step=std::max({first_manager.snapshot().last_sequence,services.snapshot().last_sequence,
                       next_heap.snapshot().last_sequence,arena.snapshot().last_sequence})+1;
        if(!execute_audio_kind1_prefix(kp,generation,step,first_manager,tail,next_heap,arena,services,kind1,error))return false;
        if(kind1.snapshot().source_failed)return fail("Native startup kind1 reservation failed");
        // A reserved native coordinate for the owned automatic 64-byte source,
        // not an assertion about the original PS1 stack pointer. Heap storage
        // must remain below this private scratch window while transfers use it.
        constexpr std::uint32_t native_pattern_coordinate=0x1FFF80;
        if(std::uint64_t(next_heap.snapshot().frontier)+76>native_pattern_coordinate)
            return fail("Native generated pattern coordinate overlaps current heap");
        OwnedAudioGeneratedStream generated;OwnedAudioSampleBackend sample_backend;
        OwnedAudioStreamQueue queue;OwnedAudioTransferServices transfer_services;
        step=std::max({kind1.snapshot().last_sequence,tail.snapshot().last_sequence,
                       next_heap.snapshot().last_sequence,arena.snapshot().last_sequence})+1;
        AudioSampleBackendBinding binding;
        binding.current_tail_observed=binding.exclusive_stable_backend_observed=true;
        binding.generation=generation;binding.tail_generation=tail.snapshot().generation;binding.sequence=step;
        binding.transfer_mode_known=binding.alignment_enabled_known=true;
        // Qualified fresh69038 source controls: DMA mode0, alignment2/unit8/mask7,
        // address0200. Native copy bus state starts0 and acknowledges synchronously;
        // this is explicit software policy, not a captured hardware DPCR preimage.
        binding.transfer_mode=0;binding.alignment_enabled=2;
        binding.alignment_unit_known=binding.alignment_mask_known=true;
        binding.alignment_unit=8;binding.alignment_mask=7;
        binding.transfer_address_known=true;binding.transfer_address=0x200;
        binding.bus_delay_known=true;binding.bus_delay=0;
        if(!begin_audio_kind1_generated_stream(kp,gp,binding,native_pattern_coordinate,step,tail,kind1,
               queue,sample_backend,transfer_services,generated,error))return false;
        // Native storage becomes available after its binding. Materialize the
        // earlier source SDK initial16-byte effect BEFORE first queued copy;
        // do not replay/fabricate original FIFO/DMA events or hardware timing.
        AudioSdkSeedProfile seed_profile;
        if(!prepare_audio_sdk_seed(gam,seed_profile,error))return false;
        step=std::max(sample_backend.snapshot().last_sequence,tail.snapshot().last_sequence)+1;
        if(!materialize_native_audio_sdk_seed(seed_profile,step,tail,sample_backend,s.sdk_seed,error))return false;
        for(unsigned block=0;block<33;++block){
            step=std::max({generated.snapshot().last_sequence,queue.snapshot().last_sequence,
                           sample_backend.snapshot().last_sequence,transfer_services.snapshot().last_sequence})+1;
            if(!advance_audio_generated_stream(gp,step,queue,sample_backend,transfer_services,generated,error))return false;
        }
        step=std::max({generated.snapshot().last_sequence,queue.snapshot().last_sequence,
                       sample_backend.snapshot().last_sequence,services.snapshot().last_sequence})+1;
        if(!resume_audio_kind1_after_generated_stream(step,kind1,generated,queue,sample_backend,tail,services,error))return false;
        OwnedAudioKind1Voice kind1_voice;++step;
        if(!execute_audio_kind1_voice(vp,generation,step,records,kind1,next_heap,tail,services,kind1_voice,error))return false;
        // The source voice kernel has advanced non-queue engine fields. Renew
        // the idle owned queue from the SAME private canonical tail, rather than
        // committing its older pre-voice engine capture as a current owner.
        auto engine_word=[&](std::size_t offset,std::uint32_t& value){
            const auto& region=queue.snapshot().engine;value=0;
            if(offset+4>region.bytes.size()||region.known.size()!=region.bytes.size())return false;
            for(unsigned b=0;b<4;++b){if(!region.known[offset+b])return false;
                value|=std::uint32_t(region.bytes[offset+b])<<(8*b);}
            return true;
        };
        std::uint32_t critical=0,head=0,end=0;
        if(queue.snapshot().pending_transfer||sample_backend.snapshot().event_pending||
           !sample_backend.snapshot().event_consumed||!generated.snapshot().returned||
           !engine_word(0x30,critical)||critical||!engine_word(0x38,head)||!engine_word(0x3C,end)||head!=end||
           queue.snapshot().engine.coordinate!=tail.snapshot().engine.coordinate||
           queue.snapshot().ring.coordinate!=tail.snapshot().ring.coordinate||
           queue.snapshot().ring.bytes!=tail.snapshot().ring.bytes||queue.snapshot().ring.known!=tail.snapshot().ring.known)
            return fail("Native voice-to-queue renewal requires genuine completed idle transfers and the same ring");
        AudioStreamEnqueueProfile qp;if(!prepare_audio_stream_enqueue(gam,qp,error))return false;
        AudioStreamQueueBinding qb;qb.current_tail_binding_observed=qb.exclusive_stable_regions_observed=true;
        qb.generation=queue.snapshot().generation+1;qb.tail_generation=tail.snapshot().generation;qb.sequence=step+1;
        if(!bind_audio_stream_queue(qp,qb,tail,queue,error))return false;
        s.queue=queue.snapshot();
        s.native_copy_control_policy=true;s.kind1=kind1.snapshot();s.generated=generated.snapshot();
        s.sample_backend=sample_backend.snapshot();s.kind1_voice=kind1_voice.snapshot();
        s.services=services.snapshot();s.headers=headers.snapshot();
        s.tail=tail.snapshot();s.known=true;
        if(!prepare_audio_attribute_lowering(gam,impl_->attribute_profile,error)||!prepare_audio_frame_prefix(gam,impl_->frame_profile,error)||!prepare_audio_kind1_cold_dispatch(gam,impl_->cold_profile,error)||!prepare_audio_bank_channel_launch(gam,impl_->launch_profile,error)||!prepare_audio_bank_active_rate(gam,impl_->rate_profile,error)||!prepare_audio_bank_active_gain(gam,impl_->gain_profile,error)||!prepare_audio_bank_physical(gam,impl_->physical_profile,error)||!prepare_audio_manager_dispatch(gam,impl_->dispatch_profile,error)||!prepare_audio_bank_request(gam,impl_->request_profile,error)||!prepare_audio_kind1_irq(gam,impl_->irq_profile,error)||!prepare_audio_stream_enqueue(gam,impl_->queue_profile,error)||
           !prepare_audio_reverb_mode(gam,impl_->reverb_mode_profile,error)||!prepare_audio_stream_start(gam,impl_->stream_start_profile,error)||!prepare_audio_bank_load_prefix(gam,impl_->bank_profile,error)||!prepare_audio_menu_bank(gam,impl_->menu_profile,error)||
           !prepare_audio_engine_shutdown(gam,impl_->shutdown_profile,error)||
           !prepare_audio_address_arena(gam,impl_->arena_profile,error)||!prepare_native_audio_room_bank(gam,impl_->room_profile,error)||!prepare_audio_sample_transfer(gam,impl_->transfer_profile,error)||
           !prepare_audio_transfer_continuation(gam,impl_->continuation_profile,error)||!prepare_audio_transfer_completion(gam,impl_->completion_profile,error))return false;
        // Source controls are requested data. Reverb/voice effects are not claimed
        // rendered just because the reconstructed constructor returned.
        impl_->boot=std::move(boot);impl_->records=std::move(records);
        impl_->arena=std::move(arena);impl_->tail=std::move(tail);
        impl_->services=std::move(services);impl_->headers=std::move(headers);
        impl_->first_manager=std::move(first_manager);
        impl_->heap=next_heap;impl_->manager_profile=mp;impl_->stream_progress_profile=streamProgressProfile;impl_->stream_refill_profile=streamRefillProfile;impl_->disc_read_profile=discReadProfile;
        impl_->kind1=std::move(kind1);impl_->generated=std::move(generated);
        impl_->sample_backend=std::move(sample_backend);impl_->queue=std::move(queue);
        impl_->transfer_services=std::move(transfer_services);impl_->kind1_voice=std::move(kind1_voice);
        impl_->key_command_profile=key_profile;impl_->reverb_mask_profile=mask_profile;
        impl_->cold_reset=std::move(reset);impl_->stream_globals=globals;
        impl_->state=std::move(s);heap=std::move(next_heap);error.clear();return true;
    }catch(const std::bad_alloc&){return fail("Native audio startup host allocation refused");}
}
const NativeAudioColdResetSnapshot& NativeAudioStartupContext::cold_reset_snapshot()const noexcept{return impl_->cold_reset;}
const NativeSceneStreamGlobals& NativeAudioStartupContext::scene_stream_globals()const noexcept{return impl_->stream_globals;}
bool NativeAudioStartupContext::complete_loaded_scene_end(std::uint64_t generation,std::uint64_t sequence,
    std::uint64_t max_updates,const OwnedTropLoad& trop,const OwnedFrontEndHeap& heap,
    OwnedSelectedWadStream& archive,NativeSceneEndReceipt& out,std::string& error){
    error.clear();const auto& ar=archive.snapshot();const auto& ts=trop.state_;const auto& h=heap.snapshot();
    const auto& f=impl_->bank_prefix.snapshot();const auto& g=impl_->stream_globals;
    auto sameHeap=[&](const OwnedFrontEndHeap& witness){const auto& w=witness.snapshot();return
        h.known&&w.known&&!h.execution_stopped&&!w.execution_stopped&&h.generation==w.generation&&
        h.lower==w.lower&&h.upper==w.upper&&h.frontier==w.frontier&&h.last_sequence==w.last_sequence&&
        shares_front_end_heap_identity(heap,witness);};
    if(!matches_loaded_scene_stream(archive,heap)||!impl_->cold_reset.returned||!g.known||
       g.generation!=impl_->state.generation||g.native_owner!=impl_->output.device_snapshot().owner||
       impl_->output.device_snapshot().voices_ever_submitted||impl_->scene_end.known||!generation||
       generation<=out.generation||!sequence||!max_updates||sequence<=out.sequence||
       sequence<=std::max({ar.last_sequence,h.last_sequence,ts.last_sequence,f.last_sequence,g.last_sequence})||
       !ar.pending||ar.payload_read||ar.tag_word!=0x454E4420||ar.next_source_address!=0x17AE0||
       !ar.payload_bytes||ar.termination_word||ar.cursor!=ar.payload_offset||!archive.image_||
       ar.cursor>std::numeric_limits<std::uint32_t>::max()||ar.payload_offset>archive.image_->size()||
       ar.payload_bytes>archive.image_->size()-ar.payload_offset||!ts.known||!ts.handler_returned||
       ts.next_source_address!=0x17A1C||ar.header_offset!=ts.payload_offset+ts.declared_bytes||
       trop.image_!=archive.image_||!sameHeap(trop.heap_witness_)||!sameHeap(archive.heap_witness_)){
        error="Nonzero END requires current cold reset/metadata/TROP/heap/immutable archive before playback";return false;
    }
    try {
        auto prefix=impl_->bank_prefix;auto state=impl_->state;auto next_archive=archive;auto globals=g;
        auto& chunk=prefix.state_.chunk;NativeSceneEndReceipt receipt;
        receipt.generation=generation;receipt.sequence=sequence;receipt.file_position=ar.cursor;
        // This native file-domain query is the Windows replacement for10F04.
        // It does not certify the original CD ring's sector/bias values.
        receipt.native_file_position_policy=true;
        receipt.aligned_position=(std::uint32_t(ar.cursor)+2047u)&0xFFFFF800u;
        auto read=[&](std::uint32_t address,std::uint32_t& value){
            if(chunk.bytes.size()!=chunk.known.size()||address<chunk.coordinate)return false;
            const auto at=std::uint64_t(address)-chunk.coordinate;
            if(at>chunk.bytes.size()||chunk.bytes.size()-at<4)return false;
            value=0;for(unsigned j=0;j<4;++j){if(!chunk.known[std::size_t(at)+j])return false;
                value|=std::uint32_t(chunk.bytes[std::size_t(at)+j])<<(8*j);}return true;
        };
        auto store=[&](std::uint32_t pc,std::uint32_t address,std::uint32_t value){
            if(address<chunk.coordinate)return false;
            const auto at=std::uint64_t(address)-chunk.coordinate;
            if(at>chunk.bytes.size()||chunk.bytes.size()-at<4)return false;
            for(unsigned j=0;j<4;++j){chunk.bytes[std::size_t(at)+j]=std::uint8_t(value>>(8*j));chunk.known[std::size_t(at)+j]=1;}
            prefix.state_.writes.push_back({pc,address,value,4});
            receipt.writes.push_back({pc,address,value,4,false});return true;
        };
        if(g.auxiliary){
            if(!f.auxiliary_coordinate_known||f.auxiliary_coordinate!=g.auxiliary||g.auxiliary_writer!=0x4C99C){
                error="END auxiliary pointer is not the current private4C99C publication";return false;
            }
            std::uint32_t mask=0;if(!read(g.auxiliary+4u,mask)){error="END auxiliary mask unknown/outside current owned bytes";return false;}
            std::uint32_t cursor=12;
            for(unsigned bit=1;bit<16;++bit){
                if(!(mask&(1u<<bit)))continue;
                if(std::uint64_t(receipt.auxiliary_updates)+receipt.directory_updates>=max_updates){error="END work budget: native atomic refusal";return false;}
                const auto address=g.auxiliary+cursor+8u;std::uint32_t value=0;
                if(!read(address,value)||!store(0x4C910,address,value+receipt.aligned_position)){
                    error="END selected auxiliary record outside current known chunk";return false;
                }
                ++receipt.auxiliary_updates;cursor+=16;
            }
        }else if(f.auxiliary_coordinate_known||g.auxiliary_writer!=0x4C694){
            error="END NULL auxiliary must come from the actual cold reset";return false;
        }
        if(g.directory){
            if(!f.directory_coordinate_known||f.directory_coordinate!=g.directory||g.directory_writer!=0x4CC94){
                error="END directory pointer is not the current private4CC94 publication";return false;
            }
            std::uint32_t count=0,base=0;
            if(!read(g.directory,count)||!read(g.directory+4u,base)){error="END directory header unknown/outside current owned bytes";return false;}
            if(count>max_updates-receipt.auxiliary_updates){error="END directory work budget: native atomic refusal";return false;}
            for(std::uint32_t i=0;i<count;++i){
                const auto address=g.directory+8u+i*16u;std::uint32_t value=0;
                if(!read(address,value)||!store(0x4C95C,address,value+receipt.aligned_position+base)){
                    error="END directory record outside current known chunk";return false;
                }
                ++receipt.directory_updates;
            }
        }else if(f.directory_coordinate_known||g.directory_writer!=0x4C698){
            error="END NULL directory must come from the actual cold reset";return false;
        }
        receipt.callee_return=0x4C974;receipt.caller_return=0x17B04;
        receipt.writes.push_back({0x17B0C,0x7918C,100,4,false});
        receipt.termination_word=std::uint16_t(ar.termination_word+1u);
        receipt.source_local_store=0x17B18;receipt.next_source_address=0x17A1C;receipt.known=true;
        prefix.state_.last_sequence=sequence;state.bank_prefix=prefix.snapshot();globals.last_sequence=sequence;
        auto& a=next_archive.state_;a.pending=false;a.last_sequence=sequence;a.next_source_address=0x17A1C;
        a.termination_word=receipt.termination_word;
        // Original END queries position; it does not read or skip declared payload.
        // Preserve cursor and payload_read=false instead of inventing a giant read.
        auto retained=receipt;
        static_assert(std::is_nothrow_move_assignable<NativeSceneEndReceipt>::value,"END receipt atomic publication");
        static_assert(std::is_nothrow_move_assignable<OwnedAudioBankLoadPrefix>::value,"END metadata atomic publication");
        static_assert(std::is_nothrow_move_assignable<OwnedSelectedWadStream>::value,"END archive atomic publication");
        impl_->bank_prefix=std::move(prefix);impl_->state=std::move(state);reconcile_source_runtime_after_commit();impl_->stream_globals=globals;
        impl_->scene_end=std::move(retained);archive=std::move(next_archive);out=std::move(receipt);return true;
    }catch(const std::bad_alloc&){error="END metadata allocation refused before publication";return false;}
}

const FrontEndHeapSnapshot& NativeAudioStartupContext::loaded_scene_heap()const noexcept{return impl_->heap.snapshot();}
bool NativeAudioStartupContext::loaded_scene_finished()const noexcept{return impl_->scene_finish.snapshot().returned;}
bool NativeAudioStartupContext::bind_finished_scene_heap(const OwnedSelectedWadStream& archive,
    const OwnedFrontEndHeap& heap,const OwnedSceneFinish& finished,std::string& e){
    e.clear();const auto& f=finished.snapshot();const auto& a=archive.snapshot();
    const auto& h=heap.snapshot();const auto& w=finished.heap_witness_.snapshot();
    const auto live=impl_->output.device_snapshot();
    if(!matches_loaded_scene_stream(archive,heap)||impl_->scene_finish.snapshot().known||
       !live.initialized||!live.owner||live.owner!=impl_->stream_globals.native_owner||
       live.live_voices||live.voices_ever_submitted||!f.known||!f.returned||!f.generation||!f.sequence||
       f.source_return!=0x19410||f.stack_restore!=0x98||f.next_source_address||
       a.pending||a.next_source_address||a.termination_word!=1||a.last_sequence!=f.sequence||
       finished.image_!=archive.image_||!w.known||w.execution_stopped||
       h.generation!=w.generation||h.lower!=w.lower||h.upper!=w.upper||h.frontier!=w.frontier||
       h.last_sequence!=w.last_sequence||!shares_front_end_heap_identity(heap,finished.heap_witness_)){
        e="Audio finished-scene transition requires actual current returned loader/heap/archive owners";return false;
    }
    try{
        auto next=finished;
        static_assert(std::is_nothrow_move_assignable_v<OwnedSceneFinish>);
        impl_->heap=heap;impl_->scene_finish=std::move(next);return true;
    }catch(const std::bad_alloc&){e="Audio finished-scene owner allocation refused before publication";return false;}
}

void NativeAudioStartupContext::borrow_remap_index(std::uint32_t word7c6ec)noexcept{if(impl_){impl_->remap_index_known=true;impl_->remap_index=word7c6ec;}}

bool NativeAudioStartupContext::remap_index(std::uint32_t& word7c6ec)const noexcept{if(!impl_||!impl_->remap_index_known)return false;word7c6ec=impl_->remap_index;return true;}

bool NativeAudioStartupContext::select_actor_sound(std::int32_t rawId,NativeSoundBankSelection& out,std::string& error)const{
    if(!impl_||!impl_->scene_finish.snapshot().returned||!impl_->stream_globals.known||
       impl_->stream_globals.native_owner!=impl_->state.device.owner||
       !impl_->driver.current_thread()||impl_->state.frame_prefix.known){
        error="Actor sound selection requires SAME idle scene audio owner";return false;
    }
    const auto& globals=impl_->stream_globals;const auto& prefix=impl_->bank_prefix.snapshot();
    if((globals.auxiliary&&(globals.auxiliary_writer!=0x4C99C||!prefix.auxiliary_coordinate_known||prefix.auxiliary_coordinate!=globals.auxiliary))||
       (!globals.auxiliary&&(globals.auxiliary_writer!=0x4C694||prefix.auxiliary_coordinate_known))){
        error="Actor sound current remap global differs from its current producer";return false;
    }
    NativeSoundRemapView view;view.pointer_known=true;view.pointer=globals.auxiliary;
    // 0x7C6EC is borrowed from the process source view (557C4 is its only writer); without it, active nonzero masks refuse.
    view.index_known=impl_->remap_index_known;view.index=impl_->remap_index;
    NativeSoundBankSelection selected;const unsigned bank=(std::uint32_t(rawId)>>16)?3:1;
    if(!select_native_sound_bank(impl_->headers.snapshot(),bank,rawId,selected,error,&prefix,&view))return false;
    out=selected;error.clear();return true;
}

bool NativeAudioStartupContext::plan_actor_sound_request(std::int32_t rawId,std::uint32_t rangeFlags,
    std::uint32_t volume,std::uint32_t pitchFactor,NativeSceneSoundGroupPlan& out,
    NativeSoundBankSelection& selection,std::string& error)const{
    if(!impl_||out.owned()||(rangeFlags&~0x80000000u)){
        error="Actor sound request requires SAME idle scene audio owner/fresh plan/source range flag";return false;
    }
    NativeSoundBankSelection selected;const unsigned bank=(std::uint32_t(rawId)>>16)?3:1;
    if(!select_actor_sound(rawId,selected,error))return false;
    NativeSceneSoundGroupPlan next;
    if(selected.raw_return){
        if(bank!=1){error="Active remapped bank3 upload/backend is not composed";return false;}
        NativeAudioBankRequest request;request.bank=bank;request.sample_index=selected.sample_bits<32768?
            std::int16_t(selected.sample_bits):std::int16_t(std::int32_t(selected.sample_bits)-65536);
        request.flags=rangeFlags|0xD;request.volume=volume;request.pitch_factor=pitchFactor;
        if(!plan_actor_bank_sound(request,next,error))return false;
    }else{
        const auto last=std::max(impl_->first_manager.snapshot().last_sequence,impl_->tail.snapshot().last_sequence);
        if(last==UINT64_MAX){error="Actor sound refused-preparation group order exhausted";return false;}
        try{
            next.manager_index_=0;next.manager_=impl_->first_manager;
            next.tail_engine_preimage_=impl_->tail.snapshot().engine;next.manager_.state_.engine=next.tail_engine_preimage_;
            if(!allocate_audio_bank_group(impl_->manager_profile,impl_->state.generation,last+1,1,impl_->tail,next.manager_,next.group_,error))return false;
            next.indexed_request_complete_=true;next.indexed_request_return_=0;
            next.owner_=impl_.get();next.expected_sequence_=impl_->first_manager.snapshot().last_sequence;
        }catch(const std::bad_alloc&){error="Refused actor sound group staging allocation failed";return false;}
    }
    selection=selected;out=std::move(next);error.clear();return true;
}

bool NativeAudioStartupContext::plan_actor_source_bank_request(std::int32_t rawId,std::uint32_t root,std::uint32_t rangeFlags,
    std::uint32_t volume,std::uint32_t pitchFactor,NativeSceneSoundGroupPlan& out,std::int32_t& channel,std::string& error,const NativeSceneSoundGroupPlan* preceding)const{
    if(!impl_||out.owned()||(rangeFlags&~0x80000000u)||(!impl_->source_runtime_active&&!native_source_audio_enabled())){
        error="Actor source bank request requires canonical mode/current fresh plan/range flags";return false;
    }
    if(preceding&&(preceding->owner_!=impl_.get()||preceding->committed_||!preceding->indexed_request_complete_||
       preceding->manager_index_!=0||preceding->expected_sequence_!=impl_->first_manager.snapshot().last_sequence||
       !same_source_frame_region(preceding->tail_engine_preimage_,impl_->tail.snapshot().engine))){
        error="Actor source request predecessor is stale, foreign or a different manager";return false;
    }
    NativeSoundBankSelection selected;if(!select_actor_sound(rawId,selected,error))return false;
    try{
        const auto& headers=impl_->headers.snapshot();
        AudioEngineRegion metadata;
        if(selected.raw_return&&!build_retained_audio_bank_metadata(impl_->bank_prefix,impl_->menu_bank.snapshot().loader_returned?&impl_->menu_bank:nullptr,metadata,error))return false;
        NativeSoundDescriptorSelection descriptor;
        if(selected.raw_return){
            const AudioEngineRegion* header=nullptr;
            for(const auto& candidate:headers.headers)if(candidate.coordinate==selected.header_coordinate&&candidate.bytes.size()==16){
                if(header&&!same_source_frame_region(*header,candidate))throw std::logic_error("Actor source selected header aliases differ");
                header=&candidate;
            }
            if(!header)throw std::logic_error("Actor source selected header is not currently owned");
            const auto count=source_frame_word(*header,header->coordinate),base=source_frame_word(*header,header->coordinate+12);
            const auto bits=std::uint32_t(selected.sample_bits),index=bits<32768?bits:bits|0xffff0000u;
            if(index<count){
                const auto address=std::uint64_t(base)+std::uint64_t(index)*20;
                if(address>UINT32_MAX||address<metadata.coordinate||address-metadata.coordinate+20>metadata.bytes.size()||metadata.known.size()!=metadata.bytes.size())
                    throw std::logic_error("Actor source sample20 is outside retained metadata");
                descriptor.coordinate=std::uint32_t(address);descriptor.stride=20;descriptor.count=count;
                const auto at=std::size_t(address-metadata.coordinate);
                std::copy_n(metadata.bytes.begin()+at,20,descriptor.bytes.begin());std::copy_n(metadata.known.begin()+at,20,descriptor.known.begin());
            }
        }
        auto last=std::max({impl_->first_manager.snapshot().last_sequence,impl_->tail.snapshot().last_sequence,impl_->services.snapshot().last_sequence,
            impl_->bank_prefix.snapshot().last_sequence,headers.last_sequence,impl_->sample_backend.snapshot().last_sequence,
            preceding?preceding->manager().last_sequence:0,preceding?preceding->services().last_sequence:0});
        if(last>UINT64_MAX-96)throw std::logic_error("Actor source bank request order exhausted");
        NativeSceneSoundGroupPlan next;next.manager_index_=0;next.manager_=preceding?preceding->manager_:impl_->first_manager;
        next.tail_engine_preimage_=impl_->tail.snapshot().engine;
        // Later producers see the entire preceding private manager/queue/engine,
        // while final publication still validates the original live preimage.
        if(!preceding)next.manager_.state_.engine=next.tail_engine_preimage_;
        next.services_=preceding?preceding->services_:impl_->services;
        auto tail=impl_->tail;tail.state_.engine=next.manager().engine;
        next.services_.state_.engine=tail.snapshot().engine;
        if(!root){
            if(!allocate_audio_bank_group(impl_->manager_profile,impl_->state.generation,++last,1,tail,next.manager_,next.group_,error))return false;
            if(!next.group().allocated||!next.group().root_coordinate){
                // Original3879C stores AF and NULL BC at38878/38880, then
                // returns false at388FC. No4CDD0 request or4CD3C start is
                // issued. Keep the real allocator result and publish it
                // through the same actor/audio quantum transaction.
                const auto& g=next.group();
                if(!g.known||g.allocated||!g.partial_failure||g.requested_channels!=1||g.completed_channels||g.root_coordinate||g.return_value||g.source_return_instruction!=0x4B2B4||source_frame_word(next.manager().manager,next.manager().manager.coordinate+0x10))
                    throw std::logic_error("Actor source group failure lacks exact empty single-channel allocator receipt");
                next.indexed_request_complete_=true;next.indexed_request_return_=0;next.owner_=impl_.get();next.expected_sequence_=impl_->first_manager.snapshot().last_sequence;
                channel=-1;out=std::move(next);
                std::cout<<"SOURCE_ACTOR_GROUP_ALLOCATION_EMPTY manager=0 channels=1 completed=0 root=0 channel=-1 staged=1 source_return=388FC native_voice_created=0\n";
                error.clear();return true;
            }
        }else if(!adopt_audio_live_group(impl_->manager_profile,next.manager_,impl_->state.generation,root,next.group_,error))return false;
        if(!selected.raw_return){
            next.indexed_request_complete_=true;next.indexed_request_return_=0;next.owner_=impl_.get();next.expected_sequence_=impl_->first_manager.snapshot().last_sequence;
            channel=-1;out=std::move(next);error.clear();return true;
        }
        AudioSoundRequestCapture packet;
        const auto put=[&](unsigned at,std::uint32_t value,unsigned size=4){for(unsigned b=0;b<size;++b){packet.bytes[at+b]=std::uint8_t(value>>(8*b));packet.known[at+b]=1;}};
        put(0,rangeFlags|0xd);put(4,selected.header_coordinate);put(8,next.group().root_coordinate);
        put(12,selected.sample_bits,2);put(14,root?65535u:0u,2);put(16,volume);put(28,pitchFactor);
        AudioSourceBankRequestReceipt request;
        if(!execute_audio_source_bank_request(impl_->manager_profile,++last,descriptor,metadata,packet,tail,next.services_,next.manager_,next.group_,request,error))return false;
        next.member_=request.member;next.descriptor_=descriptor;next.indexed_request_complete_=true;next.indexed_request_return_=request.start.member_return;
        next.owner_=impl_.get();next.expected_sequence_=impl_->first_manager.snapshot().last_sequence;
        channel=request.raw_return;out=std::move(next);error.clear();return true;
    }catch(const std::exception& e){error=e.what();return false;}
}

bool NativeAudioStartupContext::plan_actor_bank_sound(const NativeAudioBankRequest& request,
    NativeSceneSoundGroupPlan& out,std::string& error)const{
    if(!impl_||!impl_->scene_finish.snapshot().returned||!impl_->stream_globals.native_owner||out.owned()||
       !impl_->driver.current_thread()||impl_->state.frame_prefix.known||request.bank!=1||
       (request.flags&~0x8000000Du)||((request.flags&0xD)!=0xD)){
        error="Actor bank request requires SAME idle returned scene, fresh plan and source DE bank1 flags";return false;
    }
    const auto last=std::max({impl_->first_manager.snapshot().last_sequence,impl_->tail.snapshot().last_sequence,
        impl_->services.snapshot().last_sequence,impl_->bank_prefix.snapshot().last_sequence,impl_->headers.snapshot().last_sequence,
        impl_->sample_backend.snapshot().last_sequence,impl_->first_bank_upload.snapshot().last_sequence});
    if(last>UINT64_MAX-32){error="Actor bank request sequence exhausted";return false;}
    try{
        NativeSceneSoundGroupPlan next;next.manager_index_=0;next.manager_=impl_->first_manager;
        next.tail_engine_preimage_=impl_->tail.snapshot().engine;next.manager_.state_.engine=next.tail_engine_preimage_;
        auto tail=impl_->tail;next.services_=impl_->services;next.services_.state_.engine=next.tail_engine_preimage_;
        if(!allocate_audio_bank_group(impl_->manager_profile,impl_->state.generation,last+1,1,tail,next.manager_,next.group_,error))return false;
        if(!next.group().allocated||!next.group().root_coordinate){error="Actor bank group allocation refusal publication not composed";return false;}
        if(!execute_first_audio_bank_request(impl_->request_profile,impl_->manager_profile,last+2,request,impl_->bank_prefix,impl_->headers,
            impl_->sample_backend,impl_->first_bank_upload,tail,next.services_,next.manager_,next.group_,next.bank_request_,error))return false;
        next.indexed_request_complete_=true;next.indexed_request_return_=next.bank_request_.raw_return;
        next.owner_=impl_.get();next.expected_sequence_=impl_->first_manager.snapshot().last_sequence;
        out=std::move(next);error.clear();return true;
    }catch(const std::bad_alloc&){error="Actor bank request staging allocation refused before publication";return false;}
}

bool NativeAudioStartupContext::plan_scene_sound_group(std::uint64_t sequence,unsigned channels,
    NativeSceneSoundGroupPlan& out,std::string& error,unsigned managerIndex)const{
    if((managerIndex!=1&&managerIndex!=2)||!impl_||!impl_->scene_finish.snapshot().returned||!impl_->stream_globals.native_owner||out.owned()){
        error="Scene sound group plan requires SAME returned scene audio owner/fresh plan";return false;
    }
    try{
        NativeSceneSoundGroupPlan next;next.manager_index_=managerIndex;next.manager_=impl_->manager(managerIndex);
        // The tail owns the canonical engine memory; manager engine copies are stale aliases between sync points.
        next.tail_engine_preimage_=impl_->tail.snapshot().engine;next.manager_.state_.engine=next.tail_engine_preimage_;
        if(!allocate_audio_scene_group(impl_->manager_profile,impl_->state.generation,sequence,channels,
            impl_->tail,next.manager_,next.group_,error,managerIndex))return false;
        next.owner_=impl_.get();next.expected_sequence_=impl_->manager(managerIndex).snapshot().last_sequence;
        out=std::move(next);return true;
    }catch(const std::bad_alloc&){error="Scene sound group plan allocation refused before publication";return false;}
}

bool NativeAudioStartupContext::plan_scene_sound_release(std::uint64_t sequence,std::uint32_t root,NativeSceneSoundGroupPlan& out,std::string& error)const{
    if(!impl_||out.owned()||!impl_->scene_finish.snapshot().returned||!impl_->stream_globals.native_owner||sequence>UINT64_MAX-10){
        error="Scene group release requires SAME returned scene audio owner/fresh plan";return false;
    }
    try{
        NativeSceneSoundGroupPlan next;next.manager_=impl_->third_manager;
        next.tail_engine_preimage_=impl_->tail.snapshot().engine;next.manager_.state_.engine=next.tail_engine_preimage_;
        next.owner_=impl_.get();next.expected_sequence_=impl_->third_manager.snapshot().last_sequence;
        unsigned released=0;
        if(!release_audio_group(impl_->manager_profile,sequence,impl_->tail,next.manager_,root,released,error))return false;
        next.indexed_request_return_=0;next.indexed_request_complete_=true;out=std::move(next);return true;
    }catch(const std::bad_alloc&){error="Scene group release allocation refused";return false;}
}
bool NativeAudioStartupContext::read_sound_mode_mask(std::uint32_t& out,std::string& error)const{
    if(!impl_||!impl_->stream_globals.known){error="Sound mode mask current remap global unknown";return false;}
    const auto& globals=impl_->stream_globals;const auto& prefix=impl_->bank_prefix.snapshot();
    if((globals.auxiliary&&(globals.auxiliary_writer!=0x4C99C||!prefix.auxiliary_coordinate_known||prefix.auxiliary_coordinate!=globals.auxiliary))||
       (!globals.auxiliary&&(globals.auxiliary_writer!=0x4C694||prefix.auxiliary_coordinate_known))){
        error="Sound mode mask remap global differs from its current producer";return false;
    }
    if(!globals.auxiliary){out=0;error.clear();return true;}
    const auto& r=prefix.chunk;
    if(!prefix.known||r.bytes.size()!=r.known.size()||globals.auxiliary<r.coordinate||std::uint64_t(globals.auxiliary-r.coordinate)+4>r.bytes.size()){error="Sound mode mask outside retained bank metadata";return false;}
    const auto at=std::size_t(globals.auxiliary-r.coordinate);std::uint32_t word=0;
    for(unsigned b=0;b<4;++b){if(r.known[at+b]!=1){error="Sound mode mask word unknown";return false;}word|=std::uint32_t(r.bytes[at+b])<<(8*b);}
    out=word==0xffffffffu?0u:word;error.clear();return true;
}
bool NativeAudioStartupContext::plan_sound_group_release(unsigned manager,std::uint64_t sequence,std::uint32_t root,NativeSceneSoundGroupPlan& out,std::string& error)const{
    if(manager==2)return plan_scene_sound_release(sequence,root,out,error);
    if(manager>1||!impl_||out.owned()||!impl_->scene_finish.snapshot().returned||!impl_->stream_globals.native_owner||sequence>UINT64_MAX-10){
        error="Group release requires manager 0/1/2 and SAME returned scene audio owner/fresh plan";return false;
    }
    try{
        NativeSceneSoundGroupPlan next;next.manager_index_=manager;next.manager_=impl_->manager(manager);
        next.tail_engine_preimage_=impl_->tail.snapshot().engine;next.manager_.state_.engine=next.tail_engine_preimage_;
        next.owner_=impl_.get();next.expected_sequence_=impl_->manager(manager).snapshot().last_sequence;
        unsigned released=0;
        if(!release_audio_group(impl_->manager_profile,sequence,impl_->tail,next.manager_,root,released,error))return false;
        next.indexed_request_return_=0;next.indexed_request_complete_=true;out=std::move(next);return true;
    }catch(const std::bad_alloc&){error="Group release allocation refused";return false;}
}
bool NativeAudioStartupContext::plan_scene_sound_live_group(std::uint32_t root,NativeSceneSoundGroupPlan& out,std::string& error,unsigned managerIndex,
    const NativeSceneSoundGroupPlan* preceding)const{
    if((managerIndex!=1&&managerIndex!=2)||!impl_||!impl_->scene_finish.snapshot().returned||!impl_->stream_globals.native_owner||out.owned()){
        error="Scene live group plan requires SAME returned scene audio owner/fresh plan";return false;
    }
    if(preceding&&(preceding->owner_!=impl_.get()||preceding->committed_||!preceding->indexed_request_complete_||
       preceding->manager_index_!=managerIndex||preceding->expected_sequence_!=impl_->manager(managerIndex).snapshot().last_sequence||
       !same_source_frame_region(preceding->tail_engine_preimage_,impl_->tail.snapshot().engine))){
        error="Scene live group predecessor is stale, foreign or a different manager";return false;
    }
    try{
        NativeSceneSoundGroupPlan next;next.manager_index_=managerIndex;next.manager_=preceding?preceding->manager_:impl_->manager(managerIndex);
        next.tail_engine_preimage_=impl_->tail.snapshot().engine;
        if(!preceding)next.manager_.state_.engine=next.tail_engine_preimage_;
        if(preceding&&preceding->services().known)next.services_=preceding->services_;
        if(!adopt_audio_live_group(impl_->manager_profile,next.manager_,impl_->state.generation,root,next.group_,error))return false;
        next.owner_=impl_.get();next.expected_sequence_=impl_->manager(managerIndex).snapshot().last_sequence;
        out=std::move(next);return true;
    }catch(const std::bad_alloc&){error="Scene live group plan allocation refused before publication";return false;}
}
bool NativeAudioStartupContext::plan_scene_sound_channel(std::uint64_t sequence,NativeSceneSoundGroupPlan& plan,std::string& error)const{
    if(!impl_||(plan.manager_index_!=1&&plan.manager_index_!=2)||plan.owner_!=impl_.get()||plan.expected_sequence_!=impl_->manager(plan.manager_index_).snapshot().last_sequence||!plan.group().allocated){
        error="Scene sound channel requires SAME current source group plan";return false;
    }
    try{
        auto next=plan;
        auto tail=impl_->tail;tail.state_.engine=next.manager().engine;
        if(!select_audio_group_channel(impl_->manager_profile,sequence,tail,next.group_,next.manager_,next.channel_,error))return false;
        const auto index=next.channel_.raw_return&65535u;
        const auto signedIndex=index<32768?std::int32_t(index):std::int32_t(index)-65536;
        if(!resolve_audio_group_member(impl_->manager_profile,next.group_,next.manager_,signedIndex,next.member_,error))return false;
        plan=std::move(next);return true;
    }catch(const std::bad_alloc&){error="Scene sound channel plan allocation refused";return false;}
}

bool NativeAudioStartupContext::plan_scene_sound_descriptor(unsigned bank,std::int32_t rawId,NativeSceneSoundGroupPlan& plan,std::string& error)const{
    if(!impl_||(plan.manager_index_!=1&&plan.manager_index_!=2)||plan.owner_!=impl_.get()||plan.expected_sequence_!=impl_->manager(plan.manager_index_).snapshot().last_sequence||!plan.channel().known||!plan.member_coordinate()||bank>=5||std::uint32_t(rawId)>>16){
        error="Scene sound descriptor requires SAME current plan/raw16 request";return false;
    }
    NativeSoundDescriptorSelection next;
    if(!select_native_sound_descriptor(impl_->headers.snapshot(),impl_->bank_prefix.snapshot(),bank,1,rawId,next,error))return false;
    plan.descriptor_=next;plan.image_=impl_->bank_stream_image;plan.image_generation_=impl_->bank_stream_generation;return true;
}

bool NativeAudioStartupContext::plan_scene_stream_open_prefix(NativeSceneSoundGroupPlan& plan,std::string& error)const{
    if(!impl_||(plan.manager_index_!=1&&plan.manager_index_!=2)||plan.owner_!=impl_.get()||plan.expected_sequence_!=impl_->manager(plan.manager_index_).snapshot().last_sequence||!plan.descriptor().coordinate||plan.stream_open().known){error="Stream-open prefix requires SAME fresh source descriptor plan";return false;}
    try{
        const auto& service=impl_->services.snapshot();const auto& engine=impl_->tail.snapshot().engine;
        const auto read=[&](const AudioEngineRegion& r,std::size_t at,std::uint32_t& out){
            if(r.bytes.size()!=r.known.size()||at>r.bytes.size()||4>r.bytes.size()-at)return false;
            std::uint32_t value=0;for(unsigned b=0;b<4;++b){if(r.known[at+b]!=1)return false;value|=std::uint32_t(r.bytes[at+b])<<(8*b);}out=value;return true;
        };
        std::uint32_t count=0,records=0;if(!service.known||!service.returned||service.source_allocation_failed||service.engine.coordinate!=engine.coordinate||!read(engine,0x94,count)||!read(engine,0x98,records)||records!=service.records.coordinate||service.records.bytes.size()!=std::uint64_t(count)*104){error="Stream-open actual service pool/engine unavailable";return false;}
        auto next=plan;std::uint32_t argument5=0,argument6=0;
        for(unsigned i=0;i<count;++i){std::uint32_t occupied=0;if(!read(service.records,104*i+8,occupied)){error="Stream-open service occupancy unknown";return false;}if(occupied)continue;
            if(!read(service.records,104*i+0x54,argument5)||!read(service.records,104*i+0x4c,argument6)){error="Stream-open actual service buffer arguments unknown";return false;}
            const auto buffer=std::find_if(service.buffers.begin(),service.buffers.end(),[&](const auto& r){return r.coordinate==argument5&&r.bytes.size()==argument6;});
            if(buffer==service.buffers.end()){error="Stream-open buffer arguments outside SAME owned service buffers";return false;}
            next.service_=records+104*i;break;
        }
        if(!next.service_){error="Stream-open prefix has no free source service; full binding failure writes remain unported";return false;}
        auto sourceEngine=engine;
        if(!prepare_audio_stream_open_prefix(impl_->manager_profile,sourceEngine,argument5,argument6,next.stream_open_,error))return false;
        next.manager_.state_.engine=std::move(sourceEngine);plan=std::move(next);return true;
    }catch(const std::bad_alloc&){error="Stream-open scene plan allocation refused";return false;}
}

bool NativeAudioStartupContext::configure_scene_wad_stream_transport(NativeSceneSoundGroupPlan& plan,std::string& error)const{
    if(!impl_||(plan.manager_index_!=1&&plan.manager_index_!=2)||plan.owner_!=impl_.get()||plan.expected_sequence_!=impl_->manager(plan.manager_index_).snapshot().last_sequence||
       !impl_->scene_finish.snapshot().returned||!plan.image_||plan.image_!=impl_->bank_stream_image||
       !plan.image_generation_||plan.image_generation_!=impl_->bank_stream_generation||!plan.stream_open_.known||
       plan.stream_open_.returned||plan.stream_open_.next_source_pc!=0x47208||!plan.stream_open_.record_coordinate){
        error="Native WAD transport requires SAME returned scene/image/pending source command";return false;
    }
    // Native files expose decoded logical file bytes. Hardware speed/sector mode
    // is replaced by this explicit idempotent read configuration, not source cache0.
    plan.native_read_mode_=0xa0;plan.native_wad_mode_configured_=true;
    error.clear();return true;
}
bool NativeAudioStartupContext::copy_scene_sound_block(const NativeSceneSoundGroupPlan& plan,std::uint32_t relative,
    unsigned bytes,std::vector<std::uint8_t>& out,std::string& error)const{
    if(!impl_||(plan.manager_index_!=1&&plan.manager_index_!=2)||plan.owner_!=impl_.get()||plan.expected_sequence_!=impl_->manager(plan.manager_index_).snapshot().last_sequence||
       !plan.image_||plan.image_!=impl_->bank_stream_image||plan.image_generation_!=impl_->bank_stream_generation||
       !plan.native_wad_mode_configured_||plan.native_read_mode_!=0xa0||!plan.descriptor().coordinate||bytes>0x8000){
        error="Sound block copy requires SAME configured native WAD transport/descriptor";return false;
    }
    const auto& d=plan.descriptor();std::uint32_t begin=0,length=0;
    for(unsigned b=0;b<4;++b){if(d.known[b]!=1||d.known[12+b]!=1){error="Sound block source range unknown";return false;}begin|=std::uint32_t(d.bytes[b])<<(8*b);length|=std::uint32_t(d.bytes[12+b])<<(8*b);}
    if(relative>length||bytes>length-relative||std::uint64_t(begin)+relative+bytes>plan.image_->size()){
        error="Sound block outside actual descriptor/SAME WAD bytes";return false;
    }
    try{
        const auto first=plan.image_->begin()+std::size_t(begin)+relative;
        std::vector<std::uint8_t> result(first,first+bytes);out=std::move(result);error.clear();return true;
    }catch(const std::bad_alloc&){error="Sound block storage allocation refused before publication";return false;}
}

static bool finish_native_audio_open_record(AudioStreamOpenPrefix& opened,const AudioEngineRegion& engine,std::string& error){
    if(!opened.known||opened.returned||opened.next_source_pc!=0x47208){error="Native file open needs actual pending source record";return false;}
    const auto record=opened.record_coordinate;
    if(record<engine.coordinate||std::uint64_t(record-engine.coordinate)+36>engine.bytes.size()||engine.bytes.size()!=engine.known.size()){error="Native file open record outside same current engine";return false;}
    const auto at=std::size_t(record-engine.coordinate);std::uint32_t identity=0,flags=0;
    for(unsigned b=0;b<4;++b){if(engine.known.at(at+0x20+b)!=1||engine.known.at(at+4+b)!=1){error="Native file open identity unknown";return false;}
        identity|=std::uint32_t(engine.bytes.at(at+0x20+b))<<(8*b);flags|=std::uint32_t(engine.bytes.at(at+4+b))<<(8*b);}
    if(!(flags&1)||identity!=opened.identifier){error="Native file open source identity differs";return false;}
    opened.returned=true;opened.raw_return=record;opened.next_source_pc=0;error.clear();return true;
}
bool NativeAudioStartupContext::finish_scene_stream_open_native_transport(NativeSceneSoundGroupPlan& plan,std::string& error)const{
    // Native platform boundary: successful configuration/data backing replaces
    // original CD Setmode polling, never fabricates original SDK acknowledgement.
    std::vector<std::uint8_t> probe;
    if(!copy_scene_sound_block(plan,0,16,probe,error)||!plan.stream_open_.known||plan.stream_open_.returned||plan.stream_open_.next_source_pc!=0x47208){error="Native stream open lacks configured data backing/pending source record: "+error;return false;}
    return finish_native_audio_open_record(plan.stream_open_,plan.manager().engine,error);
}

bool NativeAudioStartupContext::plan_scene_kind1_stream_binding(std::uint64_t sequence,std::uint32_t startOffset,
    NativeSceneSoundGroupPlan& plan,std::string& error)const{
    if(!impl_||(plan.manager_index_!=1&&plan.manager_index_!=2)||plan.owner_!=impl_.get()||plan.expected_sequence_!=impl_->manager(plan.manager_index_).snapshot().last_sequence||
       !plan.member_||!plan.descriptor_.coordinate||plan.stream_open_.known||sequence>UINT64_MAX-1){error="Kind1 scene bind requires fresh SAME descriptor/member plan";return false;}
    try{
        auto next=plan;if(!next.services().known)next.services_=impl_->services;const auto at=std::size_t(next.member_-next.manager().logical_records.coordinate)+0x48;
        // Caller4BC84/4BC80 is explicit; offset0 is source99 flags0D without10.
        if(next.early_.known&&next.early_.needs_bind){
            if(next.early_.offset!=startOffset){error="Early sound offset differs from bind argument";return false;}
            for(unsigned b=0;b<4;++b)if(next.manager_.state_.logical_records.known.at(at+b)!=1||next.manager_.state_.logical_records.bytes.at(at+b)!=std::uint8_t(startOffset>>(8*b))){error="Early sound offset preimage differs";return false;}
        }else for(unsigned b=0;b<4;++b){next.manager_.state_.logical_records.bytes.at(at+b)=std::uint8_t(startOffset>>(8*b));next.manager_.state_.logical_records.known.at(at+b)=1;}
        if(!prepare_audio_kind1_stream_bind(impl_->manager_profile,sequence,next.group_,next.member_,next.descriptor_,next.manager_,next.services_,next.binding_,error))return false;
        if(next.binding_.needs_open){
            next.service_=next.binding_.service;
            if(!prepare_audio_stream_open_prefix(impl_->manager_profile,next.manager_.state_.engine,next.binding_.argument5,next.binding_.argument6,next.stream_open_,error))return false;
            if(!next.stream_open_.returned&&(!configure_scene_wad_stream_transport(next,error)||!finish_scene_stream_open_native_transport(next,error)))return false;
            if(!finish_audio_kind1_stream_bind(impl_->manager_profile,sequence+1,next.stream_open_,next.manager_,next.services_,next.binding_,error))return false;
        }
        plan=std::move(next);return true;
    }catch(const std::bad_alloc&){error="Kind1 scene bind plan allocation refused";return false;}catch(const std::out_of_range& e){error=e.what();return false;}
}

bool NativeAudioStartupContext::plan_scene_audio_command(std::uint64_t sequence,const NativeAudioCommandCapture& command,
    std::uint32_t delay,NativeSceneSoundGroupPlan& plan,std::string& error)const{
    if(!impl_||(plan.manager_index_!=1&&plan.manager_index_!=2)||plan.owner_!=impl_.get()||plan.expected_sequence_!=impl_->manager(plan.manager_index_).snapshot().last_sequence||!plan.binding_.bound){error="Scene command plan requires SAME current bound sound";return false;}
    try{
        auto next=plan;
        if(!enqueue_audio_manager_command(impl_->manager_profile,sequence,command,delay,next.manager_,next.last_command_,error))return false;
        plan=std::move(next);return true;
    }catch(const std::bad_alloc&){error="Scene command plan allocation refused";return false;}
}

bool NativeAudioStartupContext::plan_scene_sound_parameters(std::uint64_t sequence,const AudioSoundRequestCapture& request,
    NativeSceneSoundGroupPlan& plan,std::string& error)const{
    if(!impl_||(plan.manager_index_!=1&&plan.manager_index_!=2)||plan.owner_!=impl_.get()||plan.expected_sequence_!=impl_->manager(plan.manager_index_).snapshot().last_sequence||!plan.binding_.bound||!plan.admission_.known||!plan.admission_.admitted){error="Scene sound parameter commands require SAME bound plan";return false;}
    const auto& canonical=impl_->manager(plan.manager_index_).snapshot().scratch;
    for(const auto* alias:{&impl_->first_manager.snapshot().scratch,&impl_->second_manager.snapshot().scratch}){
        if(alias->coordinate!=canonical.coordinate||alias->bytes!=canonical.bytes||alias->known!=canonical.known){error="Sound parameter shared scratch live aliases disagree";return false;}
    }
    try{
        auto next=plan;
        if(!enqueue_audio_sound_parameters(impl_->manager_profile,sequence,next.member_,next.descriptor_,request,next.manager_,next.parameters_,error))return false;
        plan=std::move(next);return true;
    }catch(const std::bad_alloc&){error="Scene sound parameter plan allocation refused";return false;}
}

bool NativeAudioStartupContext::plan_scene_sound_start(std::uint64_t sequence,const AudioSoundRequestCapture& request,
    NativeSceneSoundGroupPlan& plan,std::string& error)const{
    if(!impl_||(plan.manager_index_!=1&&plan.manager_index_!=2)||plan.owner_!=impl_.get()||plan.expected_sequence_!=impl_->manager(plan.manager_index_).snapshot().last_sequence||!plan.binding_.bound||!plan.admission_.known||!plan.admission_.admitted){error="Scene sound start requires SAME accepted bound plan";return false;}
    const auto& canonical=impl_->manager(plan.manager_index_).snapshot().scratch;
    for(const auto* alias:{&impl_->first_manager.snapshot().scratch,&impl_->second_manager.snapshot().scratch}){
        if(alias->coordinate!=canonical.coordinate||alias->bytes!=canonical.bytes||alias->known!=canonical.known){error="Sound start shared scratch live aliases disagree";return false;}
    }
    try{auto next=plan;if(!apply_audio_sound_start(impl_->manager_profile,sequence,next.group_,next.member_,request,next.manager_,next.start_,error))return false;plan=std::move(next);return true;}
    catch(const std::bad_alloc&){error="Scene sound start plan allocation refused";return false;}
}

bool NativeAudioStartupContext::plan_scene_sound_admission(std::uint64_t sequence,const AudioSoundRequestCapture& request,
    NativeSceneSoundGroupPlan& plan,std::string& error)const{
    if(!impl_||(plan.manager_index_!=1&&plan.manager_index_!=2)||plan.owner_!=impl_.get()||plan.expected_sequence_!=impl_->manager(plan.manager_index_).snapshot().last_sequence||!plan.binding_.bound){error="Scene sound admission requires SAME bound plan";return false;}
    try{auto next=plan;if(!admit_audio_sound_parameters(impl_->manager_profile,sequence,next.member_,request,next.manager_,next.services_,next.admission_,error))return false;plan=std::move(next);return true;}
    catch(const std::bad_alloc&){error="Scene sound admission allocation refused";return false;}
}

bool NativeAudioStartupContext::copy_native_speech_asset(unsigned index,NativeSpeechAsset& out,std::string& error)const{
    const auto fail=[&](const char* text){error=text;return false;};
    if(!impl_||!impl_->state.known||!impl_->driver.current_thread()||index>32767||
       !impl_->scene_finish.snapshot().returned||!impl_->state.bank_sample_borrows_expired||
       !impl_->bank_stream_image||!impl_->bank_stream_generation||!impl_->bank_stream_read_sequence||
       impl_->bank_stream_image->size()!=impl_->state.selected_wad_bytes)
        return fail("Speech asset needs current returned scene and retained immutable WAD owner");
    const auto& prefix=impl_->bank_prefix.snapshot();
    if(!prefix.known||!prefix.heap_rewind_performed||prefix.generation!=impl_->state.generation||
       prefix.heap_generation!=impl_->bank_stream_read_heap.generation||
       !impl_->stream_globals.known||impl_->stream_globals.generation!=impl_->state.generation)
        return fail("Speech asset retained prefix/heap/scene lifetime differs");
    NativeSoundDescriptorSelection d;
    if(!select_native_sound_descriptor(impl_->headers.snapshot(),prefix,4,1,std::int32_t(index),d,error))return false;
    if(!d.coordinate||d.stride!=16)return fail("Speech asset sample outside current bank4");
    for(unsigned i=0;i<16;++i)if(d.known[i]!=1)return fail("Speech asset descriptor byte unknown");
    const auto word=[&](unsigned at){return std::uint32_t(d.bytes[at])|(std::uint32_t(d.bytes[at+1])<<8)|(std::uint32_t(d.bytes[at+2])<<16)|(std::uint32_t(d.bytes[at+3])<<24);};
    const auto begin=word(0),length=word(12),pitch=std::uint32_t(d.bytes[4])|(std::uint32_t(d.bytes[5])<<8);
    if(!length||length>64u*1024u*1024u||std::uint64_t(begin)+length>impl_->bank_stream_image->size()||!pitch||pitch>=32768)
        return fail("Speech asset descriptor extent/rate outside current WAD");
    try{
        NativeSpeechAsset next;next.known=true;next.index=index;next.count=d.count;next.begin=begin;next.nominal_rate=(pitch*44100u)>>12;
        next.descriptor_flags=std::uint16_t(d.bytes[6]|(unsigned(d.bytes[7])<<8));
        next.channels=(next.descriptor_flags&1u)+1; // original4B6A0..4B6B0.
        if(!next.nominal_rate)return fail("Speech asset nominal rate zero");
        next.output_owner=impl_->output.device_snapshot().owner;next.context_generation=impl_->state.generation;
        next.archive_generation=impl_->bank_stream_generation;next.archive_bytes=impl_->state.selected_wad_bytes;next.archive_fnv1a=impl_->state.selected_wad_fnv1a;
        std::copy_n(d.bytes.begin(),16,next.descriptor.begin());
        next.encoded.assign(impl_->bank_stream_image->begin()+begin,impl_->bank_stream_image->begin()+begin+length);
        out=std::move(next);error.clear();return true;
    }catch(const std::bad_alloc&){return fail("Speech asset allocation refused without publication");}
}
bool NativeAudioStartupContext::decode_native_speech_one_shot(unsigned index,NativePcmAudio& out,std::string& error)const{
    NativeSpeechAsset asset;if(!copy_native_speech_asset(index,asset,error))return false;
    if(asset.channels!=1||asset.descriptor_flags!=2){error="Native speech one-shot profile excludes stereo/looping or unknown descriptor flags";return false;}
    return decode_ps_adpcm_one_shot(asset.encoded,1,asset.nominal_rate,0,out,error);
}
bool NativeAudioStartupContext::scene_sound_descriptor_info(unsigned bank,std::int32_t sample,std::uint32_t& length_bytes,std::uint32_t& rate_hz,std::string& error)const{
    if(!impl_){error="Descriptor info needs the scene audio owner";return false;}
    NativeSoundDescriptorSelection d;
    if(!select_native_sound_descriptor(impl_->headers.snapshot(),impl_->bank_prefix.snapshot(),bank,1,sample,d,error))return false;
    if(!d.coordinate){error="Sound descriptor is NULL/out of range";return false;}
    for(unsigned b:{4u,5u,12u,13u,14u,15u})if(d.known[b]!=1){error="Sound descriptor length/rate bytes unknown";return false;}
    length_bytes=std::uint32_t(d.bytes[12])|(std::uint32_t(d.bytes[13])<<8)|(std::uint32_t(d.bytes[14])<<16)|(std::uint32_t(d.bytes[15])<<24);
    const std::uint32_t half=std::uint32_t(d.bytes[4])|(std::uint32_t(d.bytes[5])<<8);
    const std::int32_t signedHalf=half<32768?std::int32_t(half):std::int32_t(half)-65536;
    if(signedHalf<=0){error="Sound descriptor rate half not positive";return false;}
    rate_hz=(std::uint32_t(signedHalf)*44100u)>>12;if(!rate_hz){error="Sound descriptor rate is zero";return false;}
    error.clear();return true;
}

bool NativeAudioStartupContext::query_scene_actor_sound(unsigned bank,std::int32_t rawId,std::uint32_t group,std::int32_t& result,std::string& error)const{
    return query_actor_sound(2,bank,rawId,group,nullptr,result,error);
}
// r607 item 106: same 4CF48 -> 4C14C -> 4C0D8 walk on manager [0x78878+4*AF] for AF 0 (first manager) or 2 (scene manager).
// A same-quantum staged start plan on that manager (sequential source: the start precedes the query) is read in place of the
// published manager. The descriptor stride follows the manager kind (+0x4C: kind 0 -> 20, kind 1 -> 16), like 4C14C.
bool NativeAudioStartupContext::query_actor_sound(unsigned managerIndex,unsigned bank,std::int32_t rawId,std::uint32_t group,
    const NativeSceneSoundGroupPlan* staged,std::int32_t& result,std::string& error)const{
    if(!impl_||!impl_->scene_finish.snapshot().returned||!impl_->stream_globals.native_owner||!group||std::uint32_t(rawId)>>16||managerIndex>2){
        error="Scene sound query requires SAME returned scene audio owner, manager 0/1/2, live group and raw16 key";return false;
    }
    try{
        if(staged&&staged->owned()&&(staged->manager_index_>2||staged->owner_!=impl_.get()||staged->committed_||staged->expected_sequence_!=impl_->manager(staged->manager_index_).snapshot().last_sequence)){error="Sound query staged owner/sequence differs";return false;}
        const bool useStaged=staged&&staged->owned()&&staged->manager_index()==managerIndex;
        const auto& m=useStaged?staged->manager():impl_->manager(managerIndex).snapshot();
        const std::uint32_t expectedCoordinate=0x78878u+4*managerIndex;
        if(!m.known||!m.returned||!m.published||m.published_coordinate!=expectedCoordinate||m.manager.bytes.size()!=100){error="Scene sound query needs current manager "+std::to_string(managerIndex);return false;}
        const auto word=[&](const AudioEngineRegion& r,std::uint32_t coordinate,unsigned width,std::uint32_t& out){
            if(coordinate<r.coordinate||r.bytes.size()!=r.known.size()){return false;}
            const auto at=std::size_t(coordinate-r.coordinate);
            if(at>r.bytes.size()||width>r.bytes.size()-at){return false;}
            out=0;
            for(unsigned b=0;b<width;++b){
                if(r.known[at+b]!=1){return false;}
                out|=std::uint32_t(r.bytes[at+b])<<(8*b);
            }
            return true;
        };
        std::uint32_t kind=0,node=0;
        if(!word(m.manager,m.manager.coordinate+0x4C,4,kind)||!word(m.manager,m.manager.coordinate+0x18,4,node)){error="Scene sound query manager kind/list unknown";return false;}
        if(kind>1){error="Scene sound query manager kind unknown";return false;}
        NativeSoundDescriptorSelection descriptor;
        if(!select_native_sound_descriptor(impl_->headers.snapshot(),impl_->bank_prefix.snapshot(),bank,kind,rawId,descriptor,error))return false;
        if(!descriptor.coordinate){result=-1;error.clear();return true;} // 4C14C a2==0 -> returns 0 -> ASL result -1
        const auto& rec=m.logical_records;unsigned count=0,steps=0;result=-1;
        while(node){
            // r607 item 221: 4C0D8 walks the whole member list (no step limit); the bound is the logical record count (a cycle still refuses).
            if(++steps>rec.bytes.size()/76||node<rec.coordinate||(node-rec.coordinate)%76||std::uint64_t(node-rec.coordinate)+76>rec.bytes.size()){error="Scene sound query list traversal invalid/cyclic";return false;}
            std::uint32_t owner=0,next=0;
            if(!word(rec,node+12,4,owner)||!word(rec,node,4,next)){error="Scene sound query member header unknown";return false;}
            if(owner==group){
                std::uint32_t d=0,flags=0,limit=0,channel=0;
                if(!word(rec,node+0x44,4,d)){error="Scene sound query member descriptor unknown";return false;}
                if(d==descriptor.coordinate){
                    if(!word(rec,node+0x1C,4,flags)){error="Scene sound query member flags unknown";return false;}
                    if(flags&8u){
                        if(!word(rec,node+0x38,2,channel)){error="Scene sound query member channel unknown";return false;}
                        result=std::int32_t(std::int16_t(channel));error.clear();return true;
                    }
                }
                ++count;
                if(!word(rec,node+0x3D,1,limit)){error="Scene sound query member count unknown";return false;}
                if(count==limit)break;
            }
            node=next;
        }
        result=-1;error.clear();return true;
    }catch(const std::bad_alloc&){error="Scene sound query allocation refused";return false;}
}

// r607 item 120: 4BE10 reads the bound descriptor's pitch half (+4); the member keeps only its coordinate (+0x44), whose bytes
// are the retained bank payload (the same chunk select_native_sound_descriptor copies from). Unknown / outside refuses.
static bool fill_retained_sound_descriptor(const AudioBankLoadPrefixSnapshot& prefix,NativeSoundDescriptorSelection& selected,std::string& error){
    const auto& chunk=prefix.chunk;
    if(!prefix.known||chunk.bytes.size()!=chunk.known.size()||selected.coordinate<chunk.coordinate||
       std::uint64_t(selected.coordinate-chunk.coordinate)+16>chunk.bytes.size()){error="Sound update pitch descriptor outside SAME retained bank payload";return false;}
    const auto at=std::size_t(selected.coordinate-chunk.coordinate);selected.stride=16;
    for(unsigned b=0;b<16;++b){if(chunk.known[at+b]>1){error="Sound update descriptor knowledge invalid";return false;}selected.bytes[b]=chunk.bytes[at+b];selected.known[b]=chunk.known[at+b];}
    return true;
}

bool NativeAudioStartupContext::plan_scene_sound_update(std::uint64_t sequence,const AudioSoundRequestCapture& request,
    NativeSceneSoundGroupPlan& out,std::string& error)const{
    if(!impl_||out.owned()||!impl_->scene_finish.snapshot().returned||!impl_->stream_globals.native_owner||sequence>UINT64_MAX-10||
       sequence<=impl_->third_manager.snapshot().last_sequence||sequence<=impl_->services.snapshot().last_sequence){
        error="Scene sound update requires SAME returned scene audio owner/fresh plan/ordered sequence";return false;
    }
    try{
        const auto read=[&](unsigned at,unsigned width){std::uint32_t value=0;for(unsigned b=0;b<width;++b){if(request.known[at+b]!=1)throw std::logic_error("Sound update consumed request word unknown");value|=std::uint32_t(request.bytes[at+b])<<(8*b);}return value;};
        const auto flags=read(0,4),channel=read(14,2),group=read(8,4);
        if(flags&1u){error="Sound update with start/bind flag is not this path";return false;}
        if(flags&~0x8000000Eu){error="Sound update request flags beyond volume/pan/rate/high-bit are not composed";return false;}
        if(channel==65535u){error="Whole-group sound update (channel -1, 0x4B784) is not composed here";return false;}
        NativeSceneSoundGroupPlan next;next.manager_=impl_->third_manager;
        next.tail_engine_preimage_=impl_->tail.snapshot().engine;next.manager_.state_.engine=next.tail_engine_preimage_;next.services_=impl_->services;
        next.owner_=impl_.get();next.expected_sequence_=impl_->third_manager.snapshot().last_sequence;
        std::uint32_t member=0;
        if(!resolve_audio_group_member_at_root(impl_->manager_profile,next.manager_,group,std::int32_t(std::int16_t(channel)),member,error))return false;
        if(!member){next.indexed_request_complete_=true;out=std::move(next);return true;} // source lookup returned 0, no effects
        next.member_=member;
        if(!prepare_audio_sound_early(impl_->manager_profile,sequence,member,request,NativeSoundDescriptorSelection{},next.manager_,next.early_,error))return false;
        if(next.early_.source_failed||next.early_.needs_bind){
            if(next.early_.needs_bind){error="Sound update reuse branch unexpectedly needs bind";return false;}
            next.indexed_request_complete_=true;out=std::move(next);return true;
        }
        if(!admit_audio_sound_parameters(impl_->manager_profile,sequence+1,member,request,next.manager_,next.services_,next.admission_,error))return false;
        if(next.admission_.admitted){
            NativeSoundDescriptorSelection selected;selected.coordinate=next.early_.descriptor;
            if((flags&4u)&&!fill_retained_sound_descriptor(impl_->bank_prefix.snapshot(),selected,error))return false; // r607 item 120
            if(!enqueue_audio_sound_parameters(impl_->manager_profile,sequence+2,member,selected,request,next.manager_,next.parameters_,error))return false;
            AudioManagerQueueReceipt distance;
            if(!enqueue_audio_sound_distance_transition(impl_->manager_profile,next.manager().last_sequence+1,member,request,next.manager_,distance,error))return false;
            next.indexed_request_return_=member;
        }
        next.indexed_request_complete_=true;out=std::move(next);return true;
    }catch(const std::bad_alloc&){error="Sound update staging allocation refused";return false;}catch(const std::logic_error& e){error=e.what();return false;}
}

// r607 item 120: manager-0 copy of plan_scene_sound_update (identical source path 4BB2C, manager [0x78878]).
bool NativeAudioStartupContext::plan_sound_update(unsigned manager,std::uint64_t sequence,const AudioSoundRequestCapture& request,
    NativeSceneSoundGroupPlan& out,std::string& error,const NativeSceneSoundGroupPlan* preceding)const{
    if(manager==2&&!preceding)return plan_scene_sound_update(sequence,request,out,error);
    if(manager>2||!impl_||out.owned()||!impl_->scene_finish.snapshot().returned||!impl_->stream_globals.native_owner||sequence>UINT64_MAX-10||
       sequence<=impl_->manager(manager).snapshot().last_sequence||sequence<=impl_->services.snapshot().last_sequence){
        error="Scene sound update requires SAME returned scene audio owner/fresh plan/ordered sequence";return false;
    }
    if(preceding&&(preceding->owner_!=impl_.get()||preceding->committed_||!preceding->indexed_request_complete_||
       preceding->manager_index_!=manager||preceding->expected_sequence_!=impl_->manager(manager).snapshot().last_sequence||
       sequence<=preceding->manager().last_sequence||sequence<=preceding->services().last_sequence||
       !same_source_frame_region(preceding->tail_engine_preimage_,impl_->tail.snapshot().engine)||impl_->state.frame_prefix.known||
       (!impl_->source_runtime_active&&!native_source_audio_enabled()))){
        error="Sound followup needs a current same-manager complete source predecessor and ordered private sequence";return false;
    }
    try{
        const auto read=[&](unsigned at,unsigned width){std::uint32_t value=0;for(unsigned b=0;b<width;++b){if(request.known[at+b]!=1)throw std::logic_error("Sound update consumed request word unknown");value|=std::uint32_t(request.bytes[at+b])<<(8*b);}return value;};
        const auto flags=read(0,4),channel=read(14,2),group=read(8,4);
        if(flags&1u){error="Sound update with start/bind flag is not this path";return false;}
        if(flags&~0x8000000Eu){error="Sound update request flags beyond volume/pan/rate/high-bit are not composed";return false;}
        if(channel==65535u){error="Whole-group sound update (channel -1, 0x4B784) is not composed here";return false;}
        NativeSceneSoundGroupPlan next;next.manager_index_=manager;next.manager_=preceding?preceding->manager_:impl_->manager(manager);
        next.tail_engine_preimage_=impl_->tail.snapshot().engine;
        if(!preceding)next.manager_.state_.engine=next.tail_engine_preimage_;
        next.services_=preceding&&preceding->services().known?preceding->services_:impl_->services;
        next.services_.state_.engine=next.manager().engine;
        next.owner_=impl_.get();next.expected_sequence_=impl_->manager(manager).snapshot().last_sequence;
        std::uint32_t member=0;
        if(!resolve_audio_group_member_at_root(impl_->manager_profile,next.manager_,group,std::int32_t(std::int16_t(channel)),member,error))return false;
        if(!member){next.indexed_request_complete_=true;out=std::move(next);return true;} // source lookup returned 0, no effects
        next.member_=member;
        if(!prepare_audio_sound_early(impl_->manager_profile,sequence,member,request,NativeSoundDescriptorSelection{},next.manager_,next.early_,error))return false;
        if(next.early_.source_failed||next.early_.needs_bind){
            if(next.early_.needs_bind){error="Sound update reuse branch unexpectedly needs bind";return false;}
            next.indexed_request_complete_=true;out=std::move(next);return true;
        }
        if(!admit_audio_sound_parameters(impl_->manager_profile,sequence+1,member,request,next.manager_,next.services_,next.admission_,error))return false;
        if(next.admission_.admitted){
            NativeSoundDescriptorSelection selected;selected.coordinate=next.early_.descriptor;
            if((flags&4u)&&!fill_retained_sound_descriptor(impl_->bank_prefix.snapshot(),selected,error))return false; // r607 item 120
            if(!enqueue_audio_sound_parameters(impl_->manager_profile,sequence+2,member,selected,request,next.manager_,next.parameters_,error))return false;
            AudioManagerQueueReceipt distance;
            if(!enqueue_audio_sound_distance_transition(impl_->manager_profile,next.manager().last_sequence+1,member,request,next.manager_,distance,error))return false;
            next.indexed_request_return_=member;
        }
        next.indexed_request_complete_=true;out=std::move(next);return true;
    }catch(const std::bad_alloc&){error="Sound update staging allocation refused";return false;}catch(const std::logic_error& e){error=e.what();return false;}
}

bool NativeAudioStartupContext::plan_scene_sound_stop(std::uint64_t sequence,std::uint32_t group,std::int32_t channel,
    NativeSceneSoundGroupPlan& out,std::string& error)const{
    if(!impl_||out.owned()||!impl_->scene_finish.snapshot().returned||!impl_->stream_globals.native_owner||sequence>UINT64_MAX-10||
       sequence<=impl_->third_manager.snapshot().last_sequence||sequence<=impl_->services.snapshot().last_sequence){
        error="Scene sound stop requires SAME returned scene audio owner/fresh plan/ordered sequence";return false;
    }
    if(!group||channel<0){error="ASL scene sound stop needs a group and an original nonnegative stack channel";return false;}
    try{
        NativeSceneSoundGroupPlan next;next.manager_=impl_->third_manager;
        next.tail_engine_preimage_=impl_->tail.snapshot().engine;next.manager_.state_.engine=next.tail_engine_preimage_;next.services_=impl_->services;
        next.owner_=impl_.get();next.expected_sequence_=impl_->third_manager.snapshot().last_sequence;
        NativeSceneSoundStopReceipt stop;
        if(!enqueue_native_scene_sound_stop(impl_->manager_profile,sequence,group,channel,next.manager_,stop,error))return false;
        next.last_command_=std::move(stop.command);next.member_=stop.member;
        next.indexed_request_return_=0; // Original4C0C0 always returns zero.
        next.indexed_request_complete_=true;out=std::move(next);return true;
    }catch(const std::bad_alloc&){error="Sound stop staging allocation refused";return false;}catch(const std::logic_error& e){error=e.what();return false;}
}

bool NativeAudioStartupContext::plan_sound_stop(unsigned manager,std::uint64_t sequence,std::uint32_t group,std::int32_t channel,
    NativeSceneSoundGroupPlan& out,std::string& error,const NativeSceneSoundGroupPlan* preceding)const{
    if(manager==2&&!preceding)return plan_scene_sound_stop(sequence,group,channel,out,error);
    if(manager>2||!impl_||out.owned()||!impl_->scene_finish.snapshot().returned||!impl_->stream_globals.native_owner||sequence>UINT64_MAX-10||
       sequence<=impl_->manager(manager).snapshot().last_sequence||sequence<=impl_->services.snapshot().last_sequence){
        error="Sound stop requires manager 0/1/2, SAME returned scene audio owner/fresh plan/ordered sequence";return false;
    }
    if(!group||channel<0){error="ASL sound stop needs a group and an original nonnegative stack channel";return false;}
    if(preceding&&(preceding->owner_!=impl_.get()||preceding->committed_||!preceding->indexed_request_complete_||
       preceding->manager_index_!=manager||preceding->expected_sequence_!=impl_->manager(manager).snapshot().last_sequence||
       sequence<=preceding->manager().last_sequence||sequence<=preceding->services().last_sequence||
       !same_source_frame_region(preceding->tail_engine_preimage_,impl_->tail.snapshot().engine)||impl_->state.frame_prefix.known||
       (!impl_->source_runtime_active&&!native_source_audio_enabled()))){
        error="Sound followup needs a current same-manager complete source predecessor and ordered private sequence";return false;
    }
    try{
        NativeSceneSoundGroupPlan next;next.manager_index_=manager;next.manager_=preceding?preceding->manager_:impl_->manager(manager);
        next.tail_engine_preimage_=impl_->tail.snapshot().engine;
        if(!preceding)next.manager_.state_.engine=next.tail_engine_preimage_;
        next.services_=preceding&&preceding->services().known?preceding->services_:impl_->services;
        next.services_.state_.engine=next.manager().engine;
        next.owner_=impl_.get();next.expected_sequence_=impl_->manager(manager).snapshot().last_sequence;
        NativeSceneSoundStopReceipt stop;
        if(!enqueue_native_scene_sound_stop(impl_->manager_profile,sequence,group,channel,next.manager_,stop,error))return false;
        next.last_command_=std::move(stop.command);next.member_=stop.member;
        next.indexed_request_return_=0;next.indexed_request_complete_=true;out=std::move(next);return true;
    }catch(const std::bad_alloc&){error="Sound stop staging allocation refused";return false;}catch(const std::logic_error& e){error=e.what();return false;}
}

struct NativeSceneSoundCommit::Data {
    OwnedAudioServiceTail tail;OwnedAudioStreamingServices services;OwnedAudioKind1Prefix kind1;OwnedAudioKind1Voice kind1_voice;
    OwnedAudioKind1IRQ irq;OwnedAudioResourceManager first,second,third;OwnedAudioStreamQueue queue;NativeAudioStartupSnapshot state;
    std::uint64_t expected_sequence=0,published_sequence=0;const void* owner=nullptr;
    unsigned manager_index=2;
    bool engine_only=false;
    AudioEngineRegion engine_preimage;
};

bool NativeAudioStartupContext::prepare_scene_fade_commit(const AudioEngineRegion& before,const AudioEngineRegion& after,
    NativeSceneSoundCommit& out,std::string& error)const{return prepare_scene_fade_commit_impl(before,after,0u,0xfffffe00u,out,error);}
bool NativeAudioStartupContext::prepare_scene_fade_in_commit(const AudioEngineRegion& before,const AudioEngineRegion& after,
    NativeSceneSoundCommit& out,std::string& error)const{return prepare_scene_fade_commit_impl(before,after,0x1000u,0x200u,out,error);}
bool NativeAudioStartupContext::prepare_scene_fade_commit_values(const AudioEngineRegion& before,const AudioEngineRegion& after,std::uint32_t b8,std::uint32_t bc,
    NativeSceneSoundCommit& out,std::string& error)const{return prepare_scene_fade_commit_impl(before,after,b8,bc,out,error);}
bool NativeAudioStartupContext::prepare_scene_fade_commit_impl(const AudioEngineRegion& before,const AudioEngineRegion& after,
    std::uint32_t target_b8,std::uint32_t slew_bc,NativeSceneSoundCommit& out,std::string& error)const{
    if(!impl_||!impl_->state.known||!impl_->driver.current_thread()||impl_->state.frame_prefix.known){error="Scene fade needs current idle audio owner";return false;}
    const auto& engine=impl_->tail.snapshot().engine;
    if(!engine.coordinate||before.coordinate!=engine.coordinate||before.bytes!=engine.bytes||before.known!=engine.known||
       after.coordinate!=engine.coordinate||after.bytes.size()!=engine.bytes.size()||after.known.size()!=engine.known.size()||engine.bytes.size()<0xc0){error="Scene fade actual engine preimage/extent differs";return false;}
    for(unsigned i=0;i<engine.bytes.size();++i){
        if(i<0xb8||i>=0xc0){if(after.bytes[i]!=before.bytes[i]||after.known[i]!=before.known[i]){error="Scene fade attempted unrelated engine write";return false;}}
        else{
            const auto at=i<0xbc?i-0xb8:i-0xbc;
            const std::uint32_t value=i<0xbc?target_b8:slew_bc;
            if(after.known[i]!=1||after.bytes[i]!=std::uint8_t(value>>(8*at))){error="Scene fade target/slew differs from qualified source mode";return false;}
        }
    }
    const auto last=std::max({impl_->tail.snapshot().last_sequence,impl_->services.snapshot().last_sequence,impl_->kind1.snapshot().last_sequence,
        impl_->kind1_voice.snapshot().last_sequence,impl_->irq.snapshot().last_sequence,impl_->queue.snapshot().last_sequence,
        impl_->first_manager.snapshot().last_sequence,impl_->second_manager.snapshot().last_sequence,impl_->third_manager.snapshot().last_sequence,
        impl_->sample_backend.snapshot().last_sequence});
    if(last>UINT64_MAX-2){error="Scene fade audio sequence exhausted";return false;}
    try{
        auto data=std::make_shared<NativeSceneSoundCommit::Data>();
        data->tail=impl_->tail;data->services=impl_->services;data->kind1=impl_->kind1;data->kind1_voice=impl_->kind1_voice;data->irq=impl_->irq;
        data->first=impl_->first_manager;data->second=impl_->second_manager;data->third=impl_->third_manager;data->queue=impl_->queue;
        const auto patch=[&](AudioEngineRegion& region){
            if(region.coordinate!=engine.coordinate||region.bytes.size()!=engine.bytes.size()||region.known.size()!=region.bytes.size())return false;
            for(unsigned i=0xb8;i<0xc0;++i){
                if(region.known[i]!=before.known[i]||(before.known[i]&&region.bytes[i]!=before.bytes[i]))return false;
                region.bytes[i]=after.bytes[i];region.known[i]=1;
            }
            return true;
        };
        if(!patch(data->tail.state_.engine)||!patch(data->services.state_.engine)||!patch(data->kind1.state_.storage.engine)||
           !patch(data->kind1_voice.state_.engine)||!patch(data->irq.state_.engine)||!patch(data->first.state_.engine)||
           !patch(data->second.state_.engine)||!patch(data->third.state_.engine)){error="Scene fade consumed engine aliases disagree";return false;}
        const auto sequence=last+1;
        data->tail.state_.last_sequence=data->services.state_.last_sequence=data->kind1.state_.last_sequence=data->kind1_voice.state_.last_sequence=
            data->irq.state_.last_sequence=data->kind1.state_.storage.last_sequence=data->first.state_.last_sequence=data->second.state_.last_sequence=data->third.state_.last_sequence=sequence;
        auto backend=impl_->sample_backend;
        if(!impl_->renew_queue(data->queue,data->tail,backend,sequence+1,error))return false;
        data->state=impl_->updated_state(data->tail,data->kind1,data->kind1_voice,data->services,impl_->sample_backend,data->queue);
        data->state.first_manager=data->first.snapshot();data->state.second_manager=data->second.snapshot();data->state.third_manager=data->third.snapshot();
        data->owner=impl_.get();data->expected_sequence=impl_->third_manager.snapshot().last_sequence;data->engine_only=true;data->engine_preimage=before;
        out.data_=std::move(data);error.clear();return true;
    }catch(const std::bad_alloc&){error="Scene fade audio allocation refused before publication";return false;}
}
bool NativeAudioStartupContext::publish_scene_fade_commit(NativeSceneSoundCommit& commit)noexcept{
    if(!impl_||!commit.data_||!commit.data_->engine_only||commit.data_->owner!=impl_.get()||
       commit.data_->expected_sequence!=impl_->third_manager.snapshot().last_sequence)return false;
    auto& d=*commit.data_;const auto& engine=impl_->tail.snapshot().engine;
    if(d.engine_preimage.coordinate!=engine.coordinate||d.engine_preimage.bytes!=engine.bytes||d.engine_preimage.known!=engine.known)return false;
    impl_->tail=std::move(d.tail);impl_->services=std::move(d.services);impl_->kind1=std::move(d.kind1);impl_->kind1_voice=std::move(d.kind1_voice);
    impl_->irq=std::move(d.irq);impl_->first_manager=std::move(d.first);impl_->second_manager=std::move(d.second);impl_->third_manager=std::move(d.third);
    impl_->queue=std::move(d.queue);impl_->state=std::move(d.state);reconcile_source_runtime_after_commit();commit.data_.reset();return true;
}

bool NativeAudioStartupContext::prepare_scene_sound_commit(const NativeSceneSoundGroupPlan& plan,NativeSceneSoundCommit& out,std::string& error)const{
    if(!impl_||plan.owner_!=impl_.get()||plan.committed_||!plan.indexed_request_complete_||
       plan.manager_index_>2||
       plan.expected_sequence_!=impl_->manager(plan.manager_index_).snapshot().last_sequence){error="Scene sound commit requires SAME fresh complete plan";return false;}
    if(impl_->state.frame_prefix.known){error="Scene sound commit blocked by outstanding source audio frame";return false;}
    const auto& engine=impl_->tail.snapshot().engine;const auto& planned=plan.manager().engine;
    const auto sameExtent=[&](const AudioEngineRegion& r){return r.coordinate==engine.coordinate&&r.bytes.size()==engine.bytes.size()&&r.known.size()==r.bytes.size();};
    const auto sameBytes=[&](const AudioEngineRegion& r){return sameExtent(r)&&r.bytes==engine.bytes&&r.known==engine.known;};
    if(!sameExtent(planned)||!sameExtent(impl_->services.snapshot().engine)||!sameExtent(impl_->kind1.snapshot().storage.engine)||
       !sameExtent(impl_->kind1_voice.snapshot().engine)||!sameExtent(impl_->irq.snapshot().engine)||!sameExtent(impl_->queue.snapshot().engine)||
       !sameExtent(impl_->first_manager.snapshot().engine)||!sameExtent(impl_->second_manager.snapshot().engine)||!sameExtent(impl_->third_manager.snapshot().engine)||
       plan.tail_engine_preimage_.coordinate!=engine.coordinate||!sameBytes(plan.tail_engine_preimage_)){
        const auto diff=[&](const AudioEngineRegion& r){std::string text;unsigned n=0;if(r.bytes.size()!=engine.bytes.size())return std::string("size");
            for(std::size_t i=0;i<r.bytes.size();++i)if(r.bytes[i]!=engine.bytes[i]||r.known[i]!=engine.known[i]){if(n++<6)text+=" +0x"+[&]{char b[16];std::snprintf(b,sizeof b,"%zX",i);return std::string(b);}()+"("+std::to_string(r.known[i])+std::to_string(engine.known[i])+")";}
            return std::to_string(n)+":"+text;};
        error="Scene sound commit live engine aliases differ from the plan preimage: third_vs_tail="+diff(impl_->third_manager.snapshot().engine)+" first_vs_tail="+diff(impl_->first_manager.snapshot().engine)+" planned_vs_tail="+diff(planned)+" planned="+std::to_string(sameExtent(planned))+
            " services="+std::to_string(sameExtent(impl_->services.snapshot().engine))+" kind1="+std::to_string(sameExtent(impl_->kind1.snapshot().storage.engine))+
            " voice="+std::to_string(sameExtent(impl_->kind1_voice.snapshot().engine))+" irq="+std::to_string(sameExtent(impl_->irq.snapshot().engine))+
            " queue="+std::to_string(sameExtent(impl_->queue.snapshot().engine))+" first_bytes="+std::to_string(sameBytes(impl_->first_manager.snapshot().engine))+
            " second_bytes="+std::to_string(sameBytes(impl_->second_manager.snapshot().engine))+" third_bytes="+std::to_string(sameBytes(impl_->third_manager.snapshot().engine));
        return false;
    }
    const auto& canonical=impl_->third_manager.snapshot().scratch;
    for(const auto* alias:{&impl_->first_manager.snapshot().scratch,&impl_->second_manager.snapshot().scratch}){
        if(alias->coordinate!=canonical.coordinate||alias->bytes!=canonical.bytes||alias->known!=canonical.known){error="Scene sound commit shared scratch live aliases disagree";return false;}
    }
    if(plan.manager().scratch.coordinate!=canonical.coordinate||plan.manager().scratch.bytes.size()!=canonical.bytes.size()){error="Scene sound plan scratch extent differs";return false;}
    const auto last=std::max({impl_->tail.snapshot().last_sequence,impl_->services.snapshot().last_sequence,impl_->kind1.snapshot().last_sequence,
        impl_->kind1_voice.snapshot().last_sequence,impl_->irq.snapshot().last_sequence,impl_->queue.snapshot().last_sequence,
        impl_->first_manager.snapshot().last_sequence,impl_->second_manager.snapshot().last_sequence,impl_->third_manager.snapshot().last_sequence,
        impl_->sample_backend.snapshot().last_sequence,plan.manager().last_sequence});
    if(last>std::numeric_limits<std::uint64_t>::max()-2){error="Scene sound commit sequence exhausted";return false;}
    try{
        auto data=std::make_shared<NativeSceneSoundCommit::Data>();
        data->tail=impl_->tail;data->services=impl_->services;data->kind1=impl_->kind1;data->kind1_voice=impl_->kind1_voice;data->irq=impl_->irq;
        data->first=impl_->first_manager;data->second=impl_->second_manager;data->third=impl_->third_manager;
        if(plan.manager_index_==0)data->first=plan.manager_;else if(plan.manager_index_==1)data->second=plan.manager_;else data->third=plan.manager_;data->queue=impl_->queue;
        if(plan.services_.snapshot().known)data->services=plan.services_;
        const auto sequence=last+1;
        const auto newEngine=plan.manager().engine;
        data->tail.state_.engine=data->services.state_.engine=data->kind1_voice.state_.engine=data->kind1.state_.storage.engine=newEngine;
        data->irq.state_.engine=data->first.state_.engine=data->second.state_.engine=data->third.state_.engine=newEngine;
        data->first.state_.scratch=data->second.state_.scratch=data->third.state_.scratch=plan.manager().scratch;
        data->tail.state_.last_sequence=data->services.state_.last_sequence=data->kind1_voice.state_.last_sequence=data->kind1.state_.last_sequence=
            data->irq.state_.last_sequence=data->kind1.state_.storage.last_sequence=sequence;
        data->first.state_.last_sequence=data->second.state_.last_sequence=data->third.state_.last_sequence=sequence;
        if(plan.manager_index_==1){
            if(data->second.snapshot().auxiliary.bytes.empty()&&!bind_cold_audio_kind1_auxiliary(data->kind1,data->second,error))return false;
            if(!reconcile_cold_audio_kind1_prefix(data->second,data->tail,data->kind1,error))return false;
        }
        auto backend=impl_->sample_backend;
        if(!impl_->renew_queue(data->queue,data->tail,backend,sequence+1,error))return false;
        data->state=impl_->updated_state(data->tail,data->kind1,data->kind1_voice,data->services,impl_->sample_backend,data->queue);
        data->state.first_manager=data->first.snapshot();data->state.second_manager=data->second.snapshot();data->state.third_manager=data->third.snapshot();
        data->manager_index=plan.manager_index_;data->expected_sequence=plan.expected_sequence_;data->published_sequence=sequence;data->owner=impl_.get();
        out.data_=std::move(data);error.clear();return true;
    }catch(const std::bad_alloc&){error="Scene sound commit staging allocation refused before publication";return false;}
}

bool NativeAudioStartupContext::publish_scene_sound_commit(NativeSceneSoundGroupPlan& plan,NativeSceneSoundCommit& commit)noexcept{
    if(!impl_||!commit.data_||commit.data_->engine_only||commit.data_->owner!=impl_.get()||plan.owner_!=impl_.get()||plan.committed_||
       commit.data_->manager_index!=plan.manager_index_||plan.manager_index_>2||
       commit.data_->expected_sequence!=impl_->manager(plan.manager_index_).snapshot().last_sequence)return false;
    auto& d=*commit.data_;
    impl_->tail=std::move(d.tail);impl_->services=std::move(d.services);impl_->kind1=std::move(d.kind1);impl_->kind1_voice=std::move(d.kind1_voice);
    impl_->irq=std::move(d.irq);impl_->first_manager=std::move(d.first);impl_->second_manager=std::move(d.second);impl_->third_manager=std::move(d.third);
    impl_->queue=std::move(d.queue);impl_->state=std::move(d.state);reconcile_source_runtime_after_commit();plan.committed_=true;commit.data_.reset();
    if(impl_->source_runtime_active||native_source_audio_enabled())return true; // Original callbacks own queued requests; no compatibility stop timers.
    // r607 item 123: the native model never runs the manager callbacks (0x496F8), so every newly queued node of opcode 1 (0x48348
    // release), 2 (0x48538 start) or 4 (0x487AC stop) on manager 0 / 2 is recorded here with its due tick (relative delays summed in
    // queue order). Start -> the stop it queues after max(1000 * descriptor word0 / member+24, manager+58) (none: no descriptor or
    // member+40 == 0); release -> its kind0 flag write, then (member+40 == 0) a stop after manager+58; stop -> 487AC.
    // Stream members (+18 service) keep the item 79 lifecycle and are skipped.
    try{
        if(impl_->sample_seen_generation!=impl_->state.generation){impl_->sample_seen.clear();impl_->sample_seen_generation=impl_->state.generation;}
        for(unsigned mi:{0u,1u,2u}){
            const auto& ms=impl_->manager(mi).snapshot();
            if(!ms.known||!ms.returned||!ms.published)continue;
            const auto rd=[&](std::uint32_t a,unsigned w,std::uint32_t& v){
                for(const AudioEngineRegion* r:{&ms.manager,&ms.commands,&ms.logical_records}){
                    if(a<r->coordinate||std::uint64_t(a-r->coordinate)+w>r->bytes.size()||r->known.size()!=r->bytes.size())continue;
                    v=0;const auto at=std::size_t(a-r->coordinate);for(unsigned b=0;b<w;++b){if(!r->known[at+b])return false;v|=std::uint32_t(r->bytes[at+b])<<(8*b);}return true;}
                return false;};
            const auto q=ms.manager.coordinate+0x20;std::uint32_t p=0,m58=0,kind=0;
            if(!rd(q+8,4,p)||!rd(ms.manager.coordinate+0x58,4,m58)||!rd(ms.manager.coordinate+0x4c,4,kind))throw std::logic_error("queue head / manager+58 / +4C unknown");
            std::vector<std::uint32_t> present;std::uint32_t sum=0;std::vector<std::pair<std::uint32_t,std::uint32_t>> factors; // member -> latest opcode-8 payload
            for(unsigned visits=0;p&&visits<512;++visits){
                std::uint32_t d=0,next=0,op=0,member=0;
                if(!rd(p+8,4,d)||!rd(p,4,next))throw std::logic_error("queue node unknown");
                sum+=d;present.push_back(p);
                if(rd(p+0x0c,2,op)&&rd(p+0x18,4,member)&&member){
                    if(op==8){std::uint32_t f=0;if(rd(p+0x10,4,f)){bool set=false;for(auto& e:factors)if(e.first==member){e.second=f;set=true;}if(!set)factors.push_back({member,f});}}
                    const bool seen=std::any_of(impl_->sample_seen.begin(),impl_->sample_seen.end(),[&](const auto& s){return s.manager==mi&&s.node==p;});
                    if(!seen&&(op==1||op==2||op==4)){
                        if(std::getenv("HP1_SAMPLE_STOP_TRACE")){std::uint32_t td=0,th=0,tf=0;rd(member+0x44,4,td);rd(member+0x40,2,th);rd(member+0x1c,4,tf);std::cout<<"SAMPLE_STOP_NODE m="<<mi<<" kind="<<kind<<" op="<<op<<" member="<<member<<" desc="<<td<<" h40="<<th<<" f1c="<<tf<<" sum="<<sum<<'\n';} // r607 diagnostics only
                        impl_->sample_seen.push_back({mi,p});
                        std::uint32_t service=0,flags=0;
                        if(!rd(member+0x18,4,service)||!rd(member+0x1c,4,flags))throw std::logic_error("member +18 / +1C unknown");
                        // A requested release of a kind1 stream is keyoff48348 followed by
                        // cleanup49778. The Windows voice replaces the hardware keyoff;
                        // use the existing exact member/service cleanup at the due tick.
                        if(service&&kind==1&&op==1){impl_->sample_stops.push_back({mi,member,std::int64_t(sum),impl_->state.generation,false,true});++impl_->sample_stop_counts.scheduled;}
                        else if(service||(kind==1&&op!=2)){++impl_->sample_stop_counts.unscheduled;}
                        else if(op==4){impl_->sample_stops.push_back({mi,member,std::int64_t(sum),impl_->state.generation,false});++impl_->sample_stop_counts.scheduled;}
                        else if(op==1){impl_->sample_stops.push_back({mi,member,std::int64_t(sum),impl_->state.generation,true});++impl_->sample_stop_counts.scheduled;}
                        else{
                            std::uint32_t desc=0,h40=0,factor=0;
                            if(!rd(member+0x44,4,desc)||!rd(member+0x40,2,h40))throw std::logic_error("member +44 / +40 unknown");
                            for(const auto& e:factors)if(e.first==member)factor=e.second;
                            if(!factor&&!rd(member+0x24,4,factor))throw std::logic_error("member +24 unknown");
                            if(!desc||!h40){++impl_->sample_stop_counts.unscheduled;}
                            else{
                                std::int64_t delay=m58;
                                if(factor){
                                    const auto& chunk=impl_->bank_prefix.snapshot().chunk;std::uint32_t frames=0;
                                    if(desc<chunk.coordinate||std::uint64_t(desc-chunk.coordinate)+4>chunk.bytes.size()||chunk.known.size()!=chunk.bytes.size())throw std::logic_error("descriptor outside the retained bank payload");
                                    for(unsigned b=0;b<4;++b){if(!chunk.known[desc-chunk.coordinate+b])throw std::logic_error("descriptor word0 unknown");frames|=std::uint32_t(chunk.bytes[desc-chunk.coordinate+b])<<(8*b);}
                                    const std::uint32_t ticks=std::uint32_t(frames*1000u)/factor; // 0x48708..0x48734 (32-bit product)
                                    delay=ticks<m58?m58:ticks;
                                }
                                impl_->sample_stops.push_back({mi,member,std::int64_t(sum)+delay,impl_->state.generation,false});++impl_->sample_stop_counts.scheduled;
                            }
                        }
                    }
                }
                p=next;
            }
            if(std::getenv("HP1_SAMPLE_STOP_TRACE")){std::map<std::uint32_t,unsigned> hist;for(auto n:present){std::uint32_t o=0;if(rd(n+0x0c,2,o))++hist[o];}std::cout<<"SAMPLE_STOP_QUEUE m="<<mi<<" nodes="<<present.size();for(auto& h:hist)std::cout<<" op"<<h.first<<"="<<h.second;}std::cout<<'\n'; // r607 diagnostics only
            impl_->sample_seen.erase(std::remove_if(impl_->sample_seen.begin(),impl_->sample_seen.end(),[&](const auto& s){
                return s.manager==mi&&std::find(present.begin(),present.end(),s.node)==present.end();}),impl_->sample_seen.end());
        }
    }catch(const std::exception& e){if(impl_->sample_stop_error.empty())impl_->sample_stop_error=std::string("Sample stop scheduling: ")+e.what();}
    return true;
}
NativeAudioStartupContext::SampleStopCounts NativeAudioStartupContext::sample_stop_counts()const{
    SampleStopCounts c;if(!impl_)return c;c=impl_->sample_stop_counts;c.pending=impl_->sample_stops.size();return c;
}
bool NativeAudioStartupContext::advance_native_sample_stops(std::string& error){
    if(!impl_){error="Sample stops need the audio owner";return false;}
    if(impl_->source_runtime_active||native_source_audio_enabled()){error.clear();return true;} // Keep requests for actual4A3EC callbacks; never drain by compatibility budgets.
    if(!impl_->sample_stop_error.empty()){error=impl_->sample_stop_error;return false;}
    // r607 item 217: no early return on an empty stop list; the queue drain below runs every frame.
    const auto& engine=impl_->tail.snapshot().engine;std::uint32_t ac=0;
    if(engine.coordinate>0xFFFFFF00u||engine.bytes.size()<0xB0||engine.known.size()!=engine.bytes.size()){if(impl_->sample_stops.empty()){error.clear();return true;}error="Sample stop clock: engine+AC unavailable";return false;}
    for(unsigned b=0;b<4;++b){if(!engine.known[0xAC+b]){if(impl_->sample_stops.empty()){error.clear();return true;}error="Sample stop clock: engine+AC unknown";return false;}ac|=std::uint32_t(engine.bytes[0xAC+b])<<(8*b);}
    const std::int64_t step=2*std::int64_t(ac);
    for(auto& t:impl_->sample_stops)t.ticks-=step;
    impl_->sample_stops.erase(std::remove_if(impl_->sample_stops.begin(),impl_->sample_stops.end(),[&](const auto& t){return t.generation!=impl_->state.generation;}),impl_->sample_stops.end()); // a new scene audio lifetime drops them
    for(std::size_t i=0;i<impl_->sample_stops.size();){
        auto t=impl_->sample_stops[i];if(t.ticks>0){++i;continue;}
        try{
            if(t.stream){
                if(!complete_native_stream_member(t.member,error,t.manager)){error="Requested stream release cleanup: "+error;return false;}
                ++impl_->sample_stop_counts.applied;
                if(std::getenv("HP1_STREAM_MANAGER_CHECK"))std::cout<<"STREAM_PCM_STOP_REQUEST manager="<<t.manager<<" member="<<t.member<<" source_cleanup=49778 native_keyoff_policy=1\n";
                impl_->sample_stops.erase(impl_->sample_stops.begin()+std::ptrdiff_t(i));continue;
            }
            auto& owner=impl_->manager(t.manager);
            const auto last=std::max(owner.snapshot().last_sequence,impl_->services.snapshot().last_sequence);
            NativeSceneSoundGroupPlan plan;plan.manager_index_=t.manager;plan.manager_=owner;plan.services_=impl_->services;
            plan.tail_engine_preimage_=impl_->tail.snapshot().engine;plan.manager_.state_.engine=plan.tail_engine_preimage_;plan.services_.state_.engine=plan.tail_engine_preimage_;
            plan.owner_=impl_.get();plan.expected_sequence_=owner.snapshot().last_sequence;
            if(t.release){
                std::uint32_t h40=0;
                if(!release_audio_sample_member(impl_->manager_profile,last+1,t.member,plan.manager_,h40,error)){error="Sample member release 0x48348: "+error;return false;}
                plan.member_=t.member;plan.indexed_request_complete_=true;NativeSceneSoundCommit commit;
                if(!prepare_scene_sound_commit(plan,commit,error)){error="Sample member release commit: "+error;return false;}
                if(!publish_scene_sound_commit(plan,commit)){error="Sample member release publication refused";return false;}
                if(!h40){std::uint32_t m58=0;const auto& ms=owner.snapshot();const auto at=std::size_t(0x58);
                    for(unsigned b=0;b<4;++b)m58|=std::uint32_t(ms.manager.bytes.at(at+b))<<(8*b);
                    impl_->sample_stops.push_back({t.manager,t.member,std::max<std::int64_t>(1,m58),impl_->state.generation,false});++impl_->sample_stop_counts.scheduled;}
                ++impl_->sample_stop_counts.released;
                impl_->sample_stops.erase(impl_->sample_stops.begin()+std::ptrdiff_t(i));continue;
            }
            AudioSampleMemberStopReceipt receipt;
            if(!stop_audio_sample_member(impl_->manager_profile,last+1,t.member,plan.manager_,receipt,error)){error="Sample member stop 0x487AC: "+error;return false;}
            if(receipt.deferred){std::uint32_t m58=0;const auto& ms=owner.snapshot();const auto at=std::size_t(ms.manager.coordinate+0x58-ms.manager.coordinate);
                for(unsigned b=0;b<4;++b)m58|=std::uint32_t(ms.manager.bytes.at(at+b))<<(8*b);
                impl_->sample_stops[i].ticks+=std::max<std::int64_t>(1,m58);++impl_->sample_stop_counts.deferred;++i;continue;}
            if(receipt.applied){
                plan.member_=t.member;plan.indexed_request_complete_=true;NativeSceneSoundCommit commit;
                if(!prepare_scene_sound_commit(plan,commit,error)){error="Sample member stop commit: "+error;return false;}
                if(!publish_scene_sound_commit(plan,commit)){error="Sample member stop publication refused";return false;}
                ++impl_->sample_stop_counts.applied;
            }else if(receipt.inactive)++impl_->sample_stop_counts.inactive;else ++impl_->sample_stop_counts.held;
        }catch(const std::bad_alloc&){error="Sample stop allocation refused";return false;}catch(const std::exception& e){error=std::string("Sample stop: ")+e.what();return false;}
        impl_->sample_stops.erase(impl_->sample_stops.begin()+std::ptrdiff_t(i));
    }
    // r607 item 217: drain the manager 0 / 2 queue heads (0x4A3EC -> 0x496F8 -> 0x47860) by the same elapsed ticks.
    if(impl_->queue_drain_generation!=impl_->state.generation){for(auto& b:impl_->queue_drain_budget)b=0;impl_->queue_drain_generation=impl_->state.generation;}
    for(unsigned mi:{0u,1u,2u}){
        auto& owner=impl_->manager(mi);const auto& ms=owner.snapshot();
        if(!ms.known||!ms.returned||!ms.published)continue;
        impl_->queue_drain_budget[mi]+=step;
        const auto last=std::max(ms.last_sequence,impl_->services.snapshot().last_sequence);
        AudioQueueDrainReceipt drain;
        if(!drain_audio_manager_queue(impl_->manager_profile,last+1,owner,impl_->queue_drain_budget[mi],drain,error)){error="Manager queue drain 0x47860: "+error;return false;}
        impl_->sample_stop_counts.drained+=drain.popped;if(drain.blocked)++impl_->sample_stop_counts.drain_blocked;
        if(drain.popped){if(mi==0)impl_->state.first_manager=owner.snapshot();else if(mi==1)impl_->state.second_manager=owner.snapshot();else impl_->state.third_manager=owner.snapshot();} // keep the published snapshot copy current
        if(drain.popped)impl_->sample_seen.erase(std::remove_if(impl_->sample_seen.begin(),impl_->sample_seen.end(),[&](const auto& s){
            return s.manager==mi&&std::find(drain.nodes.begin(),drain.nodes.end(),s.node)!=drain.nodes.end();}),impl_->sample_seen.end());
    }
    error.clear();return true;
}

bool NativeAudioStartupContext::plan_scene_indexed_sound_request(std::uint64_t sequence,unsigned bank,std::int32_t rawId,
    const AudioSoundRequestCapture& request,NativeSceneSoundGroupPlan& plan,std::string& error)const{
    if(!impl_||(plan.manager_index_!=1&&plan.manager_index_!=2)||plan.owner_!=impl_.get()||plan.expected_sequence_!=impl_->manager(plan.manager_index_).snapshot().last_sequence||!plan.member_||plan.indexed_request_complete_||sequence>UINT64_MAX-10){error="Indexed sound request needs SAME fresh resolved member plan";return false;}
    try{
        const auto read=[&](unsigned at,unsigned width){std::uint32_t value=0;for(unsigned b=0;b<width;++b){if(request.known[at+b]!=1)throw std::logic_error("Indexed sound request consumed input unknown");value|=std::uint32_t(request.bytes[at+b])<<(8*b);}return value;};
        const auto flags=read(0,4),channel=read(14,2);
        if(!flags){error="Zero flags start-only wrapper path is not composed";return false;}
        if(channel==65535||channel!=(plan.channel_.raw_return&65535u)||read(8,4)!=plan.group().root_coordinate){error="Indexed sound request unresolved/whole-group selector unsupported";return false;}
        auto next=plan;
        if(flags&1){
            const auto header=read(4,4);
            if(!header)next.descriptor_={};
            else{
                if(bank>=5||header!=impl_->headers.snapshot().headers[bank].coordinate||(read(12,2)!=(std::uint32_t(rawId)&65535u))){error="Indexed sound request actual header/sample authority differs";return false;}
                if(!plan_scene_sound_descriptor(bank,rawId,next,error))return false;
            }
        }
        if(!prepare_audio_sound_early(impl_->manager_profile,sequence,next.member_,request,next.descriptor_,next.manager_,next.early_,error))return false;
        if(next.early_.source_failed){next.indexed_request_complete_=true;next.indexed_request_return_=0;plan=std::move(next);return true;}
        if(next.early_.needs_bind){if(!plan_scene_kind1_stream_binding(sequence+1,next.early_.offset,next,error))return false;}
        else if(next.early_.descriptor!=next.descriptor_.coordinate||!next.binding_.bound){error="Indexed reused descriptor requires actual retained binding";return false;}
        if(!next.binding_.bound){next.indexed_request_complete_=true;next.indexed_request_return_=0;plan=std::move(next);return true;}
        if(!plan_scene_sound_admission(sequence+3,request,next,error))return false;
        if(next.admission_.admitted){
            if(!plan_scene_sound_parameters(sequence+4,request,next,error)||!plan_scene_sound_start(sequence+8,request,next,error))return false;
            next.indexed_request_return_=next.start_.member_return;
        }
        next.indexed_request_complete_=true;plan=std::move(next);return true;
    }catch(const std::bad_alloc&){error="Indexed sound request staging allocation refused";return false;}catch(const std::logic_error& e){error=e.what();return false;}
}

}


namespace hp1native {
bool NativeAudioStartupContext::uses_source_text_speech()const noexcept{
    // Text requests in27028 precede the first53F68 audio boundary too.
    // Choose the canonical queue from the selected Main mode and completed
    // scene owner; published PCM is a later result, not a routing selector.
    return impl_&&(impl_->source_runtime_active||
        (native_source_audio_enabled()&&impl_->source_text_mode_qualified&&impl_->scene_finish.snapshot().returned));
}
bool NativeAudioStartupContext::stop_source_text_speech(unsigned lane,std::string& error){
    if(!impl_||!uses_source_text_speech()||lane>=2||!impl_->driver.current_thread()||impl_->source_main_pending){
        error="Source text stop requires current canonical owner outside a pending frame";return false;
    }
    if(!impl_->source_text_requested[lane]){error.clear();return true;}
    const auto sequence=std::max({impl_->source_runtime_sequence,impl_->tail.snapshot().last_sequence,
        impl_->services.snapshot().last_sequence,impl_->second_manager.snapshot().last_sequence});
    if(sequence>UINT64_MAX-32){error="Source text stop sequence exhausted";return false;}
    auto nextRequest=impl_->state.runtime_request;
    if(nextRequest.coordinate!=0x7C89C||nextRequest.bytes.size()!=44||nextRequest.known.size()!=44){error="Source text stop request owner unavailable";return false;}
    for(unsigned b=0;b<4;++b){nextRequest.bytes[8+b]=std::uint8_t(impl_->source_text_groups[lane]>>(8*b));nextRequest.known[8+b]=1;}
    nextRequest.bytes[14]=nextRequest.bytes[15]=0;nextRequest.known[14]=nextRequest.known[15]=1;
    NativeSceneSoundGroupPlan plan;NativeSceneSoundCommit commit;
    if(!plan_sound_stop(1,sequence+1,impl_->source_text_groups[lane],0,plan,error)||
       !prepare_scene_sound_commit(plan,commit,error)||!publish_scene_sound_commit(plan,commit))return false;
    impl_->state.runtime_request=std::move(nextRequest);
    impl_->source_text_requested[lane]=false;error.clear();return true;
}
bool NativeAudioStartupContext::start_source_text_speech(unsigned lane,unsigned sample,std::string& error,bool* admitted){
    if(!impl_||!uses_source_text_speech()||!impl_->source_text_mode_qualified||lane>=2||sample>65535||
       !impl_->driver.current_thread()||impl_->source_main_pending||impl_->source_text_requested[lane]){
        error="Source text start requires qualified current mode and a stopped text lane";return false;
    }
    const auto sequence=std::max({impl_->source_runtime_sequence,impl_->tail.snapshot().last_sequence,
        impl_->services.snapshot().last_sequence,impl_->second_manager.snapshot().last_sequence});
    if(sequence>UINT64_MAX-64){error="Source text start sequence exhausted";return false;}
    NativeSceneSoundGroupPlan plan;NativeSceneSoundCommit commit;
    if(impl_->source_text_groups[lane]){
        if(!plan_scene_sound_live_group(impl_->source_text_groups[lane],plan,error,1))return false;
    }else if(!plan_scene_sound_group(sequence+1,1,plan,error,1))return false;
    //525EC supplies channel0 explicitly; do not run auto channel selection.
    plan.channel_.known=true;plan.channel_.raw_return=0;
    if(!resolve_audio_group_member(impl_->manager_profile,plan.group_,plan.manager_,0,plan.member_,error))return false;
    if(!plan_scene_sound_descriptor(4,std::int32_t(sample),plan,error))return false;
    AudioSoundRequestCapture request;
    const auto put=[&](unsigned at,std::uint32_t value,unsigned width){for(unsigned b=0;b<width;++b){
        request.bytes[at+b]=std::uint8_t(value>>(8*b));request.known[at+b]=1;}};
    put(0,45,4);put(4,impl_->headers.snapshot().headers[4].coordinate,4);
    put(8,plan.group().root_coordinate,4);put(12,sample,2);put(14,0,2);put(16,127,4);put(28,4096,4);
    if(!plan_scene_indexed_sound_request(sequence+2,4,std::int32_t(sample),request,plan,error))return false;
    const bool started=plan.indexed_request_return_!=0;
    if(!started){
        // Original4CD3C maps the source request's zero to channel-1.
        // 525EC stores that handle; 526EC sees-1 and reports NOT playing.
        // Preserve the real failed-bind stores and all busy stream owners.
        error="Source text source-declared decline: lane="+std::to_string(lane)+" sample="+std::to_string(sample)
            +" descriptor="+std::to_string(plan.descriptor_.coordinate)+" early_failed="+std::to_string(plan.early_.source_failed)
            +" needs_bind="+std::to_string(plan.early_.needs_bind)+" bound="+std::to_string(plan.binding_.bound)
            +" admission_known="+std::to_string(plan.admission_.known)+" admitted="+std::to_string(plan.admission_.admitted)
            +" service="+std::to_string(plan.binding_.service)+" open_known="+std::to_string(plan.stream_open_.known)
            +" open_returned="+std::to_string(plan.stream_open_.returned)+" open_return="+std::to_string(plan.stream_open_.raw_return);
        if(const char* directory=std::getenv("HP1_SOURCE_AUDIO_LIVE_FIXTURES")){
            try{
                const auto path=std::filesystem::path(directory)/"source-text-bind-refusal";
                std::filesystem::create_directories(path);
                std::ofstream meta(path/"state.txt");meta<<error<<'\n';
                const auto dump=[&](const char* name,const AudioEngineRegion& region){
                    meta<<name<<' '<<region.coordinate<<' '<<region.bytes.size()<<'\n';
                    std::ofstream bytes(path/(std::string(name)+".bin"),std::ios::binary);
                    bytes.write(reinterpret_cast<const char*>(region.bytes.data()),std::streamsize(region.bytes.size()));
                    std::ofstream known(path/(std::string(name)+".known"),std::ios::binary);
                    known.write(reinterpret_cast<const char*>(region.known.data()),std::streamsize(region.known.size()));
                };
                dump("engine-before",impl_->tail.snapshot().engine);dump("engine-plan",plan.manager().engine);
                dump("services-before",impl_->services.snapshot().records);dump("services-plan",plan.services().records);
                dump("logical-before",impl_->second_manager.snapshot().logical_records);dump("logical-plan",plan.manager().logical_records);
                dump("manager-before",impl_->second_manager.snapshot().manager);dump("manager-plan",plan.manager().manager);
                dump("header4",impl_->headers.snapshot().headers[4]);dump("bank-payload",impl_->bank_prefix.snapshot().chunk);
                std::ofstream packet(path/"request.bin",std::ios::binary);
                packet.write(reinterpret_cast<const char*>(request.bytes.data()),44);
                packet.write(reinterpret_cast<const char*>(request.known.data()),44);
                meta<<"member "<<plan.member_<<" group "<<plan.group().root_coordinate<<" argument5 "<<plan.binding_.argument5<<" argument6 "<<plan.binding_.argument6<<'\n';
            }catch(const std::exception& ex){std::cerr<<"SOURCE_TEXT_BIND_DIAGNOSTIC_FAILED "<<ex.what()<<'\n';}
        }
    }
    const auto group=plan.group().root_coordinate;
    auto nextRequest=impl_->state.runtime_request;
    if(nextRequest.coordinate!=0x7C89C||nextRequest.bytes.size()!=44||nextRequest.known.size()!=44){error="Source text start request owner unavailable";return false;}
    for(unsigned b=0;b<44;++b)if(request.known[b]){nextRequest.bytes[b]=request.bytes[b];nextRequest.known[b]=1;}
    if(!prepare_scene_sound_commit(plan,commit,error)||!publish_scene_sound_commit(plan,commit))return false;
    impl_->state.runtime_request=std::move(nextRequest);
    impl_->source_text_groups[lane]=group;impl_->source_text_requested[lane]=started;
    if(admitted)*admitted=started;
    std::cout<<(started?"SOURCE_TEXT_SPEECH_START":"SOURCE_TEXT_SPEECH_DECLINED")<<" lane="<<lane<<" sample="<<sample<<" manager=1 group="<<group
        <<" channel="<<(started?0:-1)<<" flags=45 native_direct_voice=0 source_failure_committed="<<!started<<'\n';
    error.clear();return true;
}
bool NativeAudioStartupContext::query_source_text_speech(unsigned lane,bool& active,std::string& error){
    if(!impl_||!uses_source_text_speech()||lane>=2||!impl_->driver.current_thread()){
        error="Source text query requires SAME current canonical owner";return false;
    }
    if(!impl_->source_text_requested[lane]){active=false;error.clear();return true;}
    NativeSceneSoundGroupPlan plan;
    if(!plan_scene_sound_live_group(impl_->source_text_groups[lane],plan,error,1))return false;
    std::uint32_t member=0;
    if(!resolve_audio_group_member(impl_->manager_profile,plan.group_,plan.manager_,0,member,error))return false;
    const auto& records=plan.manager().logical_records;
    if(member<records.coordinate||std::uint64_t(member-records.coordinate)+32>records.bytes.size()){
        error="Source text query member outside actual manager";return false;
    }
    std::uint32_t flags=0;
    for(unsigned b=0;b<4;++b){const auto at=member-records.coordinate+0x1C+b;
        if(records.known[at]!=1){error="Source text query flags unknown";return false;}flags|=std::uint32_t(records.bytes[at])<<(8*b);}
    auto nextRequest=impl_->state.runtime_request;
    if(nextRequest.coordinate!=0x7C89C||nextRequest.bytes.size()!=44||nextRequest.known.size()!=44){error="Source text query request owner unavailable";return false;}
    for(unsigned b=0;b<4;++b){nextRequest.bytes[b]=0;nextRequest.known[b]=1;
        nextRequest.bytes[8+b]=std::uint8_t(impl_->source_text_groups[lane]>>(8*b));nextRequest.known[8+b]=1;}
    nextRequest.bytes[14]=nextRequest.bytes[15]=0;nextRequest.known[14]=nextRequest.known[15]=1;
    impl_->state.runtime_request=std::move(nextRequest);
    //526EC ->4CF48 ->4C14C flags0 path: (member.flags &28)==8.
    active=(flags&0x28u)==8u;if(!active)impl_->source_text_requested[lane]=false;error.clear();return true;
}
bool NativeAudioStartupContext::submit_native_speech(unsigned lane,unsigned sample,float volume,NativeSpeechVoiceId& out,
    std::string& error,bool observe_processing){
    if(!impl_||lane>=impl_->speech.size()||impl_->speech[lane].id.native.value||impl_->speech_backend_failed||
       !std::isfinite(volume)||volume<0||volume>1||!impl_->driver.current_thread()||!impl_->state.known||
       !impl_->scene_finish.snapshot().returned||!impl_->state.bank_sample_borrows_expired||
       impl_->queue.snapshot().pending_transfer||impl_->sample_backend.snapshot().event_pending||impl_->clock_voice.value||
       impl_->prepared_clock_voice.prepared||impl_->prepared_bank_voice.prepared||impl_->source_frame_output.prepared||impl_->source_frame_output_failed||impl_->reverb_binding_failed||impl_->frame_flush_failed||
       impl_->speech_submitted==UINT64_MAX){
        error="Native speech submission needs current loaded healthy owner, free lane and no legacy/transfer work";return false;
    }
    const auto device=impl_->output.device_snapshot();std::size_t tracked=0;
    for(const auto& track:impl_->speech){
        if(!track.id.native.value)continue;
        ++tracked;NativeAudioSnapshot existing;
        if(!impl_->output.snapshot(track.id.native,existing)||existing.state==NativeAudioState::Failed||existing.backend_error){
            impl_->speech_backend_failed=true;error="Native speech owner has a missing or failed retained voice";return false;
        }
    }
    if(!device.initialized||!device.owner||device.group_activation_failed||device.live_voices!=tracked||
       impl_->source_output_submitted!=impl_->source_output_destroyed||device.voices_ever_submitted<impl_->source_output_submitted||
       device.voices_ever_submitted-impl_->source_output_submitted!=impl_->speech_submitted||impl_->speech_destroyed+tracked!=impl_->speech_submitted){
        error="Native speech output has untracked current or historical submissions";return false;
    }
    NativeSpeechAsset asset;if(!copy_native_speech_asset(sample,asset,error))return false;
    if(asset.channels!=1||asset.descriptor_flags!=2){error="Native speech playback profile excludes stereo/looping descriptors";return false;}
    NativePcmAudio pcm;if(!decode_ps_adpcm_one_shot(asset.encoded,1,asset.nominal_rate,0,pcm,error))return false;
    const auto frames=pcm.samples.size();NativeAudioVoiceId voice;
    if(!impl_->output.submit(std::move(pcm),volume,voice,error))return false;
    ++impl_->speech_submitted;
    auto& track=impl_->speech[lane];track.id={voice,impl_->state.generation,lane};
    track.sample=sample;track.rate=asset.nominal_rate;track.pcm_frames=frames;
    if(observe_processing&&!impl_->output.attach_processing_observer(voice,error)){
        impl_->speech_backend_failed=true;
        // The failed diagnostic preparation never escapes as an accepted token.
        // DestroyVoice is still accounted, without claiming natural completion.
        if(impl_->output.release(voice)){++impl_->speech_destroyed;track={};}
        return false;
    }
    out=track.id;error.clear();return true;
}
bool NativeAudioStartupContext::native_speech_snapshot(NativeSpeechVoiceId id,NativeSpeechPlaybackSnapshot& out,std::string& error)const{
    const auto* track=impl_?impl_->speech_track(id):nullptr;
    if(!track){error="Native speech token is foreign, stale, released or on another thread";return false;}
    NativeSpeechPlaybackSnapshot next;next.id=id;next.sample=track->sample;next.rate=track->rate;next.pcm_frames=track->pcm_frames;
    if(!impl_->output.snapshot(id.native,next.native)){error="Native speech tracked voice missing from output";return false;}
    next.processing_observed=impl_->output.processing_observer_snapshot(id.native,next.processing);
    next.device=impl_->output.device_snapshot();next.known=true;out=next;error.clear();return true;
}
bool NativeAudioStartupContext::start_native_speech(NativeSpeechVoiceId id,std::string& error){
    NativeSpeechPlaybackSnapshot before;
    if(!native_speech_snapshot(id,before,error))return false;
    if(before.native.state==NativeAudioState::Failed||before.native.backend_error)impl_->speech_backend_failed=true;
    if(impl_->speech_backend_failed||before.native.playback_admitted||before.native.state!=NativeAudioState::Submitted){
        error="Native speech start requires healthy unadmitted submitted voice";return false;
    }
    if(!impl_->output.start(id.native,error)){impl_->speech_backend_failed=true;return false;}
    return true;
}
bool NativeAudioStartupContext::pause_native_speech(NativeSpeechVoiceId id,bool paused,std::string& error){
    NativeSpeechPlaybackSnapshot before;
    if(!native_speech_snapshot(id,before,error))return false;
    if(before.native.state==NativeAudioState::Failed||before.native.backend_error)impl_->speech_backend_failed=true;
    if(impl_->speech_backend_failed||(before.native.state!=NativeAudioState::Submitted&&before.native.state!=NativeAudioState::Started)){
        error="Native speech pause requires healthy live owned voice";return false;
    }
    if(!impl_->output.pause(id.native,paused,error)){impl_->speech_backend_failed=true;return false;}
    return true;
}
bool NativeAudioStartupContext::release_native_speech(NativeSpeechVoiceId id,NativeSpeechReleaseReceipt& out,std::string& error){
    NativeSpeechPlaybackSnapshot before;if(!native_speech_snapshot(id,before,error))return false;
    NativeSpeechReleaseReceipt receipt;receipt.id=id;auto observed=before.native;
    if(observed.state==NativeAudioState::Submitted||observed.state==NativeAudioState::Started){
        receipt.cancel_attempted=true;const bool cancelled=impl_->output.cancel(id.native);
        NativeAudioSnapshot after;
        if(!impl_->output.snapshot(id.native,after))receipt.backend_failed=true;
        else{
            observed=after;
            if(!cancelled&&observed.state!=NativeAudioState::Finished&&observed.state!=NativeAudioState::Cancelled)receipt.backend_failed=true;
        }
    }
    receipt.observed=observed.state;receipt.backend_failed|=observed.state==NativeAudioState::Failed||observed.backend_error!=0;
    receipt.natural_end=observed.state==NativeAudioState::Finished&&observed.stream_ended;
    if(!impl_->output.release(id.native)){
        impl_->speech_backend_failed=true;error="Native speech DestroyVoice bookkeeping failed; owner must be discarded";return false;
    }
    ++impl_->speech_destroyed;impl_->speech[id.lane]={};impl_->speech_backend_failed|=receipt.backend_failed;
    receipt.known=receipt.destroyed=true;out=receipt;error.clear();return true;
}
bool NativeAudioStartupContext::inspect_native_speech_retirement(NativeSpeechRetirementReceipt& out,std::string& error)const{
    if(!impl_||!impl_->state.known||!impl_->driver.current_thread()||!impl_->scene_finish.snapshot().returned||
       !impl_->state.bank_sample_borrows_expired||impl_->queue.snapshot().pending_transfer||impl_->sample_backend.snapshot().event_pending||
       impl_->clock_voice.value||impl_->prepared_clock_voice.prepared||impl_->prepared_bank_voice.prepared||impl_->source_frame_output.prepared||impl_->source_frame_output_failed||
       impl_->reverb_binding_failed||impl_->frame_flush_failed||impl_->speech_backend_failed){
        error="Native speech retirement needs loaded healthy same-thread owner and no legacy/transfer work";return false;
    }
    const auto live=impl_->output.device_snapshot();
    if(!live.initialized||!live.owner||live.group_activation_failed||live.live_voices||
       impl_->source_output_submitted!=impl_->source_output_destroyed||live.voices_ever_submitted<impl_->source_output_submitted||
       live.voices_ever_submitted-impl_->source_output_submitted!=impl_->speech_submitted||impl_->speech_submitted!=impl_->speech_destroyed){
        error="Native speech retirement needs every historical voice tracked and actually destroyed";return false;
    }
    for(const auto& track:impl_->speech){if(track.id.native.value){error="Native speech retirement has a retained voice token";return false;}}
    NativeSpeechRetirementReceipt next;next.owner_=impl_.get();next.generation_=impl_->state.generation;
    next.submitted_=impl_->speech_submitted;next.destroyed_=impl_->speech_destroyed;next.device_=live;
    next.source_submitted_=impl_->source_output_submitted;next.source_destroyed_=impl_->source_output_destroyed;
    out=next;error.clear();return true;
}
bool NativeAudioStartupContext::inherit_native_speech_master(const NativeAudioStartupContext& prior,
    const NativeSpeechRetirementReceipt& receipt,std::string& error){
    if(!impl_||!prior.impl_||impl_.get()==prior.impl_.get()||receipt.owner_!=prior.impl_.get()){
        error="Native speech master transfer requires a distinct explicit original owner and its receipt";return false;
    }
    NativeSpeechRetirementReceipt current,previous;
    if(!inspect_native_speech_retirement(current,error)||!prior.inspect_native_speech_retirement(previous,error))return false;
    const auto& live=current.device_;const auto& old=previous.device_;const auto& witnessed=receipt.device_;
    if(current.submitted_||current.destroyed_||current.source_submitted_||current.source_destroyed_||previous.generation_!=receipt.generation_||
       previous.submitted_!=receipt.submitted_||previous.destroyed_!=receipt.destroyed_||old.owner!=witnessed.owner||
       previous.source_submitted_!=receipt.source_submitted_||previous.source_destroyed_!=receipt.source_destroyed_||old.voices_ever_submitted!=witnessed.voices_ever_submitted||
       old.master_volume!=witnessed.master_volume||old.output_channels!=witnessed.output_channels||old.output_sample_rate!=witnessed.output_sample_rate||
       old.owner==live.owner||old.output_channels!=live.output_channels||old.output_sample_rate!=live.output_sample_rate){
        error="Native speech master transfer witness is stale, destination used, or device format differs";return false;
    }
    return impl_->output.set_master_volume(old.master_volume,error);
}
bool NativeAudioStartupContext::inspect_native_silent_retirement(NativeAudioDeviceSnapshot& out,std::string& error)const{
    if(!impl_||!impl_->state.known||!impl_->driver.current_thread()||!impl_->scene_finish.snapshot().returned||
       !impl_->state.bank_sample_borrows_expired||impl_->queue.snapshot().pending_transfer||
       impl_->sample_backend.snapshot().event_pending||impl_->clock_voice.value||
       impl_->prepared_clock_voice.prepared||impl_->prepared_bank_voice.prepared||impl_->source_frame_output.prepared||impl_->source_frame_output_failed||impl_->reverb_binding_failed||impl_->frame_flush_failed){
        error="Native silent retirement needs loaded owner thread, expired bank borrows and no native transfer/voice work";return false;
    }
    const auto live=impl_->output.device_snapshot();
    if(!live.initialized||!live.owner||live.group_activation_failed||live.live_voices||live.voices_ever_submitted){
        error="Native scene retirement currently supports only live Windows devices with no PCM ever submitted";return false;
    }
    out=live;error.clear();return true;
}
bool NativeAudioStartupContext::inherit_native_silent_master(const NativeAudioDeviceSnapshot& prior,std::string& error){
    NativeAudioDeviceSnapshot live;if(!inspect_native_silent_retirement(live,error))return false;
    if(!prior.initialized||!prior.owner||prior.owner==live.owner||prior.live_voices||prior.voices_ever_submitted||
       prior.group_activation_failed||prior.output_channels!=live.output_channels||prior.output_sample_rate!=live.output_sample_rate){
        error="Native scene master inheritance needs a distinct silent same-format Windows device witness";return false;
    }
    return impl_->output.set_master_volume(prior.master_volume,error);
}
}

namespace hp1native {
bool NativeAudioStartupContext::query_actor_sound_position(unsigned manager,std::uint32_t group,std::int32_t channel,
    const NativeSceneSoundGroupPlan* staged,bool& active,bool& written,std::uint32_t& position,std::string& error)const{
    if(!impl_||!impl_->scene_finish.snapshot().returned||!impl_->stream_globals.native_owner||manager>=3){error="Sound position needs actual returned audio owner/manager";return false;}
    const bool anyStaged=staged&&staged->owned();
    if(anyStaged){
        const auto stagedManager=staged->manager_index();
        if(stagedManager>=3||staged->owner_!=impl_.get()||staged->committed_||staged->expected_sequence_!=(stagedManager==0?impl_->first_manager:stagedManager==1?impl_->second_manager:impl_->third_manager).snapshot().last_sequence){error="Sound position staged plan is stale or foreign";return false;}
    }
    const bool use=anyStaged&&staged->manager_index()==manager;
    const auto& source=use?staged->manager():(manager==0?impl_->first_manager:manager==1?impl_->second_manager:impl_->third_manager).snapshot();
    if(!source.known||!source.returned||!source.published||source.published_coordinate!=0x78878u+4*manager||source.manager.bytes.size()!=100){error="Sound position actual manager unavailable";return false;}
    // New streaming services belong to the staged plan. Physical resident voices
    // are read only from the current canonical voice record owner.
    const auto& streams=anyStaged?staged->services():impl_->services.snapshot();
    NativeSoundPositionMemory memory{&source.manager,&source.logical_records,&streams.records,&impl_->kind1_voice.snapshot().physical_records};
    NativeSoundPositionResult result;
    if(!read_native_sound_position(memory,group,channel,result)){error="Sound position source list/service words unavailable or cyclic";return false;}
    active=result.active;written=result.written;position=result.position;error.clear();return true;
}
bool NativeAudioStartupContext::can_publish_runtime_request(std::uint64_t generation,const AudioEngineRegion& before,const AudioEngineRegion& after)const noexcept{
    if(!impl_||!impl_->state.known||!impl_->driver.current_thread()||generation!=impl_->state.generation||after.coordinate!=0x7c89c||after.bytes.size()!=44||after.known.size()!=44)return false;
    const auto& current=impl_->state.runtime_request;
    if(current.coordinate!=before.coordinate||current.bytes!=before.bytes||current.known!=before.known)return false;
    for(auto known:after.known)if(known>1)return false;
    return true;
}
bool NativeAudioStartupContext::publish_runtime_request(std::uint64_t generation,const AudioEngineRegion& before,AudioEngineRegion&& after)noexcept{
    if(!can_publish_runtime_request(generation,before,after))return false;
    impl_->state.runtime_request=std::move(after);return true;
}
}

#include "native-audio-room-runtime-impl.h"
