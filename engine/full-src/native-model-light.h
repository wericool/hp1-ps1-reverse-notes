#pragma once
#include "dpsx_load_prefix.h"
#include "actor-frame-callback-leaves.h"
#include "recovered_gameplay.h"
#include <cstring>
namespace hp1native {
inline std::int32_t light_signed(std::uint32_t bits){std::int32_t value;std::memcpy(&value,&bits,4);return value;}
inline std::int32_t light_sra1(std::uint32_t bits){return light_signed((bits>>1)|(bits&0x80000000u));}
struct NativeModelLightView {
    const DpsxLoadPrefixSnapshot* scene=nullptr;
    std::uint32_t records=0,count=0,grid=0,header=0;bool grid_present=false;
    bool read(std::uint64_t offset,unsigned width,std::uint32_t& value,std::string& error)const{
        if(!scene||offset>scene->bytes.size()||width>scene->bytes.size()-offset||!callback_bytes_known(scene->bytes,scene->known_bytes,std::size_t(offset),width)){error="Model light scene byte unavailable (offset "+std::to_string(offset)+" width "+std::to_string(width)+" scene "+std::to_string(scene?scene->bytes.size():0)+" records "+std::to_string(records)+" count "+std::to_string(count)+" grid "+std::to_string(grid)+")";return false;}
        value=callback_read(scene->bytes,std::size_t(offset),width);return true;
    }
    bool row(std::uint32_t index,unsigned field,unsigned width,std::uint32_t& value,std::string& error)const{
        // Original36FA4/34D24 perform address arithmetic without a count guard.
        // In particular grid byte255 is read as row255, not an absent sentinel.
        // Keep the actual scene byte/knownness boundary; count bounds fallback scans only.
        if(field+width>32){error="Model light record field outside source stride";return false;}
        return read(std::uint64_t(records)+32ull*index+field,width,value,error);
    }
};
inline bool prepare_native_model_lights(const DpsxLoadPrefixSnapshot& scene,NativeModelLightView& out,std::string& error){
    if(!scene.known||!scene.heap_generation||!scene.base||scene.bytes.size()!=scene.known_bytes.size()){error="Model light current scene unavailable";return false;}
    const auto binding=[&](std::uint32_t global,std::uint32_t& value){bool found=false;for(const auto& write:scene.writes)if(write.coordinate==global&&write.width==4){value=write.value;found=true;}return found;};
    std::uint32_t base=0,count=0,grid=0;
    if(!binding(0x79438,base)||!binding(0x7c7a0,count)||!binding(0x79174,grid)){error="Model light source loader bindings unavailable";return false;}
    if(base<scene.base||std::uint64_t(base-scene.base)+std::uint64_t(count)*32>scene.bytes.size()){error="Model light record binding extent unavailable";return false;}
    NativeModelLightView next;next.scene=&scene;next.records=base-scene.base;next.count=count;
    if(grid){
        if(!scene.map.present||!scene.map.lighting||std::uint64_t(scene.base)+scene.map.lighting!=grid||
           std::uint64_t(scene.map.lighting)+scene.map.lighting_bytes>scene.bytes.size()||std::uint64_t(scene.map.header)+24>scene.bytes.size()){
            error="Model light grid/header binding differs from current mapped scene";return false;
        }
        next.grid_present=true;next.grid=scene.map.lighting;next.header=scene.map.header;
    }else if(scene.map.lighting){error="Model light null grid differs from mapped scene";return false;}
    out=next;error.clear();return true;
}
//34D24: signed wrapped XYZ box test; encoded radius shift uses MIPS low5 bits.
inline bool native_model_light_contains(const NativeModelLightView& view,const std::array<std::int32_t,3>& position,
    std::uint32_t index,bool& out,std::string& error){
    std::uint32_t encoded=0,base=0;
    if(!view.row(index,24,4,encoded,error)||!view.row(index,20,4,base,error))return false;
    const auto shift=(std::uint32_t(light_sra1(encoded))+8u)&31u;
    const auto extentBits=(((encoded&1u)+2u)<<shift)+base;
    const auto extent=light_signed(extentBits),negative=light_signed(0u-extentBits);
    for(unsigned axis=0;axis<3;++axis){std::uint32_t center=0;if(!view.row(index,4*axis,4,center,error))return false;
        const auto delta=light_signed(std::uint32_t(position[axis])-center);
        if(extent<delta||delta<negative){out=false;error.clear();return true;}
    }
    out=true;error.clear();return true;
}
struct NativeModelLightSelection {std::array<std::uint8_t,2> indices{};unsigned writes=0;bool used_grid=false;};
//364E8 moved-model selection: grid36FA4 or ordered34D24 retention/scan fallback.
// frontEndScene (NATIVE POLICY, cosmetic, mode-6 front-end background only): a grid candidate whose 32-byte row lies past the scene
// bytes (empty cell byte 255 in T1I0M000: the original reads whatever heap follows the scene) is skipped instead of refusing.
inline bool select_native_model_lights(const NativeModelLightView& view,const std::array<std::int32_t,3>& position,
    const std::array<std::uint8_t,2>& previous,NativeModelLightSelection& out,std::string& error,bool frontEndScene=false){
    if(!view.scene){error="Model light selection has no scene owner";return false;}
    NativeModelLightSelection next;next.indices=previous;
    const auto cell=[](std::int32_t value){return value>=0?value/4096:std::int32_t(-((-std::int64_t(value)+4095)/4096));};
    const auto x=cell(position[0]),z=cell(position[2]);std::uint32_t columns=0,rows=0;
    bool grid=false;
    if(view.grid_present&&x>=0){
        if(!view.read(std::uint64_t(view.header)+16,4,columns,error))return false;
        if(columns>=std::uint32_t(x)&&z>=0){
            if(!view.read(std::uint64_t(view.header)+20,4,rows,error))return false;
            grid=rows>=std::uint32_t(z);
        }
    }
    if(grid){
        if(!columns||!rows||columns>INT32_MAX||rows>INT32_MAX){error="Model light grid dimensions invalid";return false;}
        std::array<std::int32_t,2> selected{{-1,-1}},distance{{0x186a0000,0x186a0000}};
        const auto metric=[&](std::uint32_t index,std::int32_t& value){std::array<std::int32_t,3> center{};
            for(unsigned axis=0;axis<3;++axis){std::uint32_t bits=0;if(!view.row(index,4*axis,4,bits,error))return false;center[axis]=light_signed(bits);}
            value=hp1_native::gameplay::squared_distance_q12(center,position);return true;
        };
        for(unsigned i=0;i<2;++i)if(previous[i]!=255){selected[i]=previous[i];if(!metric(previous[i],distance[i]))return false;}
        const auto lowX=x>0?x-1:0,lowZ=z>0?z-1:0;
        const auto highX=std::uint32_t(x)<columns-1?x+1:std::int32_t(columns-1);
        const auto highZ=std::uint32_t(z)<rows-1?z+1:std::int32_t(rows-1);
        for(auto cx=lowX;cx<=highX;++cx)for(auto cz=lowZ;cz<=highZ;++cz){
            const auto at=(std::uint64_t(cx)+std::uint64_t(cz)*columns)*2;
            if(at+2>view.scene->map.lighting_bytes){error="Model light cell outside owned grid extent";return false;}
            std::uint32_t pair=0;if(!view.read(std::uint64_t(view.grid)+at,2,pair,error))return false;
            for(unsigned i=0;i<2;++i){const auto candidate=std::int32_t((pair>>(i*8))&255u);
                if(candidate==selected[0]||candidate==selected[1])continue;
                // r607 item 197 (NATIVE POLICY, cosmetic: which 2 light records tint a model): the same skip in EVERY scene (T1L8M003 empty
                // cell 255 -> row 255 past the scene bytes; the original reads unknown heap words there). Rows inside the scene stay exact.
                (void)frontEndScene;if(std::uint64_t(view.records)+32ull*std::uint32_t(candidate)+32>view.scene->bytes.size())continue;
                std::int32_t value=0;if(!metric(std::uint32_t(candidate),value))return false;
                if(value<distance[0]){if(distance[0]<distance[1]){distance[1]=distance[0];selected[1]=selected[0];}distance[0]=value;selected[0]=candidate;}
                else if(value<distance[1]){distance[1]=value;selected[1]=candidate;}
            }
        }
        for(unsigned i=0;i<2;++i)next.indices[i]=std::uint8_t(std::uint32_t(selected[i]));
        next.writes=3;next.used_grid=true;
    }else{
        for(unsigned i=0;i<2;++i){bool inside=false;
            if(next.indices[i]!=255){if(!native_model_light_contains(view,position,next.indices[i],inside,error))return false;if(inside)continue;}
            next.indices[i]=255;next.writes|=1u<<i;
            for(std::uint32_t candidate=0;candidate<view.count;++candidate){
                if(candidate==next.indices[i^1u])continue;
                if(!native_model_light_contains(view,position,candidate,inside,error))return false;
                if(inside){next.indices[i]=std::uint8_t(candidate);break;}
            }
        }
    }
    out=next;error.clear();return true;
}
// r607: ASL 0x13D (0x3F45C). Cell = (x >> 12) + (z >> 12) * columns (MULT low, no bounds guard in the original: an extent
// outside the scene bytes refuses); grid halfword -> two record indices. Record 0 wins only if its type byte +19 == 2 AND
// 4534C(record0) < 4534C(record1) (unsigned); otherwise record 1 if its type is 2; otherwise 0 (even when record 0 is type 2).
inline bool find_native_scene_light_13d(const NativeModelLightView& view,std::uint32_t sceneBase,const std::array<std::int32_t,3>& position,
    std::uint32_t& out,std::string& error){
    if(!view.scene||!view.grid_present){error="Scene light grid unavailable";return false;}
    std::uint32_t columns=0;if(!view.read(std::uint64_t(view.header)+16,4,columns,error))return false;
    const auto cell=std::uint32_t(position[0]>>12)+std::uint32_t(position[2]>>12)*columns;
    const auto at=std::uint32_t(view.grid+2u*cell);std::uint32_t pair=0;
    if(!view.read(at,2,pair,error))return false;
    const std::uint32_t first=pair&0xff,second=pair>>8;
    const auto distance=[&](std::uint32_t index,std::uint32_t& value){std::array<std::int32_t,3> center{};
        for(unsigned axis=0;axis<3;++axis){std::uint32_t bits=0;if(!view.row(index,4*axis,4,bits,error))return false;center[axis]=light_signed(bits);}
        value=std::uint32_t(hp1_native::gameplay::squared_distance_q12(center,position));return true;};
    std::uint32_t type=0;if(!view.row(first,19,1,type,error))return false;
    const auto address=[&](std::uint32_t index){return sceneBase+view.records+32u*index;};
    if(type==2){std::uint32_t d0=0,d1=0;if(!distance(first,d0)||!distance(second,d1))return false;if(d0<d1){out=address(first);error.clear();return true;}}
    if(!view.row(second,19,1,type,error))return false;
    out=type==2?address(second):0u;error.clear();return true;
}
// r607: ASL 0x13E (0x3F5B4) operand check: only a record address 0x13D can produce (records base + 32 * grid byte, so index <= 255
// with no count guard, as in the original), and the 32-byte row must lie in the scene bytes.
inline bool native_scene_light_record_address(const NativeModelLightView& view,std::uint32_t sceneBase,std::uint32_t address){
    const auto base=sceneBase+view.records;
    return view.scene&&address>=base&&(address-base)%32==0&&(address-base)/32<256&&
        std::uint64_t(view.records)+(address-base)+32<=view.scene->bytes.size();
}
}
