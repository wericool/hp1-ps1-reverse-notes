#pragma once
#include "native-actor-light-gte.h"
#include "native-cell-visibility.h"
#include "front_end_heap.h"
#include "native-process-projection.h"
#include <limits>

namespace hp1native {

struct NativeSceneSetupFixedState {
    std::array<std::uint8_t,32> light{},light_known{},colour{},colour_known{};
    std::array<std::uint8_t,32> working_light{},working_light_known{},working_colour{},working_colour_known{};
    std::array<std::uint8_t,128> light_rotations{},light_rotations_known{},transposes{},transposes_known{};
    std::array<std::int32_t,3> far_colour{},background{};
    bool device_colours_known=false;
};

inline void initialize_native_scene_setup_crt(NativeSceneSetupFixedState& state) noexcept {
    state={};
    state.light_known.fill(1);state.colour_known.fill(1);
    state.working_light_known.fill(1);state.working_colour_known.fill(1);
    state.light_rotations_known.fill(1);state.transposes_known.fill(1);
}

struct NativeSceneSetupProfile {
    bool ready=false;
    FrontEndHeapProfile heap;
    SourceCameraTables camera;
    NativeActorLightTables square_root;
};

struct NativeSceneSetupProcessPreimage {
    NativeSceneSetupFixedState fixed;
    std::array<std::uint8_t,128> basis{},basis_known{};
    NativeProcessProjection projection;
};

inline bool prepare_native_scene_setup(const std::filesystem::path& gam,
    NativeSceneSetupProfile& out,std::string& error) {
    std::ifstream file(gam,std::ios::binary);
    std::uint64_t hash=14695981039346656037ull;std::size_t size=0;char byte;
    while(file.get(byte)){hash=(hash^std::uint8_t(byte))*1099511628211ull;++size;}
    if(!file.eof()||size!=0x69800||hash!=0x01ac5fbd8197d1c9ull){error="Scene setup requires original Europe executable";return false;}
    NativeSceneSetupProfile next;
    if(!prepare_front_end_heap(gam,next.heap,error)||!load_source_camera_tables(gam,next.camera,error)||
       !load_native_actor_light_tables(gam,next.square_root,error))return false;
    next.ready=true;out=std::move(next);error.clear();return true;
}

struct NativeSceneSetupPlan {
    bool known=false,special=false;
    std::uint32_t mode=0,next_source_pc=0;
    std::uint64_t sequence=0;
    OwnedFrontEndHeap heap;
    NativeCellBuffer vectors,records,reciprocal,lighting;
    NativeSceneSetupFixedState fixed;
    std::array<std::uint8_t,128> basis{},basis_known{};
    // Only mode0 changes the scene's existing two packet-cache lanes.
    std::vector<std::uint8_t> scene_bytes,scene_known;
};

// Entire1B5A0, including mode0 cached packets and all special-lighting branches.
// Heap operations use the genuine107D4 owner. No payload is assumed cleared.
// All output is staged; the caller publishes it into its current scene/view.
inline bool plan_native_scene_setup(const NativeSceneSetupProfile& profile,
    const DpsxLoadPrefixSnapshot& scene,const NativeCellBuffer& descriptors,
    const NativeSceneSetupFixedState& fixed_before,
    const std::array<std::uint8_t,128>& basis_before,
    const std::array<std::uint8_t,128>& basis_known_before,
    const OwnedFrontEndHeap& heap_before,std::uint64_t sequence,
    NativeSceneSetupPlan& out,std::string& error) {
    try {
        const auto fail=[](const char* message){throw std::runtime_error(message);};
        if(!profile.ready||!scene.known||!scene.map.present||!scene.heap_generation||
           scene.heap_generation!=heap_before.snapshot().generation||!heap_before.snapshot().known||
           scene.bytes.size()!=scene.known_bytes.size()||!sequence||sequence<=heap_before.snapshot().last_sequence||
           sequence>std::numeric_limits<std::uint64_t>::max()-6)fail("Scene setup requires current mapped scene/heap and fresh sequence");
        const auto read_bytes=[&](const auto& bytes,const auto& known,std::uint32_t base,std::uint32_t address,unsigned width){
            if(width>4||address<base||std::uint64_t(address-base)+width>bytes.size()||known.size()!=bytes.size())fail("Scene setup source extent unavailable");
            std::uint32_t value=0;
            for(unsigned i=0;i<width;++i){if(known[address-base+i]!=1)fail("Scene setup consumed byte unknown");value|=std::uint32_t(bytes[address-base+i])<<(8*i);}
            return value;
        };
        const auto read=[&](std::uint32_t address,unsigned width=4){return read_bytes(scene.bytes,scene.known_bytes,scene.base,address,width);};
        const auto binding=[&](std::uint32_t address){bool found=false;std::uint32_t value=0;for(const auto& w:scene.writes)if(w.coordinate==address&&w.width==4){found=true;value=w.value;}if(!found)fail("Scene setup source binding unavailable");return value;};
        NativeSceneSetupPlan next;next.fixed=fixed_before;next.basis=basis_before;next.basis_known=basis_known_before;next.heap=heap_before;
        next.mode=binding(0x7c78c);
        const auto header=scene.base+scene.map.header;
        const auto allocate=[&](std::uint32_t bytes,NativeCellBuffer& buffer){
            FrontEndHeapCall call;call.observed=true;call.source_address=0x107d4;call.argument=bytes;
            call.generation=scene.heap_generation;call.sequence=sequence++;
            FrontEndHeapResult result;
            if(!execute_front_end_heap(profile.heap,call,next.heap,result,error))throw std::runtime_error(error);
            if(!result.value||result.value<heap_before.snapshot().lower||std::uint64_t(result.value)+bytes>heap_before.snapshot().upper)fail("Scene setup allocation outside native heap");
            buffer.coordinate=result.value;buffer.bytes.resize(bytes);buffer.known.assign(bytes,0);
        };
        allocate(4096,next.vectors);
        next.special=next.mode==1;
        if(!next.special){
            const auto count=read(header+24,2);
            if(count){const auto doors=read(header+28);for(unsigned i=0;i<count;++i){const auto at=doors+84*i;
                if(!(read(at+30,2)&4)&&read(at+48,2)==1){next.special=true;break;}}}
        }
        const auto copy_matrix=[&](std::uint32_t address,auto& bytes,auto& known){
            for(unsigned i=0;i<bytes.size();++i){bytes[i]=std::uint8_t(read(address+i,1));known[i]=1;}
        };
        copy_matrix(header+0x58,next.fixed.light,next.fixed.light_known);
        copy_matrix(header+0x78,next.fixed.colour,next.fixed.colour_known);
        next.fixed.working_light=next.fixed.light;next.fixed.working_light_known=next.fixed.light_known;
        next.fixed.working_colour=next.fixed.colour;next.fixed.working_colour_known=next.fixed.colour_known;
        if(!initialize_native_cell_basis(profile.camera,next.basis,next.basis_known,error))throw std::runtime_error(error);
        std::array<std::int16_t,9> light{};
        for(unsigned j=0;j<9;++j)light[j]=native_frustum_detail::s16(read_bytes(next.fixed.light,next.fixed.light_known,0,2*j,2));
        const auto put=[](auto& bytes,auto& known,std::size_t at,std::uint32_t value,unsigned width){for(unsigned i=0;i<width;++i){bytes[at+i]=std::uint8_t(value>>(8*i));known[at+i]=1;}};
        for(unsigned i=0;i<4;++i){
            std::array<std::int16_t,9> rotation{};
            for(unsigned j=0;j<9;++j)rotation[j]=native_frustum_detail::s16(read_bytes(next.basis,next.basis_known,0,32*i+2*j,2));
            //45250 transpose is made before5E1D4 multiplies the source L.
            for(unsigned row=0;row<3;++row)for(unsigned column=0;column<3;++column)
                put(next.fixed.transposes,next.fixed.transposes_known,32*i+2*(row*3+column),std::uint16_t(rotation[column*3+row]),2);
            for(unsigned j=20;j<32;++j)put(next.fixed.transposes,next.fixed.transposes_known,32*i+j,0,1);
            const auto product=native_gte_matrix_product(light,rotation);
            for(unsigned j=0;j<8;++j)put(next.fixed.light_rotations,next.fixed.light_rotations_known,32*i+2*j,std::uint16_t(product[j]),2);
            //5E2D0 SWC2 IR3 stores a sign-extended WORD, including bytes18/19.
            put(next.fixed.light_rotations,next.fixed.light_rotations_known,32*i+16,std::uint32_t(std::int32_t(product[8])),4);
        }
        next.fixed.far_colour={0,0,0};
        for(unsigned channel=0;channel<3;++channel)next.fixed.background[channel]=std::int32_t(read(scene.base+0x44+channel,1)<<4);
        next.fixed.device_colours_known=true;
        if(next.special||(scene.flags&0x800)){
            allocate(0x8000,next.reciprocal);
            for(unsigned i=0;i<8192;++i)put(next.reciprocal.bytes,next.reciprocal.known,4*i,i?0x1000000u/i:0u,4);
        }
        if(next.mode){
            allocate(8192,next.records);
            if(next.special){
                allocate(0x8000,next.lighting);
                for(unsigned x=0;x<32;++x)for(unsigned y=0;y<32;++y)for(unsigned z=0;z<32;++z){
                    const auto radius=native_square_root12(profile.square_root,std::int32_t((x*x+y*y+z*z)<<12));
                    put(next.lighting.bytes,next.lighting.known,(x*32+y)*32+z,std::uint8_t(radius>>10),1);
                }
                //Actual5FA88(0,0,0) for mode1 resets BACKGROUND colour.
                if(next.mode==1)next.fixed.background={0,0,0};
            }
        }else{
            const auto pieces=read(header);
            if(pieces>0x10000)fail("Scene setup mode0 piece budget");
            allocate(pieces*32,next.records);
            next.scene_bytes=scene.bytes;next.scene_known=scene.known_bytes;
            if(pieces){
                const auto models=binding(0x78ae8),first=binding(0x7c7d4),second=binding(0x7c7d8);
                const auto indices=read(header+0x4c);
                const auto store=[&](std::uint32_t address,std::uint32_t value,unsigned width){
                    if(address<scene.base||std::uint64_t(address-scene.base)+width>next.scene_bytes.size())fail("Scene setup mode0 packet write outside current scene");
                    put(next.scene_bytes,next.scene_known,address-scene.base,value,width);
                };
                const auto texture=[&](std::uint32_t address){return read_bytes(descriptors.bytes,descriptors.known,descriptors.coordinate,address,2);};
                const auto descriptor_base=descriptors.coordinate;
                for(unsigned i=0;i<pieces;++i){
                    const auto model=models+104u*read(indices+4*i),faces=read(model+0x54),source=read(model+0x58),destination=read(first+4*i);
                    if(faces>100000)fail("Scene setup mode0 face budget");
                    for(unsigned face=0;face<faces;++face){
                        const auto at=source+12*face,to=destination+52*face,flags=read(at+10,2),descriptor=descriptor_base+12*read(at+8,2);
                        store(to+0x1a,texture(descriptor+6),2);store(to+0x0e,texture(descriptor+2),2);
                        store(to+0x0c,texture(descriptor),2);store(to+0x18,texture(descriptor+4),2);store(to+0x24,texture(descriptor+8),2);
                        if(flags&0x800)store(to+0x30,texture(descriptor+10),2);
                        store(to+3,(flags&0x800)?12:9,1);
                        store(to+7,(flags&0x800)?((flags&0x2000)?0x3e:0x3c):((flags&0x2000)?0x36:0x34),1);
                    }
                }
                //The original forward word copies propagate unknown payload
                //bytes too. They do not invent known zeros for unwritten XY/RGB.
                for(unsigned i=0;i<pieces;++i){
                    const auto model=models+104u*read(indices+4*i),faces=read(model+0x54),source=read(first+4*i),destination=read(second+4*i);
                    for(unsigned face=0;face<faces;++face)for(unsigned word=0;word<13;++word){
                        const auto from=source+52*face+4*word,to=destination+52*face+4*word;
                        if(from<scene.base||to<scene.base||std::uint64_t(from-scene.base)+4>next.scene_bytes.size()||std::uint64_t(to-scene.base)+4>next.scene_bytes.size())fail("Scene setup mode0 packet copy outside current scene");
                        std::array<std::uint8_t,4> bytes{},known{};
                        for(unsigned j=0;j<4;++j){bytes[j]=next.scene_bytes[from-scene.base+j];known[j]=next.scene_known[from-scene.base+j];}
                        for(unsigned j=0;j<4;++j){next.scene_bytes[to-scene.base+j]=bytes[j];next.scene_known[to-scene.base+j]=known[j];}
                    }
                }
            }
        }
        if(!publish_front_end_heap_transaction(profile.heap,heap_before,sequence,next.heap,error))throw std::runtime_error(error);
        next.sequence=sequence;next.next_source_pc=0x1bcb4;next.known=true;
        out=std::move(next);error.clear();return true;
    }catch(const std::exception& failure){error=failure.what();return false;}
}

} // namespace hp1native
