#pragma once
#include "actor-frame-callback-leaves.h"
#include "actor_animation_context.h"
#include "dpsx_load_prefix.h"
#include "level_records.h"
#include <cstring>
namespace hp1native {
struct NativeC5Keys {std::uint32_t first=0,second=0,weight=0,groups=0;};
inline std::int32_t native_c5_signed_half(std::uint32_t bits){
    return (bits&65535u)<32768u?std::int32_t(bits&65535u):std::int32_t(bits&65535u)-65536;
}
inline bool native_c5_source_read(const DpsxLoadPrefixSnapshot& scene,std::uint64_t coordinate,unsigned width,std::uint32_t& out){
    if(coordinate<scene.base||coordinate>UINT32_MAX||!callback_bytes_known(scene.bytes,scene.known_bytes,std::size_t(coordinate-scene.base),width))return false;
    out=callback_read(scene.bytes,std::size_t(coordinate-scene.base),width);return true;
}
// Actual538D8/53750 selection, bound to current loader key pointers and the
// current map's own metadata. Supplemental5396C does NOT read a frame cache.
inline bool select_native_c5_keys(const DpsxLoadPrefixSnapshot& scene,const CastleHubLevelRecords& level,
    std::uint32_t header,std::uint32_t frame,bool baseCache,NativeC5Keys& out,std::string& error){
    const auto fail=[&](const char* why){error=why;return false;};
    const auto found=std::find_if(level.animations.begin(),level.animations.end(),[&](const auto& c){return c.entire.offset==header;});
    if(found==level.animations.end()||!found->quaternion_frames||!found->stored_frames||!found->vertex_groups||frame>=found->total_frames){error="C5 current compressed clip/frame unavailable header="+std::to_string(header)+" frame="+std::to_string(frame)+(found==level.animations.end()?std::string(" clip=none"):" qf="+std::to_string(found->quaternion_frames)+" sf="+std::to_string(found->stored_frames)+" vg="+std::to_string(found->vertex_groups)+" total="+std::to_string(found->total_frames));return false;}
    const std::uint64_t raw=std::uint64_t(scene.base)+header,expectedKeys=std::uint64_t(scene.base)+found->stored_frame_info.offset;
    std::uint32_t keyTable=0,count=0,groups=0;
    if(expectedKeys>UINT32_MAX||!native_c5_source_read(scene,raw+36,4,keyTable)||keyTable!=expectedKeys||
       !native_c5_source_read(scene,raw+32,4,count)||count!=found->stored_frames||
       !native_c5_source_read(scene,raw+24,4,groups)||groups!=found->vertex_groups)return fail("C5 loader key table binding differs");
    if(baseCache){
        const auto expectedFrames=std::uint64_t(scene.base)+found->frame_info.offset;
        std::uint32_t table=0,pose=0;
        if(expectedFrames>UINT32_MAX||!native_c5_source_read(scene,raw+28,4,table)||table!=expectedFrames||
           !native_c5_source_read(scene,std::uint64_t(table)+4ull*frame,4,pose))return fail("C5 loader frame table binding differs");
        if(pose)return fail("C5 direct cached pose not recovered");
    }
    NativeC5Keys next;next.groups=groups;std::uint32_t firstTime=0,secondTime=0,lastTime=0;
    for(unsigned key=0;key<count;++key){
        std::uint32_t pointer=0,time=0;
        const auto expected=std::uint64_t(scene.base)+found->poses.offset+std::uint64_t(key)*groups*16;
        if(expected>UINT32_MAX||!native_c5_source_read(scene,std::uint64_t(keyTable)+4ull*key,4,pointer)||pointer!=expected||
           !native_c5_source_read(scene,std::uint64_t(pointer)+14,2,time)||time>=found->total_frames||(key&&time<=lastTime))return fail("C5 stored-key source order/binding unavailable");
        lastTime=time;
        if(time<=frame){next.first=pointer;firstTime=time;next.second=0;}else if(next.first&&!next.second){next.second=pointer;secondTime=time;}
    }
    if(!next.first)return fail("C5 frame precedes initial key");
    next.weight=next.second?((frame-firstTime)*4096u)/(secondTime-firstTime):0u;
    out=next;return true;
}
//537A0: signed-half operands/weight, arithmetic right shift, then SH narrowing.
//A zero weight makes the second operand mathematically irrelevant even when
//the source routine performs its low-RAM read with a NULL second key pointer.
inline std::int32_t native_c5_lerp_half(std::int32_t first,std::int32_t second,std::int32_t weight){
    const auto product=std::int64_t(second-first)*weight;
    const auto delta=product>=0?product/4096:-((-product+4095)/4096);
    return native_c5_signed_half(std::uint16_t(std::int64_t(first)+delta));
}
inline bool sample_native_c5_keys(const DpsxLoadPrefixSnapshot& scene,const NativeC5Keys& keys,
    std::uint32_t group,std::array<std::int32_t,3>& out,std::string& error){
    if(group>=keys.groups){error="C5 compressed group outside current clip";return false;}
    std::array<std::int32_t,3> next{};
    for(unsigned axis=0;axis<3;++axis){
        std::uint32_t a=0,b=0;
        if(!native_c5_source_read(scene,std::uint64_t(keys.first)+std::uint64_t(group)*16+8+2*axis,2,a)||
           (keys.weight&&!native_c5_source_read(scene,std::uint64_t(keys.second)+std::uint64_t(group)*16+8+2*axis,2,b))){error="C5 consumed key translation unknown";return false;}
        const auto first=native_c5_signed_half(a);
        next[axis]=keys.weight?native_c5_lerp_half(first,native_c5_signed_half(b),native_c5_signed_half(keys.weight)):first;
    }
    out=next;return true;
}
inline bool select_native_c5_layer(const DpsxLoadPrefixSnapshot& scene,const CastleHubLevelRecords& level,
    const ActorAnimationLayerReference& ref,const ActorAnimationContextField<std::uint32_t>& frame,
    NativeC5Keys& out,std::string& error){
    if(ref.kind!=ActorAnimationLayerReference::Kind::ArchiveClip||ref.archive_clip>=level.animations.size()||
       level.animations[ref.archive_clip].entire.offset!=ref.source_header||!frame.known){error="C5 consumed layer reference/frame unavailable";return false;}
    return select_native_c5_keys(scene,level,ref.source_header,frame.value,false,out,error);
}
//5396C translations: primary is ROOT-relative replacement on a mask hit and
//returns before secondary. Otherwise secondary mixes GROUP ZERO, not group.
inline bool sample_native_c5_compressed(const DpsxLoadPrefixSnapshot& scene,const CastleHubLevelRecords& level,
    std::uint32_t base,std::uint32_t frame,std::uint32_t group,const OwnedActorAnimationContext* context,
    std::array<std::int32_t,3>& out,std::string& error){
    NativeC5Keys keys;
    if(!select_native_c5_keys(scene,level,base,frame,true,keys,error))return false;
    if(context&&context->primary.kind!=ActorAnimationLayerReference::Kind::Null){
        if(context->primary.kind==ActorAnimationLayerReference::Kind::Unknown||!context->source_word_0c.known){error="C5 primary pointer/mask unknown";return false;}
        if(context->source_word_0c.value&(1u<<(group&31))){
            NativeC5Keys primary;std::array<std::int32_t,3> root{},primaryRoot{},requested{};
            if(!sample_native_c5_keys(scene,keys,0,root,error)||!select_native_c5_layer(scene,level,context->primary,context->primary_frame,primary,error)||
               !sample_native_c5_keys(scene,primary,0,primaryRoot,error)||!sample_native_c5_keys(scene,primary,group,requested,error))return false;
            for(unsigned axis=0;axis<3;++axis)root[axis]=root[axis]-primaryRoot[axis]+requested[axis]; // source SW, no signed-half narrowing
            out=root;return true;
        }
    }
    std::array<std::int32_t,3> next{};
    if(!sample_native_c5_keys(scene,keys,group,next,error))return false;
    if(context&&context->secondary.kind!=ActorAnimationLayerReference::Kind::Null){
        if(context->secondary.kind==ActorAnimationLayerReference::Kind::Unknown||!context->blend_weight.known){error="C5 secondary pointer/blend unknown";return false;}
        const auto blend=context->blend_weight.value;
        if(blend&&blend<4096){
            NativeC5Keys secondary;std::array<std::int32_t,3> other{};
            if(!select_native_c5_layer(scene,level,context->secondary,context->secondary_frame,secondary,error)||!sample_native_c5_keys(scene,secondary,0,other,error))return false;
            for(unsigned axis=0;axis<3;++axis)next[axis]=native_c5_lerp_half(next[axis],other[axis],native_c5_signed_half(blend));
        }
    }
    out=next;return true;
}
}
