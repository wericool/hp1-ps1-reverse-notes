#pragma once
#include "native-primary-animation.h"
namespace hp1native {
struct QuantumSecondaryAnimation {
    QuantumBaseAnimation7D* base=nullptr;
    std::string refusal;
    bool prepare(NativeActorAnimationContextBank& next,std::size_t& entry,ActorArchive& identity,bool assets){
        refusal.clear();
        if(!base||!base->owner()||!base->animation_profile||!base->animation_contexts){refusal="Secondary current actor/context owner unavailable";return false;}
        if(assets&&!prepare_primary_animation_identity(*base->level,*base->scene,identity,refusal))return false;
        return prepare_native_actor_animation_context(*base->animation_profile,*base->world,*base->pools,
            *base->animation_contexts,base->runtime,base->slot,next,entry,refusal);
    }
    ActorAnimationContextCallReceipt call(NativeActorAnimationContextBank& next,std::size_t entry,ActorAnimationContextCallKind kind,std::uint32_t pc){
        ActorAnimationContextCallReceipt c;c.observed=c.admitted=c.context_ensure_observed=true;
        c.owner=next.entries[entry].context.owner;c.kind=kind;c.source_address=pc;c.sequence=++next.call_sequence;return c;
    }
    void publish(NativeActorAnimationContextBank& next){
        *base->animation_contexts=std::move(next);
        auto& region=NativeActorFramePrefixAccess::pools(*base->pools).normal;
        const auto at=std::size_t(base->slot-region.base)+0x144;
        for(unsigned b=0;b<4;++b)region.byte_known[at+b]=0;
    }
    bool current_clip(const ActorAnimationLayerReference& ref,std::uint32_t& count,bool& gateKnown,std::uint32_t& gate){
        std::uint32_t encoded=0;
        return base->resource(ref.source_header,encoded,count,gateKnown,gate);
    }
    static bool start(void* user,hp1_native::gameplay::ActorState& actor,std::uint32_t value)noexcept try {
        if(!user)return false;
        auto& self=*static_cast<QuantumSecondaryAnimation*>(user);
        NativeActorAnimationContextBank next;std::size_t entry=0;ActorArchive identity;
        if(!self.prepare(next,entry,identity,true))return false;
        std::uint32_t encoded=0,count=0,gate=0;bool gateKnown=false;ActorResourceReference resolved;
        if(resolve_actor_resource_reference(*self.base->level,ActorResourceReference::Kind::Animation,value,resolved)!=ActorInstantiationStatus::Ok||
           !self.base->resource(value,encoded,count,gateKnown,gate)){self.refusal="1D5 current scene clip unavailable";return false;}
        if(!gateKnown||gate){self.refusal="1D5 vertex path requires actual22B28 deformation";return false;}
        const ActorAnimationLayerReference reference{ActorAnimationLayerReference::Kind::ArchiveClip,resolved.index,resolved.dpsx_offset};
        const auto c=self.call(next,entry,ActorAnimationContextCallKind::SecondaryWriter1D5,0x41540);
        auto& item=next.entries[entry];auto flags=actor.flags;ActorAnimationContextResult result;
        if(start_actor_secondary_animation_context(*self.base->animation_profile,c,{true,c.owner},identity,reference,
            {true,c.owner,flags},item.capacity,item.context,flags,result,self.refusal)!=ActorAnimationContextStatus::Applied)return false;
        self.publish(next);actor.flags=flags;return true;
    }catch(...){return false;}
    // r607: ASL 0x1CE (0x4117C), the primary-layer twin of start().
    static bool start_primary(void* user,hp1_native::gameplay::ActorState& actor,std::uint32_t value)noexcept try {
        if(!user)return false;
        auto& self=*static_cast<QuantumSecondaryAnimation*>(user);
        NativeActorAnimationContextBank next;std::size_t entry=0;ActorArchive identity;
        if(!self.prepare(next,entry,identity,true))return false;
        std::uint32_t encoded=0,count=0,gate=0;bool gateKnown=false;ActorResourceReference resolved;
        if(resolve_actor_resource_reference(*self.base->level,ActorResourceReference::Kind::Animation,value,resolved)!=ActorInstantiationStatus::Ok||
           !self.base->resource(value,encoded,count,gateKnown,gate)){self.refusal="1CE current scene clip unavailable";return false;}
        if(!gateKnown||gate){self.refusal="1CE vertex path requires actual22B28 deformation";return false;}
        const ActorAnimationLayerReference reference{ActorAnimationLayerReference::Kind::ArchiveClip,resolved.index,resolved.dpsx_offset};
        const auto c=self.call(next,entry,ActorAnimationContextCallKind::PrimaryWriter1CE,0x4117C);
        auto& item=next.entries[entry];auto flags=actor.flags;ActorAnimationContextResult result;
        if(start_actor_primary_animation_context(*self.base->animation_profile,c,{true,c.owner},identity,reference,
            {true,c.owner,flags},item.capacity,item.context,flags,result,self.refusal)!=ActorAnimationContextStatus::Applied)return false;
        self.publish(next);actor.flags=flags;return true;
    }catch(...){return false;}
    static bool seek(void* user,std::uint32_t value)noexcept try {
        if(!user)return false;
        auto& self=*static_cast<QuantumSecondaryAnimation*>(user);
        NativeActorAnimationContextBank next;std::size_t entry=0;ActorArchive identity;
        if(!self.prepare(next,entry,identity,true))return false;
        auto& item=next.entries[entry];const auto& context=item.context;
        if(context.allocation==ActorAnimationContextAllocation::OwnedPresent&&context.secondary.kind==ActorAnimationLayerReference::Kind::ArchiveClip){
            std::uint32_t count=0,gate=0;bool gateKnown=false;
            if(!self.current_clip(context.secondary,count,gateKnown,gate)){self.refusal="1D6 live secondary header unavailable";return false;}
            if(count&&count<=0x7fffffffu&&context.secondary_frame.known&&context.secondary_frame.value<count&&
               context.secondary_frame.value!=std::min(value>>12,count-1)&&(!gateKnown||gate)){
                self.refusal="1D6 vertex advance requires actual22B28 deformation";return false;
            }
        }
        const auto c=self.call(next,entry,ActorAnimationContextCallKind::SecondarySeek1D6,0x415F0);ActorAnimationContextResult result;
        if(seek_actor_secondary_animation_context(*self.base->animation_profile,c,{true,c.owner},identity,value,item.capacity,item.context,result,self.refusal)!=ActorAnimationContextStatus::Applied)return false;
        self.publish(next);return true;
    }catch(...){return false;}
    static bool rate(void* user,std::uint32_t value)noexcept try {
        if(!user)return false;
        auto& self=*static_cast<QuantumSecondaryAnimation*>(user);
        NativeActorAnimationContextBank next;std::size_t entry=0;ActorArchive unused;
        if(!self.prepare(next,entry,unused,false))return false;
        const auto c=self.call(next,entry,ActorAnimationContextCallKind::SecondaryRate1D9,0x41754);
        auto& item=next.entries[entry];ActorAnimationContextResult result;
        if(set_actor_secondary_animation_rate(*self.base->animation_profile,c,{true,c.owner},value,item.capacity,item.context,result,self.refusal)!=ActorAnimationContextStatus::Applied)return false;
        self.publish(next);return true;
    }catch(...){return false;}
    // r607: ASL 0x1D2 (0x41388), the primary-layer twin of rate().
    static bool rate_primary(void* user,std::uint32_t value)noexcept try {
        if(!user)return false;
        auto& self=*static_cast<QuantumSecondaryAnimation*>(user);
        NativeActorAnimationContextBank next;std::size_t entry=0;ActorArchive unused;
        if(!self.prepare(next,entry,unused,false))return false;
        const auto c=self.call(next,entry,ActorAnimationContextCallKind::PrimaryRate1D2,0x41388);
        auto& item=next.entries[entry];ActorAnimationContextResult result;
        if(set_actor_primary_animation_rate(*self.base->animation_profile,c,{true,c.owner},value,item.capacity,item.context,result,self.refusal)!=ActorAnimationContextStatus::Applied)return false;
        self.publish(next);return true;
    }catch(...){return false;}
    static bool total(void* user,std::int32_t& value)noexcept try {
        if(!user)return false;
        auto& self=*static_cast<QuantumSecondaryAnimation*>(user);
        NativeActorAnimationContextBank next;std::size_t entry=0;ActorArchive identity;
        if(!self.prepare(next,entry,identity,true))return false;
        auto& item=next.entries[entry];
        if(item.context.allocation==ActorAnimationContextAllocation::OwnedPresent&&item.context.secondary.kind==ActorAnimationLayerReference::Kind::ArchiveClip){
            std::uint32_t count=0,gate=0;bool gateKnown=false;
            if(!self.current_clip(item.context.secondary,count,gateKnown,gate)){self.refusal="145 live secondary header unavailable";return false;}
        }
        const auto c=self.call(next,entry,ActorAnimationContextCallKind::ReadSecondaryTotal145,0x3D7E4);ActorAnimationContextResult result;
        std::int32_t out=0;
        if(read_actor_secondary_animation_total(*self.base->animation_profile,c,{true,c.owner},identity,item.capacity,item.context,out,result,self.refusal)!=ActorAnimationContextStatus::Applied)return false;
        self.publish(next);value=out;return true;
    }catch(...){return false;}
    static bool write_blend(void* user,std::uint32_t value)noexcept try {
        if(!user)return false;
        auto& self=*static_cast<QuantumSecondaryAnimation*>(user);
        NativeActorAnimationContextBank next;std::size_t entry=0;ActorArchive unused;
        if(!self.prepare(next,entry,unused,false))return false;
        const auto c=self.call(next,entry,ActorAnimationContextCallKind::WriteSecondaryBlend146,0x3C7C8);
        auto& item=next.entries[entry];ActorAnimationContextResult result;
        if(write_actor_secondary_animation_blend(*self.base->animation_profile,c,{true,c.owner},value,item.capacity,item.context,result,self.refusal)!=ActorAnimationContextStatus::Applied)return false;
        self.publish(next);return true;
    }catch(...){return false;}
    static bool read_blend(void* user,std::int32_t& value)noexcept try {
        if(!user)return false;
        auto& self=*static_cast<QuantumSecondaryAnimation*>(user);
        NativeActorAnimationContextBank next;std::size_t entry=0;ActorArchive unused;
        if(!self.prepare(next,entry,unused,false))return false;
        const auto c=self.call(next,entry,ActorAnimationContextCallKind::ReadSecondaryBlend146,0x3D80C);
        auto& item=next.entries[entry];ActorAnimationContextResult result;std::int32_t out=0;
        if(read_actor_secondary_animation_blend(*self.base->animation_profile,c,{true,c.owner},item.capacity,item.context,out,result,self.refusal)!=ActorAnimationContextStatus::Applied)return false;
        self.publish(next);value=out;return true;
    }catch(...){return false;}
};
}
