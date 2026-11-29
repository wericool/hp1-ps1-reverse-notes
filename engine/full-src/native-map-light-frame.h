#pragma once
#include "native-map-light-undo.h"
#include "native-distance12c.h"
#include "native-cell-visibility.h"
#include <unordered_map>
namespace hp1native {
struct NativeMapLightFrameWrite {std::uint32_t address=0,value=0;unsigned width=4;};
struct NativeMapLightFramePlan {
    std::vector<NativeMapLightFrameWrite> writes;
    NativeActorLightTable lights{};
    std::uint32_t count=0,visited=0,lit=0;
};
// Full 1E368, including 1E2FC and the actual 5E2E4 ROM-table square root.
// Caller supplies the same frame's 7D30C/7C794 candidate list. No GPU, emulator,
// guessed heap preimage or scene mutation occurs during preparation.
inline bool prepare_native_map_light_frame(const DpsxLoadPrefixSnapshot& scene,
    const DpsxTailPoolSnapshot& pool,std::uint32_t previous_count,
    const NativeActorLightTable& lights,const NativeCellBuffer& records,
    std::uint32_t candidates,std::uint32_t frame_word,
    const NativeDistance12CProfile& sqrt,const SourceCameraTables& tables,
    NativeMapLightFramePlan& out,std::string& error,std::uint64_t budget=1000000){
    try{
        NativeMapLightUndoPlan undo;
        if(!prepare_native_map_light_undo(scene,pool,previous_count,lights,undo,error))return false;
        NativeMapLightFramePlan next;next.lights=undo.lights;
        std::unordered_map<std::uint32_t,std::uint8_t> overlay;
        const auto fail=[](const char* text){throw std::runtime_error(text);};
        const auto room=[](std::uint32_t address,unsigned n,std::uint32_t base,std::size_t size){return address>=base&&std::uint64_t(address-base)+n<=size;};
        const auto owned=[&](std::uint32_t address,unsigned n){return room(address,n,scene.base,scene.bytes.size())||room(address,n,pool.coordinate,pool.bytes.size());};
        const auto read=[&](std::uint32_t address,unsigned n=4){
            if(!budget--)fail("Map light frame source work budget");
            if(!owned(address,n))fail("Map light frame read outside current DPSX/tail");
            std::uint32_t result=0;
            for(unsigned i=0;i<n;++i){const auto a=address+i;const auto found=overlay.find(a);std::uint8_t value=0;
                if(found!=overlay.end())value=found->second;
                else if(room(a,1,scene.base,scene.bytes.size())){
                    if(scene.bytes.size()!=scene.known_bytes.size()||scene.known_bytes[a-scene.base]!=1)fail("Map light frame DPSX byte unknown");
                    value=scene.bytes[a-scene.base];
                }else{
                    if(pool.bytes.size()!=pool.known_bytes.size()||pool.known_bytes[a-pool.coordinate]!=1)fail("Map light frame tail byte unknown");
                    value=pool.bytes[a-pool.coordinate];
                }
                result|=std::uint32_t(value)<<(8*i);
            }return result;
        };
        const auto store=[&](std::uint32_t address,std::uint32_t value,unsigned n=4){
            if(!budget--)fail("Map light frame source work budget");
            if(!owned(address,n))fail("Map light frame write outside current DPSX/tail");
            next.writes.push_back({address,value,n});for(unsigned i=0;i<n;++i)overlay[address+i]=std::uint8_t(value>>(8*i));
        };
        for(const auto& w:undo.writes)store(w.address,w.value);
        for(unsigned i=4;i;--i)next.writes.push_back({0x7c6f4+(i-1)*36+24,0,4});
        next.writes.push_back({0x7ba40,0,4}); // The caller resets after undo.
        const auto signed32=[](std::uint32_t value){std::int32_t result;std::memcpy(&result,&value,4);return result;};
        const auto signed16=[](std::uint32_t value){return std::uint32_t(std::int32_t(std::int16_t(std::uint16_t(value))));};
        const auto sar=[](std::uint32_t value,unsigned shift){shift&=31;return shift?(value>>shift)|((value&0x80000000u)?(~std::uint32_t(0)<<(32-shift)):0u):value;};
        const auto square=[](std::uint32_t value){return std::uint32_t(std::uint64_t(value)*value);};
        const auto magnitude=[&](std::uint32_t value){return signed32(value)<0?0u-value:value;};
        // 1E368 reads header+3C even if the four lights are inactive.
        const auto positions=read(scene.base+scene.map.header+0x3c);
        for(const auto& light:next.lights){
            if(!light.active)continue;
            const auto radius=std::uint32_t(light.radius_raw),limit=square(radius+0xd00),r2=square(radius);
            if(!candidates)continue;
            if(!scene.known||!scene.map.present||!pool.known||!tables.ready||records.bytes.size()!=records.known.size()||std::uint64_t(candidates)*32>records.bytes.size())fail("Map light frame current resource extent unavailable");
            for(std::uint32_t cell=0;cell<candidates;++cell){
                ++next.visited;const auto at=std::size_t(cell)*32+18;
                if(records.known[at]!=1||records.known[at+1]!=1)fail("Map light frame candidate index unknown");
                const auto piece=signed16(std::uint32_t(records.bytes[at])|(std::uint32_t(records.bytes[at+1])<<8));
                const auto row=positions+piece*24u;
                const auto px=read(row+8),pz=read(row+16);
                const auto dx=px-std::uint32_t(light.position[0]),dz=pz-std::uint32_t(light.position[2]);
                if(signed32(magnitude(dx))>=10000||signed32(magnitude(dz))>=10000||square(dx)+square(dz)>=limit)continue;
                const auto header=scene.base+scene.map.header;
                const auto model=read(read(header+0x4c)+piece*4u);
                const auto descriptor=scene.base+scene.terrain_base+model*104u;
                auto colours=read(read(header+0x54)+piece*4u);
                const auto code=read(colours+7,1),type=code&63u;
                const auto vertices=read(descriptor+0x48);
                unsigned frame=0;if(type==1)frame=frame_word==1?1:frame_word==3?2:0;
                else if(type==2)frame=(code>>6)==1?1:(code>>6)==2?2:0;
                colours+=vertices*4u*frame;
                const std::array<std::uint32_t,3> relative{{std::uint32_t(light.position[0])-px,std::uint32_t(light.position[1])-read(row+12),std::uint32_t(light.position[2])-pz}};
                const auto rotation=(read(row+2,2)>>10)&3u;
                const auto vertex_data=vertices?read(descriptor+0x4c):0;
                for(std::uint32_t vertex=0;vertex<vertices;++vertex){
                    const auto v=vertex_data+vertex*8u;
                    const auto x=signed16(read(v,2)),y=signed16(read(v+2,2)),z=signed16(read(v+4,2));
                    const auto vx=rotation==0?x:rotation==1?z:rotation==2?0u-x:0u-z;
                    const auto vz=rotation==0?z:rotation==1?0u-x:rotation==2?0u-z:x;
                    const auto distance=square(vx-relative[0])+square(y-relative[1])+square(vz-relative[2]);
                    if(signed32(distance)>=signed32(r2))continue;
                    const auto target=colours+vertex*4u,log=pool.coordinate+next.count*8u;
                    store(log+4,target);store(log,read(target));
                    ++next.count;++next.lit;next.writes.push_back({0x7ba40,next.count,4});
                    std::uint32_t root=0;if(!native_sqrt_5e2e4_word(sqrt,distance,root))fail("Map light frame original sqrt table unavailable");
                    const auto shift=radius==0x800?1u:2u;
                    const auto delta=sar(std::uint32_t(std::int32_t(tables.eye_sine[(sar(root,shift)+0x400)&4095])),light.count);
                    const auto channel=[&](unsigned channel){const auto address=target+channel;const auto value=read(address,1)+delta;store(address,signed32(value)<256?value:255u,1);};
                    if(light.mode[0]==1)channel(light.mode[1]);
                    else if(light.mode[0]==2){channel(light.mode[1]);channel(light.mode[2]);}
                    else{channel(0);channel(1);channel(2);}
                }
            }
        }
        out=std::move(next);error.clear();return true;
    }catch(const std::exception& e){error=e.what();return false;}
}
}
