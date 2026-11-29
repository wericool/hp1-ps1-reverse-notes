#pragma once
#include "native-mode5-map-selection.h"
#include "native-source-visibility.h"
#include "tpsx_image.h"
namespace hp1native {
struct NativeMode5MapWriter {unsigned piece=0,face=0,bucket=0;std::uint16_t tpage=0;};
struct NativeMode5MapWitnessPlan {std::vector<NativeMode5MapWriter> writers;unsigned records=0,lod_unqualified=0,deferred_near=0,lod_selected=0;};
// Borrows the SAME visibility records produced by1A7A4/1AE60 and read by
// 1CF34..1D16C. No reconstructed float camera/piece transform is substituted.
// Same original1CF34 LOD model and colour-stream selection;no float distance.
// Certifies normal5804C writers; partial near-clipped polygons are not witnesses.
inline bool plan_native_mode5_map_witness(const NativeMode5MapProfile& profile,const DpsxLoadPrefixSnapshot& scene,
    const NativeSourceVisibilityState& visibility,const NativeSourceViewState& view,const std::vector<std::array<std::uint8_t,12>>& descriptors,
    NativeMode5MapWitnessPlan& out,std::string& error){
    const auto fail=[&](const char* s){error=s;return false;};
    if(!profile.ready()||!scene.known||!scene.map.present||!visibility.known||visibility.mode!=5||!view.known||!view.projection.known||
       scene.bytes.size()!=scene.known_bytes.size()||visibility.records.bytes.size()!=visibility.records.known.size()||32ull*visibility.candidates>visibility.records.bytes.size())return fail("Map mode5 witness source/current visibility owner unavailable");
    try{
        const auto read=[](const auto& bytes,const auto& known,std::uint64_t at,unsigned n){
            if(at+n>bytes.size()||known.size()!=bytes.size()){throw std::runtime_error("Map mode5 witness read outside current owner");}
            std::uint32_t v=0;
            for(unsigned i=0;i<n;++i){if(!known[at+i])throw std::runtime_error("Map mode5 witness consumed byte unknown");v|=std::uint32_t(bytes[at+i])<<(8*i);}return v;};
        const auto sr=[&](std::uint64_t at,unsigned n=4){return read(scene.bytes,scene.known_bytes,at,n);};
        const auto local=[&](std::uint32_t pointer){if(pointer<scene.base)throw std::runtime_error("Map mode5 witness pointer outside current scene");return std::uint64_t(pointer-scene.base);};
        NativeMode5MapWitnessPlan next;
        if(!visibility.candidates){out=std::move(next);error.clear();return true;}
        bool thresholdKnown=false;std::uint32_t threshold=0;for(const auto& w:scene.writes)if(w.coordinate==0x7b60c&&w.width==4){threshold=w.value;thresholdKnown=true;}
        for(unsigned r=0;r<visibility.candidates;++r){const auto at=32ull*r;const auto& b=visibility.records.bytes;const auto& k=visibility.records.known;
            const auto piece=read(b,k,at+18,2);if(piece>=scene.map.pieces)return fail("Map mode5 witness piece index outside current map");if(piece>=32768)continue;
            NativeMode5PieceSelection selected;if(!select_native_mode5_piece(profile,scene,std::uint16_t(piece),view,threshold,thresholdKnown,selected,error))return false;
            const auto header=selected.header;++next.records;next.lod_selected+=selected.lod_selected;
            const auto colours=selected.colour_source,count=sr(header+0x48);const auto vertex=local(sr(header+0x4c));
            const auto faceCount=sr(header+0x54);const auto faces=local(sr(header+0x58));
            if(count>65535||!faceCount)continue;
            if(vertex+8ull*(count+1)>scene.bytes.size()||faces+12ull*faceCount>scene.bytes.size())return fail("Map mode5 witness geometry outside current owner");
            // 1CF3C..1D104 may select colour frames0/1/2. Require ALL possible
            // selected-frame reads known; relight log bits cannot invalidate
            // this certificate and no guessed colour/frame enters the key.
            const auto type=sr(colours+7,1)&63u;const unsigned frames=type==1||type==2?3u:1u;
            for(unsigned frame=0;frame<frames;++frame)for(unsigned v=0;v<count;++v)(void)sr(colours+4ull*(frame*count+v));
            NativeMode5ProjectionInput input;input.count=count;input.count_known=input.limits_known=input.projection_known=true;
            input.near_clip=native_mode5_boot_near;input.screen_y_limit=native_mode5_boot_y_limit;input.far_clip=native_cell_detail::s32(visibility.far_clip);
            input.projection.focal=view.projection.h_focal;input.projection.offset_x=256*65536;input.projection.offset_y=205*65536;
            for(unsigned i=0;i<9;++i)input.projection.rotation[i]=native_frustum_detail::s16(read(b,k,at+2*i,2));
            for(unsigned i=0;i<3;++i)input.projection.translation[i]=read(b,k,at+20+4*i,4);
            input.bytes.assign(scene.bytes.begin()+vertex,scene.bytes.begin()+vertex+8ull*(count+1));input.known.assign(scene.known_bytes.begin()+vertex,scene.known_bytes.begin()+vertex+8ull*(count+1));
            NativeMode5ProjectionPlan projected;if(!project_native_mode5_map(profile,input,projected,error))return false;
            for(unsigned f=0;f<faceCount;++f){const auto row=faces+12ull*f;NativeMode5FaceKeyInput key;key.control=sr(row+8);key.control_known=true;
                for(unsigned c=0;c<(key.control&0x8000000u?4u:3u);++c){const auto index=sr(row+2*c,2);if(index>=count)return fail("Map mode5 witness face index outside logical source vertices");key.vertices[c]=projected.vertices[index];key.known.set(c);}
                NativeMode5FaceKeyPlan plan;if(!plan_native_mode5_face_key(profile,key,plan,error))return false;
                next.deferred_near+=plan.deferred_near;if(!plan.emits)continue;
                const auto id=key.control&65535u;if(id>=descriptors.size())return fail("Map mode5 witness descriptor outside current owner");
                const auto& descriptor=descriptors[id];next.writers.push_back({piece,f,plan.bucket,std::uint16_t(descriptor[6]|unsigned(descriptor[7])<<8)});
            }
        }
        out=std::move(next);error.clear();return true;
    }catch(const std::exception& e){error=e.what();return false;}
}
}
