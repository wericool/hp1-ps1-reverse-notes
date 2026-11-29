#pragma once
#include "native-portal-visibility.h"
#include "native-source-frustum.h"
namespace hp1native {
struct NativeCellBuffer {
    std::uint32_t coordinate=0;
    std::vector<std::uint8_t> bytes,known;
};
struct NativeCellInput {
    std::array<std::uint8_t,32> view{},view_known{};
    std::array<std::uint8_t,128> basis{},basis_known{},rotated{},rotated_known{};
    NativeCellBuffer cells,records,vectors;
    NativePortalQuery portal;
    std::uint32_t fallback=0;
    std::uint16_t stamp=0;
    bool fallback_known=false,stamp_known=false;
    std::uint32_t max_links=0;
};
struct NativeCellPlan {
    std::array<std::uint8_t,128> rotated{},rotated_known{};
    NativeCellBuffer cells,records,vectors;
    NativePortalPlan portal;
    std::vector<NativePortalWrite> writes;
    std::vector<std::uint8_t> write_known;
    std::uint32_t candidates=0,links=0,stamps=0,culled=0,empty_models=0;
    std::uint16_t stamp=0;
    bool portal_called=false;
};
namespace native_cell_detail {
using native_frustum_detail::s32;
using native_frustum_detail::s16;
using native_frustum_detail::sar;
inline std::int64_t floor12(std::int64_t v){return v>=0?v/4096:-((-v+4095)/4096);}
inline std::uint32_t word(const std::uint8_t* p,unsigned at,unsigned n=4){std::uint32_t v=0;for(unsigned i=0;i<n;++i)v|=std::uint32_t(p[at+i])<<(8*i);return v;}
inline std::array<std::uint32_t,3> translated(const std::array<std::int16_t,9>& view,
    const std::array<std::uint32_t,3>& t,const std::array<std::uint32_t,3>& position){
    std::array<std::int16_t,3> high{},low{};
    for(unsigned i=0;i<3;++i){const auto p=position[i];const bool negative=s32(p)<0;const auto magnitude=negative?0u-p:p;
        high[i]=s16(negative?0u-sar(magnitude,15):sar(magnitude,15));
        low[i]=s16(negative?0u-(magnitude&32767):(magnitude&32767));}
    std::array<std::uint32_t,3> result{};
    for(unsigned row=0;row<3;++row){std::int64_t a=0,b=std::int64_t(s32(t[row]))*4096;
        for(unsigned col=0;col<3;++col){a+=std::int64_t(view[3*row+col])*high[col];b+=std::int64_t(view[3*row+col])*low[col];}
        // Original1AC50: signed magnitude split, high IR halves, MAC(sf0)<<3,
        // plus MAC(sf12,TR). Do not replace with a rounded float transform.
        result[row]=(std::uint32_t(a)<<3)+std::uint32_t(floor12(b));}
    return result;
}
}
// Original1B7AC quarter-yaw calls to13E0C. Only the18 rotation bytes are
// initialized; the rest of each32-byte preimage and known mask survive.
inline bool initialize_native_cell_basis(const SourceCameraTables& tables,
    std::array<std::uint8_t,128>& bytes,std::array<std::uint8_t,128>& known,std::string& error){
    error.clear();if(!tables.ready||tables.eye_sine[0]!=0||tables.eye_sine[1024]!=4096||tables.eye_sine[2048]!=0||tables.eye_sine[3072]!=-4096){error="Cell basis quarter source table unavailable";return false;}
    for(auto k:known)if(k>1){error="Cell basis known mask invalid";return false;}
    for(unsigned i=0;i<4;++i){const auto sine=tables.eye_sine[i*1024],cosine=tables.eye_sine[((i+1)*1024)&4095];
        const std::array<std::int16_t,9> r{cosine,0,sine,0,4096,0,std::int16_t(-sine),0,cosine};
        for(unsigned j=0;j<9;++j)for(unsigned b=0;b<2;++b){bytes[i*32+j*2+b]=std::uint8_t(std::uint16_t(r[j])>>(8*b));known[i*32+j*2+b]=1;}}
    return true;
}
// Complete source1A7A4, including555C8, both guarded no-query exits, all cell
// stamps and candidate matrices/vectors. A detached atomic plan; publishing
// into the same scene/process owner and source outer-loop order is separate.
inline bool plan_native_portal_cells(const DpsxLoadPrefixSnapshot& scene,const TropLoadSnapshot& trop,
    const NativeCellInput& in,NativeCellPlan& out,std::string& error){
    using namespace native_cell_detail;error.clear();try{
        if(!scene.known||!scene.map.present||!in.stamp_known||!in.fallback_known||!in.max_links)
            throw std::runtime_error("Cell current source/work admission unavailable");
        for(unsigned i=0;i<32;++i)if((i<18||i>=20)&&in.view_known[i]!=1)throw std::runtime_error("Cell view consumed byte unknown");
        for(unsigned i=0;i<128;++i){if(i%32<18&&in.basis_known[i]!=1)throw std::runtime_error("Cell basis consumed byte unknown");
            if(in.rotated_known[i]>1)throw std::runtime_error("Cell rotated preimage known mask invalid");}
        const auto sr=[&](std::uint32_t at,unsigned n=4){return native_portal_detail::read(scene.bytes,scene.known_bytes,scene.base,at,n);};
        const auto header=scene.base+scene.map.header,positions=sr(header+60),grid=sr(header+64),indices=sr(header+76);
        const auto check=[&](const NativeCellBuffer& b,unsigned alignment){
            if(b.coordinate<0x88744||std::uint64_t(b.coordinate)+b.bytes.size()>0x200000||b.coordinate%alignment||b.bytes.empty()||b.bytes.size()!=b.known.size())throw std::runtime_error("Cell private buffer extent/alignment unavailable");
            for(auto k:b.known)if(k>1)throw std::runtime_error("Cell buffer known mask invalid");};
        check(in.cells,2);check(in.records,4);check(in.vectors,4);
        if(in.cells.coordinate!=scene.map.aux_coordinate||in.cells.bytes!=scene.map.aux_bytes||in.cells.known!=scene.map.aux_known)throw std::runtime_error("Cell stamp buffer differs from current owned7D360 auxiliary table");
        const auto overlap=[](std::uint32_t a,std::size_t an,std::uint32_t b,std::size_t bn){return std::uint64_t(a)<std::uint64_t(b)+bn&&std::uint64_t(b)<std::uint64_t(a)+an;};
        const std::array<const NativeCellBuffer*,3> buffers{&in.cells,&in.records,&in.vectors};
        for(unsigned a=0;a<3;++a){for(unsigned b=0;b<a;++b)if(overlap(buffers[a]->coordinate,buffers[a]->bytes.size(),buffers[b]->coordinate,buffers[b]->bytes.size()))throw std::runtime_error("Cell private buffers alias");
            if(overlap(buffers[a]->coordinate,buffers[a]->bytes.size(),scene.base,scene.bytes.size())||overlap(buffers[a]->coordinate,buffers[a]->bytes.size(),trop.base,trop.bytes.size())||
                (a&&overlap(buffers[a]->coordinate,buffers[a]->bytes.size(),scene.map.aux_coordinate,scene.map.aux_bytes.size())))throw std::runtime_error("Cell workspace aliases current source");}
        NativeCellPlan next;next.cells=in.cells;next.records=in.records;next.vectors=in.vectors;next.rotated=in.rotated;next.rotated_known=in.rotated_known;next.stamp=std::uint16_t(in.stamp+1);
        const auto emit=[&](std::uint32_t at,std::uint32_t v,unsigned n=4,unsigned mask=15){
            bool stored=false;
            for(auto* b:{&next.cells,&next.records,&next.vectors})if(at>=b->coordinate&&std::uint64_t(at-b->coordinate)+n<=b->bytes.size()){
                for(unsigned j=0;j<n;++j){b->bytes[at-b->coordinate+j]=std::uint8_t(v>>(8*j));b->known[at-b->coordinate+j]=(mask>>j)&1;}stored=true;break;}
            if(at>=0x7d370&&at+n<=0x7d3f0){for(unsigned j=0;j<n;++j){next.rotated[at-0x7d370+j]=std::uint8_t(v>>(8*j));next.rotated_known[at-0x7d370+j]=(mask>>j)&1;}stored=true;}
            if(!stored&&at!=0x77a6c&&at!=0x7c794)throw std::runtime_error("Cell output exceeds explicit private work budget");
            next.writes.push_back({at,v,n});next.write_known.push_back(std::uint8_t(mask&((1u<<n)-1)));};
        std::array<std::int16_t,9> view;std::array<std::uint32_t,3> t;
        for(unsigned j=0;j<9;++j)view[j]=s16(word(in.view.data(),2*j,2));
        for(unsigned j=0;j<3;++j)t[j]=word(in.view.data(),20+4*j);
        emit(0x77a6c,next.stamp,2);
        for(unsigned basis=0;basis<4;++basis){std::array<std::int16_t,9> product{};
            for(unsigned row=0;row<3;++row)for(unsigned col=0;col<3;++col){std::int64_t sum=0;
                for(unsigned k=0;k<3;++k)sum+=std::int64_t(view[3*row+k])*s16(word(in.basis.data(),32*basis+2*(3*k+col),2));
                const auto mac=s32(std::uint32_t(floor12(sum)));product[3*row+col]=std::int16_t(std::max(-32768,std::min(32767,mac)));}
            const auto at=0x7d370+32*basis;
            const auto r=[&](unsigned i){return std::uint32_t(std::int32_t(product[i]));};
            emit(at,r(0));emit(at+12,r(6));emit(at+6,r(3),2);emit(at+8,r(4));emit(at+2,r(1),2);emit(at+14,r(7),2);emit(at+16,r(8));emit(at+4,r(2),2);emit(at+10,r(5),2);
        }
        emit(0x7c794,0);
        if(in.fallback||!trop.descriptor_count){out=std::move(next);return true;}
        auto query=in.portal;query.camera_r00=view[0];query.camera_r02=view[2];
        if(!plan_native_portal_visibility(scene,trop,query,next.portal,error))return false;
        next.portal_called=true;next.writes.insert(next.writes.end(),next.portal.writes.begin(),next.portal.writes.end());
        for(const auto& w:next.portal.writes)next.write_known.push_back(std::uint8_t((1u<<w.width)-1));
        const auto tr=[&](std::uint32_t at,unsigned n=4){return native_portal_detail::read(next.portal.trop_bytes,next.portal.trop_known,trop.base,at,n);};
        const auto qr=[&](std::uint32_t at){return native_portal_detail::read(next.portal.queue_bytes,next.portal.queue_known,0x83854,at,4);};
        const auto ar=[&](std::uint32_t at,unsigned n=4){
            if(at>=scene.map.aux_coordinate&&std::uint64_t(at-scene.map.aux_coordinate)+n<=scene.map.aux_bytes.size())return native_portal_detail::read(scene.map.aux_bytes,scene.map.aux_known,scene.map.aux_coordinate,at,n);
            return sr(at,n);};
        const auto pieces=sr(header),terrain=scene.base+scene.terrain_base;
        const auto pmax=std::uint64_t(positions)+24ull*pieces,imax=std::uint64_t(indices)+4ull*pieces;
        if(pmax>0x200000||imax>0x200000||std::uint64_t(terrain)+104ull*scene.terrain_count>std::uint64_t(scene.base)+scene.bytes.size())throw std::runtime_error("Cell current piece/terrain layout unavailable");
        for(unsigned q=0;q<next.portal.processed;++q){const auto entry=0x83854+28*q,desc=qr(entry),start=tr(desc+4,2),count=tr(desc+2,1);
            const native_portal_detail::Plane left{qr(entry+4),qr(entry+8),qr(entry+12)},right{qr(entry+16),qr(entry+20),qr(entry+24)};
            for(unsigned c=0;c<count;++c){const auto cell=tr(trop.tail+2*(start+c),2);
                if(std::uint64_t(cell)*4+4>std::uint64_t(scene.map.cells)*4||std::uint64_t(cell)*2+2>next.cells.bytes.size())throw std::runtime_error("Cell TROP tail outside current map id="+std::to_string(cell)+" descriptor="+std::to_string(desc)+" start="+std::to_string(start)+" item="+std::to_string(c));
                auto link=ar(grid+4*cell);
                while(link){if(++next.links>in.max_links)throw std::runtime_error("Cell linked-piece work budget unavailable");
                    const auto piece=ar(link),following=ar(link+4);link=following;
                    if(piece>=pieces)throw std::runtime_error("Cell piece outside current position/index tables");
                    const auto modelIndex=sr(indices+4*piece);
                    if(modelIndex>=scene.terrain_count)throw std::runtime_error("Cell model index outside current terrain table");
                    const auto model=terrain+104*modelIndex,position=positions+24*piece;
                    const auto px=sr(position+8)+sar(std::uint32_t(std::int32_t(view[6])),1),pz=sr(position+16)+sar(std::uint32_t(std::int32_t(view[8])),1);
                    bool admitted=false;
                    for(unsigned corner:{8u,16u,40u,48u}){const auto x=sar(px+std::uint32_t(std::int32_t(s16(sr(model+corner,2)))),7),z=sar(pz+std::uint32_t(std::int32_t(s16(sr(model+corner+4,2)))),7);
                        if(s32(native_portal_detail::dot(left,x,z))<=0||s32(native_portal_detail::dot(right,x,z))<=0){admitted=true;break;}}
                    if(!admitted){++next.culled;continue;}
                    emit(next.cells.coordinate+2*cell,next.stamp,2);++next.stamps;
                    if(!sr(model+84)){++next.empty_models;continue;}
                    const auto record=next.records.coordinate+next.candidates*32,vector=next.vectors.coordinate+next.candidates*16;
                    const auto translation=translated(view,t,{sr(position+8),sr(position+12),sr(position+16)});
                    for(unsigned axis=0;axis<3;++axis)emit(record+20+4*axis,translation[axis]);
                    const auto basis=(sr(position+2,2)>>5)&0x60;
                    for(unsigned j=0;j<4;++j){const auto v=word(next.rotated.data(),basis+4*j);emit(record+4*j,v);emit(record+4*j,v);}
                    emit(record+16,std::uint32_t(std::int32_t(s16(word(next.rotated.data(),basis+16,2)))),2);
                    for(unsigned j=0;j<4;++j){const auto at=position+8+4*j;
                        if(at<scene.base||std::uint64_t(at-scene.base)+4>scene.bytes.size()||scene.bytes.size()!=scene.known_bytes.size())throw std::runtime_error("Cell copied position extent unavailable");
                        unsigned mask=0;for(unsigned k=0;k<4;++k){const auto known=scene.known_bytes[at-scene.base+k];if(known>1)throw std::runtime_error("Cell copied position known mask invalid");mask|=known<<k;}
                        emit(vector+4*j,word(scene.bytes.data(),at-scene.base),4,mask);}
                    emit(record+18,piece,2);++next.candidates;emit(0x7c794,next.candidates);
                }
            }
        }
        out=std::move(next);return true;
    }catch(const std::exception& e){error=e.what();return false;}
}
}
