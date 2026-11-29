#pragma once
#include "native-source-projection.h"
#include "native-story-book.h"
namespace hp1native {
// Whole15114 consumed-number port. Camera is an already qualified current
// source view; book translation and level byte remain in the same book owner.
// Projection writes the column-major13x33 screen/depth arrays, preserving
// both colour strips and all other primitive bytes. No gameplay tick occurs.
inline bool project_native_book_grid(const SourceCameraTables& tables,const NativeSourceProjection& camera,
    NativeStoryBookSnapshot& book,std::string& error){
    using namespace native_cell_detail;
    if(!tables.ready||!book.initialized||!book.loaded||!book.generation||book.grid.size()!=3432||book.grid_known.size()!=3432||
       book.primitive_storage.size()!=5280||book.primitive_known.size()!=5280){error="Book15114 current owner/grid/primitive extent unavailable";return false;}
    std::array<std::uint32_t,3> position{};std::uint32_t level=0;
    for(unsigned axis=0;axis<3;++axis)if(!story_read(book,4*axis,4,position[axis])){error="Book15114 translation unknown";return false;}
    if(!story_read(book,0x22,1,level)){error="Book15114 level byte unknown";return false;}
    for(unsigned v=0;v<429;++v)for(unsigned b=0;b<6;++b)if(!book.grid_known[8*v+b]){error="Book15114 consumed grid coordinate unknown";return false;}
    NativeSourceProjection view=camera;view.translation=translated(camera.rotation,camera.translation,position);
    if(level==9){
        // Actual778C8 identity template, then the fixed source Ry, then3/4
        // scale. Each matrix product saturates its IR halves independently.
        const auto sine=tables.eye_sine[0xf30/2],cosine=tables.eye_sine[0x1730/2];
        const std::array<std::int16_t,9> turn{cosine,0,sine,0,4096,0,s16(0u-std::uint32_t(sine)),0,cosine};
        const auto multiply=[](const std::array<std::int16_t,9>& a,const std::array<std::int16_t,9>& b){
            std::array<std::int16_t,9> out{};
            for(unsigned row=0;row<3;++row)for(unsigned col=0;col<3;++col){
                std::int64_t sum=0;for(unsigned k=0;k<3;++k)sum+=std::int64_t(a[3*row+k])*b[3*k+col];
                out[3*row+col]=std::int16_t(std::clamp<std::int64_t>(floor12(sum),-32768,32767));
            }
            return out;
        };
        view.rotation=multiply(multiply(camera.rotation,turn),{3072,0,0,0,3072,0,0,0,3072});
    }
    try{
        auto primitives=book.primitive_storage,known=book.primitive_known;
        const auto put=[&](unsigned at,std::uint32_t value){for(unsigned b=0;b<4;++b){primitives[at+b]=std::uint8_t(value>>(8*b));known[at+b]=1;}};
        for(unsigned row=0;row<13;++row)for(unsigned col=0;col<33;++col){
            const auto at=8*(row*33+col);std::array<std::int16_t,3> vertex{};
            for(unsigned axis=0;axis<3;++axis)vertex[axis]=s16(word(book.grid.data(),at+2*axis,2));
            const auto point=project_native_source_point(view,vertex);
            const auto y=sar(std::uint32_t(std::int32_t(point.y)),1)+sar(std::uint32_t(std::int32_t(point.y)),3);
            const auto out=52*col+4*row;
            put(out,std::uint32_t(std::uint16_t(point.x))|(std::uint32_t(std::uint16_t(y))<<16));
            put(1716+out,point.depth);
        }
        book.primitive_storage.swap(primitives);book.primitive_known.swap(known);error.clear();return true;
    }catch(const std::exception& e){error=e.what();return false;}
}
}
