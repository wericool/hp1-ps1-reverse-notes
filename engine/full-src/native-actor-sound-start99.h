#include "native-source-audio-policy.h"
#pragma once
#include "native-actor-sound-request.h"
#include "native-sound-resume.h"
#include "native-front-end-sound.h"
#include "native_audio_startup.h"
#include "native-local-reference.h"
namespace hp1native {
// Source 0x38ED8 (ASL opcode 0x99): pop raw sound id, skip to result -1 when
// mode word 0x775F8==6 or id==-1, otherwise 0x3879C request preparation and
// 0x4CD3C start. Everything here is STAGING: actor bytes go into the quantum's
// private pool copy, the audio effect is a fully prepared (not published)
// NativeSceneSoundCommit. The caller publishes the commit only after the whole
// quantum succeeded; on any refusal/failure nothing becomes visible.
// Shared by99/9C(manager2) and9A/9D/9E(manager1); BC/AF are canonical group references.
// Existing-group AF must be a composed stream manager1/2. Unknown packet fields remain unknown.
// NULL selected header/partial actor effects, whole-group no-channel starts and
// fresh allocation after a staged effect still refuse. Existing stream groups
// can continue on a completed private predecessor of the same manager.
// One final commit per quantum. Canonical manager0 starts compose on their
// preceding private plan, preserving source order and the original live preimage.
struct QuantumAudioStage {
    bool pending=false;
    // Native stream backend: the scene-manager group this effect addresses and its request volume (99 start: 3879C volume;
    // E1: volume >> 12), both clamped 128 like 4BB2C; published with the commit (NativeColdSceneContext stream volumes).
    std::uint32_t stream_group=0,stream_volume=0;
    NativeSceneSoundGroupPlan plan;
    NativeSceneSoundCommit commit;
    // r607 item 102: a 0x98 stop after the staged effect in the same quantum (source order: start, then 0x4CF14 stop).
    // The stop is planned on the audio owner right after the staged effect is published, so it sees the group/channel
    // the start created, exactly as the sequential source calls do. At most one deferred stop per quantum.
    bool deferred_stop=false;unsigned stop_manager=0;std::uint32_t stop_group=0;std::int32_t stop_channel=0;
    // r607 item 198: further 0x98 stops after the first deferred one (no deferred update): each a sequential 4CF14 call, applied in
    // source order right after the first deferred stop.
    struct ExtraStop{unsigned manager=0;std::uint32_t group=0;std::int32_t channel=0;};
    std::vector<ExtraStop> extra_stops;
    // r607 item 202: 0x98 stops AFTER the deferred update chain (source order: effect, E1/E5 update(s), then 4CF14 stops); applied
    // after the last update. Once one is queued, further updates refuse (their order relative to it would be lost).
    std::vector<ExtraStop> post_update_stops;
    // r607 item 110: a second 0xE1 volume update after the staged effect in the same quantum (source order: the first effect,
    // then 386E4 -> 4BB2C again). Planned on the audio owner right after the staged effect is published, like the deferred stop.
    // At most one deferred update per quantum, never together with a deferred stop (their relative order is not recorded).
    bool deferred_update=false;std::uint32_t update_group=0;std::int32_t update_channel=0;std::uint32_t update_volume_word=0;
    // r607 item 120: E5 pitch (request flags 4, +28 = 4D7CC factor) on manager 0 or 2; E1 stays flags 8 on manager 2.
    unsigned update_manager=2;std::uint32_t update_flags=8,update_pitch_factor=0;
    // r607 item 150: further E5 / E1 updates after the first deferred one in the same quantum (source order: DE start, E5 pitch,
    // E1 volume, each a sequential 4CEE0 call). Applied in order after the first deferred update; never mixed with a deferred stop.
    struct ExtraUpdate{std::uint32_t group=0;std::int32_t channel=0;std::uint32_t volume_word=0;unsigned manager=2;std::uint32_t flags=8,pitch_factor=0;};
    std::vector<ExtraUpdate> extra_updates;
    bool queue_extra(std::uint32_t group,std::int32_t channel,std::uint32_t volume,unsigned manager,std::uint32_t flags,std::uint32_t pitch){
        if(deferred_stop||!deferred_update||!post_update_stops.empty()||extra_updates.size()>=8){return false;}
        extra_updates.push_back({group,channel,volume,manager,flags,pitch});return true;}
    // Canonical producers compose immediately on the private predecessor.
    // One final commit is still published only after the actor quantum succeeds.
    bool append_source_effect(const NativeAudioStartupContext& audio,unsigned manager,const AudioSoundRequestCapture* update,
        std::uint32_t group,std::int32_t channel,bool& applied,std::string& error){
        if(pending&&(deferred_stop||deferred_update||!extra_stops.empty()||!extra_updates.empty()||!post_update_stops.empty())){
            error="Canonical sound effect has an uncomposed legacy deferred predecessor";return false;
        }
        const auto& live=audio.snapshot();const auto& selected=manager==0?live.first_manager:manager==1?live.second_manager:live.third_manager;
        auto last=std::max({selected.last_sequence,live.services.last_sequence,live.tail.last_sequence,
            pending?plan.manager().last_sequence:0,pending?plan.services().last_sequence:0});
        if(last>UINT64_MAX-16){error="Canonical sound effect private sequence exhausted";return false;}
        NativeSceneSoundGroupPlan next;const auto* preceding=pending?&plan:nullptr;
        if(update){if(!audio.plan_sound_update(manager,last+1,*update,next,error,preceding))return false;}
        else if(!audio.plan_sound_stop(manager,last+1,group,channel,next,error,preceding))return false;
        applied=next.member_coordinate()!=0;
        if(!applied)return true; // Original lookup made no stores; retain any preceding effects.
        NativeSceneSoundCommit prepared;if(!audio.prepare_scene_sound_commit(next,prepared,error))return false;
        plan=std::move(next);commit=std::move(prepared);pending=true;error.clear();return true;
    }

};
struct QuantumActorSound99;struct NativeActorSoundRequest;
inline bool start_existing_group(QuantumActorSound99&,const NativeActorSoundRequest&,std::int32_t,std::int32_t&,bool=false,std::uint32_t=0);
struct QuantumActorSound99 {
    QuantumAudioStage* stage=nullptr;
    const SourceAudioSpatialProfile* spatial=nullptr;
    const NativeLocalReferenceWorld* world=nullptr;
    const NativeAudioStartupContext* audio=nullptr;
    const SourceAudioListener* listener=nullptr;
    // r607 item 136 NATIVE POLICY: a cold start (no pass has produced the 0x240D4 cache, no live camera pose yet) starts the sound
    // with a listener AT the emitting actor (distance 0: unattenuated, centred); later passes re-pan with the real cache.
    bool cold_start_listener=false;SourceAudioListener cold_listener{};
    static const SourceAudioListener* effective_listener(QuantumActorSound99& self,const hp1_native::gameplay::ActorState& actor){
        const auto* l=self.listener;
        if(l&&source_audio_listener_owned_at(*l,self.process_id,self.primary_lifetime,self.actor_pass_ordinal-1))return l;
        if(!self.cold_start_listener||!self.process_id||!self.primary_lifetime)return l; // ordinal 0: quantum wraps to the "previous" pass
        self.cold_listener=SourceAudioListener{};self.cold_listener.known=true;self.cold_listener.owner=self.process_id;
        self.cold_listener.generation=self.primary_lifetime;self.cold_listener.quantum=self.actor_pass_ordinal-1;
        for(unsigned i=0;i<3;++i)self.cold_listener.position[i]=actor.position_q12[i];
        return &self.cold_listener;
    }
    ActorPoolRegion* region=nullptr; // staged normal pool of this quantum
    std::uint64_t process_id=0,primary_lifetime=0,actor_pass_ordinal=0;
    bool mode_known=false;std::uint32_t mode=0;
    std::uint32_t runtime=0,slot=0;
    unsigned calls=0,source_skips=0,planned=0;unsigned requested_manager=2;
    std::string refusal;
    static bool start(void* p,const hp1_native::gameplay::ActorState& actor,std::int32_t rawId,std::int32_t& out){
        return start_request(p,actor,rawId,false,0,out);
    }
    // Original9C/38F9C: same3879C(manager2,bank4) as99; raw sector offset, no Q12 shift.
    static bool resume(void* p,const hp1_native::gameplay::ActorState& actor,std::int32_t rawId,std::uint32_t sector,std::int32_t& out){
        return start_request(p,actor,rawId,true,sector,out);
    }
    static bool start_manager1(void* p,const hp1_native::gameplay::ActorState& actor,std::int32_t rawId,std::uint32_t volume,std::int32_t& out){
        if(!p||volume!=127)return false;
        return start_request(p,actor,rawId,false,0,out);
    }
    static bool start_request(void* p,const hp1_native::gameplay::ActorState& actor,std::int32_t rawId,bool resumed,std::uint32_t sector,std::int32_t& out){
        if(!p)return false;
        auto& self=*static_cast<QuantumActorSound99*>(p);++self.calls;self.refusal.clear();
        const auto refuse=[&](const std::string& why){self.refusal=why;return false;};
        if(!self.spatial||!self.world||!self.audio||!self.region||!self.stage)return refuse("services unavailable");
        if(rawId==-1){++self.source_skips;out=-1;return true;}
        if(!self.mode_known)return refuse("mode word 0x775F8 unknown");
        if(self.mode==6){++self.source_skips;out=-1;return true;}
        if(self.stage->pending&&(self.stage->plan.manager_index()!=self.requested_manager||self.stage->deferred_stop||self.stage->deferred_update||
           !self.stage->extra_stops.empty()||!self.stage->extra_updates.empty()||!self.stage->post_update_stops.empty()))
            return refuse("stream start predecessor has an uncomposed manager or deferred operation");
        const auto* listener=effective_listener(self,actor);
        // The source globals retain the last real camera write across null
        // cameras/actor iterations. Legacy pass observations keep exact epochs.
        if(!listener||!source_audio_listener_owned_at(*listener,self.process_id,self.primary_lifetime,self.actor_pass_ordinal-1))return refuse("retained listener (0x240D4 cache) unavailable or foreign for this pass");
        NativeActorSoundRequest request;std::string error;
        if(!prepare_native_actor_sound_request(*self.spatial,*self.world,self.slot,actor,*listener,listener->owner,listener->generation,
               listener->quantum,rawId,request,error,self.requested_manager))return refuse("request preparation 0x3879C: "+error);
        if(request.bank!=4||std::uint32_t(rawId)>>16)return refuse("bank/high16 remapping not recovered");
        if(!request.needs_group)return start_existing_group(self,request,rawId,out,resumed,sector);
        if(self.stage->pending)return refuse("new stream group after a private predecessor is not composed");
        const auto& audio=*self.audio;const auto& snapshot=audio.snapshot();
        NativeSoundBankSelection bank;
        if(!select_native_sound_bank(snapshot.headers,request.bank,rawId,bank,error))return refuse("bank selection 0x4CDD0: "+error);
        if(!bank.header_coordinate)return refuse("0x4CDD0 NULL-header return path (actor BC/AF effects only) not composed");
        NativeSceneSoundGroupPlan plan;
        const auto groupSequence=std::max((self.requested_manager==1?snapshot.second_manager:snapshot.third_manager).last_sequence,snapshot.tail.last_sequence)+1;
        if(!audio.plan_scene_sound_group(groupSequence,1,plan,error,self.requested_manager))return refuse("scene group 0x4CE6C plan: "+error);
        if(!audio.plan_scene_sound_channel(groupSequence+1,plan,error))return refuse("scene channel plan: "+error);
        if(plan.group().return_value!=plan.group().root_coordinate||!plan.group().root_coordinate)return refuse("scene group return differs from root coordinate");
        AudioSoundRequestCapture capture;
        const auto word=[&](unsigned at,std::uint32_t value,unsigned width=4){for(unsigned b=0;b<width;++b){capture.bytes[at+b]=std::uint8_t(value>>(8*b));capture.known[at+b]=1;}};
        // Request image after 0x3879C/0x4CDD0 on the new-group path (source 0x38888..0x388F0).
        word(0,request.request_flags|0xD);word(4,bank.header_coordinate);word(8,plan.group().root_coordinate);
        word(12,bank.sample_bits,2);word(14,0,2);word(16,request.volume);word(28,request.pitch_factor);
        if(resumed&&!prepare_native_sound_resume(capture,sector))return refuse("Resume prepared flags unavailable");
        const auto sequence=std::max({groupSequence+2,snapshot.services.last_sequence+1,snapshot.tail.last_sequence+1});
        if(!audio.plan_scene_indexed_sound_request(sequence,request.bank,rawId,capture,plan,error))return refuse("indexed request plan: "+error);
        if(!plan.indexed_request_complete())return refuse("indexed request plan incomplete");
        ++self.planned;
        // Actor effects of 0x3879C/0x38ED8 in the staged pool: AF=2, BC=group, B8|=1<<channel on success.
        auto& r=*self.region;
        if(self.slot<r.base||!r.stride||(self.slot-r.base)%r.stride||std::uint64_t(self.slot-r.base)+r.stride>r.bytes.size()||r.bytes.size()!=r.byte_known.size())return refuse("actor slot outside staged pool");
        const auto at=std::size_t(self.slot-r.base);
        const bool started=plan.indexed_request_return()!=0;
        std::uint32_t b8=0;
        if(started){
            for(unsigned b=0;b<4;++b){if(r.byte_known[at+0xb8+b]!=1)return refuse("actor B8 preimage unknown");b8|=std::uint32_t(r.bytes[at+0xb8+b])<<(8*b);}
        }
        NativeSceneSoundCommit commit;
        if(!audio.prepare_scene_sound_commit(plan,commit,error))return refuse("live audio commit staging: "+error);
        r.bytes[at+0xaf]=std::uint8_t(self.requested_manager);r.byte_known[at+0xaf]=1;
        for(unsigned b=0;b<4;++b){r.bytes[at+0xbc+b]=std::uint8_t(plan.group().root_coordinate>>(8*b));r.byte_known[at+0xbc+b]=1;}
        if(started){b8|=1u;for(unsigned b=0;b<4;++b){r.bytes[at+0xb8+b]=std::uint8_t(b8>>(8*b));r.byte_known[at+0xb8+b]=1;}}
        out=started?0:-1; // source 0x4CD3C returns request+14 (channel 0) when the start wrapper returned nonzero
        self.stage->stream_group=plan.group().root_coordinate;self.stage->stream_volume=std::min(request.volume,128u);self.stage->plan=std::move(plan);self.stage->commit=std::move(commit);self.stage->pending=true;
        return true;
    }
};
// r607: source 0x3879C with actor +BC != 0: request+8 = BC, request+14 = -1, +AF untouched; 0x4CDD0 bank, flags|0xD, 0x4D7CC volume;
// 0x4CD3C(manager[AF]) resolves channel -1 through 0x4B2BC on that group, starts via 0x4BEEC and returns request+14 (else -1);
// 0x38ED8 then sets +B8 |= 1 << channel.
inline bool start_existing_group(QuantumActorSound99& self,const NativeActorSoundRequest& request,std::int32_t rawId,std::int32_t& out,bool resumed,std::uint32_t sector){
    const auto refuse=[&](const std::string& why){self.refusal=why;return false;};
    auto& r=*self.region;
    if(self.slot<r.base||!r.stride||(self.slot-r.base)%r.stride||std::uint64_t(self.slot-r.base)+r.stride>r.bytes.size()||r.bytes.size()!=r.byte_known.size())return refuse("actor slot outside staged pool");
    const auto at=std::size_t(self.slot-r.base);
    if(r.byte_known[at+0xaf]!=1||(r.bytes[at+0xaf]!=1&&r.bytes[at+0xaf]!=2))return refuse("Existing stream group needs actual manager1/2");
    std::uint32_t root=0;for(unsigned b=0;b<4;++b){if(r.byte_known[at+0xbc+b]!=1)return refuse("actor BC unknown");root|=std::uint32_t(r.bytes[at+0xbc+b])<<(8*b);}
    const auto& audio=*self.audio;const auto& snapshot=audio.snapshot();std::string error;
    NativeSoundBankSelection bank;
    if(!select_native_sound_bank(snapshot.headers,request.bank,rawId,bank,error))return refuse("bank selection 0x4CDD0: "+error);
    if(!bank.header_coordinate)return refuse("0x4CDD0 NULL-header return path not composed");
    NativeSceneSoundGroupPlan plan;
    const unsigned manager=r.bytes[at+0xaf];
    const auto groupSequence=std::max({(manager==1?snapshot.second_manager:snapshot.third_manager).last_sequence,snapshot.tail.last_sequence,
        self.stage->pending?self.stage->plan.manager().last_sequence:0,self.stage->pending?self.stage->plan.services().last_sequence:0})+1;
    if(!audio.plan_scene_sound_live_group(root,plan,error,manager,self.stage->pending?&self.stage->plan:nullptr))return refuse("live group BC: "+error);
    if(!audio.plan_scene_sound_channel(groupSequence,plan,error))return refuse("0x4B2BC channel in live group: "+error);
    const auto channel=plan.channel().raw_return&65535u;
    if(channel==65535u)return refuse("0x4B2BC found no channel (whole-group start) not composed");
    AudioSoundRequestCapture capture;
    const auto word=[&](unsigned offset,std::uint32_t value,unsigned width=4){for(unsigned b=0;b<width;++b){capture.bytes[offset+b]=std::uint8_t(value>>(8*b));capture.known[offset+b]=1;}};
    word(0,request.request_flags|0xD);word(4,bank.header_coordinate);word(8,root);
    word(12,bank.sample_bits,2);word(14,channel,2);word(16,request.volume);word(28,request.pitch_factor);
        if(resumed&&!prepare_native_sound_resume(capture,sector))return refuse("Resume prepared flags unavailable");
    const auto sequence=std::max({groupSequence+1,snapshot.services.last_sequence+1,snapshot.tail.last_sequence+1,
        plan.services().last_sequence+1});
    if(!audio.plan_scene_indexed_sound_request(sequence,request.bank,rawId,capture,plan,error))return refuse("indexed request plan: "+error);
    if(!plan.indexed_request_complete())return refuse("indexed request plan incomplete");
    ++self.planned;
    const bool started=plan.indexed_request_return()!=0;std::uint32_t b8=0;
    if(started){for(unsigned b=0;b<4;++b){if(r.byte_known[at+0xb8+b]!=1)return refuse("actor B8 preimage unknown");b8|=std::uint32_t(r.bytes[at+0xb8+b])<<(8*b);}}
    NativeSceneSoundCommit commit;
    if(!audio.prepare_scene_sound_commit(plan,commit,error))return refuse("live audio commit staging: "+error);
    if(started){b8|=1u<<(channel&31u);for(unsigned b=0;b<4;++b){r.bytes[at+0xb8+b]=std::uint8_t(b8>>(8*b));r.byte_known[at+0xb8+b]=1;}}
    out=started?std::int32_t(std::int16_t(channel)):-1;
    self.stage->stream_group=root;self.stage->stream_volume=std::min(request.volume,128u);self.stage->plan=std::move(plan);self.stage->commit=std::move(commit);self.stage->pending=true;
    return true;
}
// Source DE/38A94, manager0 fresh-group/resident-bank1 path. Uses SAME quantum
// audio stage and canonical live manager as99; refuses uncomposed branches.
struct QuantumActorSoundDE : QuantumActorSound99 {
    bool canonical_bank=false;
    std::int32_t observed_id=0;std::uint32_t observed_volume=0;unsigned existing_unselected=0,policy_restarts=0;
    NativeSoundBankSelection observed_selection;
    // r607 item 100: the manager-0 policy service (QuantumActorSoundD0::start_result) for an actor whose group this engine owns.
    void* policy=nullptr;bool(*policy_start)(void*,const hp1_native::gameplay::ActorState&,std::int32_t,std::uint32_t,std::int32_t&)=nullptr;
    std::string* policy_refusal=nullptr;
    static bool start_source(void* p,const hp1_native::gameplay::ActorState& actor,std::int32_t rawId,
        std::uint32_t volume,std::int32_t pitchArg,std::int32_t& out){
        if(!p)return false;
        auto& self=*static_cast<QuantumActorSoundDE*>(p);self.refusal.clear();
        const auto refuse=[&](const std::string& why){self.refusal=why;return false;};
        if(!self.mode_known)return refuse("source bank actor mode unknown");
        if(self.mode==6){++self.source_skips;out=-1;return true;}
        if(!self.spatial||!self.world||!self.audio||!self.region||!self.stage)return refuse("source bank actor services unavailable");
        if(self.stage->pending&&(self.stage->plan.manager_index()!=0||self.stage->deferred_stop||self.stage->deferred_update))
            return refuse("source bank predecessor has an uncomposed manager or intervening deferred operation");
        const auto* listener=effective_listener(self,actor);
        if(!listener||!source_audio_listener_owned_at(*listener,self.process_id,self.primary_lifetime,self.actor_pass_ordinal-1))
            return refuse("source bank actor retained listener unavailable");
        NativeActorSoundRequest request;std::string error;
        if(!prepare_native_actor_sound_request(*self.spatial,*self.world,self.slot,actor,*listener,listener->owner,listener->generation,listener->quantum,
            rawId,request,error,0,(std::uint32_t(rawId)>>16)?3u:1u,volume))return refuse("source3879C preparation: "+error);
        if(!request.manager_af_known||request.manager_af!=0)return refuse("source bank actor existing nonzero manager not composed");
        const auto sum=std::uint32_t(pitchArg)+std::uint32_t(request.pitch);
        auto pitch=sum<0x80000000u?std::int64_t(sum):std::int64_t(sum)-0x100000000ll;
        pitch=std::max<std::int64_t>(-0xa000,std::min<std::int64_t>(pitch,0xa000));
        if(!native_sound_pitch_factor(std::int32_t(pitch),request.pitch_factor))return refuse("source3879C clamped pitch unavailable");
        NativeSceneSoundGroupPlan plan;std::int32_t channel=-1;
        if(!self.audio->plan_actor_source_bank_request(rawId,request.group_coordinate,request.request_flags,request.volume,request.pitch_factor,plan,channel,error,self.stage->pending?&self.stage->plan:nullptr))
            return refuse("source manager0 bank request: "+error);
        auto& region=*self.region;
        if(self.slot<region.base||std::uint64_t(self.slot-region.base)+region.stride>region.bytes.size()||region.bytes.size()!=region.byte_known.size())return refuse("source actor pool extent differs");
        const auto at=std::size_t(self.slot-region.base);std::uint32_t b8=0;
        if(channel>=0){for(unsigned b=0;b<4;++b){if(region.byte_known[at+0xb8+b]!=1)return refuse("source actorB8 preimage unknown");b8|=std::uint32_t(region.bytes[at+0xb8+b])<<(8*b);}}
        NativeSceneSoundCommit commit;if(!self.audio->prepare_scene_sound_commit(plan,commit,error))return refuse("source actor bank commit: "+error);
        if(request.needs_group){
            region.bytes[at+0xaf]=0;region.byte_known[at+0xaf]=1;
            for(unsigned b=0;b<4;++b){region.bytes[at+0xbc+b]=std::uint8_t(plan.group().root_coordinate>>(8*b));region.byte_known[at+0xbc+b]=1;}
        }
        if(channel>=0){b8|=1u<<(unsigned(channel)&31u);for(unsigned b=0;b<4;++b){region.bytes[at+0xb8+b]=std::uint8_t(b8>>(8*b));region.byte_known[at+0xb8+b]=1;}}
        self.stage->plan=std::move(plan);self.stage->commit=std::move(commit);self.stage->pending=true;++self.planned;out=channel;return true;
    }
    static bool start(void* p,const hp1_native::gameplay::ActorState& actor,std::int32_t rawId,
        std::uint32_t volume,std::int32_t& out){
        if(!p)return false;
        auto& self=*static_cast<QuantumActorSoundDE*>(p);++self.calls;self.refusal.clear();
        if(self.canonical_bank)return start_source(p,actor,rawId,volume,0,out);
        self.observed_id=rawId;self.observed_volume=volume;
        const auto refuse=[&](const std::string& why){self.refusal=why;return false;};
        if(!self.mode_known)return refuse("mode775F8 unknown");
        if(self.mode==6){++self.source_skips;out=-1;return true;}
        if(!self.spatial||!self.world||!self.audio||!self.region||!self.stage)return refuse("services unavailable");
        const auto* listener=effective_listener(self,actor);
        if(!listener||!source_audio_listener_owned_at(*listener,self.process_id,self.primary_lifetime,self.actor_pass_ordinal-1))return refuse("retained listener unavailable or foreign for current pass");
        const unsigned bank=(std::uint32_t(rawId)>>16)?3:1;
        {   // r607 item 100: BC deliberately unknown = a manager-0 group created by the 0xD0 policy (AF 0). The source takes the
            // 0x3889C existing-group branch (BC != 0); NATIVE POLICY exactly as the 0xD0 restart: the request is recorded again on
            // that single channel, AF / BC unchanged, B8 bit 0 set, result 0 (channel 0). Anything else refuses in the D0 service.
            auto& r=*self.region;
            if(self.slot>=r.base&&std::uint64_t(self.slot-r.base)+364<=r.bytes.size()&&r.bytes.size()==r.byte_known.size()){
                const auto at=std::size_t(self.slot-r.base);bool unknown=true;for(unsigned b=0;b<4;++b)unknown=unknown&&r.byte_known[at+0xbc+b]==0;
                if(unknown){
                    if(!self.policy||!self.policy_start)return refuse("3879C: actor BC unknown and no policy service");
                    if(!self.policy_start(self.policy,actor,rawId,volume,out))return refuse("3879C policy restart: "+(self.policy_refusal?*self.policy_refusal:std::string()));
                    ++self.policy_restarts;return true;
                }
            }
        }
        NativeActorSoundRequest request;std::string error;
        if(!prepare_native_actor_sound_request(*self.spatial,*self.world,self.slot,actor,*listener,listener->owner,
            listener->generation,listener->quantum,rawId,request,error,0,bank,volume))return refuse("3879C: "+error);
        if(!request.needs_group){
            // r607: 0x3889C existing group: request group = BC, channel = -1, then 0x4CDD0 selection; a NULL selection returns 0 from 3879C
            // and the caller pushes -1 with NO audio or actor effect (read-only, so it composes with a staged effect in the same quantum).
            NativeSoundBankSelection existing;
            if(!self.audio->select_actor_sound(rawId,existing,error))return refuse("4CDD0 existing group selection: "+error);
            if(!existing.raw_return){++self.existing_unselected;out=-1;return true;}
            // r607 item 101: NATIVE POLICY (cosmetic playback) for the selected-sample restart on a live group of this manager:
            // the D0 live-group branch records the request for the Windows backend and the result is channel 0 (as for the
            // policy groups); AF / BC / B8 unchanged. The 0x98 stop of that channel also ends the recorded request.
            if(!self.policy||!self.policy_start)return refuse("existing actor group with a selected sample: no policy service");
            if(!self.policy_start(self.policy,actor,rawId,volume,out))return refuse("existing live group policy restart: "+(self.policy_refusal?*self.policy_refusal:std::string()));
            ++self.policy_restarts;return true;
        }
        if(self.stage->pending)return refuse("second live audio effect in one quantum not composed");
        NativeSoundBankSelection selected;NativeSceneSoundGroupPlan plan;
        if(!self.audio->plan_actor_sound_request(rawId,request.request_flags,request.volume,request.pitch_factor,plan,selected,error))return refuse("manager0 actor sound plan: "+error);
        self.observed_selection=selected;
        auto& r=*self.region;
        if(self.slot<r.base||std::uint64_t(self.slot-r.base)+364>r.bytes.size()||r.bytes.size()!=r.byte_known.size())return refuse("staged actor extent differs");
        const auto at=std::size_t(self.slot-r.base);const bool started=plan.indexed_request_return()!=0;
        std::uint32_t b8=0;
        if(started){for(unsigned b=0;b<4;++b){if(r.byte_known[at+0xb8+b]!=1)return refuse("actorB8 unknown");b8|=std::uint32_t(r.bytes[at+0xb8+b])<<(8*b);}}
        NativeSceneSoundCommit commit;
        if(!self.audio->prepare_scene_sound_commit(plan,commit,error))return refuse("manager0 commit staging: "+error);
        // New group request+14 is exactly0 (3888C), verified again by bank request membership.
        r.bytes[at+0xaf]=0;r.byte_known[at+0xaf]=1;
        for(unsigned b=0;b<4;++b){r.bytes[at+0xbc+b]=std::uint8_t(plan.group().root_coordinate>>(8*b));r.byte_known[at+0xbc+b]=1;}
        if(started){b8|=1u;for(unsigned b=0;b<4;++b){r.bytes[at+0xb8+b]=std::uint8_t(b8>>(8*b));r.byte_known[at+0xb8+b]=1;}}
        out=started?0:-1;++self.planned;
        self.stage->plan=std::move(plan);self.stage->commit=std::move(commit);self.stage->pending=true;return true;
    }
};
// Source 0x389EC (ASL opcode 0xD0): pop sound id, skip when mode word 0x775F8==6, else 0x3879C(actor, manager 0,
// bank 1 (3 when the id has high16 bits), id, 0x7F, 0) + 0x4CD3C. Manager 0 is the front-end audio manager, which this
// engine does not run as a live scene manager. NATIVE POLICY (explicit difference): the group/channel/engine state of
// manager 0 is NOT replayed; the request (bank, id, scaled volume, pitch word) is recorded in the same quantum
// transaction for the native audio backend, and the visible actor bytes follow the source success path: AF=0 and
// B8|=1 (first channel of a fresh group). BC (the manager-0 group coordinate) is left UNKNOWN so any later reader
// (0xE1, a second 0xD0/0x99 on the same actor) refuses instead of consuming an invented coordinate.
struct QuantumActorSoundD0 {
    void* canonical=nullptr;
    bool(*canonical_start)(void*,const hp1_native::gameplay::ActorState&,std::int32_t,std::uint32_t,std::int32_t,std::int32_t&)=nullptr;
    const std::string* canonical_refusal=nullptr;
    std::vector<NativeFrontEndSoundRequest>* staged=nullptr;
    ActorPoolRegion* region=nullptr;
    std::uint64_t sequence=0;std::uint32_t runtime=0,slot=0;
    bool mode_known=false;std::uint32_t mode=0;
    unsigned calls=0,source_skips=0,live_group_restarts=0;
    std::string refusal;
    // Audio manager of the request (3879C arg a1 -> actor AF): 0 for ASL 0xD0/0xDD (0x389EC), 1 for ASL 0x9D (0x391C4, bank 4 = a2).
    // NATIVE POLICY as for manager 0: the backend owns playback and the channel number (B8 bit 0), BC stays unknown.
    std::uint32_t manager=0;
    QuantumAudioStage* stage=nullptr;const NativeAudioStartupContext* audio=nullptr; // scene-manager (AF=2) stop 0x98 -> 0x4C044
    static constexpr std::size_t capacity=4096;
    // ASL D1/38924: forward the real4CD3C channel or -1 in canonical mode.
    // The ordinary compatibility policy still owns only channel0. Keep its
    // existing mode6/id-1 skip behavior and publish output only on success.
    static bool start_result(void* p,const hp1_native::gameplay::ActorState& actor,std::int32_t rawId,std::uint32_t volume,std::int32_t& out){
        if(!p){return false;}
        auto& self=*static_cast<QuantumActorSoundD0*>(p);
        if(rawId==-1){++self.calls;++self.source_skips;out=-1;return true;}
        const auto skips=self.source_skips;
        std::int32_t result=0;
        if(!start_impl(p,actor,rawId,volume,0,&result))return false;
        out=self.source_skips!=skips?-1:result;return true;
    }
    // ASL 0xA7 (0x38D08): the D0 request with the volume AND a pitch word taken from the script (3879C arg6, added to C1<<6, clamped).
    // ASL 0x98 (0x3873C): pops a channel; BC == 0 or channel < 0 -> no effect; otherwise 0x4CF14 stops that channel of the actor's group.
    // NATIVE POLICY: the policy group (AF=manager, B8 bit0, BC unknown) has the single channel 0; stopping it ends the sound, so the
    // recorded requests of the actor are dropped, B8 bit0 is cleared and BC becomes the known NULL group (the released state).
    // Any other channel or an unlisted actor with unknown BC refuses.
    static bool stop(void* p,const hp1_native::gameplay::ActorState&,std::int32_t channel){
        if(!p){return false;}
        auto& self=*static_cast<QuantumActorSoundD0*>(p);self.refusal.clear();
        if(!self.staged||!self.region){self.refusal="services unavailable";return false;}
        auto& r=*self.region;
        if(!r.stride||self.slot<r.base||std::uint64_t(self.slot-r.base)+r.stride>r.bytes.size()||r.bytes.size()!=r.byte_known.size()||r.stride<0xc2){self.refusal="actor slot outside staged pool";return false;}
        const auto at=std::size_t(self.slot-r.base);
        bool bcKnown=true,bcUnknown=true;
        for(unsigned b=0;b<4;++b){if(!r.byte_known[at+0xbc+b])bcKnown=false;else bcUnknown=false;}
        if(bcKnown){
            std::uint32_t bc=0;for(unsigned b=0;b<4;++b)bc|=std::uint32_t(r.bytes[at+0xbc+b])<<(8*b);
            if(bc==0||channel<0)return true;
            // r607 item 101: manager 0 (a live group of the verified 0x99 / 0xDE path) through the same 0x4CF14 stop.
            if(channel<0||r.byte_known[at+0xaf]!=1||r.bytes[at+0xaf]>2||!self.stage||!self.audio){self.refusal="actor sound group stop: only managers 0 / 2 with a live audio owner are composed";return false;}
            const unsigned stopManager=r.bytes[at+0xaf];
            if(native_source_audio_enabled()){
                bool applied=false;std::string error;
                if(!self.stage->append_source_effect(*self.audio,stopManager,nullptr,bc,channel,applied,error)){
                    self.refusal="Canonical actor stop: "+error;return false;}
                return true;
            }
            if(self.stage->pending){
                if(self.stage->deferred_stop&&!self.stage->deferred_update&&self.stage->extra_stops.size()<8){ // r607 item 198
                    self.stage->extra_stops.push_back({stopManager,bc,channel});
                    if(stopManager==0){for(auto it=self.staged->begin();it!=self.staged->end();){if(it->slot==self.slot&&it->manager==0)it=self.staged->erase(it);else ++it;}}
                    return true;
                }
                if(self.stage->deferred_update&&!self.stage->deferred_stop&&self.stage->post_update_stops.size()<8){ // r607 item 202
                    self.stage->post_update_stops.push_back({stopManager,bc,channel});
                    if(stopManager==0){for(auto it=self.staged->begin();it!=self.staged->end();){if(it->slot==self.slot&&it->manager==0)it=self.staged->erase(it);else ++it;}}
                    return true;
                }
                if(self.stage->deferred_stop||self.stage->deferred_update){self.refusal=std::string("second live audio stop in one quantum is not composed (after ")+(self.stage->deferred_update?"an update":"8 stops")+")";return false;}
                self.stage->deferred_stop=true;self.stage->stop_manager=stopManager;self.stage->stop_group=bc;self.stage->stop_channel=channel;
                if(stopManager==0){for(auto it=self.staged->begin();it!=self.staged->end();){if(it->slot==self.slot&&it->manager==0)it=self.staged->erase(it);else ++it;}}
                return true;
            }
            const auto& snapshot=self.audio->snapshot();std::string error;NativeSceneSoundGroupPlan plan;
            const auto sequence=std::max({stopManager==0?snapshot.first_manager.last_sequence:stopManager==1?snapshot.second_manager.last_sequence:snapshot.third_manager.last_sequence,snapshot.services.last_sequence,snapshot.tail.last_sequence})+1;
            if(!self.audio->plan_sound_stop(stopManager,sequence,bc,channel,plan,error)){self.refusal="sound stop plan: "+error;return false;}
            if(stopManager==0){ // r607 item 101: the live-group policy restarts of this actor end with the stop (backend only)
                for(auto it=self.staged->begin();it!=self.staged->end();){if(it->slot==self.slot&&it->manager==0)it=self.staged->erase(it);else ++it;}
            }
            if(!plan.member_coordinate())return true; // lookup returned 0: no source effects
            NativeSceneSoundCommit commit;
            if(!self.audio->prepare_scene_sound_commit(plan,commit,error)){self.refusal="live audio commit staging: "+error;return false;}
            self.stage->plan=std::move(plan);self.stage->commit=std::move(commit);self.stage->pending=true;return true;
        }
        if(!bcUnknown){self.refusal="actor BC partially known";return false;}
        if(channel<0)return true;
        if(channel!=0||r.byte_known[at+0xaf]!=1||r.byte_known[at+0xb8]!=1||r.byte_known[at+0xb9]!=1||r.byte_known[at+0xba]!=1||r.byte_known[at+0xbb]!=1){self.refusal="stop of a non-policy channel/unknown AF,B8";return false;}
        const std::uint32_t manager=r.bytes[at+0xaf];bool listed=false;
        for(const auto& request:*self.staged)if(request.slot==self.slot&&request.manager==manager)listed=true;
        if(!listed){self.refusal="actor BC unknown and no engine-owned group on this actor";return false;}
        std::uint32_t b8=0;for(unsigned b=0;b<4;++b)b8|=std::uint32_t(r.bytes[at+0xb8+b])<<(8*b);
        b8&=~1u;
        for(unsigned b=0;b<4;++b){r.bytes[at+0xb8+b]=std::uint8_t(b8>>(8*b));r.bytes[at+0xbc+b]=0;r.byte_known[at+0xbc+b]=1;}
        for(auto it=self.staged->begin();it!=self.staged->end();){if(it->slot==self.slot&&it->manager==manager)it=self.staged->erase(it);else ++it;}
        return true;
    }
    static bool start_pitch(void* p,const hp1_native::gameplay::ActorState& actor,std::int32_t rawId,std::uint32_t volume,std::int32_t pitchArg){
        return start_impl(p,actor,rawId,volume,pitchArg);
    }
    static bool start(void* p,const hp1_native::gameplay::ActorState& actor,std::int32_t rawId,std::uint32_t requestVolume){
        return start_impl(p,actor,rawId,requestVolume,0);
    }
    static bool start_impl(void* p,const hp1_native::gameplay::ActorState& actor,std::int32_t rawId,std::uint32_t requestVolume,std::int32_t pitchArg,std::int32_t* result=nullptr){
        if(!p){return false;}
        auto& self=*static_cast<QuantumActorSoundD0*>(p);++self.calls;self.refusal.clear();
        const auto refuse=[&](const std::string& why){self.refusal=why;return false;};
        if(!self.staged||!self.region){return refuse("services unavailable");}
        if(!self.mode_known){return refuse("mode word 0x775F8 unknown");}
        if(self.mode==6){++self.source_skips;return true;}
        if(self.canonical_start){
            std::int32_t channel=-1;
            if(!self.canonical_start(self.canonical,actor,rawId,requestVolume,pitchArg,channel))return refuse("canonical D0: "+(self.canonical_refusal?*self.canonical_refusal:std::string("source request failed")));
            if(result)*result=channel; // D1 publishes actual4CD3C channel/-1; D0/DD/A7 ignore it.
            return true;
        }
        if(self.staged->size()>=capacity){return refuse("front-end sound request queue full");}
        auto& r=*self.region;
        if(!r.stride||self.slot<r.base||std::uint64_t(self.slot-r.base)+r.stride>r.bytes.size()||r.bytes.size()!=r.byte_known.size()||r.stride<0xc2){return refuse("actor slot outside staged pool");}
        const auto at=std::size_t(self.slot-r.base);
        const auto rd=[&](unsigned off,unsigned width,std::uint32_t& out){
            out=0;
            for(unsigned b=0;b<width;++b){
                if(r.byte_known[at+off+b]!=1){return false;}
                out|=std::uint32_t(r.bytes[at+off+b])<<(8*b);
            }
            return true;
        };
        std::uint32_t bc=0,b8=0,c0=0,c1=0;
        bool bcKnown=true;
        for(unsigned b=0;b<4;++b){
            if(r.byte_known[at+0xbc+b]!=1){bcKnown=false;}
        }
        if(!bcKnown){
            // Second start on an actor whose manager-0 group this engine created (BC deliberately unknown): the source takes the
            // 0x3879C existing-group branch (BC!=0) and restarts the sample on that group's channel. NATIVE POLICY: record the request
            // again; AF/BC/B8 are unchanged, exactly as that branch leaves them.
            bool listed=false,completed=false;
            for(const auto& previous:*self.staged){
                if(previous.slot==self.slot){listed=true;completed=previous.completed;}
            }
            // Item 82: after a completed one-shot the actor keeps its group (BC) with B8 = 0 (3684C), and the restart sets the channel again.
            if(!listed||!rd(0xb8,4,b8)||!((b8&1u)||(completed&&!b8))||r.byte_known[at+0xaf]!=1||r.bytes[at+0xaf]!=self.manager||!rd(0xc0,1,c0)||!rd(0xc1,1,c1)){
                return refuse("actor BC unknown and no engine-owned manager-0 group on this actor");
            }
            const std::uint32_t restartBank=self.manager?4u:((std::uint32_t(rawId)>>16)?3u:1u);
            auto restartPitch=std::int32_t(std::uint32_t(pitchArg)+std::uint32_t(std::int32_t(std::int8_t(c1))*64));
            if(restartPitch<-0xA000){restartPitch=-0xA000;}
            if(restartPitch>0xA000){restartPitch=0xA000;}
            if(!(b8&1u)){b8|=1u;for(unsigned b=0;b<4;++b){r.bytes[at+0xb8+b]=std::uint8_t(b8>>(8*b));r.byte_known[at+0xb8+b]=1;}}
            // r607 item 222: a new request on this slot/manager supersedes its completed (ended) requests. The latest one is kept, so
            // the listed / completed reads (item 82) and the 0x121 policy answers are unchanged; without it the list only grew (cap 4096).
            prune_completed(self);
            self.staged->push_back({self.sequence,self.runtime,self.slot,self.manager,restartBank,rawId,(requestVolume*c0)>>7,restartPitch});
            return true;
        }
        if(!rd(0xbc,4,bc)||!rd(0xb8,4,b8)||!rd(0xc0,1,c0)||!rd(0xc1,1,c1)){return refuse("actor BC/B8/C0/C1 preimage unknown");}
        if(bc!=0){
            // r607 item 101: a LIVE manager group (BC known, created by the verified 0x99 / 0xDE path) and a 0xD0-family start: the
            // source takes the 0x3889C existing-group branch (request group = BC, channel -1; the manager picks the channel). NATIVE
            // POLICY (cosmetic playback): the request is recorded for the Windows backend; AF / BC / B8 stay as they are (the frame
            // pass 369B0 rewrites B8 from the live manager's active mask, so the restart never invents a channel bit). Another
            // manager's group refuses.
            if(r.byte_known[at+0xaf]!=1||r.bytes[at+0xaf]!=self.manager){return refuse("existing actor sound group (BC!=0) of another manager bc="+std::to_string(bc)+" af="+std::to_string(r.bytes[at+0xaf]));}
            const std::uint32_t liveBank=self.manager?4u:((std::uint32_t(rawId)>>16)?3u:1u);
            auto livePitch=std::int32_t(std::uint32_t(pitchArg)+std::uint32_t(std::int32_t(std::int8_t(c1))*64));
            if(livePitch<-0xA000){livePitch=-0xA000;}
            if(livePitch>0xA000){livePitch=0xA000;}
            prune_completed(self); // r607 item 222
            self.staged->push_back({self.sequence,self.runtime,self.slot,self.manager,liveBank,rawId,(requestVolume*c0)>>7,livePitch});
            self.staged->back().source_group_known=true;self.staged->back().source_group=bc;
            ++self.live_group_restarts;return true;
        }
        const std::uint32_t bank=self.manager?4u:((std::uint32_t(rawId)>>16)?3u:1u);
        auto pitch=std::int32_t(std::uint32_t(pitchArg)+std::uint32_t(std::int32_t(std::int8_t(c1))*64)); // 0x3879C: arg6 + (C1<<6), clamped
        if(pitch<-0xA000){pitch=-0xA000;}
        if(pitch>0xA000){pitch=0xA000;}
        const auto volume=(requestVolume*c0)>>7;
        r.bytes[at+0xaf]=std::uint8_t(self.manager);r.byte_known[at+0xaf]=1;
        for(unsigned b=0;b<4;++b){r.byte_known[at+0xbc+b]=0;}
        b8|=1u;
        for(unsigned b=0;b<4;++b){r.bytes[at+0xb8+b]=std::uint8_t(b8>>(8*b));r.byte_known[at+0xb8+b]=1;}
        prune_completed(self); // r607 item 222
        self.staged->push_back({self.sequence,self.runtime,self.slot,self.manager,bank,rawId,volume,pitch});
        return true;
    }
    static void prune_completed(QuantumActorSoundD0& self){
        for(auto it=self.staged->begin();it!=self.staged->end();){if(it->slot==self.slot&&it->manager==self.manager&&it->completed)it=self.staged->erase(it);else ++it;}
    }
};
// Source 0x386B4 (ASL opcode 0xE1): pops volume word (top) and channel; no result. Actor
// without a group (BC==0) or negative channel: no effect. Otherwise 0x4CEE0(AF,request
// flags=8) -> 0x4BB2C single-channel path (member lookup, reuse early, admission, volume
// command). Live PS1 manager staging below remains scene-manager-only. For the
// existing Windows single-channel groups (AF0/1, BC deliberately unknown), E1
// updates the latest owned request's desired volume/revision. This is an explicit
// native backend policy, not a claim to reproduce original queues/culling flags.
// Source 0x385DC (ASL opcode 0xE5): pops pitch P (top) and channel C; BC == 0 or C < 0 -> no effect; otherwise command 4
// (group BC, channel C, 0x4D7CC(P)) through 0x4CEE0(AF). NATIVE POLICY as E1: on the Windows single-channel group (AF 0/1,
// BC deliberately unknown) channel 0 replaces the latest request's pitch word (revision = quantum); a completed channel or
// another channel finds no member (no effect). The scene-manager command (AF 2, BC known) is not composed and refuses.
struct QuantumActorSoundPitchE5 {
    ActorPoolRegion* region=nullptr;
    QuantumAudioStage* stage=nullptr;const NativeAudioStartupContext* audio=nullptr; // r607 item 120: known-BC command 4
    std::vector<NativeFrontEndSoundRequest>* staged=nullptr;
    std::uint32_t slot=0,runtime=0;std::uint64_t sequence=0;
    unsigned calls=0,noops=0,policy_updates=0;
    std::string refusal;
    static bool set(void* p,std::int32_t channel,std::int32_t pitch){
        if(!p)return false;
        auto& self=*static_cast<QuantumActorSoundPitchE5*>(p);++self.calls;self.refusal.clear();
        const auto refuse=[&](const std::string& why){self.refusal=why;return false;};
        if(!self.region||!self.staged)return refuse("services unavailable");
        auto& r=*self.region;
        if((r.stride!=200&&r.stride!=364)||self.slot<r.base||(self.slot-r.base)%r.stride||std::uint64_t(self.slot-r.base)+r.stride>r.bytes.size()||
           r.bytes.size()!=r.byte_known.size())return refuse("actor slot outside staged pool");
        const auto at=std::size_t(self.slot-r.base);
        bool bcKnown=true,bcUnknown=true;
        for(unsigned b=0;b<4;++b){bcKnown=bcKnown&&r.byte_known[at+0xbc+b]==1;bcUnknown=bcUnknown&&r.byte_known[at+0xbc+b]==0;}
        if(bcKnown){
            std::uint32_t group=0;for(unsigned b=0;b<4;++b)group|=std::uint32_t(r.bytes[at+0xbc+b])<<(8*b);
            if(!group||channel<0){++self.noops;return true;}
            // r610: an existing source group may have been restarted by D0/DE
            // through the Windows backend. Continue on that same owned request;
            // never read or invent its unbound legacy descriptor (+44).
            if(!native_source_audio_enabled()&&r.byte_known[at+0xaf]==1&&r.bytes[at+0xaf]==0&&std::uint16_t(channel)==0){
                NativeFrontEndSoundRequest* latest=nullptr;
                for(auto& request:*self.staged)if(request.slot==self.slot&&request.runtime==self.runtime&&request.manager==0)latest=&request;
                if(latest&&latest->source_group_known&&latest->source_group==group){
                    if(!self.sequence||self.sequence<latest->quantum_sequence)return refuse("E5 native source-group request sequence differs");
                    if(latest->completed){++self.noops;return true;}
                    std::uint32_t factor=0;if(!native_sound_pitch_factor(pitch,factor))return refuse("E5 native source-group pitch outside the 4D7CC range");
                    latest->pitch_word=pitch;latest->pitch_revision=self.sequence;++self.policy_updates;return true;
                }
            }
            // r607 item 120: 0x38620..0x38658: request flags 4, +8 group, +14 channel (low 16), +28 = 4D7CC(P), 4CEE0(AF) -> 4BB2C.
            if(!self.stage||!self.audio)return refuse("E5 known group without audio stage");
            if(r.byte_known[at+0xaf]!=1||r.bytes[at+0xaf]>2)return refuse("E5 known group on manager other than 0/2");
            const unsigned manager=r.bytes[at+0xaf];
            std::uint32_t factor=0;if(!native_sound_pitch_factor(pitch,factor))return refuse("E5 pitch outside the 4D7CC range");
            if(native_source_audio_enabled()){
                AudioSoundRequestCapture capture;
                const auto put=[&](unsigned off,std::uint32_t value,unsigned width=4){for(unsigned b=0;b<width;++b){capture.bytes[off+b]=std::uint8_t(value>>(8*b));capture.known[off+b]=1;}};
                put(0,4);put(8,group);put(14,std::uint16_t(channel),2);put(28,factor);
                bool applied=false;
                if(!self.stage->append_source_effect(*self.audio,manager,&capture,0,0,applied,self.refusal))return false;
                if(applied)++self.policy_updates;else ++self.noops;
                return true;
            }
            if(self.stage->pending){
                if(self.stage->deferred_update&&!self.stage->deferred_stop){if(!self.stage->queue_extra(group,channel,0,manager,4,factor))return refuse("E5 extra deferred update not composed");++self.policy_updates;return true;}
                if(self.stage->deferred_update||self.stage->deferred_stop)return refuse("third live audio effect in one quantum is not composed");
                self.stage->deferred_update=true;self.stage->update_group=group;self.stage->update_channel=channel;self.stage->update_volume_word=0;
                self.stage->update_manager=manager;self.stage->update_flags=4;self.stage->update_pitch_factor=factor;++self.policy_updates;return true;
            }
            AudioSoundRequestCapture capture;
            const auto word=[&](unsigned off,std::uint32_t value,unsigned width=4){for(unsigned b=0;b<width;++b){capture.bytes[off+b]=std::uint8_t(value>>(8*b));capture.known[off+b]=1;}};
            word(0,4);word(8,group);word(14,std::uint16_t(channel),2);word(28,factor);
            const auto& snapshot=self.audio->snapshot();std::string error;NativeSceneSoundGroupPlan plan;
            const auto sequence=std::max({manager==0?snapshot.first_manager.last_sequence:manager==1?snapshot.second_manager.last_sequence:snapshot.third_manager.last_sequence,snapshot.services.last_sequence,snapshot.tail.last_sequence})+1;
            if(!self.audio->plan_sound_update(manager,sequence,capture,plan,error))return refuse("E5 pitch update plan: "+error);
            if(!plan.member_coordinate()){++self.noops;return true;} // 4B448 found no member: no source effects
            NativeSceneSoundCommit commit;
            if(!self.audio->prepare_scene_sound_commit(plan,commit,error))return refuse("E5 pitch commit staging: "+error);
            self.stage->stream_group=0;self.stage->plan=std::move(plan);self.stage->commit=std::move(commit);self.stage->pending=true;
            ++self.policy_updates;return true;
        }
        if(native_source_audio_enabled())return refuse("Canonical E5 actor BC unknown");
        if(!bcUnknown)return refuse("actor BC partially known");
        if(channel<0){++self.noops;return true;}
        if(!self.sequence||r.byte_known[at+0xaf]!=1||r.bytes[at+0xaf]>1)return refuse("unknown BC without Windows manager0/1 owner");
        std::uint32_t active=0;
        for(unsigned b=0;b<4;++b){if(r.byte_known[at+0xb8+b]!=1)return refuse("policy B8 unknown");active|=std::uint32_t(r.bytes[at+0xb8+b])<<(8*b);}
        NativeFrontEndSoundRequest* latest=nullptr;
        for(auto& request:*self.staged)if(request.slot==self.slot&&request.runtime==self.runtime&&request.manager==r.bytes[at+0xaf])latest=&request;
        if(latest&&latest->source_group_known)return refuse("E5 unknown BC cannot borrow a source-owned native request");
        if(latest&&latest->completed&&active<=1){++self.noops;return true;}
        if(std::uint16_t(channel)!=0){++self.noops;return true;}
        if(active!=1)return refuse("policy group must own exactly channel0");
        if(!latest||self.sequence<latest->quantum_sequence)return refuse("policy group current start unavailable");
        std::uint32_t factor=0;if(!native_sound_pitch_factor(pitch,factor))return refuse("E5 pitch outside the 4D7CC range");
        latest->pitch_word=pitch;latest->pitch_revision=self.sequence;++self.policy_updates;return true;
    }
};
struct QuantumActorSoundVolumeE1 {
    QuantumAudioStage* stage=nullptr;
    const NativeAudioStartupContext* audio=nullptr;
    ActorPoolRegion* region=nullptr;
    std::vector<NativeFrontEndSoundRequest>* staged=nullptr;
    std::uint32_t slot=0,runtime=0;std::uint64_t sequence=0;
    unsigned calls=0,noops=0,planned=0,policy_updates=0;
    std::string refusal;
    static bool set(void* p,std::int32_t channel,std::int32_t volumeWord){
        if(!p)return false;
        auto& self=*static_cast<QuantumActorSoundVolumeE1*>(p);++self.calls;self.refusal.clear();
        const auto refuse=[&](const std::string& why){self.refusal=why;return false;};
        if(!self.stage||!self.audio||!self.region)return refuse("services unavailable");
        auto& r=*self.region;
        if((r.stride!=200&&r.stride!=364)||self.slot<r.base||(self.slot-r.base)%r.stride||
           (self.slot-r.base)/r.stride>=r.count||std::uint64_t(self.slot-r.base)+r.stride>r.bytes.size()||
           r.bytes.size()!=r.byte_known.size())return refuse("actor slot outside staged pool");
        const auto at=std::size_t(self.slot-r.base);
        bool bcKnown=true,bcUnknown=true;
        for(unsigned b=0;b<4;++b){bcKnown=bcKnown&&r.byte_known[at+0xbc+b]==1;bcUnknown=bcUnknown&&r.byte_known[at+0xbc+b]==0;}
        if(!bcKnown){
            if(native_source_audio_enabled())return refuse("Canonical E1 actor BC unknown");
            if(!bcUnknown)return refuse("actor BC partially known");
            if(!self.staged||!self.sequence||r.byte_known[at+0xaf]!=1||r.bytes[at+0xaf]>1)return refuse("unknown BC without Windows manager0/1 owner");
            std::uint32_t active=0;
            for(unsigned b=0;b<4;++b){if(r.byte_known[at+0xb8+b]!=1)return refuse("policy B8 unknown");active|=std::uint32_t(r.bytes[at+0xb8+b])<<(8*b);}
            NativeFrontEndSoundRequest* latest=nullptr;
            for(auto& request:*self.staged)if(request.slot==self.slot&&request.runtime==self.runtime&&request.manager==r.bytes[at+0xaf])latest=&request;
            // Item 82: a completed channel (B8 0 or still 1 before the next pass) has no active member: 4BB2C does nothing audible.
            if(latest&&latest->completed&&active<=1){++self.noops;return true;}
            if(active!=1)return refuse("policy group must own exactly channel0");
            if(!latest||self.sequence<latest->quantum_sequence||self.sequence<latest->volume_revision)return refuse("policy group current start/revision unavailable");
            // Source386E4/386EC skips BCNULL or signed-negative raw index.
            //386F4..38724 stores low16 channel and unsigned volume>>12. The
            //4B448 lookup sees only our known channel0;4BB2C clamps volume128.
            if(channel<0||std::uint16_t(channel)!=0){++self.noops;return true;}
            const auto shifted=std::uint32_t(volumeWord)>>12;
            latest->volume=shifted<128?shifted:128;latest->volume_revision=self.sequence;
            ++self.policy_updates;return true; //No allocation or failure after publication.
        }
        std::uint32_t group=0;
        for(unsigned b=0;b<4;++b){if(r.byte_known[at+0xbc+b]!=1)return refuse("actor BC unknown");group|=std::uint32_t(r.bytes[at+0xbc+b])<<(8*b);}
        if(!group||channel<0){++self.noops;return true;}
        if(r.byte_known[at+0xaf]!=1)return refuse("actor AF unknown");
        if(native_source_audio_enabled()){
            const unsigned manager=r.bytes[at+0xaf];if(manager>2)return refuse("Canonical E1 manager unavailable");
            AudioSoundRequestCapture capture;
            const auto put=[&](unsigned off,std::uint32_t value,unsigned width=4){for(unsigned b=0;b<width;++b){capture.bytes[off+b]=std::uint8_t(value>>(8*b));capture.known[off+b]=1;}};
            put(0,8);put(8,group);put(14,std::uint16_t(channel),2);put(16,std::uint32_t(volumeWord)>>12);
            bool applied=false;
            if(!self.stage->append_source_effect(*self.audio,manager,&capture,0,0,applied,self.refusal))return false;
            if(applied)++self.planned;else ++self.noops;
            return true;
        }
        if(r.bytes[at+0xaf]<2){
            const unsigned manager=r.bytes[at+0xaf];
            // r607 item 149: 0x386E4..0x38724 builds {8, BC group, channel low16, volume>>12} and calls 4CEE0(AF) for ANY
            // manager (the same dispatcher as E5, item 120). Manager 0 (live group of the 0x99/0xDE path) uses the common
            // plan_sound_update; the scene-manager (2) path below is unchanged.
            if(self.stage->pending){
                if(self.stage->deferred_update&&!self.stage->deferred_stop){if(!self.stage->queue_extra(group,channel,std::uint32_t(volumeWord),manager,8,0))return refuse("E1 extra deferred update not composed");++self.planned;return true;}
                if(self.stage->deferred_update||self.stage->deferred_stop)return refuse("third live audio effect in one quantum is not composed");
                self.stage->deferred_update=true;self.stage->update_group=group;self.stage->update_channel=channel;self.stage->update_volume_word=std::uint32_t(volumeWord);
                self.stage->update_manager=manager;self.stage->update_flags=8;++self.planned;return true;
            }
            AudioSoundRequestCapture capture;
            const auto word=[&](unsigned off,std::uint32_t value,unsigned width=4){for(unsigned b=0;b<width;++b){capture.bytes[off+b]=std::uint8_t(value>>(8*b));capture.known[off+b]=1;}};
            word(0,8);word(8,group);word(14,std::uint16_t(channel),2);word(16,std::uint32_t(volumeWord)>>12);
            const auto& snapshot=self.audio->snapshot();std::string error;NativeSceneSoundGroupPlan plan;
            const auto sequence=std::max({(manager==0?snapshot.first_manager:snapshot.second_manager).last_sequence,snapshot.services.last_sequence,snapshot.tail.last_sequence})+1;
            if(!self.audio->plan_sound_update(manager,sequence,capture,plan,error))return refuse("E1 manager0 update plan: "+error);
            ++self.planned;
            if(!plan.member_coordinate()){++self.noops;return true;} // 4B448 found no member: no source effects
            NativeSceneSoundCommit commit;
            if(!self.audio->prepare_scene_sound_commit(plan,commit,error))return refuse("E1 manager0 commit staging: "+error);
            self.stage->stream_group=manager?group:0;self.stage->stream_volume=std::min(std::uint32_t(volumeWord)>>12,128u);self.stage->plan=std::move(plan);self.stage->commit=std::move(commit);self.stage->pending=true;
            return true;
        }
        if(r.bytes[at+0xaf]!=2)return refuse("actor sound manager other than scene manager not composed");
        if(self.stage->pending){
            if(self.stage->deferred_update&&!self.stage->deferred_stop){if(!self.stage->queue_extra(group,channel,std::uint32_t(volumeWord),2,8,0))return refuse("E1 extra deferred update not composed");++self.planned;return true;}
            if(self.stage->deferred_update||self.stage->deferred_stop)return refuse("third live audio effect in one quantum is not composed");
            self.stage->deferred_update=true;self.stage->update_group=group;self.stage->update_channel=channel;self.stage->update_volume_word=std::uint32_t(volumeWord);
            ++self.planned;return true;
        }
        AudioSoundRequestCapture capture;
        const auto word=[&](unsigned off,std::uint32_t value,unsigned width=4){for(unsigned b=0;b<width;++b){capture.bytes[off+b]=std::uint8_t(value>>(8*b));capture.known[off+b]=1;}};
        word(0,8);word(8,group);word(14,std::uint16_t(channel),2);word(16,std::uint32_t(volumeWord)>>12);
        const auto& snapshot=self.audio->snapshot();std::string error;NativeSceneSoundGroupPlan plan;
        const auto sequence=std::max({snapshot.third_manager.last_sequence,snapshot.services.last_sequence,snapshot.tail.last_sequence})+1;
        if(!self.audio->plan_scene_sound_update(sequence,capture,plan,error))return refuse("sound update plan: "+error);
        ++self.planned;
        if(!plan.member_coordinate()){++self.noops;return true;} // group/channel lookup returned 0: no source effects
        NativeSceneSoundCommit commit;
        if(!self.audio->prepare_scene_sound_commit(plan,commit,error))return refuse("live audio commit staging: "+error);
        self.stage->stream_group=group;self.stage->stream_volume=std::min(std::uint32_t(volumeWord)>>12,128u);self.stage->plan=std::move(plan);self.stage->commit=std::move(commit);self.stage->pending=true;
        return true;
    }
};
}
