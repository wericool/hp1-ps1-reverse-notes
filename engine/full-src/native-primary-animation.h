#pragma once
#include "native-base-animation.h"
namespace hp1native {
// Metadata-only adapter for the existing context reader's asset-identity
// contract. All spans/raw headers come from this map's own DPSX; a nonnull
// result is separately checked against the current relocated loader receipt. Not a sampled/render ActorArchive.
inline bool prepare_primary_animation_identity(const CastleHubLevelRecords& level,
    const DpsxLoadPrefixSnapshot& scene,ActorArchive& out,std::string& error){
    const auto fail=[&](const char* message){error=message;return false;};
    if(!scene.known||!same_native_scene_image(scene.original_bytes,level.dpsx)||
       std::uint64_t(level.dpsx_file_offset)+level.dpsx.size()>level.source_bytes)return fail("Primary identity current scene/source differs");
    ActorArchive next;next.source=level.source;next.dpsx={level.dpsx_file_offset,std::uint32_t(level.dpsx.size())};
    for(std::size_t i=0;i<level.animations.size();++i){
        const auto& a=level.animations[i];
        if(a.entire.size<48||a.entire.offset>level.dpsx.size()||a.entire.size>level.dpsx.size()-a.entire.offset||
           !std::equal(a.raw_header.begin(),a.raw_header.end(),level.dpsx.begin()+a.entire.offset))return fail("Primary identity animation span/order/header differs");
        ActorAnimation clip;clip.source={level.dpsx_file_offset+a.entire.offset,a.entire.size};
        for(unsigned j=0;j<12;++j)clip.raw_header[j]=callback_read(level.dpsx,a.entire.offset+4*j,4);
        clip.total_frames=a.total_frames;clip.stored_frames=a.stored_frames;clip.group_count=a.vertex_groups;clip.matrix_format=!a.quaternion_frames;
        next.animations.push_back(std::move(clip));
    }
    out=std::move(next);error.clear();return true;
}
// An opaque, already-bound clip reference does not read mutable pose/header
// bytes. Unknown unused payload must not turn a valid reference into NULL/refusal.
inline bool project_native_primary_reference(const DpsxLoadPrefixSnapshot& scene,
    const ActorAnimationLayerReference& reference,std::uint32_t& out,std::string& error){
    std::uint32_t value=0;
    if(!scene.known||!scene.base){error="Primary scene identity unavailable";return false;}
    if(reference.kind==ActorAnimationLayerReference::Kind::ArchiveClip){
        if(std::count_if(scene.animations.begin(),scene.animations.end(),[&](const auto& clip){return clip.header==reference.source_header;})!=1||
           std::uint64_t(scene.base)+reference.source_header>UINT32_MAX){error="Primary current relocated clip unavailable";return false;}
        value=scene.base+reference.source_header;
    }else if(reference.kind!=ActorAnimationLayerReference::Kind::Null||reference.archive_clip||reference.source_header){error="Primary reference unknown or malformed";return false;}
    out=value;error.clear();return true;
}
inline bool read_native_primary_animation140(const ActorAnimationContextProfile& profile,
    const NativeLocalReferenceWorld& world,OwnedActorPoolBootstrap& pools,
    NativeActorAnimationContextBank& bank,const ActorArchive& identity,
    const DpsxLoadPrefixSnapshot& scene,std::uint32_t runtime,std::uint32_t slot,
    std::uint32_t& raw,std::string& error){
    NativeActorAnimationContextBank next;std::size_t entry=0;
    if(!prepare_native_actor_animation_context(profile,world,pools,bank,runtime,slot,next,entry,error))return false;
    auto& item=next.entries[entry];const ActorAnimationContextOwner owner{std::int32_t(runtime),item.lease.allocation_sequence};
    ActorAnimationContextCallReceipt call;call.observed=call.admitted=call.context_ensure_observed=true;call.owner=owner;
    call.kind=ActorAnimationContextCallKind::ReadPrimary8C;call.source_address=0x3d74c;call.sequence=++next.call_sequence;
    ActorAnimationLayerReference reference;ActorAnimationContextResult result;
    const auto status=read_actor_primary_animation_context(profile,call,{true,owner},identity,item.capacity,item.context,reference,result,error);
    if(status!=ActorAnimationContextStatus::Applied&&status!=ActorAnimationContextStatus::Retained)return false;
    std::uint32_t value=0;
    if(!project_native_primary_reference(scene,reference,value,error))return false;
    bank=std::move(next);auto& region=NativeActorFramePrefixAccess::pools(pools).normal;
    const auto at=std::size_t(slot-region.base)+0x144;
    for(unsigned i=0;i<4;++i)region.byte_known[at+i]=0;
    raw=value;error.clear();return true;
}
struct QuantumPrimaryAnimation140 {
    const ActorAnimationContextProfile* profile;const NativeLocalReferenceWorld* world;
    OwnedActorPoolBootstrap* pools;NativeActorAnimationContextBank* bank;
    const CastleHubLevelRecords* level;const DpsxLoadPrefixSnapshot* scene;
    std::uint32_t runtime,slot;unsigned applied=0;std::string refusal;
    static bool read(void* user,std::uint32_t& raw){
        if(!user)return false;
        auto& s=*static_cast<QuantumPrimaryAnimation140*>(user);
        if(!s.profile||!s.world||!s.pools||!s.bank||!s.level||!s.scene)return false;
        try{ActorArchive identity;
            if(!prepare_primary_animation_identity(*s.level,*s.scene,identity,s.refusal)||
               !read_native_primary_animation140(*s.profile,*s.world,*s.pools,*s.bank,identity,*s.scene,s.runtime,s.slot,raw,s.refusal))return false;
            ++s.applied;return true;
        }catch(const std::exception& e){s.refusal=e.what();return false;}
    }
};
inline bool QuantumBaseAnimation7D::primary_reference140(void* raw,std::uint32_t& out)noexcept try {
    if(!raw)return false;
    auto& s=*static_cast<QuantumBaseAnimation7D*>(raw);
    if(!s.owner()||!s.animation_profile||!s.animation_contexts)return false;
    QuantumPrimaryAnimation140 reader{s.animation_profile,s.world,s.pools,s.animation_contexts,s.level,s.scene,s.runtime,s.slot,0,{}};
    if(!QuantumPrimaryAnimation140::read(&reader,out)){s.refusal=reader.refusal;return false;}
    std::cout<<"ANIMATION_PRIMARY staged=1 record="<<s.runtime<<" raw="<<out<<"\n";
    return true;
}catch(...){return false;}

}
