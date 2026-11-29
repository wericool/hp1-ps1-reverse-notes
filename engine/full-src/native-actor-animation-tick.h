#pragma once
#include "actor-frame-callback-leaves.h"
#include "dpsx_load_prefix.h"
#include "actor_animation_context.h"
#include "native-actor-motion3d.h"
namespace hp1native {
struct NativeAnimationTickEffects {unsigned pose_mask=0;bool yaw_written=false,context_written=false;};
//3534C: same actor and owned context, no host or fabricated guest pointer.
inline bool native_actor_animation_tick(const ActorFrameCallbackProfile& profile,const DpsxLoadPrefixSnapshot& scene,
    std::vector<std::uint8_t>& bytes,std::vector<std::uint8_t>& known,std::size_t actor,
    OwnedActorAnimationContext* context,NativeAnimationTickEffects& out,std::string& error){
    if(!profile.ready()||!scene.known||actor>bytes.size()||364>bytes.size()-actor||bytes.size()!=known.size()){error="Animation tick qualified owner/extent unavailable";return false;}
    auto b=bytes,k=known;OwnedActorAnimationContext c;if(context)c=*context;NativeAnimationTickEffects effects;
    const auto read=[&](unsigned field,unsigned width,std::uint32_t& value){if(!callback_bytes_known(b,k,actor+field,width)){error="Animation tick consumed actor field unknown "+std::to_string(field);return false;}value=callback_read(b,actor+field,width);return true;};
    const auto put=[&](unsigned field,unsigned width,std::uint32_t value){for(unsigned i=0;i<width;++i){b[actor+field+i]=std::uint8_t(value>>(8*i));k[actor+field+i]=1;}};
    const auto source=[&](std::uint32_t pointer,unsigned field,unsigned width,std::uint32_t& value){const auto at=std::uint64_t(pointer)+field;if(pointer<scene.base||at<scene.base||at-scene.base>scene.bytes.size()||!callback_bytes_known(scene.bytes,scene.known_bytes,std::size_t(at-scene.base),width)){error="Animation tick current scene bytes unavailable";return false;}value=callback_read(scene.bytes,std::size_t(at-scene.base),width);return true;};
    const auto typedClip=[&](const ActorAnimationLayerReference& ref,std::uint32_t& pointer){if(ref.kind!=ActorAnimationLayerReference::Kind::ArchiveClip||std::uint64_t(scene.base)+ref.source_header>UINT32_MAX){error="Animation tick context clip unavailable";return false;}pointer=scene.base+ref.source_header;return true;};
    const auto clip=[&](std::uint32_t pointer){if(pointer<scene.base)return false;const auto off=pointer-scene.base;return std::any_of(scene.animations.begin(),scene.animations.end(),[&](const auto& span){return span.header==off;});};
    std::uint32_t flags=0;if(!read(0x9c,4,flags))return false;put(0x114,2,0);
    const auto events=[&](std::uint32_t pointer,std::uint32_t frame){std::uint32_t count=0,table=0;if(!source(pointer,0,4,count))return false;if(!count)return true;if(!source(pointer,4,4,table))return false;
        if(std::uint64_t(table)+4ull*count>std::uint64_t(scene.base)+scene.bytes.size()){error="Animation event list extent unavailable";return false;}
        for(std::uint32_t i=0;i<count;++i){std::uint32_t atFrame=0,mask=0;if(!source(table,4*i,2,atFrame))return false;if(atFrame==frame){if(!source(table,4*i+2,2,mask))return false;const auto before=callback_read(b,actor+0x114,2);put(0x114,2,before|mask);}}
        return true;
    };
    const auto vertex=[&](std::uint32_t pointer){std::uint32_t gate=0;if(!source(pointer,16,4,gate))return false;if(gate){error="Animation frame advance needs real22B28 model deformation";return false;}return true;};
    if(flags&8u){
        std::uint32_t rate=0,fraction=0;if(!read(0x140,2,rate)||!read(0x142,2,fraction))return false;fraction=(fraction+rate)&65535u;put(0x142,2,fraction);
        while(fraction>=4096){fraction=(fraction-4096)&65535u;put(0x142,2,fraction);
            std::uint32_t pointer=0,frame=0;if(!read(0x138,4,pointer)||!read(0x13c,4,frame))return false;
            if(!clip(pointer)){error="Animation tick base is not current parsed clip";return false;}
            bool emit=true;if(flags&0x10000u){if(!context||!c.blend_weight.known){error="Animation base blend weight unknown";return false;}emit=c.blend_weight.value<=2048;}
            if(emit&&!events(pointer,frame))return false;
            std::uint32_t motion=0;if(!source(pointer,12,4,motion))return false;
            if(motion){
                if(std::uint64_t(motion)+8ull*frame+8>UINT32_MAX){error="Animation motion frame address overflow";return false;}const auto at=motion+8*frame;
                std::array<std::int32_t,3> input{};std::array<std::int16_t,9> matrix{};
                for(unsigned i=0;i<3;++i){std::uint32_t word=0;if(!source(at,2*i,2,word))return false;const auto signedHalf=word<32768?std::int32_t(word):std::int32_t(word)-65536;input[i]=signedHalf*4;}
                for(unsigned i=0;i<9;++i){std::uint32_t word=0;if(!read(0x64+2*i,2,word))return false;matrix[i]=word<32768?std::int16_t(word):std::int16_t(int(word)-65536);}
                const auto delta=native_apply_matrix_lv(matrix,input);
                for(unsigned i=0;i<3;++i){std::uint32_t current=0;if(!read(0x34+4*i,4,current))return false;const auto sum=std::uint32_t(delta[i])+2u;const auto shifted=(sum>>2)|((sum&0x80000000u)?0xc0000000u:0u);put(0x34+4*i,4,current+shifted);effects.pose_mask|=1u<<i;}
                std::uint32_t yaw=0,currentYaw=0;if(!source(at,6,2,yaw)||!read(0x28,4,currentYaw))return false;const auto yawBits=yaw<32768?yaw:yaw|0xffff0000u;put(0x28,4,currentYaw+(yawBits<<12));effects.yaw_written=true;
            }
            std::uint32_t total=0;if(!source(pointer,8,4,total))return false;
            if(frame==total-1){flags&=~8u;put(0x9c,4,flags);break;}
            put(0x13c,4,frame+1);if(!vertex(pointer))return false;
        }
    }
    const auto layer=[&](bool secondary){
        const auto flag=secondary?0x10000u:0x4000u;if(!(flags&flag))return true;
        if(!context){error="Animation tick needs actual typed context";return false;}
        auto& rate=secondary?c.secondary_rate:c.primary_rate;auto& fraction=secondary?c.secondary_fraction:c.primary_fraction;auto& frame=secondary?c.secondary_frame:c.primary_frame;const auto& ref=secondary?c.secondary:c.primary;
        if(!rate.known||!fraction.known){error="Animation context rate/fraction unknown secondary="+std::to_string(secondary)+" flags="+std::to_string(flags)+" rate_known="+std::to_string(rate.known)+" rate="+std::to_string(rate.value)+" fraction_known="+std::to_string(fraction.known)+" fraction="+std::to_string(fraction.value)+" clip_kind="+std::to_string(unsigned(ref.kind))+" frame_known="+std::to_string(frame.known)+" frame="+std::to_string(frame.value)+" blend_known="+std::to_string(c.blend_weight.known)+" blend="+std::to_string(c.blend_weight.value);return false;}
        fraction.value=std::uint16_t(unsigned(fraction.value)+rate.value);effects.context_written=true;
        while(fraction.value>=4096){fraction.value=std::uint16_t(fraction.value-4096);
            std::uint32_t pointer=0;if(!typedClip(ref,pointer)||!clip(pointer)||!frame.known){error="Animation context current clip/frame unavailable";return false;}
            if(secondary&&!c.blend_weight.known){error="Animation secondary weight unknown";return false;}
            if((!secondary||c.blend_weight.value>2048)&&!events(pointer,frame.value))return false;
            std::uint32_t total=0;if(!source(pointer,8,4,total))return false;
            if(frame.value==total-1){if(!secondary||!(flags&0x20000u)){flags&=~flag;put(0x9c,4,flags);}break;}
            ++frame.value;if(!vertex(pointer))return false;
        }
        if(secondary&&(flags&0x20000u)){
            if(!c.blend_weight.known){error="Animation blend fade weight unknown";return false;}
            c.blend_weight.value-=1024;
            if(!c.blend_weight.value){flags&=0xfffcffffu;put(0x9c,4,flags);}
        }
        return true;
    };
    if(!layer(false)||!layer(true))return false;
    bytes=std::move(b);known=std::move(k);if(context)*context=std::move(c);out=effects;error.clear();return true;
}
}
