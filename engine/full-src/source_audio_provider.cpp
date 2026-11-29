#include "source_audio_provider.h"
#include "asset_fingerprint.h"
#include "audio_pan_gain.h"
#include <algorithm>
#include <array>
#include <atomic>
#include <fstream>
#include <utility>
#include <limits>

namespace hp1native {
namespace {
struct alignas(64) StreamStorage { std::array<std::uint8_t,32768> bytes{}; };
struct StreamBlock {
    bool reserved=false;
    unsigned voice=0,request=0;
    std::uint32_t serial=0,offset=0,length=0,end=0;
    std::uint32_t ready_bytes=0;
    std::unique_ptr<StreamStorage> primary,secondary;
};
struct RequestSlot {bool reserved=false;unsigned block=0;std::uint32_t serial=0;};
struct ProviderVoice {
    bool busy=false,descriptor_known=false;
    std::int32_t actor_id=-1;
    SourceAudioGroupId group;
    std::uint64_t identity=0,lifetime_generation=1;
    std::uint32_t flags=0;
    NativeAudioVoiceId backend;
    unsigned state=0;
    int cached_status=1;
    bool polled=false,completed=false,released=false,stop_requested=false,stop_completed=false;
    bool group_release_requested=false;
    SourceAudioGroupId historical_group;
    std::uint32_t rate=0;
    std::uint8_t volume=0;
    bool rate_known=false,volume_known=false;
    AudioGainVoice gain;
    bool native_unity_gain=false;
    NativeAudioSnapshot last_poll,completion,stop_terminal;
    unsigned completed_block=0,completed_request=0;
    std::uint32_t completed_serial=0;
};
bool fail(std::string& error,const char* reason){error=reason;return false;}
std::uint64_t allocate_group_id() {
    static std::atomic<std::uint64_t> next{1};
    auto current=next.load(std::memory_order_relaxed);
    while(current!=std::numeric_limits<std::uint64_t>::max())
        if(next.compare_exchange_weak(current,current+1,std::memory_order_relaxed))return current;
    return 0;
}
}
bool qualify_source_audio_provider_resources(const std::filesystem::path& selected_wad,std::string& error) {
    std::ifstream file(selected_wad,std::ios::binary);
    if(!file)return fail(error,"Source audio provider selected WAD unavailable");
    std::uint64_t digest=14695981039346656037ull;
    std::array<unsigned char,65536> block{};
    while(file.read(reinterpret_cast<char*>(block.data()),static_cast<std::streamsize>(block.size()))||file.gcount()>0) {
        const auto count=file.gcount();
        for(std::streamsize i=0;i<count;++i)digest=(digest^block[static_cast<std::size_t>(i)])*1099511628211ull;
    }
    if(file.bad()||!file.eof()||digest!=0xA6DCF793BC729D8Aull)
        return fail(error,"Source audio provider selected WAD/raw32 resource profile unsupported");
    error.clear();return true;
}
struct SourceAudioProvider::Impl {
    NativeAudioOutput output;
    NativePcmAudio pcm;
    AudioPanGainProfile gain_profile;
    std::vector<std::uint8_t> raw;
    bool initialized=false;
    bool manager_installed=false;
    std::uint64_t queue_owner=0,queue_generation=0;
    SourceAudioCommand cached_command;
    std::uint32_t serial=1; // actual engine constructor4A66C/4A688
    std::uint64_t source_owner=0;
    std::uint64_t next_hardware_id=1;
    std::array<ProviderVoice,16> voices;
    std::vector<unsigned> busy_order,free_order;
    std::array<StreamBlock,2> blocks;
    std::array<RequestSlot,3> requests;
    bool paused=false;
    std::uint32_t clock=0,due=0,progress=0,heartbeat_progress=0;
    std::uint64_t visits=0,consumed=0,keyons=0,completions=0,checkpoint_discards=0;
    std::uint64_t stop_commands=0,stop_cleanups=0;
};
SourceAudioProvider::SourceAudioProvider():impl_(std::make_unique<Impl>()){}
SourceAudioProvider::~SourceAudioProvider()=default;
bool SourceAudioProvider::initialize(const std::filesystem::path& root,std::string& error) {
    if(impl_->initialized)return fail(error,"Source audio provider already initialized");
    try {
        if(!qualify_source_audio_provider_resources(root/L"extracted/archive/T1L1M001.WAD",error))return false;
        if(!verify_checkpoint_assets(root,error))return false;
        if(!prepare_audio_pan_gain(root/L"extracted/disc/EURO1.GAM",impl_->gain_profile,error))return false;
        std::ifstream file(root/L"extracted/archive/T1L1M001.WAD",std::ios::binary);
        std::vector<std::uint8_t> raw(421888);file.seekg(0x39c800);
        if(!file.read(reinterpret_cast<char*>(raw.data()),static_cast<std::streamsize>(raw.size())))
            return fail(error,"Qualified source raw32 resource unavailable");
        NativePcmAudio pcm;
        if(!decode_ps_adpcm_one_shot(raw,2,22050,1024,pcm,error))return false;
        // Actual owned native buffers replace original allocations, not guest
        // pointers. Their zeroed native bytes do not claim source initialized data.
        for(auto& block:impl_->blocks) {
            block.primary=std::make_unique<StreamStorage>();
            block.secondary=std::make_unique<StreamStorage>();
        }
        if(!impl_->output.initialize(error))return false;
        // Native monotonic identities are not original addresses. Constructor
        // free-list order is preserved; allocation gives the head a fresh ID.
        impl_->free_order.reserve(impl_->voices.size());
        impl_->busy_order.reserve(impl_->voices.size());
        for(unsigned i=0;i<impl_->voices.size();++i) {
            impl_->voices[i].identity=allocate_group_id();
            if(!impl_->voices[i].identity)return fail(error,"Native voice identity exhausted");
        }
        for(unsigned i=16;i>0;--i)impl_->free_order.push_back(i-1);
        impl_->pcm=std::move(pcm);impl_->raw=std::move(raw);
        impl_->initialized=true;error.clear();return true;
    } catch(const std::exception& ex){error=ex.what();return false;}
}
bool SourceAudioProvider::acquire_fresh_raw32(SourceAudioActorContext& actor,
    const SourceAudioRequestScalars& scalars,unsigned mode,const SourceAudioQueueProfile& profile,
    SourceAudioQueue& queue,SourceAudioAcquireReceipt& out,std::string& error) {
    const auto topology=queue.snapshot();
    if(!impl_->initialized||mode!=3||actor.actor_id<0||!actor.owner||!actor.generation
       ||!actor.bc_known||!actor.b8_known||actor.group.value||actor.mask_b8
       ||(impl_->source_owner&&actor.owner!=impl_->source_owner)
       ||!topology.initialized||topology.owner!=actor.owner
       ||(impl_->manager_installed&&(topology.owner!=impl_->queue_owner||topology.generation!=impl_->queue_generation))
       ||scalars.volume!=126||scalars.pitch||scalars.outside_range)
        return fail(error,"Only current owned fresh nearby raw32 gameplay request is admitted");
    if(!impl_->manager_installed) {
        if(topology.count||topology.highwater||topology.mutation)
            return fail(error,"Manager install requires its actual fresh owned raw queue");
        // Actual4AEE4/4AEF0 topology: enqueue/pop constructor cache0. Payload
        // words+4/+8 are native opaque placeholders, not claimed source zeros.
        SourceAudioQueueEnqueueResult inserted;
        SourceAudioCommand prototype{{0,0,0},{topology.owner,0,topology.generation}};
        if(!queue.enqueue(profile,prototype,0,inserted,error)||!inserted.queued)return false;
        SourceAudioQueuePopResult popped;
        if(!queue.pop(profile,popped,error)||!popped.found)return false;
        impl_->cached_command=popped.command;
        impl_->queue_owner=topology.owner;impl_->queue_generation=topology.generation;
        impl_->due=impl_->clock; // manager constructor snapshots current engineA8
        impl_->manager_installed=true;
    }
    SourceAudioAcquireReceipt receipt;receipt.qualified=true;
    // Source manager free order15..0. BC/AF persist after later failure.
    int free_voice=-1;
    if(!impl_->free_order.empty())free_voice=static_cast<int>(impl_->free_order.front());
    if(free_voice>=0&&impl_->voices[static_cast<unsigned>(free_voice)].backend.value
       &&!impl_->voices[static_cast<unsigned>(free_voice)].released)
        return fail(error,"Reuse of a group-released voice before actual stream cleanup needs separate source coverage");
    const auto group_id=free_voice>=0?allocate_group_id():0;
    if(free_voice>=0&&!group_id)return fail(error,"Native audio group identity exhausted");
    actor.manager_known=true;actor.manager_af=2;
    impl_->source_owner=actor.owner;
    if(free_voice<0){out=receipt;error.clear();return true;}
    const auto slot=static_cast<unsigned>(free_voice);
    auto& voice=impl_->voices[slot];voice=ProviderVoice{};voice.busy=true;voice.actor_id=actor.actor_id;
    impl_->free_order.erase(impl_->free_order.begin());impl_->busy_order.insert(impl_->busy_order.begin(),slot);
    voice.identity=group_id;voice.lifetime_generation=actor.generation;
    voice.group={actor.owner,group_id,actor.generation};actor.group=voice.group;
    voice.historical_group=voice.group;
    // Fresh group4B1A8 writes these fields BEFORE raw descriptor assignment.
    // They are not assumptions about free voice ctor volume/pan storage.
    voice.gain={};voice.gain.identity={actor.owner,actor.generation,group_id};
    voice.gain.observation_generation=actor.generation;
    voice.gain.state={0,true};voice.gain.flags={0,true};voice.gain.channel_count={1,true};
    voice.gain.volume={128,true};voice.gain.pan_left={127,true};voice.gain.pan_right={127,true};
    voice.gain.scale_left={128,true};voice.gain.scale_right={128,true};
    for(auto& channel:voice.gain.channels)channel.presence_known=true;
    receipt.group=voice.group;receipt.voice_slot=slot;
    int free_block=-1;
    for(unsigned i=0;i<impl_->blocks.size();++i)if(!impl_->blocks[i].reserved){free_block=static_cast<int>(i);break;}
    if(free_block<0){out=receipt;error.clear();return true;}
    voice.descriptor_known=true;
    voice.gain.channel_count={2,true}; // actual raw32 descriptor4B6B0
    auto& block=impl_->blocks[static_cast<unsigned>(free_block)];
    block.reserved=true;block.voice=slot;block.offset=1976320;block.length=421888;block.end=2398208;
    receipt.stream_slot=static_cast<unsigned>(free_block);
    int free_request=-1;
    for(unsigned i=0;i<impl_->requests.size();++i)if(!impl_->requests[i].reserved){free_request=static_cast<int>(i);break;}
    if(free_request<0) {
        block.reserved=false;voice.descriptor_known=false;out=receipt;error.clear();return true;
    }
    auto& request=impl_->requests[static_cast<unsigned>(free_request)];
    request.reserved=true;request.block=static_cast<unsigned>(free_block);request.serial=impl_->serial++;
    block.request=static_cast<unsigned>(free_request);block.serial=request.serial;
    receipt.request_slot=block.request;receipt.request_serial=request.serial;
    // Native resource readiness replaces original CD request acceptance; these
    // copied bytes and owned PCM are actual host data, not an assumed status160.
    std::copy_n(impl_->raw.begin(),block.primary->bytes.size(),block.primary->bytes.begin());
    try {
        // Initial gain0 keeps output silent before the source volume consumer.
        if(!impl_->output.submit(impl_->pcm,0,voice.backend,error)) {
            request.reserved=false;block.reserved=false;voice.descriptor_known=false;
            out=receipt;return false; // real backend failure, not a fake source -1
        }
    } catch(const std::exception& ex) {
        request.reserved=false;block.reserved=false;voice.descriptor_known=false;
        error=ex.what();out=receipt;return false;
    }
    receipt.backend=voice.backend;receipt.backend_submitted=true;
    if(impl_->paused&&!impl_->output.pause(voice.backend,true,error)){out=receipt;return false;}
    // +8 prototype payload is opaque and unused by these consumers. The
    // native placeholder0 is a policy, not recovered source zero knowledge.
    for(const auto command:{std::array<std::uint32_t,3>{9,126,0}, {8,22050,0}, {2,22050,0}}) {
        if(command[0]==2)voice.flags|=8;
        SourceAudioQueueEnqueueResult queued;
        if(!queue.enqueue(profile,{command,{actor.owner,group_id,actor.generation}},0,queued,error)) {
            out=receipt;return false; // do not undo already committed partial state
        }
        if(queued.queued)++receipt.queued_commands;
        if(command[0]==2)receipt.activation_queued=queued.queued;
    }
    // Whole native platform admission + source suffix have now returned index0.
    // flags8 means reservation, never audibility or source state3A2.
    receipt.raw_index=0;actor.mask_b8|=1;out=receipt;error.clear();return true;
}
SourceAudioProviderSnapshot SourceAudioProvider::snapshot() const {
    SourceAudioProviderSnapshot value;value.initialized=impl_->initialized;value.next_request_serial=impl_->serial;
    value.manager_installed=impl_->manager_installed;
    value.service_clock=impl_->clock;value.manager_due=impl_->due;
    value.backend_progress=impl_->progress;value.service_visits=impl_->visits;
    value.commands_consumed=impl_->consumed;value.keyons=impl_->keyons;
    value.natural_completions=impl_->completions;value.paused=impl_->paused;
    value.checkpoint_discards=impl_->checkpoint_discards;
    value.stop_commands=impl_->stop_commands;value.stop_cleanups=impl_->stop_cleanups;
    for(const auto& voice:impl_->voices)if(voice.busy)--value.free_voices;
    for(const auto& block:impl_->blocks)if(block.reserved)++value.reserved_streams;
    for(const auto& request:impl_->requests)if(request.reserved)++value.reserved_requests;
    return value;
}
bool SourceAudioProvider::backend_snapshot(const SourceAudioAcquireReceipt& receipt,NativeAudioSnapshot& out) const {
    if(!receipt.qualified||!receipt.backend_submitted||receipt.raw_index!=0
       ||receipt.voice_slot>=impl_->voices.size()||receipt.stream_slot>=impl_->blocks.size()
       ||receipt.request_slot>=impl_->requests.size())return false;
    const auto& voice=impl_->voices[receipt.voice_slot];
    const auto& block=impl_->blocks[receipt.stream_slot];
    const auto& request=impl_->requests[receipt.request_slot];
    if(!block.reserved||!request.reserved||block.voice!=receipt.voice_slot||block.request!=receipt.request_slot
       ||request.block!=receipt.stream_slot||block.serial!=receipt.request_serial
       ||request.serial!=receipt.request_serial)return false;
    if(!voice.busy||voice.group.owner!=receipt.group.owner||voice.group.value!=receipt.group.value
       ||voice.group.generation!=receipt.group.generation||voice.backend.owner!=receipt.backend.owner
       ||voice.backend.value!=receipt.backend.value)return false;
    return impl_->output.snapshot(voice.backend,out);
}
bool SourceAudioProvider::pending_group_release_snapshot(const SourceAudioAcquireReceipt& receipt,NativeAudioSnapshot& out) const {
    if(!receipt.qualified||!receipt.backend_submitted||receipt.raw_index!=0
       ||receipt.voice_slot>=impl_->voices.size()||receipt.stream_slot>=impl_->blocks.size()
       ||receipt.request_slot>=impl_->requests.size())return false;
    const auto& voice=impl_->voices[receipt.voice_slot];
    const auto& block=impl_->blocks[receipt.stream_slot];
    const auto& request=impl_->requests[receipt.request_slot];
    if(voice.busy||!voice.group_release_requested||voice.released
       ||voice.identity!=receipt.group.value||voice.lifetime_generation!=receipt.group.generation
       ||voice.historical_group.owner!=receipt.group.owner||voice.historical_group.value!=receipt.group.value
       ||voice.historical_group.generation!=receipt.group.generation||voice.backend.owner!=receipt.backend.owner
       ||voice.backend.value!=receipt.backend.value||!block.reserved||!request.reserved
       ||block.voice!=receipt.voice_slot||block.request!=receipt.request_slot||request.block!=receipt.stream_slot
       ||block.serial!=receipt.request_serial||request.serial!=receipt.request_serial)return false;
    return impl_->output.snapshot(voice.backend,out);
}
bool SourceAudioProvider::set_muted(bool muted,std::string& error) {
    return impl_->output.set_master_volume(muted?0.0f:1.0f,error);
}
bool SourceAudioProvider::request_volume_index0(const SourceAudioActorContext& actor,
    std::int32_t raw_index,std::uint32_t volume_q12,const SourceAudioQueueProfile& profile,
    SourceAudioQueue& queue,SourceAudioVolumeRequestReceipt& out,std::string& error) {
    const auto topology=queue.snapshot();
    if(!impl_->initialized||!impl_->manager_installed||raw_index!=0
       ||!actor.owner||actor.owner!=impl_->source_owner||!actor.generation
       ||!actor.bc_known||!actor.b8_known||!actor.manager_known||actor.manager_af!=2
       ||!actor.group.value||actor.group.owner!=actor.owner||actor.group.generation!=actor.generation
       ||!topology.initialized||topology.owner!=impl_->queue_owner||topology.generation!=impl_->queue_generation)
        return fail(error,"E1 requires current owned index0 context and manager queue");
    ProviderVoice* resolved=nullptr;
    for(auto& voice:impl_->voices)if(voice.busy&&voice.actor_id==actor.actor_id
       &&voice.group.owner==actor.group.owner&&voice.group.value==actor.group.value
       &&voice.group.generation==actor.group.generation) {resolved=&voice;break;}
    if(!resolved||!resolved->descriptor_known)
        return fail(error,"E1 current voice descriptor ownership unavailable");
    SourceAudioVolumeRequestReceipt value;value.qualified=true;value.group=resolved->group;
    value.volume=static_cast<std::uint8_t>(std::min(volume_q12>>12,128u));
    SourceAudioQueueEnqueueResult inserted;
    // Opaque source packet words are native unused placeholders, as with99.
    // This kind1 group has no kind0 command12 on culling-bit transitions.
    if(!queue.enqueue(profile,{{9,value.volume,0},{value.group.owner,value.group.value,value.group.generation}},
        0,inserted,error))return false;
    value.queued=inserted.queued;value.dropped=!inserted.queued;
    value.culling_flag_cleared=(resolved->flags&0x80000000u)!=0;
    resolved->flags&=~0x80000000u; // Source transition survives queue exhaustion.
    out=value;error.clear();return true;
}
bool SourceAudioProvider::request_stop_index0(const SourceAudioActorContext& actor,std::int32_t raw_index,
    const SourceAudioQueueProfile& profile,SourceAudioQueue& queue,SourceAudioStopRequestReceipt& out,std::string& error) {
    const auto topology=queue.snapshot();
    if(!impl_->initialized||!impl_->manager_installed||raw_index!=0
       ||actor.owner!=impl_->source_owner||!actor.owner||!actor.generation
       ||!actor.bc_known||!actor.b8_known||!actor.manager_known||actor.manager_af!=2
       ||!actor.group.value||actor.group.owner!=actor.owner||actor.group.generation!=actor.generation
       ||!topology.initialized||topology.owner!=impl_->queue_owner||topology.generation!=impl_->queue_generation)
        return fail(error,"Source98 requires its current owned index0 context/queue");
    bool found=false;
    for(const auto& voice:impl_->voices)if(voice.busy&&voice.descriptor_known&&voice.actor_id==actor.actor_id
       &&voice.group.owner==actor.group.owner&&voice.group.value==actor.group.value
       &&voice.group.generation==actor.group.generation){found=true;break;}
    if(!found)return fail(error,"Source98 current group/descriptor unavailable");
    SourceAudioQueueEnqueueResult inserted;
    if(!queue.enqueue(profile,{{1,0,0},{actor.group.owner,actor.group.value,actor.group.generation}},0,inserted,error))return false;
    SourceAudioStopRequestReceipt value;value.qualified=true;value.queued=inserted.queued;
    value.dropped=!inserted.queued;value.group=actor.group;out=value;error.clear();return true;
}
bool SourceAudioProvider::stop_snapshot(const SourceAudioAcquireReceipt& receipt,NativeAudioSnapshot& out) const {
    if(!receipt.qualified||receipt.raw_index!=0||receipt.voice_slot>=impl_->voices.size())return false;
    const auto& voice=impl_->voices[receipt.voice_slot];
    if(!voice.stop_completed||voice.historical_group.owner!=receipt.group.owner||voice.historical_group.value!=receipt.group.value
       ||voice.historical_group.generation!=receipt.group.generation||voice.backend.owner!=receipt.backend.owner
       ||voice.backend.value!=receipt.backend.value||voice.completed_block!=receipt.stream_slot
       ||voice.completed_request!=receipt.request_slot||voice.completed_serial!=receipt.request_serial)return false;
    out=voice.stop_terminal;return true;
}
bool SourceAudioProvider::set_paused(bool paused,std::string& error) {
    if(!impl_->initialized)return fail(error,"Audio pause requires initialized provider");
    if(impl_->paused==paused){error.clear();return true;}
    for(auto& voice:impl_->voices)if(voice.backend.value&&!voice.released) {
        NativeAudioSnapshot current;
        if(!impl_->output.snapshot(voice.backend,current))return fail(error,"Audio pause lost backend owner");
        if(current.state==NativeAudioState::Failed||(current.state==NativeAudioState::Cancelled&&!voice.stop_requested&&!voice.group_release_requested))
            return fail(error,"Audio pause encountered unsuccessful terminal voice");
        if(current.state!=NativeAudioState::Finished&&current.state!=NativeAudioState::Cancelled
           &&!impl_->output.pause(voice.backend,paused,error))return false;
    }
    impl_->paused=paused;error.clear();return true;
}
bool SourceAudioProvider::completion_snapshot(const SourceAudioAcquireReceipt& receipt,NativeAudioSnapshot& out) const {
    if(!receipt.qualified||!receipt.backend_submitted||receipt.raw_index!=0||receipt.voice_slot>=impl_->voices.size())return false;
    const auto& voice=impl_->voices[receipt.voice_slot];
    if(!voice.completed||voice.historical_group.owner!=receipt.group.owner||voice.historical_group.value!=receipt.group.value
       ||voice.historical_group.generation!=receipt.group.generation||voice.backend.owner!=receipt.backend.owner
       ||voice.backend.value!=receipt.backend.value||voice.completed_block!=receipt.stream_slot
       ||voice.completed_request!=receipt.request_slot||voice.completed_serial!=receipt.request_serial)return false;
    out=voice.completion;return true;
}
bool SourceAudioProvider::service(const SourceAudioQueueProfile& profile,SourceAudioQueue& queue,std::string& error) {
    const auto topology=queue.snapshot();
    if(!impl_->initialized||!topology.initialized
       ||(impl_->manager_installed&&(topology.owner!=impl_->queue_owner||topology.generation!=impl_->queue_generation)))
        return fail(error,"Audio service requires current owned manager queue");
    if(impl_->paused){error.clear();return true;}
    // Source literal60 is a logical increment. Wall cadence is caller policy.
    impl_->clock+=60;++impl_->visits;
    if(!impl_->manager_installed){error.clear();return true;}
    auto enqueue=[&](const SourceAudioCommand& command,std::uint32_t delay) {
        SourceAudioQueueEnqueueResult inserted;
        return queue.enqueue(profile,command,delay,inserted,error); // source silent drop retained
    };
    auto block_for=[&](unsigned slot)->StreamBlock* {
        for(auto& block:impl_->blocks)if(block.reserved&&block.voice==slot) {
            if(block.request>=impl_->requests.size())return nullptr;
            const auto& request=impl_->requests[block.request];
            if(!request.reserved||request.block!=static_cast<unsigned>(&block-impl_->blocks.data())
               ||request.serial!=block.serial)return nullptr;
            return &block;
        }
        return nullptr;
    };
    auto gain_dispatch=[&](ProviderVoice& voice,unsigned opcode,std::uint32_t left,std::uint32_t right) {
        auto current=voice.gain;
        current.state={static_cast<std::uint8_t>(voice.state),true};current.flags={voice.flags,true};
        current.observation_generation=impl_->visits;
        AudioGainEnvironment environment;
        environment.owner=current.identity.owner;environment.audio_lifetime=current.identity.audio_lifetime;
        environment.observation_generation=current.observation_generation;
        // Current provider has no manager/engine preference writers yet.
        // Source ctor values persist. Polarity0 is explicitly native PC policy;
        // the original boot setting has not been established from our image.
        environment.manager_mode={1,true};environment.manager_gain={128,true};
        environment.engine_gain={4096,true};environment.engine_slew_control={0,true};
        environment.engine_pan_mode={0,true};
        AudioGainCommand input;input.voice=current.identity;
        input.observation_generation=current.observation_generation;
        input.sequence=current.last_command_sequence+1;input.actual_ordered_dispatch=true;
        input.opcode=static_cast<std::uint16_t>(opcode);input.word4=left;input.word8=right;
        AudioGainPlan plan;
        if(!plan_audio_pan_gain(impl_->gain_profile,current,environment,input,plan,error))return false;
        if(plan.hardware_calls&&!voice.released&&plan.next.channels[0].present&&plan.next.channels[1].present) {
            NativeAudioSnapshot backend;
            if(!impl_->output.snapshot(voice.backend,backend))return fail(error,"Gain dispatch lost native channel owner");
            const auto terminal_owned=[&](const NativeAudioSnapshot& s) {
                return (s.state==NativeAudioState::Finished&&s.stream_ended&&s.buffer_consumed)
                    ||(s.state==NativeAudioState::Cancelled&&(voice.stop_requested||voice.group_release_requested));
            };
            if(!terminal_owned(backend)) {
                NativeStereoRoutingReceipt receipt;
                const auto l=static_cast<float>(plan.next.channels[0].left.value)/16384.0f;
                const auto r=static_cast<float>(plan.next.channels[1].right.value)/16384.0f;
                if(!impl_->output.set_stereo_routing(voice.backend,l,r,input.sequence,receipt,error)) {
                    if(!impl_->output.snapshot(voice.backend,backend)||!terminal_owned(backend))return false;
                    error.clear();
                } else if(!voice.native_unity_gain) {
                    // Full integer gain is already in the matrix. Multiplying
                    // by volume/128 again would attenuate the same setting twice.
                    if(!impl_->output.set_volume(voice.backend,1.0f,error))return false;
                    voice.native_unity_gain=true;
                }
            }
        }
        voice.gain=std::move(plan.next);
        if(plan.volume_written){voice.volume=voice.gain.volume.value;voice.volume_known=true;}
        if(plan.flags_written)voice.flags=voice.gain.flags.value;
        return true;
    };
    unsigned dispatches=0;
    while(impl_->due<impl_->clock) {
        for(;;) {
            // Native bounded refusal for corrupt/starved topology, not a source
            // empty-queue exit. A real requeued heartbeat supplies normal delay.
            if(++dispatches>4096)return fail(error,"Audio service exceeded bounded command admission");
            auto& command=impl_->cached_command;
            const auto opcode=command.words[0]&0xffffu;
            ++impl_->consumed;
            if(opcode==0) {
                if(command.target.value||command.target.owner!=impl_->queue_owner
                   ||command.target.generation!=impl_->queue_generation)
                    return fail(error,"Audio heartbeat cache owner unavailable");
                if(!enqueue(command,60))return false;
                const auto delta=impl_->progress-impl_->heartbeat_progress;
                impl_->heartbeat_progress=impl_->progress;
                if(delta)for(const auto slot:impl_->busy_order) {
                    auto& voice=impl_->voices[slot];
                    if(!voice.busy||voice.state!=2||voice.cached_status!=0)continue;
                    auto* block=block_for(slot);
                    if(!block)continue; // source NULL stream does not clear reservation8
                    if(!voice.polled||voice.last_poll.state!=NativeAudioState::Finished
                       ||!voice.last_poll.stream_ended||!voice.last_poll.buffer_consumed)
                        return fail(error,"Audio cleanup requires actual previous natural EOS poll");
                    std::uint32_t cancelled=0;
                    if(!queue.cancel_target(profile,{voice.group.owner,voice.group.value,voice.group.generation},cancelled,error))return false;
                    voice.completed_block=static_cast<unsigned>(block-impl_->blocks.data());
                    voice.completed_request=block->request;voice.completed_serial=block->serial;
                    voice.completion=voice.last_poll;
                    if(!impl_->output.release(voice.backend))return fail(error,"Audio EOS release lost output owner");
                    voice.state=0;voice.flags&=0x9ffffe05u;
                    for(auto& channel:voice.gain.channels){channel={};channel.presence_known=true;}
                    auto& request=impl_->requests[block->request];
                    request.reserved=false;request.serial=0;request.block=0;
                    block->reserved=false;block->serial=0;block->request=0;block->ready_bytes=0;
                    voice.completed=true;voice.released=true;++impl_->completions;
                    // Group/descriptor/busy membership and actor BC/B8/AF survive.
                }
            } else {
                unsigned slot=static_cast<unsigned>(impl_->voices.size());
                for(unsigned i=0;i<impl_->voices.size();++i) {
                    const auto& voice=impl_->voices[i];
                    if(voice.actor_id>=0&&impl_->source_owner==command.target.owner&&voice.identity==command.target.value
                       &&voice.lifetime_generation==command.target.generation){slot=i;break;}
                }
                if(slot==impl_->voices.size())return fail(error,"Audio command target is not a current owned voice lifetime");
                auto& voice=impl_->voices[slot];
                if(opcode==1) {
                    ++impl_->stop_commands;
                    if(voice.state) {
                        NativeAudioSnapshot terminal;
                        impl_->output.cancel(voice.backend);
                        if(!impl_->output.snapshot(voice.backend,terminal)
                           ||(terminal.state!=NativeAudioState::Cancelled
                              &&!(terminal.state==NativeAudioState::Finished&&terminal.stream_ended&&terminal.buffer_consumed)))
                            return fail(error,"Source1 requires actual owned cancellation or winning natural EOS");
                        voice.stop_terminal=terminal;voice.stop_requested=true;voice.state=3;
                    }
                    voice.flags=(voice.flags&~0x10u)|0x20u;
                    if(voice.state) {
                        command.words[0]=(command.words[0]&0xffff0000u)|3u;
                        if(!enqueue(command,0))return false;
                    }
                } else if(opcode==3) {
                    auto* block=block_for(slot);
                    if(block) {
                        if(!voice.stop_requested&&!voice.group_release_requested)
                            return fail(error,"Source3 requires actual source1 or group-release receipt");
                        if(!voice.stop_requested) {
                            NativeAudioSnapshot terminal;
                            impl_->output.cancel(voice.backend);
                            if(!impl_->output.snapshot(voice.backend,terminal)
                               ||(terminal.state!=NativeAudioState::Cancelled
                                  &&!(terminal.state==NativeAudioState::Finished&&terminal.stream_ended&&terminal.buffer_consumed)))
                                return fail(error,"Group source3 lacks actual owned backend terminal receipt");
                        }
                        std::uint32_t cancelled=0;
                        if(!queue.cancel_target(profile,command.target,cancelled,error))return false;
                        voice.completed_block=static_cast<unsigned>(block-impl_->blocks.data());
                        voice.completed_request=block->request;voice.completed_serial=block->serial;
                        if(!impl_->output.release(voice.backend))return fail(error,"Source3 lost backend ownership");
                        voice.state=0;voice.flags&=0x9ffffe05u;voice.released=true;
                        voice.stop_completed=voice.stop_requested;
                        for(auto& channel:voice.gain.channels){channel={};channel.presence_known=true;}
                        auto& request=impl_->requests[block->request];
                        request.reserved=false;request.serial=0;request.block=0;
                        block->reserved=false;block->serial=0;block->request=0;block->ready_bytes=0;
                        if(voice.stop_requested)++impl_->stop_cleanups;
                    } // NULL stream retains source flags/group as in49778.
                } else if(opcode==9||opcode==10) {
                    if(!gain_dispatch(voice,opcode,command.words[1],command.words[2]))return false;
                } else if(opcode==8) {
                    if(command.words[1]!=22050)return fail(error,"Audio source rate outside admitted raw32 profile");
                    voice.rate=command.words[1];voice.rate_known=true;
                    if(!voice.released&&!impl_->output.set_sample_rate(voice.backend,command.words[1],error))return false;
                } else if(opcode==2||opcode==5||opcode==4) {
                    auto* block=block_for(slot);
                    if(!block)return fail(error,"Audio stream reciprocal ownership unavailable");
                    if(opcode==2) {
                        if(voice.state!=0)return fail(error,"Audio activation requires fresh source state0");
                        voice.state=1;
                        command.words[0]=(command.words[0]&0xffff0000u)|5u;
                        if(!enqueue(command,60))return false; // before first readiness receipt
                        NativeAudioSnapshot submitted;
                        if(!impl_->output.snapshot(voice.backend,submitted)||submitted.playback_admitted
                           ||submitted.state!=NativeAudioState::Submitted||impl_->raw.size()<16384
                           ||block->primary->bytes.size()<16384||impl_->pcm.samples.empty())
                            return fail(error,"Audio initial owned native buffer readiness unavailable");
                        // Native fully resident PCM replaces CD/DMA. Bytes here
                        // count original encoded input, never decoded samples.
                        block->ready_bytes=16384;
                        // Native PCM readiness replaces original hardware/CD
                        // allocation. Owned zero caches are a replacement policy,
                        // not claimed original SPU register constructor values.
                        if(impl_->next_hardware_id>std::numeric_limits<std::uint64_t>::max()-2)
                            return fail(error,"Native gain channel identity exhausted");
                        for(auto& channel:voice.gain.channels) {
                            channel.presence_known=channel.present=true;channel.owner=voice.group.owner;
                            channel.allocation_id=impl_->next_hardware_id++;
                            channel.allocation_generation=voice.group.generation;
                            channel.left={0,true};channel.right={0,true};channel.dirty={0,true};
                        }
                        // Source2 performs actual inline9 AFTER initial transfer
                        // and BEFORE command4/key-on. Initial pan is group-owned.
                        if(!voice.volume_known||!gain_dispatch(voice,9,voice.volume,0))return false;
                        command.words[0]=(command.words[0]&0xffff0000u)|4u;
                        if(!enqueue(command,60))return false;
                    } else if(opcode==5) {
                        // Bounded native resident-data policy. No invented retail
                        // ring/DMA counters or platform status160 are published.
                        if(!enqueue(command,60))return false;
                    } else {
                        if(voice.state==1&&block->ready_bytes>=16384) {
                            if(!impl_->output.start(voice.backend,error))return false;
                            voice.state=2;voice.cached_status=1;++impl_->keyons;
                        }
                        if(!enqueue(command,60))return false;
                    }
                } else return fail(error,"Audio opcode requires additional source/native coverage");
            }
            SourceAudioQueuePopResult next;next.command=impl_->cached_command;
            if(!queue.pop(profile,next,error))return false;
            impl_->cached_command=next.command;
            if(next.relative_delay) {impl_->due+=next.relative_delay;break;}
        }
    }
    // Poll AFTER managers: cached status/progress are for a later heartbeat.
    // Progress reflects actual backend observations, not visits/game time.
    for(auto& voice:impl_->voices)if(voice.backend.value&&!voice.released) {
        NativeAudioSnapshot current;
        if(!impl_->output.snapshot(voice.backend,current))return fail(error,"Audio poll lost backend owner");
        if(current.state==NativeAudioState::Failed||(current.state==NativeAudioState::Cancelled&&!voice.stop_requested&&!voice.group_release_requested))
            return fail(error,"Audio poll encountered unsuccessful terminal voice");
        if(current.samples_played!=voice.last_poll.samples_played||current.buffer_started!=voice.last_poll.buffer_started
           ||current.buffer_consumed!=voice.last_poll.buffer_consumed||current.stream_ended!=voice.last_poll.stream_ended)
            ++impl_->progress;
        voice.last_poll=current;voice.polled=true;
        if(voice.state==2)voice.cached_status=current.state==NativeAudioState::Finished
            &&current.stream_ended&&current.buffer_consumed?0:1;
    }
    error.clear();return true;
}
bool SourceAudioProvider::discard_checkpoint_transient(const SourceAudioAcquireReceipt& receipt,
    const SourceAudioQueueProfile& profile,SourceAudioQueue& queue,
    SourceAudioCheckpointDiscardReceipt& out,std::string& error) {
    const auto topology=queue.snapshot();NativeAudioSnapshot submitted;
    if(!impl_->manager_installed||topology.owner!=impl_->queue_owner||topology.generation!=impl_->queue_generation
       ||(impl_->cached_command.words[0]&0xffffu)!=0||impl_->cached_command.target.value
       ||!backend_snapshot(receipt,submitted)||submitted.playback_admitted||submitted.buffer_started
       ||submitted.state!=NativeAudioState::Submitted||submitted.samples_played)
        return fail(error,"Checkpoint transient discard requires its fresh unstarted owned submission");
    auto& voice=impl_->voices[receipt.voice_slot];
    if(voice.state!=0||voice.released)return fail(error,"Checkpoint transient already entered audio dispatch");
    SourceAudioCheckpointDiscardReceipt value;
    // Modern checkpoint restoration cancels its transient resource. No ASL98,
    // source stop1/3 execution or natural OnStreamEnd is claimed here.
    if(!impl_->output.cancel(voice.backend)||!impl_->output.snapshot(voice.backend,value.cancelled_backend)
       ||value.cancelled_backend.state!=NativeAudioState::Cancelled)
        return fail(error,"Checkpoint transient backend cancellation failed");
    if(!queue.cancel_target(profile,{voice.group.owner,voice.group.value,voice.group.generation},value.cancelled_commands,error))return false;
    if(!impl_->output.release(voice.backend))return fail(error,"Checkpoint transient release lost backend owner");
    auto& block=impl_->blocks[receipt.stream_slot];auto& request=impl_->requests[receipt.request_slot];
    request.reserved=false;request.serial=0;request.block=0;
    block.reserved=false;block.serial=0;block.request=0;block.ready_bytes=0;
    voice.flags&=0x9ffffe05u;voice.released=true;
    ++impl_->checkpoint_discards;value.qualified=true;out=value;error.clear();return true;
}
bool SourceAudioProvider::query_observation(const SourceAudioActorContext& actor,
    SourceAudioQueryObservation& out,std::string& error) const {
    if(!impl_->initialized||!actor.owner||!actor.generation
       ||(impl_->source_owner&&impl_->source_owner!=actor.owner))
        return fail(error,"Audio query snapshot owner unavailable");
    SourceAudioQueryObservation value;value.owner=actor.owner;value.generation=actor.generation;
    value.bank4_slot_known=value.bank4_present=true;value.bank4_descriptor_count=153;
    value.engine_known=value.engine_enabled=value.manager2_slot_known=value.manager2_present=true;
    value.complete_manager2_voice_list=true;value.manager2_descriptor_kind=1;value.manager2_capacity=16;
    // Fresh one-voice groups are prepended to the real owned busy list.
    for(auto slot:impl_->busy_order) {
        const auto& voice=impl_->voices[slot];if(!voice.busy)continue;
        if(voice.group.generation>actor.generation)return fail(error,"Audio snapshot generation is stale");
        value.groups.push_back(voice.group);
        SourceAudioVoiceObservation observed;observed.identity=voice.group.value;
        observed.generation=voice.group.generation;observed.group=voice.group;
        // Known null after assignment failure differs from unknown source free
        // voice44. Free voices are outside the source busy/query list.
        observed.descriptor_known=true;observed.descriptor_bank=voice.descriptor_known?4:0;
        observed.descriptor_index=voice.descriptor_known?32:0;observed.flags_1c=voice.flags;
        observed.index_38=0;observed.group_search_bound_3d=1;value.voices.push_back(observed);
    }
    out=std::move(value);error.clear();return true;
}
bool SourceAudioProvider::tail_observation(AudioTailToken current,const SourceAudioQueue& queue,
    AudioTailManager& out,std::string& error) const {
    const auto topology=queue.snapshot();
    if(!impl_->initialized||!current.owner||!current.generation||!topology.initialized
       ||topology.owner!=current.owner||(impl_->source_owner&&impl_->source_owner!=current.owner)
       ||(impl_->manager_installed&&(topology.owner!=impl_->queue_owner||topology.generation!=impl_->queue_generation)))
        return fail(error,"Tail snapshot requires actual current provider/queue owner");
    AudioTailManager value;value.current=current;value.owner=current.owner;
    value.generation=topology.generation;value.af=2;value.engine_known=value.engine_present=value.manager_known=true;
    value.manager_present=impl_->manager_installed;value.complete_voice_pool=true;value.queue=queue;
    value.voices.reserve(impl_->voices.size());
    for(const auto& voice:impl_->voices) {
        if(!voice.identity||voice.lifetime_generation>current.generation)
            return fail(error,"Tail snapshot precedes current native voice lifetime");
        AudioTailVoice observed;observed.query.identity=voice.identity;
        observed.query.generation=voice.lifetime_generation;
        observed.query.group=voice.group;observed.fields_owned=voice.busy;
        observed.kind_40=1;observed.state_3a=static_cast<std::uint8_t>(voice.state);
        // Free scalar storage is not claimed original initialized knowledge.
        if(voice.busy) {
            if(voice.group.value!=voice.identity||voice.group.generation!=voice.lifetime_generation)
                return fail(error,"Tail snapshot lost single-member head alias");
            observed.query.descriptor_known=true;
            observed.query.descriptor_bank=voice.descriptor_known?4:0;
            observed.query.descriptor_index=voice.descriptor_known?32:0;
            observed.query.flags_1c=voice.flags;observed.query.index_38=0;
            observed.query.group_search_bound_3d=1;
            value.groups.push_back({voice.group,voice.identity,true});
        }
        value.voices.push_back(observed);
    }
    for(auto slot:impl_->busy_order)value.busy.push_back(impl_->voices.at(slot).identity);
    for(auto slot:impl_->free_order)value.free.push_back(impl_->voices.at(slot).identity);
    out=std::move(value);error.clear();return true;
}
bool SourceAudioProvider::frame_tail(const AudioTailProfile& profile,const AudioTailObservation& observation,
    const std::vector<AudioTailActor>& actors,const AudioTailRequest& request,const AudioTailScratch& scratch,
    SourceAudioQueue& queue,AudioTailPlan& out,std::string& error) {
    AudioTailManager before;
    if(!tail_observation(observation.current,queue,before,error))return false;
    AudioTailPlan plan;
    if(!plan_actor_audio_tail(profile,observation,actors,before,request,scratch,plan,error))return false;
    if(!publish_tail_manager(plan.manager,queue,error))return false;
    out=std::move(plan);error.clear();return true;
}
bool SourceAudioProvider::delete_stream_child(const ChildDeletionProfile& profile,
    const ActorInstance& child,const SourceAudioActorContext& audio,
    const CutsceneParentCompletionReturnStack& stack,const NormalDeletionDomain& domain,
    const ChildStorageObservation& storage,const AudioTailScratch& scratch,
    const ChildDeletionObservation& observation,SourceAudioQueue& queue,
    ChildDeletionPlan& out,std::string& error) {
    AudioTailManager before;
    if(!tail_observation(observation.current,queue,before,error))return false;
    ChildDeletionPlan plan;
    if(!plan_stream_child_deletion(profile,child,audio,stack,domain,storage,
        before,scratch,observation,plan,error))return false;
    if(plan.retired&&audio.group.value) {
        // The pure manager uses typed group IDs but has no actor-owner field.
        // Bind the group to the actual native child before publishing release.
        // A positive-B8 deferral does not consume this unused group proof.
        const auto owned=std::find_if(impl_->voices.begin(),impl_->voices.end(),
            [&](const auto& voice) {
                return voice.busy&&voice.actor_id==child.actor_id
                    &&voice.group.owner==audio.owner&&voice.group.value==audio.group.value
                    &&voice.group.generation==audio.generation
                    &&voice.lifetime_generation==audio.generation;
            });
        if(owned==impl_->voices.end())
            return fail(error,"Child deletion group belongs to a different native actor/lifetime");
    }
    if(!publish_tail_manager(plan.manager,queue,error))return false;
    out=std::move(plan);error.clear();return true;
}
bool SourceAudioProvider::publish_tail_manager(const AudioTailManager& manager,
    SourceAudioQueue& queue,std::string& error) {
    // All dynamic allocation/validation precedes publication. The pure planner
    // owns queue attempts already; replaying attempts would enqueue twice.
    std::vector<unsigned> busy,free;
    busy.reserve(16);free.reserve(16);
    auto slot_for=[&](std::uint64_t id) {
        for(unsigned i=0;i<impl_->voices.size();++i)if(impl_->voices[i].identity==id)return i;
        return static_cast<unsigned>(impl_->voices.size());
    };
    for(auto id:manager.busy){const auto slot=slot_for(id);if(slot==16)return fail(error,"Tail publication lost busy identity");busy.push_back(slot);}
    for(auto id:manager.free){const auto slot=slot_for(id);if(slot==16)return fail(error,"Tail publication lost free identity");free.push_back(slot);}
    if(manager.voices.size()!=16||busy.size()+free.size()!=16)
        return fail(error,"Tail publication has incomplete native voice ownership");
    for(const auto& observed:manager.voices) {
        const auto slot=slot_for(observed.query.identity);
        if(slot==16||observed.query.generation!=impl_->voices[slot].lifetime_generation
           ||observed.state_3a!=impl_->voices[slot].state)
            return fail(error,"Tail publication changes an unowned voice lifetime/state");
    }
    for(const auto& observed:manager.voices) {
        auto& voice=impl_->voices[slot_for(observed.query.identity)];
        const bool remains_busy=std::find(busy.begin(),busy.end(),slot_for(observed.query.identity))!=busy.end();
        if(voice.busy&&!remains_busy)voice.group_release_requested=true;
        if(voice.busy||remains_busy) {voice.flags=observed.query.flags_1c;voice.group=observed.query.group;}
        voice.busy=remains_busy;
    }
    impl_->busy_order=std::move(busy);impl_->free_order=std::move(free);
    queue=manager.queue;error.clear();return true;
}
}
