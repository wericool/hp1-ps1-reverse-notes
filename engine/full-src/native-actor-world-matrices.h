#pragma once
#include "native-post-actor-pairs.h"
#include "player_pose.h"
#include "native-model-light.h"
#include <cstring>
namespace hp1native {
// 364E8 normal-list matrix/previous-pose update. Moved model region
// classification (36FA4/34D24) requires its own source-qualified service.
inline bool native_actor_world_matrices(const NativeActorCameraBindProfile& profile,
    const PlayerPoseTables& tables,const NativeActorUpdateOrder& order,
    ActorPoolBootstrapSnapshot& pools,std::string& error,const DpsxLoadPrefixSnapshot* scene=nullptr,bool frontEndScene=false){
    const auto refuse=[&](const char* why){error=why;return false;};
    if(!profile.ready()||!pools.known||!order.known||order.generation!=pools.generation||
       order.map_identity!=pools.map_identity||order.world_revision<pools.last_sequence||
       pools.normal.stride!=364||pools.normal.bytes.size()!=std::uint64_t(pools.normal.count)*364||
       pools.normal.byte_known.size()!=pools.normal.bytes.size()||order.normal.size()+order.hosted.size()!=pools.normal_used||
       pools.shared_words[10][0]!=0x78a34||pools.shared_words[10][1]!=(order.normal.empty()?0:order.normal.front().slot)){
        return refuse("Matrix current normal owner/order unavailable");
    }
    auto next=pools;auto& r=next.normal;NativeModelLightView lightView;bool lightViewReady=false;
    const auto put=[&](std::size_t at,unsigned size,std::uint32_t value){
        for(unsigned b=0;b<size;++b){r.bytes[at+b]=std::uint8_t(value>>(8*b));r.byte_known[at+b]=1;}
    };
    for(std::size_t i=0;i<order.normal.size();++i){
        const auto& member=order.normal[i];
        if(member.slot<r.base||(member.slot-r.base)%364||std::uint64_t(member.slot-r.base)+364>r.bytes.size()){
            return refuse("Matrix member extent unavailable");
        }
        const auto at=std::size_t(member.slot-r.base);
        if(!callback_bytes_known(r.bytes,r.byte_known,at+12,4)||callback_read(r.bytes,at+12,4)!=(i+1<order.normal.size()?order.normal[i+1].slot:0)||
           !callback_bytes_known(r.bytes,r.byte_known,at+0xa0,4)||callback_read(r.bytes,at+0xa0,4)!=member.flags_a0){
            return refuse("Matrix source links/flags differ from admitted order");
        }
        const auto flags=member.flags_a0;
        if((flags&0x18000u)==0x18000u||(flags&0x880u)==0x880u){continue;}
        if(!callback_bytes_known(r.bytes,r.byte_known,at+0x24,12)||
           !callback_bytes_known(r.bytes,r.byte_known,at+0xd0,6)||
           !callback_bytes_known(r.bytes,r.byte_known,at+0xc8,4)){
            return refuse("Matrix consumed angles/scales/model unknown");
        }
        LevelSourcePose pose;
        for(unsigned axis=0;axis<3;++axis){pose.rotation[axis]=std::uint16_t(callback_read(r.bytes,at+0x24+4*axis,4)>>12);}
        SourceActorMatrix matrix;
        if(!prepare_player_world_matrix(pose,tables,matrix,error)){return false;}
        std::array<std::uint16_t,3> scales{};
        for(unsigned axis=0;axis<3;++axis){scales[axis]=std::uint16_t(callback_read(r.bytes,at+0xd0+2*axis,2));}
        const bool unity=std::uint16_t(scales[0]|scales[1]|scales[2])==4096;
        for(unsigned row=0;row<3;++row){for(unsigned column=0;column<3;++column){
            const auto index=3*row+column;std::int32_t value=matrix.rotation[index];
            if(!unity){
                std::int16_t scale;std::memcpy(&scale,&scales[column],2);
                const auto product=std::int64_t(value)*scale;
                const auto shifted=product>=0?product/4096:-((-product+4095)/4096);
                value=std::int32_t(std::max<std::int64_t>(-32768,std::min<std::int64_t>(32767,shifted)));
            }
            put(at+0x64+2*index,2,std::uint16_t(value));
        }}
        // Final SWC2 IR3 at matrix+16 writes the last half AND sign padding.
        if(!unity){const auto last=callback_read(r.bytes,at+0x74,2);put(at+0x76,2,(last&0x8000u)?0xffffu:0u);}
        if(callback_read(r.bytes,at+0xc8,4)){
            // Original compares X, Y, Z in order, stopping on first mismatch.
            for(unsigned axis=0;axis<3;++axis){
                if(!callback_bytes_known(r.bytes,r.byte_known,at+0x34+4*axis,4)||
                   !callback_bytes_known(r.bytes,r.byte_known,at+0x54+4*axis,4)){
                    return refuse("Model matrix movement comparison unknown");
                }
                if(callback_read(r.bytes,at+0x34+4*axis,4)!=callback_read(r.bytes,at+0x54+4*axis,4)){
                    if(!scene){return refuse("Moved model needs original36FA4/34D24 region service");}
                    if(scene->heap_generation!=pools.generation){return refuse("Moved model scene generation differs");}
                    if(!lightViewReady){if(!prepare_native_model_lights(*scene,lightView,error))return false;lightViewReady=true;}
                    if(!callback_bytes_known(r.bytes,r.byte_known,at+0x34,12)||!callback_bytes_known(r.bytes,r.byte_known,at+0x156,2)){return refuse("Moved model pose/light indices unknown");}
                    std::array<std::int32_t,3> position{};
                    for(unsigned component=0;component<3;++component){const auto value=callback_read(r.bytes,at+0x34+4*component,4);std::memcpy(&position[component],&value,4);}
                    NativeModelLightSelection selection;
                    if(!select_native_model_lights(lightView,position,{{r.bytes[at+0x156],r.bytes[at+0x157]}},selection,error,frontEndScene))return false;
                    for(unsigned component=0;component<3;++component)put(at+0x78+4*component,4,std::uint32_t(position[component]));
                    for(unsigned index=0;index<2;++index)if(selection.writes&(1u<<index))put(at+0x156+index,1,selection.indices[index]);
                    break; //Original calls moved-model processing once, then copies previous pose.
                }
            }
        }
        // Preserve both opaque fourth words and uncertainty; no zero filling.
        for(unsigned b=0;b<32;++b){r.bytes[at+0x44+b]=r.bytes[at+0x24+b];r.byte_known[at+0x44+b]=r.byte_known[at+0x24+b];}
    }
    pools=std::move(next);error.clear();return true;
}
}
