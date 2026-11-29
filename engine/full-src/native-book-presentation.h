#pragma once
#include "native-story-book.h"
#include "renderer_d3d11.h"
#include <algorithm>
namespace hp1native {
enum class NativeBookSurface { Hidden,Upper,Lower,Paper };
struct NativeBookQuadMaterial {
    NativeBookSurface surface=NativeBookSurface::Hidden;
    unsigned x=0,y=0,width=0,height=0;
};
// Exact texture selections/texel extents of156F8's two passes. Projection and
//lighting are handled by the native backend, not guest GPU packets.
inline bool native_book_quad_material(unsigned geometry,bool background,bool front,unsigned column,unsigned row,NativeBookQuadMaterial& out){
    if(column>=32||row>=12)return false;
    NativeBookQuadMaterial next;
    if(background){if(column>=16)next={NativeBookSurface::Lower,(column-16)*32,row*20,32,20};}
    else if(!geometry||column>=16){
        if(!front||(!geometry&&column<16))next={NativeBookSurface::Paper,0,0,32,32};
        else next={NativeBookSurface::Upper,geometry?column*16:(column-16)*32,row*20,geometry?16u:32u,20};
    }
    out=next;return true;
}
// Modern face-on backend for the actual retained animated/base grids. Source
//15114 camera projection/14894 lighting are still separate recovery work.
// Atlas coordinates are native texture storage, not simulated VRAM.
inline bool make_native_book_presentation_mesh(const NativeBookDisplayPose& pose,Mesh& out,std::string& error){
    if(pose.animated_grid.size()!=3432||pose.animated_known.size()!=3432||pose.base_grid.size()!=3432||pose.base_known.size()!=3432){error="Native book retained grid extent unavailable";return false;}
    Mesh next;next.texture_width=1024;next.texture_height=512;next.rgba.assign(1024*512*4,0);
    const auto copy=[&](const std::shared_ptr<const NativeStoryImage>& image,unsigned x,unsigned y,unsigned width,unsigned height,NativeStoryImageKind kind){
        if(!image||image->kind!=kind||image->width!=width||image->height!=height||image->rgba.size()!=width*height*4)return false;
        for(unsigned row=0;row<height;++row)std::copy_n(image->rgba.begin()+row*width*4,width*4,next.rgba.begin()+4*((y+row)*1024+x));
        return true;
    };
    if(!copy(pose.upper,0,0,512,240,NativeStoryImageKind::Story)||!copy(pose.page,512,0,32,32,NativeStoryImageKind::Page)||
       (pose.lower&&!copy(pose.lower,0,256,512,240,NativeStoryImageKind::Story))){error="Native book image/CLUT slice unavailable";return false;}
    for(unsigned pass=0;pass<2;++pass){
        const bool background=pass==0;const auto& grid=background?pose.base_grid:pose.animated_grid;
        const auto& known=background?pose.base_known:pose.animated_known;
        for(unsigned row=0;row<12;++row)for(unsigned column=0;column<32;++column){
            std::array<std::array<std::int32_t,3>,4> positions{};bool front=true;
            const bool hidden=(background&&(column<16||!pose.lower))||(!background&&pose.flip_geometry&&column<16);
            if(!hidden){
                const unsigned vertices[]{33*row+column,33*row+column+1,33*(row+1)+column,33*(row+1)+column+1};
                for(unsigned v=0;v<4;++v)for(unsigned axis=0;axis<3;++axis){const auto at=8*vertices[v]+2*axis;
                    if(!known[at]||!known[at+1]){error="Native book consumed render vertex unknown";return false;}
                    const auto value=std::uint32_t(grid[at])|(std::uint32_t(grid[at+1])<<8);positions[v][axis]=value<32768?std::int32_t(value):std::int32_t(value)-65536;
                }
                const auto ax=std::int64_t(positions[1][0])-positions[0][0],az=std::int64_t(positions[1][2])-positions[0][2];
                const auto bx=std::int64_t(positions[2][0])-positions[0][0],bz=std::int64_t(positions[2][2])-positions[0][2];front=ax*bz-az*bx>0;
            }
            NativeBookQuadMaterial material;
            if(!native_book_quad_material(pose.flip_geometry,background,front,column,row,material))return false;
            // An initial, never-loaded lower surface is not manufactured as a
            //game image. It emits no draw until the actual mode1 load occurs.
            if(hidden)material.surface=NativeBookSurface::Hidden;
            const auto base=std::uint32_t(next.vertices.size());
            for(unsigned v=0;v<4;++v){
                if(material.surface==NativeBookSurface::Hidden){next.vertices.push_back({0,0,0,0,0});continue;}
                const auto atlasX=material.surface==NativeBookSurface::Paper?512u:0u,atlasY=material.surface==NativeBookSurface::Lower?256u:0u;
                const auto u=float(atlasX+material.x)+0.5f+float((v&1)?material.width-1:0),vv=float(atlasY+material.y)+0.5f+float((v&2)?material.height-1:0);
                next.vertices.push_back({float(positions[v][0]-1024)/1024.0f,-float(positions[v][2])/768.0f,0.5f-float(positions[v][1])/8192.0f,u/1024.0f,vv/512.0f});
            }
            for(unsigned index:{0u,1u,2u,1u,3u,2u})next.indices.push_back(base+index);
        }
    }
    out=std::move(next);error.clear();return true;
}
}
