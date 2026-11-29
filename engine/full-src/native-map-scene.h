#pragma once
#include "native-map-piece-mesh.h"
#include "dpsx_load_prefix.h"
#include "scene_asset.h"
#include "tpsx_image.h"
#include "native-map-colour.h"
#include <algorithm>
#include <set>
#include <map>
#include <limits>
namespace hp1native {
// Build the initial terrain directly from this owned DPSX and decoded TPSX.
// Keep UV rows for every terrain model, including later piece replacements.
// No OBJ, PNG, guest CPU, or inferred map/texture identifiers.
inline bool build_native_map_scene(const DpsxLoadPrefixSnapshot& scene,const TpsxImage& image,
    SceneAsset& out,std::string& error,std::vector<std::array<std::uint32_t,2>>* provenance=nullptr){
    const auto fail=[&](const char* why){error=why;return false;};
    const auto& bytes=scene.bytes;
    const auto room=[&](std::uint64_t at,std::uint64_t count){return at<=bytes.size()&&count<=bytes.size()-at;};
    const auto half=[&](std::uint64_t at){return std::uint16_t(bytes[std::size_t(at)]|unsigned(bytes[std::size_t(at)+1])<<8);};
    const auto word=[&](std::uint64_t at){std::uint32_t v=0;for(unsigned k=0;k<4;++k)v|=std::uint32_t(bytes[std::size_t(at)+k])<<(8*k);return v;};
    if(!scene.known||!scene.map.present||!scene.map.pieces||scene.map.pieces>65535||
       !room(scene.map.positions,24ull*scene.map.pieces)||!room(scene.map.model_indices,4ull*scene.map.pieces)||
       !valid_tpsx_image_extent(image)||image.stored_descriptor_count>image.descriptors.size())
        return fail("Direct map requires bounded owned DPSX/TPSX resources");
    std::set<std::uint16_t> used;
    for(const auto& m:scene.terrain_models){
        if(!room(m.faces,12ull*m.face_count))return fail("Direct map terrain faces outside DPSX");
        for(std::uint32_t f=0;f<m.face_count;++f){const auto id=half(m.faces+12ull*f+8);
            if(id>=image.stored_descriptor_count)return fail("Direct map texture outside stored TPSX descriptors");
            used.insert(id);}
    }
    struct Tile{unsigned x=0,y=0,left=0,top=0,width=0,height=0;};
    std::vector<Tile> tiles(image.stored_descriptor_count);
    constexpr unsigned width=1024,maxHeight=8192;
    constexpr unsigned xs[4]={0,4,8,10},ys[4]={1,5,9,11};
    unsigned x=0,y=0,rowHeight=0;
    for(auto id:used){const auto& d=image.descriptors[id];unsigned left=255,right=0,top=255,bottom=0;
        for(unsigned c=0;c<4;++c){left=std::min(left,unsigned(d[xs[c]]));right=std::max(right,unsigned(d[xs[c]]));top=std::min(top,unsigned(d[ys[c]]));bottom=std::max(bottom,unsigned(d[ys[c]]));}
        const auto w=right-left+1,h=bottom-top+1;
        if(x+w+2>width){x=0;y+=rowHeight;rowHeight=0;}
        if(y+h+2>maxHeight)return fail("Direct map atlas exceeds native texture limit");
        tiles[id]={x,y,left,top,w,h};x+=w+2;rowHeight=std::max(rowHeight,h+2);
    }
    const unsigned height=y+rowHeight;if(!height)return fail("Direct map has no terrain textures");
    SceneAsset next;std::vector<std::array<std::uint32_t,2>> origins;
    next.mesh.texture_width=width;next.mesh.texture_height=height;
    next.mesh.rgba.resize(std::size_t(width)*height*4);next.texcoords.resize(std::size_t(image.stored_descriptor_count)*4);
    for(auto id:used){const auto& d=image.descriptors[id];const auto& t=tiles[id];
        for(unsigned c=0;c<4;++c)next.texcoords[4u*id+c]={(float(t.x+1+d[xs[c]]-t.left)+.5f)/width,(float(t.y+1+d[ys[c]]-t.top)+.5f)/height};
        for(unsigned iy=0;iy<t.height+2;++iy)for(unsigned ix=0;ix<t.width+2;++ix){
            TpsxPixel pixel;if(!sample_tpsx_pixel(image,d,t.left+(ix?std::min(ix-1,t.width-1):0),t.top+(iy?std::min(iy-1,t.height-1):0),pixel,error))return false;
            const auto offset=(std::size_t(t.y+iy)*width+t.x+ix)*4;
            std::copy(pixel.rgba.begin(),pixel.rgba.end(),next.mesh.rgba.begin()+std::ptrdiff_t(offset));
        }
    }
    for(std::uint32_t p=0;p<scene.map.pieces;++p){
        const auto id=word(scene.map.model_indices+4ull*p);
        if(id>=scene.terrain_models.size())return fail("Direct map piece model outside terrain models");
        const auto& m=scene.terrain_models[id];NativeMapPieceMesh piece;
        if(!build_native_map_piece_mesh(bytes,scene.map.positions+24ull*p,m.vertices,m.vertex_count,m.faces,m.face_count,next.texcoords,false,piece,error))return false;
        if(next.mesh.vertices.size()+piece.vertices.size()>std::numeric_limits<std::uint32_t>::max())return fail("Direct map vertex count exceeds native index range");
        const auto base=std::uint32_t(next.mesh.vertices.size());
        if(provenance)for(auto vertex:piece.model_vertex)origins.push_back({p,vertex});
        for(const auto& v:piece.vertices){
            next.vertex_position.push_back(std::uint32_t(next.positions.size()));next.positions.push_back({v.x,v.y,v.z});
            if(next.positions.size()==1)next.minimum=next.maximum={v.x,v.y,v.z};
            else {next.minimum.x=std::min(next.minimum.x,v.x);next.minimum.y=std::min(next.minimum.y,v.y);next.minimum.z=std::min(next.minimum.z,v.z);
                  next.maximum.x=std::max(next.maximum.x,v.x);next.maximum.y=std::max(next.maximum.y,v.y);next.maximum.z=std::max(next.maximum.z,v.z);}
        }
        next.mesh.vertices.insert(next.mesh.vertices.end(),piece.vertices.begin(),piece.vertices.end());
        for(auto index:piece.indices)next.mesh.indices.push_back(base+index);
        next.source_vertices+=m.vertex_count;next.source_faces+=m.face_count;
    }
    if(next.mesh.indices.empty())return fail("Direct map has no drawable faces");
    out=std::move(next);if(provenance)provenance->swap(origins);error.clear();return true;
}
// Source identity resolves coincident positions without the exporter's geometric search.
inline bool bind_native_map_scene_colours(const DpsxLoadPrefixSnapshot& scene,
    const std::vector<std::array<std::uint32_t,2>>& origins,NativeMapColourBinding& out,std::string& error){
    NativeMapColourBinding next;
    if(!bind_native_map_colours(scene,{},{},{},next,error))return false;
    std::map<std::uint64_t,std::int32_t> indices;
    for(std::size_t i=0;i<next.vertices.size();++i){const auto& v=next.vertices[i];indices[(std::uint64_t(v.piece)<<32)|v.vertex]=std::int32_t(i);}
    for(const auto& origin:origins){
        const auto it=indices.find((std::uint64_t(origin[0])<<32)|origin[1]);
        if(it==indices.end()){next.position_vertex.push_back(-1);++next.unmatched;}
        else {next.position_vertex.push_back(it->second);++next.matched;}
    }
    out=std::move(next);error.clear();return true;
}
}
