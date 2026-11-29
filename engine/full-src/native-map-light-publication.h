#pragma once
#include "native-map-light-frame.h"
#include "native-actor-light-boot.h"

namespace hp1native {
struct NativeMapLightPublication {
    DpsxLoadPrefixSnapshot scene;
    DpsxTailPoolSnapshot pool;
    NativeMapLightFramePlan frame;
    NativeActorLightTable lights{};
};
// Original1DFFC->1E368, then1E004->1E0B4. Prepare on copies so a late
// unknown read/overflow never publishes part of the undo journal or colours.
inline bool stage_native_map_light_publication(const DpsxLoadPrefixSnapshot& scene,
    const DpsxTailPoolSnapshot& pool,std::uint32_t count,const NativeActorLightTable& lights,
    const NativeCellBuffer& records,std::uint32_t candidates,std::uint32_t frame_word,
    const NativeDistance12CProfile& sqrt,const SourceCameraTables& tables,
    NativeMapLightPublication& out,std::string& error){
    try{
        NativeMapLightPublication next;
        if(!prepare_native_map_light_frame(scene,pool,count,lights,records,candidates,frame_word,sqrt,tables,next.frame,error))return false;
        next.scene=scene;next.pool=pool;next.lights=next.frame.lights;
        const auto store=[&](std::uint32_t address,std::uint32_t value,unsigned width){
            if(width!=1&&width!=4)throw std::runtime_error("Map light publication store width differs");
            auto write=[&](std::uint32_t base,auto& bytes,auto& known){
                if(bytes.size()!=known.size()||address<base||std::uint64_t(address-base)+width>bytes.size())return false;
                for(unsigned j=0;j<width;++j){bytes[address-base+j]=std::uint8_t(value>>(8*j));known[address-base+j]=1;}return true;};
            if(write(next.scene.base,next.scene.bytes,next.scene.known_bytes)||write(next.pool.coordinate,next.pool.bytes,next.pool.known_bytes))return;
            // These are owned scalar words represented by frame.count/lights.
            if(address==0x7ba40&&width==4)return;
            for(unsigned i=0;i<4;++i)if(address==0x7c6f4+i*36+24&&width==4&&value==0)return;
            throw std::runtime_error("Map light publication escaped same scene/tail/scalars");
        };
        for(const auto& write:next.frame.writes)store(write.address,write.value,write.width);
        clear_native_actor_lights(next.lights); // actual1E004, before map/model draws
        out=std::move(next);error.clear();return true;
    }catch(const std::exception& e){error=e.what();return false;}
}
struct NativeMapLightRuntimeState {
    bool initialized=false;
    std::uint64_t process=0,generation=0,boot_sequence=0,sequence=0,frames=0,total_lit=0;
    std::uint32_t count=0;
};
inline NativeMapLightRuntimeState begin_native_map_light_runtime(const NativeActorLightBootSnapshot& boot){
    NativeMapLightRuntimeState next;next.initialized=boot.initialized;next.process=boot.process;next.generation=boot.generation;
    next.sequence=next.boot_sequence=boot.sequence;next.count=boot.count_7ba40;return next;
}
}
