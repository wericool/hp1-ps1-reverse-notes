#pragma once
#include "dpsx_load_prefix.h"
#include "native_math.h"
#include <array>
#include <cmath>
#include <cstdint>
#include <unordered_map>
#include <vector>
namespace hp1native {
// r607: the PS1 map vertex colours. The loaded DPSX keeps, per map piece j, a colour stream (table [header+84], entry j ->
// frames of vertex_count RGBA words; 0x18EA4 / 0x18EFC): frame 0 is the normal colour, further frames are the alternatives the
// 0x13E relight (55F3C: frame 2 = lerp(frame 1, frame 0, intensity), byte 7 flag 0x80 / 0x40) and the type-1 animation select.
// A piece is placed by its 24-byte row (+2 rotation bits 10..11, +8 / +0xC / +0x10 position) as in 1E368: rotation 0 (x, z),
// 1 (z, -x), 2 (-x, -z), 3 (-z, x). The Windows map mesh is the derived OBJ, so each OBJ position is bound to the piece vertex
// at the same source position (exact integer match); unmatched positions keep the neutral 128.
struct NativeMapPieceVertex {std::uint32_t piece=0,vertex=0,colour_offset=0;};
struct NativeMapColourBinding {
    bool known=false;
    std::uint32_t pieces=0,piece_vertices=0,coloured_pieces=0,matched=0,unmatched=0,ambiguous=0,unresolved=0;
    std::vector<std::int32_t> position_vertex; // per OBJ position: index into vertices, -1 = none
    std::vector<NativeMapPieceVertex> vertices;
    std::vector<std::array<std::int32_t,3>> world;
    std::vector<std::array<std::uint32_t,2>> piece_stream; // per piece: colour stream offset in the DPSX bytes, vertex count (0 = none)
};
// 1E368 frame select for one piece from its stream byte 7 (vertex 1 code byte): type (& 0x3F) 1 -> [0x78A08] 1 / 3 = frame 1 / 2,
// type 2 -> bits 6..7 (the 0x13E flags 0x40 / 0x80) = frame 1 / 2, otherwise frame 0.
inline unsigned native_map_colour_frame(std::uint8_t byte7,std::uint32_t word78a08)noexcept{
    const unsigned type=byte7&0x3fu;
    if(type==1)return word78a08==1?1u:word78a08==3?2u:0u;
    if(type==2){const unsigned hi=byte7>>6;return hi==1?1u:hi==2?2u:0u;}
    return 0;
}
// 55F3C per channel: GTE DPCS sf=1 with RGB = frame 1 byte, FC = frame 0 byte << 4, IR0 = intensity -> lerp toward frame 0.
inline std::uint8_t native_map_dpcs_55f3c(std::uint8_t frame1,std::uint8_t frame0,std::int32_t intensity)noexcept{
    const std::int64_t ir0=std::int16_t(std::uint16_t(intensity));
    const std::int64_t mac=std::int64_t(frame1)*65536;
    std::int64_t ir=(std::int64_t(frame0)*16*4096-mac)>>12;if(ir<-0x8000)ir=-0x8000;if(ir>0x7fff)ir=0x7fff;
    std::int64_t out=((ir*ir0+mac)>>12)>>4;if(out<0)out=0;if(out>255)out=255;
    return std::uint8_t(out);
}
// 3F5B4 replay over the current scene: per piece -1 untouched, else the byte 7 high bits it leaves (0, 0x40 or 0x80) and, for
// 0x80, the intensity of the frame 2 it computes. Calls apply in order (a later one overrides the pieces it reaches). The square
// walk is exact: radius ((2 + (b & 1)) << (((b >> 1) + 8) & 31)) + a (record +0x18 b, +0x14 a), n = ((r + 0x800) >> 12) + 1 cells
// around (x >> 12, z >> 12); a row index not below the grid height (unsigned) ends the call, a column not below the width ends
// the row; each cell list (grid [h+0x40], nodes piece / next) is walked.
struct NativeMapRelight {std::vector<std::int16_t> flag;std::vector<std::int32_t> intensity;};
inline bool native_map_relight_3f5b4(const DpsxLoadPrefixSnapshot& s,const NativeMapColourBinding& b,
    const std::vector<std::pair<std::uint32_t,std::int32_t>>& log,NativeMapRelight& out){
    out.flag.assign(b.piece_stream.size(),-1);out.intensity.assign(b.piece_stream.size(),0x1000);
    if(log.empty())return true;
    const auto room=[&](std::uint64_t at,std::uint64_t n){return at+n<=s.bytes.size();};
    const auto word=[&](std::uint64_t at){std::uint32_t v=0;for(unsigned k=0;k<4;++k)v|=std::uint32_t(s.bytes[std::size_t(at)+k])<<(8*k);return v;};
    const auto h=s.map.header;if(!room(h,152))return false;
    const std::uint32_t cols=word(h+0x10),rows=word(h+0x14),grid=word(h+0x40)-s.base;
    for(const auto& entry:log){
        const auto record=entry.first;const auto intensity=entry.second;
        const auto r0=std::uint64_t(record-s.base);if(record<s.base||!room(r0,32))return false;
        const auto bword=word(r0+0x18);const std::int32_t sb=std::int32_t(bword)>>1;
        const auto radius=std::int32_t((((bword&1u)+2u)<<((std::uint32_t(sb)+8u)&31u))+word(r0+0x14));
        const std::int32_t n=((radius+0x800)>>12)+1;if(n< -n)continue;
        const std::int32_t cx0=std::int32_t(word(r0))>>12,cz0=std::int32_t(word(r0+8))>>12;
        bool done=false;
        for(std::int32_t dz=-n;dz<=n&&!done;++dz){
            const std::int32_t cz=cz0+dz;if(std::uint32_t(cz)>=rows){done=true;break;}
            for(std::int32_t dx=-n;dx<=n;++dx){
                const std::int32_t cx=cx0+dx;if(std::uint32_t(cx)>=cols)break;
                if(cx<0||cz<0)continue;
                const auto cell=std::uint64_t(grid)+4ull*(std::uint64_t(cols)*std::uint32_t(cz)+std::uint32_t(cx));if(!room(cell,4))return false;
                std::uint32_t node=word(cell);
                for(unsigned guard=0;node&&guard<65536;++guard){
                    const auto at=std::uint64_t(node-s.base);if(node<s.base||!room(at,8))return false;
                    const auto piece=word(at);
                    if(piece<b.piece_stream.size()&&b.piece_stream[piece][1]){
                        const auto st=b.piece_stream[piece][0];if(!room(st,8))return false;
                        if(intensity==0)out.flag[piece]=0x40;
                        else if(intensity==0x1000)out.flag[piece]=0;
                        else if(s.bytes[st+3]==3){out.flag[piece]=0x80;out.intensity[piece]=intensity;}
                        else out.flag[piece]=0;
                    }
                    node=word(at+4);
                }
            }
        }
    }
    return true;
}
// Mesh vertex colours (R | G << 8 | B << 16 | 0xFF << 24) for the current frame selection (3 = the 55F3C frame 2 computed
// from frames 1 and 0 with that piece's relight intensity); false when a stream byte is outside.
inline bool native_map_vertex_colours(const NativeMapColourBinding& b,const std::vector<std::uint8_t>& bytes,
    const std::vector<std::uint32_t>& vertexPosition,const std::vector<std::uint8_t>& frames,std::vector<std::uint32_t>& out,
    const std::vector<std::int32_t>* intensity=nullptr){
    out.assign(vertexPosition.size(),0xff808080u);
    for(std::size_t mv=0;mv<vertexPosition.size();++mv){
        const auto p=vertexPosition[mv];if(p>=b.position_vertex.size()||b.position_vertex[p]<0)continue;
        const auto& v=b.vertices[std::size_t(b.position_vertex[p])];const auto& stream=b.piece_stream[v.piece];
        if(frames[v.piece]==3){
            const auto f0=std::uint64_t(stream[0])+4ull*v.vertex,f1=f0+std::uint64_t(stream[1])*4;
            if(!intensity||f1+3>bytes.size())return false;
            const auto i=(*intensity)[v.piece];
            out[mv]=std::uint32_t(native_map_dpcs_55f3c(bytes[f1],bytes[f0],i))|std::uint32_t(native_map_dpcs_55f3c(bytes[f1+1],bytes[f0+1],i))<<8|
                    std::uint32_t(native_map_dpcs_55f3c(bytes[f1+2],bytes[f0+2],i))<<16|0xff000000u;
            continue;
        }
        const auto at=std::uint64_t(stream[0])+std::uint64_t(frames[v.piece])*stream[1]*4+4ull*v.vertex;
        if(at+3>bytes.size())return false;
        out[mv]=std::uint32_t(bytes[at])|std::uint32_t(bytes[at+1])<<8|std::uint32_t(bytes[at+2])<<16|0xff000000u;
    }
    return true;
}
inline bool bind_native_map_colours(const DpsxLoadPrefixSnapshot& s,const std::vector<Vec3>& positions,
    const std::vector<std::uint32_t>& vertexPosition,const std::vector<std::uint32_t>& indices,NativeMapColourBinding& out,std::string& error){
    const auto room=[&](std::uint64_t at,std::uint64_t n){return at+n<=s.bytes.size();};
    const auto word=[&](std::uint64_t at){std::uint32_t v=0;for(unsigned b=0;b<4;++b)v|=std::uint32_t(s.bytes[std::size_t(at)+b])<<(8*b);return v;};
    const auto half=[&](std::uint64_t at){return std::int16_t(std::uint16_t(s.bytes[std::size_t(at)])|std::uint16_t(s.bytes[std::size_t(at)+1])<<8);};
    if(!s.known||!s.map.present||!room(s.map.header,152)){error="Map colours need the loaded DPSX map";return false;}
    NativeMapColourBinding next;const auto h=s.map.header;next.pieces=word(h);
    if(!(s.flags&0x8000u)){next.known=true;next.position_vertex.assign(positions.size(),-1);next.unmatched=std::uint32_t(positions.size());out=std::move(next);error.clear();return true;}
    const auto table=word(h+84)-s.base;
    if(!room(table,std::uint64_t(next.pieces)*4)||!room(s.map.positions,std::uint64_t(next.pieces)*24)||!room(s.map.model_indices,std::uint64_t(next.pieces)*4)){
        error="Map colour tables outside the loaded DPSX";return false;
    }
    std::unordered_map<std::uint64_t,std::vector<std::int32_t>> at;
    const auto key=[](std::int64_t x,std::int64_t y,std::int64_t z){
        return (std::uint64_t(std::uint32_t(x)&0x1fffff)<<42)|(std::uint64_t(std::uint32_t(y)&0x1fffff)<<21)|std::uint64_t(std::uint32_t(z)&0x1fffff);};
    for(std::uint32_t j=0;j<next.pieces;++j){
        const auto pointer=word(table+4ull*j);if(!pointer)continue;
        const auto model=word(s.map.model_indices+4ull*j);
        if(model>=s.terrain_models.size()){error="Map piece model index outside the terrain models";return false;}
        const auto& m=s.terrain_models[model];const auto colours=pointer-s.base;
        if(!room(m.vertices,std::uint64_t(m.vertex_count)*8)||!room(colours,std::uint64_t(m.vertex_count)*4)){error="Map piece vertex/colour stream outside the DPSX";return false;}
        ++next.coloured_pieces;
        if(next.piece_stream.size()<next.pieces)next.piece_stream.assign(next.pieces,{0,0});
        next.piece_stream[j]={colours,m.vertex_count};
        const auto row=s.map.positions+24ull*j;const unsigned rot=(std::uint16_t(half(row+2))>>10)&3;
        const std::int32_t px=std::int32_t(word(row+8)),py=std::int32_t(word(row+12)),pz=std::int32_t(word(row+16));
        for(std::uint32_t v=0;v<m.vertex_count;++v){
            const std::int32_t vx=half(m.vertices+8ull*v),vy=half(m.vertices+8ull*v+2),vz=half(m.vertices+8ull*v+4);
            std::int32_t rx=vx,rz=vz;
            if(rot==1){rx=vz;rz=-vx;}else if(rot==2){rx=-vx;rz=-vz;}else if(rot==3){rx=-vz;rz=vx;}
            const std::array<std::int32_t,3> w{px+rx,py+vy,pz+rz};
            const auto index=std::int32_t(next.vertices.size());
            next.vertices.push_back({j,v,colours+4u*v});next.world.push_back(w);++next.piece_vertices;
            at[key(w[0],w[1],w[2])].push_back(index);
        }
    }
    // Candidates per OBJ position; a face's corners lie in ONE piece, so a shared position takes the vertex of the piece that
    // every corner of a face using it can come from.
    std::vector<const std::vector<std::int32_t>*> candidates(positions.size(),nullptr);
    next.position_vertex.assign(positions.size(),-1);
    for(std::size_t i=0;i<positions.size();++i){
        const auto found=at.find(key(std::llround(double(positions[i].x)*1024.0),std::llround(double(positions[i].y)*1024.0),std::llround(double(positions[i].z)*1024.0)));
        if(found==at.end()){++next.unmatched;continue;}
        candidates[i]=&found->second;next.position_vertex[i]=found->second.front();++next.matched;
        if(found->second.size()>1)++next.ambiguous;
    }
    std::vector<std::uint8_t> settled(positions.size(),0);
    for(std::size_t t=0;t+2<indices.size();t+=3){
        std::array<std::uint32_t,3> p{};bool ok=true;
        for(unsigned c=0;c<3;++c){const auto mv=indices[t+c];if(mv>=vertexPosition.size()){ok=false;break;}p[c]=vertexPosition[mv];if(p[c]>=positions.size()||!candidates[p[c]])ok=false;}
        if(!ok)continue;
        bool need=false;for(unsigned c=0;c<3;++c)need=need||(candidates[p[c]]->size()>1&&!settled[p[c]]);
        if(!need)continue;
        for(const auto first:*candidates[p[0]]){
            const auto piece=next.vertices[std::size_t(first)].piece;std::array<std::int32_t,3> pick{first,-1,-1};
            for(unsigned c=1;c<3;++c)for(const auto other:*candidates[p[c]])if(next.vertices[std::size_t(other)].piece==piece){pick[c]=other;break;}
            if(pick[1]<0||pick[2]<0)continue;
            for(unsigned c=0;c<3;++c)if(!settled[p[c]]){next.position_vertex[p[c]]=pick[c];settled[p[c]]=1;}
            break;
        }
    }
    for(std::size_t i=0;i<positions.size();++i)if(candidates[i]&&candidates[i]->size()>1&&!settled[i])++next.unresolved;
    next.known=true;out=std::move(next);error.clear();return true;
}
}
