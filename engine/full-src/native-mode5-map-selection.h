#pragma once
#include "native-packet-storage.h"
#include <stdexcept>
#include "native-map-colour.h"
#include "native-source-visibility.h"
namespace hp1native {
struct NativeMode5PieceSelection {
    unsigned piece=0,model=0,colour_piece=0,frame=0;
    std::uint32_t header=0,colour_source=0,colour=0,distance_squared=0;
    bool has_lod=false,lod_selected=false;
};
// Actual1CF34..1D104. Source arithmetic wraps at32bits; the LOD comparison is
// unsigned and uses X/Z only. Positions+14 selects the alternative COLOUR
// stream while model+62 selects the alternative terrain header. No float LOD.
// Offsets retained below are into the SAME owned relocated DPSX image.
inline bool select_native_mode5_piece(const NativeMode5MapProfile& profile,const DpsxLoadPrefixSnapshot& scene,
    std::uint16_t piece,const NativeSourceViewState& view,std::uint32_t threshold,bool threshold_known,
    NativeMode5PieceSelection& out,std::string& error){
    const auto fail=[&](const char* s){error=s;return false;};
    if(!profile.ready()||!scene.known||!scene.map.present||!view.known||scene.bytes.size()!=scene.known_bytes.size()||piece>=32768||piece>=scene.map.pieces){return fail("Mode5 selection needs current source map/view and nonnegative admitted piece");}
    try{
        const auto read=[&](std::uint64_t at,unsigned n=4){if(at+n>scene.bytes.size()){throw std::runtime_error("Mode5 selection outside current source owner");}std::uint32_t v=0;for(unsigned j=0;j<n;++j){if(!scene.known_bytes[at+j])throw std::runtime_error("Mode5 selection consumed source byte unknown");v|=std::uint32_t(scene.bytes[at+j])<<(8*j);}return v;};
        const auto local=[&](std::uint32_t pointer){if(pointer<scene.base||std::uint64_t(pointer)-scene.base>=scene.bytes.size())throw std::runtime_error("Mode5 selection pointer outside same DPSX");return pointer-scene.base;};
        const auto model_header=[&](unsigned index){if(index>=scene.terrain_models.size())throw std::runtime_error("Mode5 terrain index outside current source table");const auto at=std::uint64_t(scene.terrain_base)+104ull*index;if(at+104>scene.bytes.size()||scene.terrain_models[index].header!=at)throw std::runtime_error("Mode5 terrain header differs from source104byte table");return std::uint32_t(at);};
        NativeMode5PieceSelection next;next.piece=next.colour_piece=piece;
        const auto h=scene.map.header,models=local(read(std::uint64_t(h)+76)),colours=local(read(std::uint64_t(h)+84));
        next.model=read(std::uint64_t(models)+4ull*piece);next.header=model_header(next.model);next.colour_source=local(read(std::uint64_t(colours)+4ull*piece));
        const auto lod=read(std::uint64_t(next.header)+98,2);next.has_lod=lod!=0;
        if(lod){if(!threshold_known)return fail("Mode5 LOD needs same scene threshold7B60C");const auto positions=local(read(std::uint64_t(h)+60));const auto row=std::uint64_t(positions)+24ull*piece;
            const auto dx=read(row+8)-view.eye[0],dz=read(row+16)-view.eye[2];next.distance_squared=std::uint32_t(std::uint64_t(dx)*dx)+std::uint32_t(std::uint64_t(dz)*dz);
            if(threshold<next.distance_squared){next.lod_selected=true;next.model=lod;next.header=model_header(lod);next.colour_piece=read(row+20);next.colour_source=local(read(std::uint64_t(colours)+4ull*next.colour_piece));}
        }
        next.frame=native_map_colour_frame(std::uint8_t(read(std::uint64_t(next.colour_source)+7,1)),view.word_78a08);
        const auto offset=next.frame?4ull*next.frame*read(std::uint64_t(next.header)+72):0;
        if(std::uint64_t(next.colour_source)+offset>UINT32_MAX)return fail("Mode5 colour pointer arithmetic outside native owner");
        next.colour=std::uint32_t(next.colour_source+offset);out=next;error.clear();return true;
    }catch(const std::exception& e){error=e.what();return false;}
}
// One genuine selected record -> existing57F28 projection ->5804C input.
// Unknown bytes are propagated, not changed into source zeros. This builder
// does not publish face-control mutations or execute nearclip continuation.
struct NativeMode5SelectedBatch {
    NativeMode5PieceSelection selection;
    NativeMode5ProjectionInput source_vertices;
    NativeMode5PacketInput packets;
    std::uint32_t source_faces=0;
};
inline bool prepare_native_mode5_selected_batch(const NativeMode5MapProfile& profile,const DpsxLoadPrefixSnapshot& scene,
    const NativeSourceVisibilityState& visibility,const NativeSourceViewState& view,unsigned ordinal,
    std::uint32_t threshold,bool threshold_known,const std::vector<std::array<std::uint8_t,12>>& descriptors,
    const NativeOrderingFrameState& order,const NativePacketStorageSnapshot& storage,NativeMode5SelectedBatch& out,std::string& error){
    const auto fail=[&](const char* s){error=s;return false;};
    if(!visibility.known||visibility.mode!=5||!view.known||!view.projection.known||ordinal>=visibility.candidates||visibility.sequence!=view.sequence||visibility.records.bytes.size()!=visibility.records.known.size()||32ull*(ordinal+1)>visibility.records.bytes.size()||order.index>1||!storage.allocated)return fail("Mode5 batch requires SAME completed visibility/view phase and real packet backing");
    try{
        const auto read=[](const auto& b,const auto& k,std::uint64_t at,unsigned n){if(at+n>b.size()||b.size()!=k.size())throw std::runtime_error("Mode5 batch read outside source owner");std::uint32_t v=0;for(unsigned j=0;j<n;++j){if(!k[at+j])throw std::runtime_error("Mode5 batch consumed byte unknown");v|=std::uint32_t(b[at+j])<<(8*j);}return v;};
        const auto sr=[&](std::uint64_t at,unsigned n=4){return read(scene.bytes,scene.known_bytes,at,n);};
        const auto local=[&](std::uint32_t pointer){if(pointer<scene.base)throw std::runtime_error("Mode5 geometry pointer below scene");return pointer-scene.base;};
        NativeMode5SelectedBatch next;const auto at=32ull*ordinal;const auto piece=read(visibility.records.bytes,visibility.records.known,at+18,2);
        if(!select_native_mode5_piece(profile,scene,std::uint16_t(piece),view,threshold,threshold_known,next.selection,error))return false;
        const auto h=next.selection.header,count=sr(std::uint64_t(h)+72),vertices=local(sr(std::uint64_t(h)+76)),face_count=sr(std::uint64_t(h)+84);next.source_faces=local(sr(std::uint64_t(h)+88));
        if(count>65535||!face_count||std::uint64_t(next.source_faces)+12ull*face_count>scene.bytes.size()||std::uint64_t(vertices)+8ull*(std::max(1u,count)+1)>scene.bytes.size()||std::uint64_t(next.selection.colour)+4ull*count>scene.bytes.size())return fail("Mode5 selected geometry/colour/prefetch extent outside owner");
        auto& projection=next.source_vertices;projection.count=count;projection.count_known=projection.projection_known=projection.limits_known=true;projection.near_clip=native_mode5_boot_near;projection.screen_y_limit=native_mode5_boot_y_limit;projection.far_clip=native_cell_detail::s32(visibility.far_clip);projection.projection.focal=view.projection.h_focal;projection.projection.offset_x=256*65536;projection.projection.offset_y=205*65536;
        for(unsigned j=0;j<9;++j){projection.projection.rotation[j]=native_frustum_detail::s16(read(visibility.records.bytes,visibility.records.known,at+2*j,2));}
        for(unsigned j=0;j<3;++j){projection.projection.translation[j]=read(visibility.records.bytes,visibility.records.known,at+20+4*j,4);}
        projection.bytes.assign(scene.bytes.begin()+vertices,scene.bytes.begin()+vertices+8ull*(std::max(1u,count)+1));projection.known.assign(scene.known_bytes.begin()+vertices,scene.known_bytes.begin()+vertices+8ull*(std::max(1u,count)+1));NativeMode5ProjectionPlan projected;if(!project_native_mode5_map(profile,projection,projected,error))return false;
        auto& input=next.packets;input.vertices=std::move(projected.vertices);input.vertex_known.assign(input.vertices.size(),1);input.colours.resize(count);input.colour_known.assign(count,0);
        for(unsigned j=0;j<count;++j){const auto colour=std::uint64_t(next.selection.colour)+4ull*j;bool known=true;for(unsigned k=0;k<4;++k){input.colours[j]|=std::uint32_t(scene.bytes[colour+k])<<(8*k);known=known&&scene.known_bytes[colour+k];}input.colour_known[j]=std::uint8_t(known);}
        for(unsigned j=0;j<face_count;++j){NativeMode5Face face;face.known.set();for(unsigned k=0;k<4;++k)face.indices[k]=std::uint16_t(sr(std::uint64_t(next.source_faces)+12ull*j+2*k,2));face.control=sr(std::uint64_t(next.source_faces)+12ull*j+8);input.faces.push_back(face);}
        input.descriptors=descriptors;input.descriptor_known.resize(descriptors.size());for(auto& k:input.descriptor_known)k.fill(1);const auto index=order.index;const auto& buffer=storage.buffers[index];input.cursor=order.packet_cursors[index];
        if(order.packet_bases[index]!=buffer.base||input.cursor<buffer.base||std::uint64_t(input.cursor)-buffer.base>buffer.bytes.size()||buffer.bytes.size()-(input.cursor-buffer.base)>UINT32_MAX)return fail("Mode5 selected batch cursor differs from real backing");
        input.cursor_known=true;input.table=order.tables[index];input.capacity=std::uint32_t(buffer.bytes.size()-(input.cursor-buffer.base));out=std::move(next);error.clear();return true;
    }catch(const std::exception& e){error=e.what();return false;}
}
struct NativeMode5MapBatchJournal {
    NativeMode5SelectedBatch before;NativeMode5PacketPlan after;NativeMode5NearPlan clipped;
};
struct NativeMode5ScenePackets {
    NativeOrderingFrameState ordering;OwnedNativePacketStorage storage;
    std::vector<NativeMode5MapBatchJournal> journal;
    unsigned faces=0,emitted=0,ordinary_emitted=0,near_faces=0,near_triangles=0,near_quads=0,near_pending=0,lod_selected=0;
    // Completing map neargeometry does not acknowledge the whole game GPUframe.
    bool near_continuation_completed=false,whole_frame_completed=false;
};
// Stage ALL candidates,interleaving5804C and1D184 per piece. This input must
// be the materialized source colour/face image at the renderer boundary; a
// deferred ASL relight log is NOT applied or guessed here. Caller journals must
// compose that phase before this plan can be used as an actual full-frame draw.
// All source/control/near journals survive;no partial-live publication.
inline bool plan_native_mode5_scene_packets(const NativeMode5MapProfile& profile,const DpsxLoadPrefixSnapshot& scene,
    const NativeSourceVisibilityState& visibility,const NativeSourceViewState& view,std::uint32_t threshold,bool threshold_known,
    const std::vector<std::array<std::uint8_t,12>>& descriptors,const NativeOrderingFrameState& ordering,
    const OwnedNativePacketStorage& storage,NativeMode5ScenePackets& out,std::string& error){
    try{NativeMode5ScenePackets next;next.ordering=ordering;next.storage=storage;auto source=scene;
        if(!storage.snapshot().allocated||!visibility.known||visibility.mode!=5||!view.known||visibility.sequence!=view.sequence){error="Mode5 scene packet phase differs from current view";return false;}
        for(unsigned r=0;r<visibility.candidates;++r){NativeMode5MapBatchJournal batch;
            if(!prepare_native_mode5_selected_batch(profile,source,visibility,view,r,threshold,threshold_known,descriptors,next.ordering,next.storage.snapshot(),batch.before,error))return false;
            if(!append_native_mode5_packet(profile,batch.before.packets,next.ordering,next.storage,batch.after,error))return false;
            if(!append_native_mode5_near(profile,batch.before.source_vertices,batch.before.packets,batch.after,NativeMode5NearPadding{},next.ordering,next.storage,batch.clipped,error))return false;
            if(!batch.clipped.completed){error="Mode5 near continuation did not return";return false;}
            // Source terrain headers may be shared across pieces. Retain each
            // prefix's control-set and near-clear effects before the nextpiece.
            for(unsigned f=0;f<batch.clipped.controls.size();++f){const auto at=std::uint64_t(batch.before.source_faces)+12ull*f+8;for(unsigned j=0;j<4;++j){source.bytes.at(at+j)=std::uint8_t(batch.clipped.controls[f]>>(8*j));source.known_bytes.at(at+j)=1;}}
            if(batch.before.packets.faces.size()>UINT32_MAX-next.faces||batch.after.near_count>UINT32_MAX-next.near_faces){error="Mode5 scene journal count exhausted";return false;}
            next.faces+=unsigned(batch.before.packets.faces.size());next.near_faces+=batch.after.near_count;next.near_triangles+=batch.clipped.triangles;next.near_quads+=batch.clipped.quads;next.lod_selected+=batch.before.selection.lod_selected;
            for(const auto& key:batch.after.keys){if(key.emits){if(next.emitted==UINT32_MAX){error="Mode5 scene emission count exhausted";return false;}++next.emitted;++next.ordinary_emitted;}}
            if(std::uint64_t(next.emitted)+batch.clipped.triangles+batch.clipped.quads>UINT32_MAX){error="Mode5 scene near emission count exhausted";return false;}next.emitted+=batch.clipped.triangles+batch.clipped.quads;
            next.journal.push_back(std::move(batch));
        }
        next.near_continuation_completed=true;out=std::move(next);error.clear();return true;
    }catch(const std::bad_alloc&){error="Mode5 scene journal allocation refused before publication";return false;}
}

}
