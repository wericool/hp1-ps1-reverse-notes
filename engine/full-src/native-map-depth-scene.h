#pragma once
#include "native-map-depth-packets.h"
#include "native-mode5-map-selection.h"
#include "native-mode5-map-near.h"

namespace hp1native {
struct NativeMapDepthSceneProfile {
    bool ready=false;
    NativeMapDepthProjectionProfile projection;
    NativeMapDepthPacketsProfile packets;
    // Immutable scalar selection/near kernels. Their retained input/output
    // semantics are also checked against this caller's original1BD38.
    NativeMode5MapProfile scalar;
};
inline bool prepare_native_map_depth_scene(const std::filesystem::path& gam,NativeMapDepthSceneProfile& out,std::string& error){
    std::ifstream file(gam,std::ios::binary);file.seekg(0x1bd38-0xf800);std::uint64_t hash=14695981039346656037ull;
    for(unsigned at=0x1bd38;at<0x1cea4;++at){const auto b=file.get();if(b<0){error="Map depth caller source truncated";return false;}hash=(hash^std::uint8_t(b))*1099511628211ull;}
    // Filled from the complete original source span; no alternate body.
    if(hash!=12510996949057526672ull){error="Map depth caller original source differs";return false;}
    NativeMapDepthSceneProfile next;
    if(!prepare_native_map_depth_projection(gam,next.projection,error)||!prepare_native_map_depth_packets(gam,next.packets,error)||
       !prepare_native_mode5_map(gam,next.scalar,error))return false;
    next.ready=true;out=std::move(next);error.clear();return true;
}
struct NativeMapDepthScratchBinding {
    bool known=false;std::uint32_t xy=0,depth=0,colour=0;
};
struct NativeMapDepthSceneInput {
    NativeMapDepthProjectionInput process; // viewport/near/fog/FC words only
    std::uint32_t threshold=0;bool threshold_known=false;
    std::vector<std::array<std::uint8_t,12>> descriptors,descriptor_known;
    NativeOrderingTable table;std::uint32_t table_base=0,index=0;bool index_known=false;
    std::uint32_t backing_base=0,cursor=0;bool cursor_known=false;
    std::vector<std::uint8_t> backing,backing_known;
    // SAME process scratchpad, static XY and static colour preimages.
    std::array<NativeCellBuffer,3> scratch;
    NativeMapDepthScratchBinding binding;
    NativeMode5NearPadding near_padding;
};
struct NativeMapDepthSceneBatch {
    NativeMode5PieceSelection selection;
    NativeMapDepthScratchBinding binding;
    unsigned projected=0,ordinary=0,deferred_faces=0,near_triangles=0,near_quads=0;
};
struct NativeMapDepthScenePlan {
    DpsxLoadPrefixSnapshot scene;
    NativeOrderingTable table;
    std::vector<std::uint8_t> backing,known;
    std::array<NativeCellBuffer,3> scratch;
    NativeMapDepthScratchBinding binding;
    std::vector<NativeMapDepthSceneBatch> batches;
    std::vector<NativeMapDepthPacketWrite> scalar_writes;
    std::uint32_t cursor=0,high_water=0;
    unsigned faces=0,ordinary=0,deferred_faces=0,near_triangles=0,near_quads=0;
    NativeSourceProjection last_projection;bool last_projection_known=false;
};
// Complete1BD38 retained scene/packet/OT/projection-buffer outputs. All
// preparation is staged. No scene mode, source frame or global time is
// changed here; the future live caller must authenticate these owners.
inline bool plan_native_map_depth_scene(const NativeMapDepthSceneProfile& profile,const DpsxLoadPrefixSnapshot& scene,
    const NativeSourceVisibilityState& visibility,const NativeSourceViewState& view,const NativeMapDepthSceneInput& in,
    NativeMapDepthScenePlan& out,std::string& error){
    try{
        const auto fail=[](const char* s){throw std::runtime_error(s);};
        if(!profile.ready||!scene.known||!visibility.known||!view.known||visibility.sequence!=view.sequence||
           !in.index_known||in.index>1||!in.cursor_known||in.cursor%4||in.cursor<in.backing_base||
           std::uint64_t(in.cursor)-in.backing_base>in.backing.size()||
           std::uint64_t(in.backing_base)+in.backing.size()>0x200000||in.backing.size()!=in.backing_known.size()||
           visibility.records.bytes.size()!=visibility.records.known.size()||32ull*visibility.candidates>visibility.records.bytes.size())
            fail("Map depth caller current scene/visibility/cursor owners unavailable");
        if(visibility.candidates){
            const auto disjoint=[](std::uint32_t a,std::uint64_t an,std::uint32_t b,std::uint64_t bn){return std::uint64_t(a)+an<=b||std::uint64_t(b)+bn<=a;};
            if(scene.base<0x88744||std::uint64_t(scene.base)+scene.bytes.size()>0x200000||
               !disjoint(scene.base,scene.bytes.size(),in.backing_base,in.backing.size())||
               !disjoint(scene.base,scene.bytes.size(),in.table_base,4096))fail("Map depth caller scene aliases mutable packet/table owner");
            constexpr std::uint32_t addresses[]{0x1f800000,0x7acdc,0x79498};
            for(unsigned j=0;j<3;++j){const auto& s=in.scratch[j];
                if(s.coordinate!=addresses[j]||s.bytes.size()!=1024||s.known.size()!=1024||
                   !disjoint(s.coordinate,s.bytes.size(),in.backing_base,in.backing.size())||
                   !disjoint(s.coordinate,s.bytes.size(),in.table_base,4096))fail("Map depth caller projection scratch owner differs");}
        }
        NativeMapDepthScenePlan next;next.scene=scene;next.table=in.table;next.backing=in.backing;next.known=in.backing_known;
        next.scratch=in.scratch;next.binding=in.binding;next.cursor=in.cursor;
        const auto read=[](const auto& bytes,const auto& known,std::uint64_t at,unsigned width){
            if(bytes.size()!=known.size()||at+width>bytes.size())throw std::runtime_error("Map depth caller read outside current owner");
            std::uint32_t value=0;for(unsigned j=0;j<width;++j){if(known[at+j]!=1)throw std::runtime_error("Map depth caller consumed source byte unknown");value|=std::uint32_t(bytes[at+j])<<(8*j);}return value;};
        const auto sr=[&](std::uint64_t at,unsigned width=4){return read(next.scene.bytes,next.scene.known_bytes,at,width);};
        const auto local=[&](std::uint32_t address){if(address<scene.base)fail("Map depth caller pointer below current DPSX");return address-scene.base;};
        const auto scratchWrite=[&](std::uint32_t address,std::uint32_t value){
            unsigned matches=0;for(auto& region:next.scratch)if(address>=region.coordinate&&std::uint64_t(address-region.coordinate)+4<=region.bytes.size()){
                if(region.bytes.size()!=region.known.size())fail("Map depth caller scratch knowledge extent differs");
                for(unsigned j=0;j<4;++j){region.bytes[address-region.coordinate+j]=std::uint8_t(value>>(8*j));region.known[address-region.coordinate+j]=1;}++matches;}
            if(matches!=1)fail("Map depth caller scratch write outside unique owned span");};
        for(unsigned ordinal=0;ordinal<visibility.candidates;++ordinal){
            NativeMapDepthSceneBatch batch;const auto record=32ull*ordinal;
            const auto piece=read(visibility.records.bytes,visibility.records.known,record+18,2);
            if(!select_native_mode5_piece(profile.scalar,next.scene,std::uint16_t(piece),view,in.threshold,in.threshold_known,batch.selection,error))return false;
            const auto header=batch.selection.header,count=sr(std::uint64_t(header)+72),points=local(sr(std::uint64_t(header)+76));
            const auto faceCount=sr(std::uint64_t(header)+84),faces=local(sr(std::uint64_t(header)+88));
            NativeMapDepthProjectionInput projection=in.process;projection.count=count;projection.count_known=true;
            if(!projection.projection_known||!projection.limits_known||!projection.fog_words_known||count>65535||
               std::uint64_t(points)+8ull*(std::max(1u,count)+1)>next.scene.bytes.size()||std::uint64_t(batch.selection.colour)+4ull*std::max(1u,count)>next.scene.bytes.size())
                fail("Map depth caller current projection/model span unavailable");
            for(unsigned j=0;j<9;++j)projection.projection.rotation[j]=native_cell_detail::s16(read(visibility.records.bytes,visibility.records.known,record+2*j,2));
            for(unsigned j=0;j<3;++j)projection.projection.translation[j]=read(visibility.records.bytes,visibility.records.known,record+20+4*j,4);
            const auto extent=8ull*(std::max(1u,count)+1);
            projection.vertices.assign(next.scene.bytes.begin()+points,next.scene.bytes.begin()+points+extent);
            projection.vertex_known.assign(next.scene.known_bytes.begin()+points,next.scene.known_bytes.begin()+points+extent);
            projection.colours.assign(next.scene.bytes.begin()+batch.selection.colour,next.scene.bytes.begin()+batch.selection.colour+4ull*std::max(1u,count));
            projection.colour_known.assign(next.scene.known_bytes.begin()+batch.selection.colour,next.scene.known_bytes.begin()+batch.selection.colour+4ull*std::max(1u,count));
            batch.binding.known=true;
            if(count<86){batch.binding.xy=0x1f800000;batch.binding.depth=0x1f800154;batch.binding.colour=0x1f8002a8;
                next.scalar_writes.push_back({0x1bfb4,0x79334,batch.binding.xy});next.scalar_writes.push_back({0x1bfb8,0x791d0,batch.binding.depth});next.scalar_writes.push_back({0x1bfbc,0x791cc,batch.binding.colour});}
            else if(count<129){batch.binding.xy=0x1f800000;batch.binding.depth=0x1f800200;batch.binding.colour=0x79498;
                next.scalar_writes.push_back({0x1bfdc,0x791d0,batch.binding.depth});next.scalar_writes.push_back({0x1bfe8,0x79334,batch.binding.xy});next.scalar_writes.push_back({0x1c010,0x791cc,batch.binding.colour});}
            else{batch.binding.xy=0x7acdc;batch.binding.depth=0x1f800000;batch.binding.colour=0x79498;
                next.scalar_writes.push_back({0x1bffc,0x79334,batch.binding.xy});next.scalar_writes.push_back({0x1c004,0x791d0,batch.binding.depth});next.scalar_writes.push_back({0x1c010,0x791cc,batch.binding.colour});}
            NativeMapDepthProjectionPlan projected;if(!project_native_map_depth(profile.projection,projection,projected,error))return false;
            for(unsigned j=0;j<projected.vertices.size();++j){const auto& vertex=projected.vertices[j];scratchWrite(batch.binding.xy+4*j,vertex.xy);scratchWrite(batch.binding.depth+4*j,vertex.depth_clip);scratchWrite(batch.binding.colour+4*j,vertex.colour);}
            batch.projected=unsigned(projected.vertices.size());next.binding=batch.binding;next.last_projection=projection.projection;next.last_projection_known=true;
            NativeMapDepthPacketsInput packets;packets.vertices=projected.vertices;
            packets.xy_known.assign(projected.vertices.size(),1);packets.depth_known=packets.colour_known=packets.xy_known;
            packets.face_base=scene.base+faces;packets.descriptors=in.descriptors;packets.descriptor_known=in.descriptor_known;
            packets.table=next.table;packets.table_base=in.table_base;packets.backing_base=in.backing_base;packets.cursor=next.cursor;packets.cursor_known=true;
            packets.backing=next.backing;packets.backing_known=next.known;
            if(faceCount>65535||std::uint64_t(faces)+12ull*faceCount>next.scene.bytes.size())fail("Map depth caller face owner extent unavailable");
            for(unsigned f=0;f<faceCount;++f){NativeMapDepthFace face;const auto at=faces+12ull*f;
                for(unsigned j=0;j<4;++j){face.indices[j]=std::uint16_t(next.scene.bytes[at+2*j]|(unsigned(next.scene.bytes[at+2*j+1])<<8));face.known.set(2*j,next.scene.known_bytes[at+2*j]==1);face.known.set(2*j+1,next.scene.known_bytes[at+2*j+1]==1);}
                face.control=sr(at+8);for(unsigned j=8;j<12;++j)face.known.set(j);packets.faces.push_back(face);}
            NativeMapDepthPacketsPlan ordinary;if(!plan_native_map_depth_packets(profile.packets,packets,ordinary,error))return false;
            next.table=ordinary.table;next.backing=std::move(ordinary.backing);next.known=std::move(ordinary.known);next.cursor=ordinary.cursor;
            next.high_water=std::max(next.high_water,next.cursor-in.backing_base+4);
            // Adapt immutable retained values to the existing scalar near
            // kernel. No live mode5 view/world or process bank is fabricated.
            NativeMode5ProjectionInput nearProjection;nearProjection.projection=projection.projection;
            nearProjection.projection_known=nearProjection.count_known=nearProjection.limits_known=true;nearProjection.count=count;
            nearProjection.near_clip=projection.near_clip;nearProjection.far_clip=projection.far_clip;nearProjection.screen_y_limit=projection.screen_y_limit;
            nearProjection.bytes=projection.vertices;nearProjection.known=projection.vertex_known;
            NativeMode5PacketInput nearInput;nearInput.descriptors=in.descriptors;nearInput.descriptor_known=in.descriptor_known;
            for(unsigned j=0;j<projected.vertices.size();++j){nearInput.vertices.push_back({projected.vertices[j].xy,projected.vertices[j].depth_clip});nearInput.vertex_known.push_back(1);
                std::uint32_t rgb=0;bool rgbKnown=true;for(unsigned k=0;k<4;++k){rgb|=std::uint32_t(projection.colours[4*j+k])<<(8*k);rgbKnown=rgbKnown&&projection.colour_known[4*j+k]==1;}
                nearInput.colours.push_back(rgb);nearInput.colour_known.push_back(std::uint8_t(rgbKnown));}
            for(const auto& face:packets.faces){NativeMode5Face f;f.indices=face.indices;f.control=face.control;f.known=face.known;nearInput.faces.push_back(f);}
            NativeMode5PacketPlan marked;marked.controls=ordinary.controls;marked.near_count=ordinary.near_count;
            NativeMode5NearPlan clipped;
            if(!plan_native_mode5_near(profile.scalar,nearProjection,nearInput,marked,next.cursor,
                unsigned(next.backing.size()-(next.cursor-in.backing_base)),next.table,in.near_padding,clipped,error))return false;
            for(const auto& w:clipped.writes){const auto at=std::uint64_t(next.cursor-in.backing_base)+w.offset;
                if(at+w.width>next.backing.size())fail("Map depth caller near write outside current backing");
                for(unsigned j=0;j<w.width;++j){next.backing[at+j]=std::uint8_t(w.value>>(8*j));next.known[at+j]=(w.known>>j)&1u;}}
            next.high_water=std::max(next.high_water,unsigned(next.cursor-in.backing_base)+clipped.high_water);
            next.cursor=clipped.cursor;next.table=clipped.table;
            for(unsigned f=0;f<clipped.controls.size();++f)for(unsigned j=0;j<4;++j){next.scene.bytes[faces+12*f+8+j]=std::uint8_t(clipped.controls[f]>>(8*j));next.scene.known_bytes[faces+12*f+8+j]=1;}
            batch.ordinary=ordinary.emitted;batch.deferred_faces=ordinary.near_count;batch.near_triangles=clipped.triangles;batch.near_quads=clipped.quads;
            next.faces+=faceCount;next.ordinary+=ordinary.emitted;next.deferred_faces+=ordinary.near_count;next.near_triangles+=clipped.triangles;next.near_quads+=clipped.quads;
            next.batches.push_back(std::move(batch));
        }
        next.scalar_writes.push_back({0x1ce70,0x78e80+4*in.index,next.cursor});out=std::move(next);error.clear();return true;
    }catch(const std::exception& e){error=e.what();return false;}
}
}
