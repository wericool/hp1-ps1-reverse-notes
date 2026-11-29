#include <iostream>
#pragma once
#include "native-actor-camera-bind.h"
#include "native-actor-reference.h"
#include "native-actor-animation-context.h"
#include "native-animation-source-admission.h"
namespace hp1native {
struct NativeBaseAnimation7DPlan {
    bool writes=false;
    std::uint32_t reference=0,flags_after=0;
};
// Exact3BF78..3BFEC NULL or header+10==0 lane. Nonzero vertex stream needs
// original22B28 effects on its real model vertex owner, never a fake return.
inline bool plan_native_base_animation7d(const NativeActorCameraBindProfile& profile,
    std::uint32_t encoded,std::uint32_t flags,bool vertex_gate_known,std::uint32_t vertex_gate,
    NativeBaseAnimation7DPlan& out,std::string& error){
    error.clear();if(!profile.ready()){error="7D original source unqualified";return false;}
    NativeBaseAnimation7DPlan next;next.flags_after=flags;
    if(encoded){
        if(!vertex_gate_known){error="7D current animation vertex stream unknown";return false;}
        if(vertex_gate){error="7D nonzero vertex stream requires real22B28 model deformation";return false;}
        next.writes=true;next.reference=encoded;next.flags_after|=8;
    }
    out=next;return true;
}
inline bool write_native_base_animation7d(const NativeBaseAnimation7DPlan& plan,
    std::vector<std::uint8_t>& bytes,std::vector<std::uint8_t>& known,std::size_t actor,
    hp1_native::gameplay::ActorState& state){
    if(!plan.writes)return true;
    if(actor>bytes.size()||0x144>bytes.size()-actor||known.size()!=bytes.size()||plan.flags_after!=(state.flags|8u))return false;
    const auto store=[&](std::size_t field,unsigned width,std::uint32_t value){for(unsigned b=0;b<width;++b){bytes[actor+field+b]=std::uint8_t(value>>(8*b));known[actor+field+b]=1;}};
    store(0x138,4,plan.reference);store(0x140,2,0x1000);store(0x13c,4,0);store(0x142,2,0);
    //9C is a mapped VM field. Its existing canonical writeback checks and
    //publishes the original preimage together with every other actor change.
    state.flags=plan.flags_after;return true;
}
struct NativeBaseAnimationSeekPlan {bool writes=false;std::uint32_t frame=0;};
//3B738..3B7F4: no per-frame22B28 call only when vertex stream is absent,
//or no frame advance occurs. Source integer clamp is signed; target is SRL12.
inline bool plan_native_base_animation_seek52(const NativeActorCameraBindProfile& profile,
    bool has_base,std::uint32_t current,std::uint32_t total,std::uint32_t raw,
    bool gate_known,std::uint32_t gate,NativeBaseAnimationSeekPlan& out,std::string& error){
    error.clear();if(!profile.ready()){error="52 original source unqualified";return false;}
    NativeBaseAnimationSeekPlan next;
    if(has_base){
        if(!total||total>0x7fffffffu||current>=total){error="52 current frame/count outside qualified finite clip clock";return false;}
        next.frame=std::min(raw>>12,total-1);next.writes=current!=next.frame;
        if(next.writes&&(!gate_known||gate)){error="52 frame advance requires real22B28 vertex deformation";return false;}
    }
    out=next;return true;
}
inline std::int32_t native_base_animation_total_q12(std::uint32_t total){
    const std::uint32_t bits=total<<12;std::int32_t out;std::memcpy(&out,&bits,4);return out;
}
// Source3CB70 reads only actor138. No count/header/vertex stream access.
inline bool read_native_base_animation_reference30(const NativeActorCameraBindProfile& profile,
    const std::vector<std::uint8_t>& bytes,const std::vector<std::uint8_t>& known,std::size_t actor,std::uint32_t& out){
    if(!profile.ready()||actor>bytes.size()||bytes.size()-actor<0x13c||bytes.size()!=known.size()||!callback_bytes_known(bytes,known,actor+0x138,4))return false;
    const auto value=callback_read(bytes,actor+0x138,4);out=value;return true;
}
struct QuantumBaseAnimation7D {
    const NativeActorCameraBindProfile* profile;
    const NativeLocalReferenceWorld* world;
    const DpsxLoadPrefixSnapshot* scene;
    const CastleHubLevelRecords* level;
    OwnedActorPoolBootstrap* pools;
    std::uint32_t runtime,slot;
    std::string refusal;
    const ActorAnimationContextProfile* animation_profile=nullptr;NativeActorAnimationContextBank* animation_contexts=nullptr;
    NativeAnimationSourceAdmission* source_admission=nullptr; // SAME immutable source owner, not an actor lease cache.
    bool source_owner(){
        if(!scene||!level||!pools||!scene->known){refusal="Base animation current canonical actor/scene owner unavailable";return false;}
        if(source_admission&&source_admission->matches(*scene,*level,pools->snapshot())){++source_admission->hits_;return true;}
        if(source_admission)++source_admission->checks_;
        if(pools->snapshot().map_identity!=dynamic_scene_identity(level->dpsx)||!same_native_scene_image(scene->original_bytes,level->dpsx)){
            refusal="Base animation current canonical actor/scene owner unavailable";return false;
        }
        if(source_admission)source_admission->remember(*scene,*level,pools->snapshot());
        return true;
    }
    bool owner(){
        refusal.clear();NativeActorReferenceLease lease;
        if(!profile||!profile->ready()||!world||!scene||!level||!pools||!lease_native_actor_reference(*world,slot,lease)||lease.owner!=runtime||!scene->known){
            refusal="Base animation current canonical actor/scene owner unavailable";return false;
        }
        if(!source_owner())return false;
        const auto& region=pools->snapshot().normal;
        if(slot<region.base||region.stride!=364||(slot-region.base)%364||std::uint64_t(slot-region.base)+364>region.bytes.size()||region.bytes.size()!=region.byte_known.size()){
            refusal="Base animation current actor destination unavailable";return false;
        }
        return true;
    }
    bool resource(std::uint32_t value,std::uint32_t& encoded,std::uint32_t& total,bool& gate_known,std::uint32_t& gate){
        encoded=0;total=0;gate_known=false;gate=0;if(!value)return true;
        ActorResourceReference reference;
        if(resolve_actor_resource_reference(*level,ActorResourceReference::Kind::Animation,value,reference)!=ActorInstantiationStatus::Ok||std::uint64_t(scene->base)+value>UINT32_MAX){
            refusal="Base animation reference outside current scene records (value "+std::to_string(value)+")";return false;
        }
        const auto found=std::find_if(scene->animations.begin(),scene->animations.end(),[&](const auto& a){return a.header==value;});
        if(found==scene->animations.end()||!callback_bytes_known(scene->bytes,scene->known_bytes,std::size_t(value)+8,4)){
            refusal="Base animation current relocated header unknown";return false;
        }
        total=callback_read(scene->bytes,std::size_t(value)+8,4);
        if(total!=found->total_frames){refusal="Base animation frame count differs from current load receipt";return false;}
        gate_known=callback_bytes_known(scene->bytes,scene->known_bytes,std::size_t(value)+0x10,4);
        if(gate_known){gate=callback_read(scene->bytes,std::size_t(value)+0x10,4);if(gate!=found->frame_gate){refusal="Base animation vertex stream differs from current load receipt";return false;}}
        encoded=scene->base+value;return true;
    }
    bool current(std::uint32_t& encoded,std::uint32_t& total,bool& gate_known,std::uint32_t& gate){
        if(!owner())return false;
        const auto& region=pools->snapshot().normal;const auto at=std::size_t(slot-region.base)+0x138;
        if(!callback_bytes_known(region.bytes,region.byte_known,at,4)){refusal="Base animation current reference unknown";return false;}
        const auto raw=callback_read(region.bytes,at,4);
        if(!raw)return resource(0,encoded,total,gate_known,gate);
        if(raw<scene->base){refusal="Base animation reference outside owned scene";return false;}
        return resource(raw-scene->base,encoded,total,gate_known,gate);
    }
    static bool transition1ed(void* raw,hp1_native::gameplay::ActorState& actor,std::uint32_t value)noexcept try {
        if(!raw)return false;
        auto& self=*static_cast<QuantumBaseAnimation7D*>(raw);if(!self.owner())return false;
        if(!value)return true; // Original NULL pop does not ensure or read context/clip.
        if(!self.animation_profile||!self.animation_contexts)return false;
        std::uint32_t encoded=0,total=0,gate=0;bool gateKnown=false;
        if(!self.resource(value,encoded,total,gateKnown,gate))return false;
        if(!gateKnown||gate){self.refusal="1ED nonzero/unknown vertex stream requires real22B28 model deformation";return false;}
        const auto& region=self.pools->snapshot().normal;const auto at=std::size_t(self.slot-region.base);
        NativeActorAnimationContextBank next;std::size_t entry=0;
        if(!prepare_native_actor_animation_context(*self.animation_profile,*self.world,*self.pools,*self.animation_contexts,self.runtime,self.slot,next,entry,self.refusal))return false;
        auto& target=next.entries[entry];const auto owner=target.context.owner;
        ActorPreviousBaseAnimationObservation old;old.observed=true;old.owner=owner;
        if(callback_bytes_known(region.bytes,region.byte_known,at+0x138,4)){
            const auto previous=callback_read(region.bytes,at+0x138,4);
            if(!previous){old.reference={ActorAnimationLayerReference::Kind::Null,0,0};}
            else{
                ActorResourceReference reference;
                if(previous<self.scene->base||resolve_actor_resource_reference(*self.level,ActorResourceReference::Kind::Animation,previous-self.scene->base,reference)!=ActorInstantiationStatus::Ok){self.refusal="1ED previous base not a current owned clip";return false;}
                old.reference={ActorAnimationLayerReference::Kind::ArchiveClip,reference.index,reference.dpsx_offset};
            }
        }
        old.frame={callback_bytes_known(region.bytes,region.byte_known,at+0x13c,4),callback_read(region.bytes,at+0x13c,4)};
        old.rate={callback_bytes_known(region.bytes,region.byte_known,at+0x140,2),std::uint16_t(callback_read(region.bytes,at+0x140,2))};
        old.fraction={callback_bytes_known(region.bytes,region.byte_known,at+0x142,2),std::uint16_t(callback_read(region.bytes,at+0x142,2))};
        std::cout<<"ANIMATION_1ED_STAGED actor="<<self.runtime<<" scene="<<self.scene->base<<" cursor="<<actor.cursor<<" old_kind="<<unsigned(old.reference.kind)<<" old_header="<<old.reference.source_header<<" old_frame_known="<<old.frame.known<<" old_frame="<<old.frame.value<<" old_rate_known="<<old.rate.known<<" old_rate="<<old.rate.value<<" old_fraction_known="<<old.fraction.known<<" old_fraction="<<old.fraction.value<<" new="<<encoded<<" flags="<<actor.flags<<"\n";
        ActorAnimationContextCallReceipt call;call.observed=call.admitted=call.context_ensure_observed=true;call.owner=owner;call.kind=ActorAnimationContextCallKind::SecondaryWriter1ED;call.source_address=0x4183c;call.sequence=++next.call_sequence;
        ActorAnimationContextResult result;
        if(capture_actor_previous_base_animation_context(*self.animation_profile,call,{true,owner},old,target.capacity,target.context,result,self.refusal)!=ActorAnimationContextStatus::Applied)return false;
        auto& destination=NativeActorFramePrefixAccess::pools(*self.pools).normal;
        NativeBaseAnimation7DPlan plan{true,encoded,actor.flags|0x30008u};
        // Same four actor base fields as7D; extra flags are mapped VM state.
        NativeBaseAnimation7DPlan basePlan{true,encoded,actor.flags|8u};
        if(!write_native_base_animation7d(basePlan,destination.bytes,destination.byte_known,at,actor))return false;
        actor.flags=plan.flags_after;
        for(unsigned b=0;b<4;++b)destination.byte_known[at+0x144+b]=0;
        *self.animation_contexts=std::move(next);return true;
    }catch(...){return false;}
    static bool bind(void* raw,hp1_native::gameplay::ActorState& actor,std::uint32_t value)noexcept try {
        if(!raw)return false;
        auto& self=*static_cast<QuantumBaseAnimation7D*>(raw);if(!self.owner())return false;
        std::uint32_t encoded=0,total=0,gate=0;bool gateKnown=false;
        if(!self.resource(value,encoded,total,gateKnown,gate))return false;
        NativeBaseAnimation7DPlan plan;if(!plan_native_base_animation7d(*self.profile,encoded,actor.flags,gateKnown,gate,plan,self.refusal))return false;
        auto& region=NativeActorFramePrefixAccess::pools(*self.pools).normal;
        if(!write_native_base_animation7d(plan,region.bytes,region.byte_known,self.slot-region.base,actor)){self.refusal="7D current actor destination unavailable";return false;}
        return true;
    }catch(...){return false;}
    static bool primary_reference140(void*,std::uint32_t&)noexcept;
    // r607: ASL 0x7F (0x3B0A8): the base clip word +138 becomes 0 and 9C loses bit 8 (common writeback publishes the typed flags).
    static bool clear(void* raw,hp1_native::gameplay::ActorState& actor)noexcept try {
        if(!raw)return false;
        auto& self=*static_cast<QuantumBaseAnimation7D*>(raw);if(!self.owner())return false;
        auto& region=NativeActorFramePrefixAccess::pools(*self.pools).normal;
        if(self.slot<region.base||(self.slot-region.base)%364||std::uint64_t(self.slot-region.base)+364>region.bytes.size()||region.byte_known.size()!=region.bytes.size()){self.refusal="7F current actor destination unavailable";return false;}
        const auto at=std::size_t(self.slot-region.base)+0x138;
        for(unsigned b=0;b<4;++b){region.bytes[at+b]=0;region.byte_known[at+b]=1;}
        actor.flags&=~8u;return true;
    }catch(...){return false;}
    static bool current_reference30(void* raw,std::uint32_t& out)noexcept try {
        if(!raw)return false;
        auto& self=*static_cast<QuantumBaseAnimation7D*>(raw);if(!self.owner())return false;
        const auto& region=self.pools->snapshot().normal;
        if(!read_native_base_animation_reference30(*self.profile,region.bytes,region.byte_known,self.slot-region.base,out)){self.refusal="Selector30 current actor138 unknown";return false;}
        return true;
    }catch(...){return false;}
    // r607 item 125: 0x1C selector 31 (table 0x76750[31] = 0x3CB80) on the ROOT [0x78A1C] actor: (*(target+0x138)+8) << 12 = total
    // frames of the target's current base clip. Read-only; the caller authenticates the target's membership. A NULL +138 would make
    // the source read address 8 (not modelled): refused, as the self selector 31.
    bool total_frames_of(std::uint32_t target,std::int32_t& out){
        refusal.clear();
        if(!profile||!profile->ready()||!scene||!level||!pools||!scene->known){refusal="Base animation current canonical actor/scene owner unavailable";return false;}
        if(!source_owner())return false;
        const auto& region=pools->snapshot().normal;
        if(target<region.base||region.stride!=364||(target-region.base)%364||std::uint64_t(target-region.base)+364>region.bytes.size()||region.bytes.size()!=region.byte_known.size()){
            refusal="Base animation target actor unavailable";return false;}
        const auto at=std::size_t(target-region.base)+0x138;
        if(!callback_bytes_known(region.bytes,region.byte_known,at,4)){refusal="Base animation target reference unknown";return false;}
        const auto raw=callback_read(region.bytes,at,4);
        if(!raw){refusal="Selector31 requires actual nonnull base animation";return false;}
        if(raw<scene->base){refusal="Base animation reference outside owned scene";return false;}
        std::uint32_t encoded=0,total=0,gate=0;bool known=false;
        if(!resource(raw-scene->base,encoded,total,known,gate))return false;
        if(!encoded){refusal="Selector31 requires actual nonnull base animation";return false;}
        out=native_base_animation_total_q12(total);return true;
    }
    static bool total_frames(void* raw,std::int32_t& out)noexcept try {
        if(!raw)return false;
        auto& self=*static_cast<QuantumBaseAnimation7D*>(raw);std::uint32_t encoded=0,total=0,gate=0;bool known=false;
        if(!self.current(encoded,total,known,gate))return false;
        if(!encoded){self.refusal="Selector31 requires actual nonnull base animation";return false;}
        out=native_base_animation_total_q12(total);return true;
    }catch(...){return false;}
    // r607 item 101: ASL 0x166 (0x3FDD8): pop V; with a base clip (+138 nonzero) frame = V >> 12 (logical), frame >= clip count -> 0,
    // +13C := frame, +140 (u16 fraction) := 0, 9C |= 8; no deformation call (unlike 0x52). Without a clip only the pop.
    static bool seek166(void* raw,hp1_native::gameplay::ActorState& actor,std::uint32_t value)noexcept try {
        if(!raw)return false;
        auto& self=*static_cast<QuantumBaseAnimation7D*>(raw);std::uint32_t encoded=0,total=0,gate=0;bool known=false;
        if(!self.current(encoded,total,known,gate))return false;
        if(!encoded)return true;
        auto& region=NativeActorFramePrefixAccess::pools(*self.pools).normal;const auto at=std::size_t(self.slot-region.base);
        std::uint32_t frame=value>>12;if(frame>=total)frame=0;
        for(unsigned b=0;b<4;++b){region.bytes[at+0x13c+b]=std::uint8_t(frame>>(8*b));region.byte_known[at+0x13c+b]=1;}
        for(unsigned b=0;b<2;++b){region.bytes[at+0x140+b]=0;region.byte_known[at+0x140+b]=1;}
        actor.flags|=8u;return true;
    }catch(...){return false;}
    static bool seek(void* raw,std::uint32_t value)noexcept try {
        if(!raw)return false;
        auto& self=*static_cast<QuantumBaseAnimation7D*>(raw);std::uint32_t encoded=0,total=0,gate=0;bool known=false;
        if(!self.current(encoded,total,known,gate))return false;
        auto& region=NativeActorFramePrefixAccess::pools(*self.pools).normal;const auto at=std::size_t(self.slot-region.base)+0x13c;
        if(encoded&&!callback_bytes_known(region.bytes,region.byte_known,at,4)){self.refusal="52 current base frame unknown";return false;}
        const auto current=encoded?callback_read(region.bytes,at,4):0;
        NativeBaseAnimationSeekPlan plan;
        if(!plan_native_base_animation_seek52(*self.profile,encoded!=0,current,total,value,known,gate,plan,self.refusal))return false;
        if(plan.writes)for(unsigned b=0;b<4;++b){region.bytes[at+b]=std::uint8_t(plan.frame>>(8*b));region.byte_known[at+b]=1;}
        return true;
    }catch(...){return false;}
};
}
