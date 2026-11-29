#pragma once
#include "native-source-projection.h"
#include <optional>
namespace hp1native {
struct NativeAlternateCellInput {
    NativeCellInput common;
    NativeCellBuffer zones; // distinct original7B5FC byte table
    std::array<std::uint32_t,4> bounds{}; // source1A114 minX,minZ,maxX,maxZ
    std::array<std::uint32_t,3> eye{};
    std::uint32_t far_clip=0,trop_enabled=0,max_cells=0;
    std::uint16_t focal=0;
    std::int32_t offset_x=0,offset_y=0;
    bool bounds_known=false,eye_known=false,far_known=false,projection_known=false,trop_known=false;
};
struct NativeAlternateCellPlan {
    NativeCellPlan cells;
    std::array<std::uint32_t,4> bounds{}; // mutated source globals, now cell coordinates
    std::uint32_t visited_cells=0,tested_points=0,zone_culled=0;
};
inline bool plan_native_alternate_cells(const DpsxLoadPrefixSnapshot& scene,const NativeAlternateCellInput& call,
    NativeAlternateCellPlan& out,std::string& error){
    using namespace native_cell_detail;error.clear();try{
        const auto& in=call.common;
        if(!scene.known||!scene.map.present||!in.stamp_known||!in.max_links||!call.max_cells||!call.bounds_known||!call.eye_known||!call.far_known||!call.projection_known||!call.trop_known)
            throw std::runtime_error("Alternate cell current source/work admission unavailable");
        for(unsigned i=0;i<32;++i)if((i<18||i>=20)&&in.view_known[i]!=1)throw std::runtime_error("Alternate cell view consumed byte unknown");
        for(unsigned i=0;i<128;++i){if(i%32<18&&in.basis_known[i]!=1)throw std::runtime_error("Alternate cell basis consumed byte unknown");if(in.rotated_known[i]>1)throw std::runtime_error("Alternate cell rotated known mask invalid");}
        const auto sr=[&](std::uint32_t at,unsigned n=4){return native_portal_detail::read(scene.bytes,scene.known_bytes,scene.base,at,n);};
        const auto header=scene.base+scene.map.header,width=sr(header+16),height=sr(header+20),positions=sr(header+60),grid=sr(header+64),indices=sr(header+76),pieces=sr(header);
        if(!width||!height||width>0x7fffffffu||height>0x7fffffffu||std::uint64_t(width)*height>scene.map.cells)throw std::runtime_error("Alternate current map dimensions unavailable");
        const std::array<const NativeCellBuffer*,4> buffers{&in.cells,&in.records,&in.vectors,&call.zones};
        const auto overlap=[](std::uint32_t a,std::size_t an,std::uint32_t b,std::size_t bn){return std::uint64_t(a)<std::uint64_t(b)+bn&&std::uint64_t(b)<std::uint64_t(a)+an;};
        for(unsigned a=0;a<buffers.size();++a){
            // With no TROP, source1AF30's transient camera-zone byte is dead:
            // all consumers are guarded by the original TROP-enabled branch.
            // No zone allocation exists in the real postloop for this domain.
            if(a==3&&!call.trop_enabled)continue;
            const auto& b=*buffers[a];const auto alignment=a==0?2u:(a==3?1u:4u);
            if(b.coordinate<0x88744||std::uint64_t(b.coordinate)+b.bytes.size()>0x200000||b.coordinate%alignment||b.bytes.empty()||b.bytes.size()!=b.known.size())throw std::runtime_error("Alternate current buffer extent/alignment unavailable index="+std::to_string(a)+" coordinate="+std::to_string(b.coordinate)+" bytes="+std::to_string(b.bytes.size()));
            for(auto k:b.known)if(k>1)throw std::runtime_error("Alternate buffer known mask invalid");
            if(overlap(b.coordinate,b.bytes.size(),scene.base,scene.bytes.size()))throw std::runtime_error("Alternate buffer aliases current map payload");
            for(unsigned c=0;c<a;++c)if(overlap(b.coordinate,b.bytes.size(),buffers[c]->coordinate,buffers[c]->bytes.size()))throw std::runtime_error("Alternate private buffers alias");}
        if(in.cells.coordinate!=scene.map.aux_coordinate||in.cells.bytes!=scene.map.aux_bytes||in.cells.known!=scene.map.aux_known)throw std::runtime_error("Alternate stamp table differs from current mapaux");
        NativeAlternateCellPlan plan;auto& next=plan.cells;next.cells=in.cells;next.records=in.records;next.vectors=in.vectors;next.rotated=in.rotated;next.rotated_known=in.rotated_known;next.stamp=in.stamp; //1AE60 never increments it.
        const auto emit=[&](std::uint32_t at,std::uint32_t value,unsigned n=4,unsigned mask=15){
            bool stored=false;
            for(auto* b:{&next.cells,&next.records,&next.vectors})if(at>=b->coordinate&&std::uint64_t(at-b->coordinate)+n<=b->bytes.size()){
                for(unsigned j=0;j<n;++j){b->bytes[at-b->coordinate+j]=std::uint8_t(value>>(8*j));b->known[at-b->coordinate+j]=(mask>>j)&1;}stored=true;break;}
            if(at>=0x7d370&&at+n<=0x7d3f0){for(unsigned j=0;j<n;++j){next.rotated[at-0x7d370+j]=std::uint8_t(value>>(8*j));next.rotated_known[at-0x7d370+j]=(mask>>j)&1;}stored=true;}
            if(!stored&&at!=0x7ba10&&at!=0x7ba18&&at!=0x7ba20&&at!=0x7ba28&&at!=0x7c794)throw std::runtime_error("Alternate output exceeds explicit private work budget");
            next.writes.push_back({at,value,n});next.write_known.push_back(std::uint8_t(mask&((1u<<n)-1)));};
        const auto zone=[&](std::uint32_t index){return native_portal_detail::read(call.zones.bytes,call.zones.known,call.zones.coordinate,call.zones.coordinate+index,1);};
        const auto trunc12=[](std::uint32_t v){return std::uint32_t(s32(v)/4096);};
        // Preserve liveness explicitly: no invented zero/known zone when the
        // source reads a byte that never affects any retained result.
        std::optional<std::uint32_t> cameraZone;
        if(call.trop_enabled)cameraZone=zone(width*trunc12(call.eye[2])+trunc12(call.eye[0]));
        for(unsigned i=0;i<4;++i)plan.bounds[i]=sar(call.bounds[i],12);
        emit(0x7ba28,plan.bounds[3]);emit(0x7ba10,plan.bounds[0]);emit(0x7ba18,plan.bounds[1]);emit(0x7ba20,plan.bounds[2]);
        if(s32(plan.bounds[0])<0){plan.bounds[0]=0;emit(0x7ba10,0);}
        if(s32(plan.bounds[1])<0){plan.bounds[1]=0;emit(0x7ba18,0);}
        if(s32(plan.bounds[2])>=s32(width)){plan.bounds[2]=width-1;emit(0x7ba20,plan.bounds[2]);}
        if(s32(plan.bounds[3])>=s32(height)){plan.bounds[3]=height-1;emit(0x7ba28,plan.bounds[3]);}
        std::array<std::int16_t,9> view;std::array<std::uint32_t,3> translation;
        for(unsigned i=0;i<9;++i)view[i]=s16(word(in.view.data(),2*i,2));
        for(unsigned i=0;i<3;++i)translation[i]=word(in.view.data(),20+4*i);
        for(unsigned basis=0;basis<4;++basis){std::array<std::int16_t,9> product;
            for(unsigned row=0;row<3;++row)for(unsigned col=0;col<3;++col){std::int64_t sum=0;
                for(unsigned k=0;k<3;++k)sum+=std::int64_t(view[3*row+k])*s16(word(in.basis.data(),32*basis+2*(3*k+col),2));
                const auto mac=s32(std::uint32_t(floor12(sum)));product[3*row+col]=std::int16_t(std::max(-32768,std::min(32767,mac)));}
            const auto at=0x7d370+32*basis;const auto r=[&](unsigned i){return std::uint32_t(std::int32_t(product[i]));};
            emit(at,r(0));emit(at+12,r(6));emit(at+6,r(3),2);emit(at+8,r(4));emit(at+2,r(1),2);emit(at+14,r(7),2);emit(at+16,r(8));emit(at+4,r(2),2);emit(at+10,r(5),2);
        }
        emit(0x7c794,0);
        const auto terrain=scene.base+scene.terrain_base;
        if(std::uint64_t(terrain)+104ull*scene.terrain_count>std::uint64_t(scene.base)+scene.bytes.size()||std::uint64_t(positions)+24ull*pieces>0x200000||std::uint64_t(indices)+4ull*pieces>0x200000)throw std::runtime_error("Alternate current terrain/piece layout unavailable");
        std::uint32_t rows=0;
        for(auto z=plan.bounds[1];s32(z)<=s32(plan.bounds[3]);++z){
            if(++rows>call.max_cells)throw std::runtime_error("Alternate empty-row traversal budget unavailable");
            for(auto x=plan.bounds[0];s32(x)<=s32(plan.bounds[2]);++x){
            if(++plan.visited_cells>call.max_cells)throw std::runtime_error("Alternate cell traversal budget unavailable");
            const auto cell=z*width+x;if(cell>=scene.map.cells||std::uint64_t(cell)*2+2>next.cells.bytes.size())throw std::runtime_error("Alternate cell index outside current map");
            auto link=sr(grid+4*cell);
            while(link){if(++next.links>in.max_links)throw std::runtime_error("Alternate linked-piece budget unavailable");
                const auto piece=sr(link);link=sr(link+4);
                if(piece>=pieces)throw std::runtime_error("Alternate piece outside current tables");
                const auto modelIndex=sr(indices+4*piece);if(modelIndex>=scene.terrain_count)throw std::runtime_error("Alternate model index outside current terrain");
                const auto model=terrain+104*modelIndex,position=positions+24*piece;
                const auto record=next.records.coordinate+32*next.candidates,vector=next.vectors.coordinate+16*next.candidates;
                const auto t=translated(view,translation,{sr(position+8),sr(position+12),sr(position+16)});
                for(unsigned i=0;i<3;++i)emit(record+20+4*i,t[i]);
                const auto basis=(sr(position+2,2)>>5)&0x60;
                for(unsigned i=0;i<4;++i){const auto v=word(next.rotated.data(),basis+4*i);emit(record+4*i,v);emit(record+4*i,v);}
                emit(record+16,std::uint32_t(std::int32_t(s16(word(next.rotated.data(),basis+16,2)))),2);
                NativeSourceProjection projection;projection.translation=t;projection.focal=call.focal;projection.offset_x=call.offset_x;projection.offset_y=call.offset_y;
                for(unsigned i=0;i<9;++i)projection.rotation[i]=s16(word(next.rotated.data(),basis+2*i,2));
                auto mask=63u;
                for(unsigned i=0;i<9;++i){const auto projected=project_native_source_point(projection,{s16(sr(model+8*i,2)),s16(sr(model+8*i+2,2)),s16(sr(model+8*i+4,2))});
                    ++plan.tested_points;mask&=native_source_cell_clip_mask(projected,call.far_clip);if(!mask)break;}
                // Source always issues one additional RTPS ahead of the mask
                // decision. Its result + trailing SZ1 read are not consumed by
                // any scalar output (next piece resets RT/TR). Not guest state
                // in this native API; tests account separately for the command.
                if(mask){++next.culled;continue;}
                const auto pieceCell=trunc12(sr(position+8))+width*trunc12(sr(position+16));
                if(call.trop_enabled&&zone(pieceCell)!=*cameraZone){++plan.zone_culled;continue;}
                emit(next.cells.coordinate+2*cell,next.stamp,2);++next.stamps;
                if(!sr(model+84)){++next.empty_models;continue;}
                for(unsigned i=0;i<4;++i){const auto at=position+8+4*i;
                    if(at<scene.base||std::uint64_t(at-scene.base)+4>scene.bytes.size()||scene.bytes.size()!=scene.known_bytes.size())throw std::runtime_error("Alternate copied vector extent unavailable");
                    unsigned maskKnown=0;for(unsigned j=0;j<4;++j){const auto known=scene.known_bytes[at-scene.base+j];if(known>1)throw std::runtime_error("Alternate copied vector known mask invalid");maskKnown|=known<<j;}
                    emit(vector+4*i,word(scene.bytes.data(),at-scene.base),4,maskKnown);}
                emit(record+18,piece,2);++next.candidates;emit(0x7c794,next.candidates);
            }
        }}
        out=std::move(plan);return true;
    }catch(const std::exception& e){error=e.what();return false;}
}
}
