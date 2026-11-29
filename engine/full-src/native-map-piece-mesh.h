#pragma once
// r607 item 184: native mesh of ONE map piece built from the DPSX terrain model it currently uses (map+0x4C), so a piece
// swapped by ASL 0x10F / 0x10E (item 114 already updates the collision) also changes on screen. The map OBJ in
// extracted/assets/levels is the Argonaut export of the LOAD-TIME models (Model3DData._to_obj / to_batch_obj):
//   world model vertex = 8 bytes (x, y, z int16, u16 group flag); face = 12 bytes (v0, v1, v2, v3, texture, flags; 0x800 = quad);
//   piece position row (24 bytes): +2 rotation half (bits 10..11), +8 x, +12 y, +16 z; rotation 0 (x, z), 1 (z, -x),
//   2 (-x, -z), 3 (-z, x); OBJ unit = 1/1024; quad corners in OBJ order q1, q0, q2, q3 with UV rows 4t+2, 4t+1, 4t+3, 4t+4,
//   triangle t1, t0, t2 with rows 4t+2, 4t+1, 4t+3 (rows 1-based into the OBJ "vt" list, V already flipped by the importer).
// The builder reproduces exactly those faces (map-piece-mesh-check compares it with every piece of every level OBJ), so a
// swapped piece is drawn with the same texture atlas. Presentation only: no game state is read or written here.
#include "renderer_d3d11.h"
#include <array>
#include <cstdint>
#include <string>
#include <utility>
#include <vector>
namespace hp1native {
struct NativeMapPieceMesh {
    std::vector<Vertex> vertices;          // OBJ space (world / 1024), UV from the OBJ vt list
    std::vector<std::uint32_t> indices;    // triangles (quad fan c0 c1 c2 / c0 c2 c3 as the OBJ importer)
    std::vector<std::uint32_t> model_vertex; // per mesh vertex: DPSX model vertex index (colour stream slot)
};
// texture_ids_by_file_order: the exporter's (buggy for mixed lists) texture choice uses the n-th texture id of the FILE order
// for the n-th quad and then the tris; pass true to reproduce the OBJ exactly (oracle), false for each face's own id.
inline bool build_native_map_piece_mesh(const std::vector<std::uint8_t>& bytes,std::uint64_t positionRow,
    std::uint64_t vertexData,std::uint32_t vertexCount,std::uint64_t faceData,std::uint32_t faceCount,
    const std::vector<std::pair<float,float>>& texcoords,bool exporterTextureOrder,NativeMapPieceMesh& out,std::string& error){
    const auto room=[&](std::uint64_t at,std::uint64_t n){return at+n<=bytes.size();};
    const auto half=[&](std::uint64_t at){return std::int16_t(std::uint16_t(bytes[std::size_t(at)])|std::uint16_t(bytes[std::size_t(at)+1])<<8);};
    const auto uhalf=[&](std::uint64_t at){return std::uint16_t(std::uint16_t(bytes[std::size_t(at)])|std::uint16_t(bytes[std::size_t(at)+1])<<8);};
    const auto word=[&](std::uint64_t at){std::uint32_t v=0;for(unsigned b=0;b<4;++b)v|=std::uint32_t(bytes[std::size_t(at)+b])<<(8*b);return v;};
    if(!room(positionRow,24)||!room(vertexData,8ull*vertexCount)||!room(faceData,12ull*faceCount)){error="Map piece mesh outside the DPSX";return false;}
    const unsigned rot=(std::uint16_t(half(positionRow+2))>>10)&3;
    const std::int32_t px=std::int32_t(word(positionRow+8)),py=std::int32_t(word(positionRow+12)),pz=std::int32_t(word(positionRow+16));
    std::vector<std::array<float,3>> world(vertexCount);
    for(std::uint32_t v=0;v<vertexCount;++v){
        const std::int32_t vx=half(vertexData+8ull*v),vy=half(vertexData+8ull*v+2),vz=half(vertexData+8ull*v+4);
        std::int32_t rx=vx,rz=vz;
        if(rot==1){rx=vz;rz=-vx;}else if(rot==2){rx=-vx;rz=-vz;}else if(rot==3){rx=-vz;rz=vx;}
        world[v]={float(px+rx)/1024.f,float(py+vy)/1024.f,float(pz+rz)/1024.f};
    }
    struct Face{std::array<std::uint16_t,4> v;std::uint16_t tex;bool quad;};
    std::vector<Face> quads,tris;std::vector<std::uint16_t> fileTex;
    for(std::uint32_t f=0;f<faceCount;++f){const auto at=faceData+12ull*f;
        Face face{{uhalf(at),uhalf(at+2),uhalf(at+4),uhalf(at+6)},uhalf(at+8),(uhalf(at+10)&0x800u)!=0};
        fileTex.push_back(face.tex);(face.quad?quads:tris).push_back(face);}
    NativeMapPieceMesh next;
    const auto corner=[&](std::uint16_t v,std::uint32_t row)->bool{
        if(v>=vertexCount||row==0||row>texcoords.size())return false;
        const auto& p=world[v];const auto& t=texcoords[row-1];
        next.vertices.push_back({p[0],p[1],p[2],t.first,t.second});next.model_vertex.push_back(v);return true;};
    std::size_t ordinal=0;
    for(const auto* list:{&quads,&tris})for(const auto& face:*list){
        const std::uint32_t t=exporterTextureOrder?fileTex[ordinal]:face.tex;++ordinal;
        const auto base=std::uint32_t(next.vertices.size());
        const bool ok=face.quad?
            corner(face.v[1],4*t+2)&&corner(face.v[0],4*t+1)&&corner(face.v[2],4*t+3)&&corner(face.v[3],4*t+4):
            corner(face.v[1],4*t+2)&&corner(face.v[0],4*t+1)&&corner(face.v[2],4*t+3);
        if(!ok){error="Map piece face vertex or texture row outside the model / OBJ UV list";return false;}
        next.indices.insert(next.indices.end(),{base,base+1,base+2});
        if(face.quad)next.indices.insert(next.indices.end(),{base,base+2,base+3});
    }
    out=std::move(next);error.clear();return true;
}
}
