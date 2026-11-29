#pragma once
#include "native-actor-reference.h"
#include "native-actor-sound-start99.h"
namespace hp1native {
struct NativeSoundPositionActorGate {bool query=false;std::uint32_t group=0;unsigned manager=0;};
inline bool gate_native_sound_position_actor(const NativeActorCameraBindProfile& source,const ActorPoolBootstrapSnapshot& pools,
    std::uint32_t slot,bool special,std::int32_t channel,NativeSoundPositionActorGate& output){
    const auto& region=special?pools.special:pools.normal;const unsigned stride=special?200u:364u;
    if(!source.ready()||!pools.known||region.stride!=stride||slot<region.base||(slot-region.base)%stride||std::uint64_t(slot-region.base)+stride>region.bytes.size()||region.byte_known.size()!=region.bytes.size())return false;
    const auto at=std::size_t(slot-region.base);NativeSoundPositionActorGate next;
    if(!callback_bytes_known(region.bytes,region.byte_known,at+0xbc,4))return false;
    next.group=callback_read(region.bytes,at+0xbc,4);
    if(!next.group){output=next;return true;}
    if(!callback_bytes_known(region.bytes,region.byte_known,at+0xb8,4))return false;
    if(!callback_read(region.bytes,at+0xb8,4)||channel<0){output=next;return true;}
    if(!callback_bytes_known(region.bytes,region.byte_known,at+0xaf,1))return false;
    next.query=true;next.manager=callback_read(region.bytes,at+0xaf,1);output=next;return true;
}
struct QuantumAudioPosition9B {
    const NativeActorCameraBindProfile* source=nullptr;const NativeLocalReferenceWorld* world=nullptr;
    const NativeAudioStartupContext* audio=nullptr;QuantumAudioStage* stage=nullptr;
    std::uint32_t runtime=0,slot=0;bool pending=false;std::uint64_t generation=0;
    AudioEngineRegion before,after;std::string refusal;
    bool begin(){
        if(!audio||!audio->snapshot().known)return false;
        const auto& state=audio->snapshot();const auto& current=state.runtime_request;
        if(pending&&generation!=state.generation)return false;
        if(!pending||before.coordinate!=current.coordinate||before.bytes!=current.bytes||before.known!=current.known){
            auto next=current;
            if(!next.coordinate){next.coordinate=0x7c89c;next.bytes.resize(44);next.known.resize(44);}
            if(next.coordinate!=0x7c89c||next.bytes.size()!=44||next.known.size()!=44)return false;
            // Only writes proved in this operation are current. Legacy packet
            // fields are not guessed from stale snapshots of other sound calls.
            next.known.assign(44,0);before=current;after=std::move(next);generation=state.generation;pending=true;
        }
        return true;
    }
    static bool invalidate(void* user){
        if(!user)return false;
        auto& self=*static_cast<QuantumAudioPosition9B*>(user);
        if(!self.audio||!self.audio->snapshot().known)return true;
        if(!self.begin())return false;
        self.after.known.assign(44,0);return true;
    }
    static bool query(void* user,std::int32_t channel,std::int32_t& output){
        if(!user)return false;
        auto& self=*static_cast<QuantumAudioPosition9B*>(user);NativeActorReferenceLease lease;
        if(!self.source||!self.source->ready()||!self.world||!self.world->pools||!lease_native_actor_subject(*self.world,self.slot,lease)||lease.owner!=self.runtime)return false;
        NativeSoundPositionActorGate gate;
        if(!gate_native_sound_position_actor(*self.source,self.world->pools->snapshot(),self.slot,self.world->states->at(self.runtime).special,channel,gate))return false;
        if(!gate.query){output=0;return true;}
        if(!self.audio||!self.begin())return false;
        const auto group=gate.group,manager=gate.manager;
        bool active=false,written=false;std::uint32_t position=0;
        const auto* staged=self.stage&&self.stage->pending?&self.stage->plan:nullptr;
        if(!self.audio->query_actor_sound_position(manager,group,channel,staged,active,written,position,self.refusal))return false;
        auto next=self.after;
        const auto put=[&](unsigned offset,unsigned width,std::uint32_t value){for(unsigned b=0;b<width;++b){next.bytes[offset+b]=std::uint8_t(value>>(8*b));next.known[offset+b]=1;}};
        put(0,4,16);put(8,4,group);put(14,2,std::uint32_t(channel));if(written)put(16,4,position);
        self.after=std::move(next);const auto bits=active?position:0u;std::memcpy(&output,&bits,4);return true;
    }
    bool prepare(){
        if(!pending)return true;
        if(!audio||generation!=audio->snapshot().generation)return false;
        const auto& current=audio->snapshot().runtime_request;
        // A later known writer (the environment/spatial callback) supersedes
        // this private packet, just as it does in original instruction order.
        if(current.coordinate!=before.coordinate||current.bytes!=before.bytes||current.known!=before.known){pending=false;return true;}
        return audio->can_publish_runtime_request(generation,before,after);
    }
    bool publish(NativeAudioStartupContext& owner){return !pending||owner.publish_runtime_request(generation,before,std::move(after));}
};
}
