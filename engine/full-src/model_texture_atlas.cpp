#include "model_texture_atlas.h"
#include <algorithm>
#include <map>
#include <utility>
namespace hp1native {
bool prepare_model_texture_atlas(const ActorArchive& archive,std::uint32_t model,const ActorRenderMesh& pose,
    const ModelTextureOverlay& overlay,const TpsxImage& image,ModelTextureAtlas& out,std::string& error){
    const auto fail=[&](const char* why){error=why;return false;};
    if(!validate_model_texture_overlay(overlay,overlay.owner,overlay.lifetime,error))return false;
    if(!overlay.ready||!overlay.owner||!overlay.lifetime||model>=archive.models.size()||model>=overlay.face_textures.size()||
        overlay.face_textures[model].size()!=archive.models[model].faces.size())return fail("Atlas model ownership/face binding differs");
    if(image.stored_descriptor_count!=overlay.temporary_base||image.descriptors.size()!=overlay.descriptors.size())return fail("Atlas image/descriptor pool binding differs");
    // Immutable authored descriptors identify the resident source image.
    // Current overlay descriptors are intentionally changed by2344C and42270;
    // their UV/CLUT/page select texels from that same immutable image below.
    if(archive.textures.size()!=image.stored_descriptor_count)return fail("Atlas authored descriptor extent differs");
    for(unsigned i=0;i<overlay.temporary_base;++i)if(image.descriptors[i]!=archive.textures[i].raw)return fail("Atlas original descriptor provenance differs");
    struct Tile {unsigned x=0,y=0,left=0,top=0,width=0,height=0;};
    std::map<std::uint16_t,Tile> tiles;
    constexpr unsigned width=1024,max_height=4096;
    unsigned x=0,y=0,row_height=0;
    const unsigned xs[4]={0,4,8,10},ys[4]={1,5,9,11};
    for(auto id:overlay.face_textures[model]){
        if(id>=overlay.descriptors.size())return fail("Atlas descriptor missing");
        if(tiles.count(id))continue;
        const auto& d=overlay.descriptors[id];
        unsigned left=255,right=0,top=255,bottom=0;
        for(unsigned i=0;i<4;++i){left=std::min(left,unsigned(d[xs[i]]));right=std::max(right,unsigned(d[xs[i]]));top=std::min(top,unsigned(d[ys[i]]));bottom=std::max(bottom,unsigned(d[ys[i]]));}
        const auto w=right-left+1,h=bottom-top+1;
        if(x+w+2>width){x=0;y+=row_height;row_height=0;}
        if(y+h+2>max_height)return fail("Atlas packing exceeds bounded height");
        tiles[id]={x,y,left,top,w,h};x+=w+2;row_height=std::max(row_height,h+2);
    }
    const auto height=y+row_height;
    if(!height)return fail("Atlas has no faces");
    ModelTextureAtlas result;result.width=width;result.height=height;result.mesh=pose;
    result.rgba.resize(std::size_t(width)*height*4);result.stp.resize(std::size_t(width)*height);
    for(const auto& item:tiles){const auto& tile=item.second;const auto& d=overlay.descriptors[item.first];
        for(unsigned iy=0;iy<tile.height+2;++iy)for(unsigned ix=0;ix<tile.width+2;++ix){
            const auto local_x=tile.left+(ix?std::min(ix-1,tile.width-1):0);
            const auto local_y=tile.top+(iy?std::min(iy-1,tile.height-1):0);
            TpsxPixel pixel;if(!sample_tpsx_pixel(image,d,local_x,local_y,pixel,error))return false;
            const auto offset=std::size_t(tile.y+iy)*width+tile.x+ix;
            std::copy(pixel.rgba.begin(),pixel.rgba.end(),result.rgba.begin()+static_cast<std::ptrdiff_t>(offset*4));
            result.stp[offset]=pixel.stp?1:0;
        }
    }
    std::size_t vertex=0,triangle=0,index=0;
    constexpr unsigned perimeter[4]={1,0,2,3};
    for(std::size_t f=0;f<archive.models[model].faces.size();++f){
        const auto& face=archive.models[model].faces[f];const auto id=overlay.face_textures[model][f];
        const auto& d=overlay.descriptors[id];const auto& tile=tiles.at(id);
        const unsigned vertices=face.quad()?4:3,triangles=face.quad()?2:1;
        if(vertex+vertices>pose.vertices.size()||triangle+triangles>pose.triangle_textures.size()||triangle+triangles>pose.triangle_flags.size()||index+triangles*3>pose.indices.size())return fail("Atlas face-expanded topology truncated");
        const std::uint32_t expected[6]={std::uint32_t(vertex),std::uint32_t(vertex+1),std::uint32_t(vertex+2),std::uint32_t(vertex),std::uint32_t(vertex+2),std::uint32_t(vertex+3)};
        for(unsigned i=0;i<triangles*3;++i)if(pose.indices[index+i]!=expected[i])return fail("Atlas mesh topology differs");
        for(unsigned i=0;i<vertices;++i){const auto p=perimeter[i];
            auto& v=result.mesh.vertices[vertex+i];
            v.u=(float(tile.x+1+d[xs[p]]-tile.left)+0.5f)/width;
            v.v=(float(tile.y+1+d[ys[p]]-tile.top)+0.5f)/height;
        }
        for(unsigned i=0;i<triangles;++i){result.mesh.triangle_textures[triangle+i]=id;result.mesh.triangle_flags[triangle+i]=face.flags;}
        vertex+=vertices;triangle+=triangles;index+=triangles*3;
    }
    if(vertex!=pose.vertices.size()||triangle!=pose.triangle_textures.size()||triangle!=pose.triangle_flags.size()||index!=pose.indices.size())return fail("Atlas mesh has unbound trailing topology");
    out=std::move(result);error.clear();return true;
}
}
