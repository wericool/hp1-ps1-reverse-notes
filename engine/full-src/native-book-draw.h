#pragma once
#include "native-book-current-update.h"
#include "native-book-lighting.h"
#include "native-book-projection.h"
#include "native-actor-normal-packets.h"
namespace hp1native {
struct NativeBookDrawInput {
    NativeSourceProjection camera;
    NativeOrderingTable table;
    std::uint64_t generation=0,sequence=0;
    std::uint32_t cursor=0,capacity=0;
    bool camera_known=false,cursor_known=false;
};
struct NativeBookDrawPlan {
    NativeStoryBookSnapshot book;
    NativeBookUpdateEffects effects;
    NativeActorNormalPacketPlan packets;
    unsigned animated_quads=0,base_quads=0,front_quads=0,back_quads=0;
};
// Complete155F8 producer: one14CA8,animated draw,14544 reset,base draw.
// Device image transfers remain typed14CA8 effects; no source process fields
// or clocks are manufactured. Caller publishes this candidate atomically.
inline bool plan_native_book_draw(const SourceCameraTables& tables,const NativeDistance12CProfile& sqrt,
    const NativeBookLightingProfile& lighting,const NativeStoryBookSnapshot& book,
    const NativeBookDrawInput& in,NativeBookDrawPlan& out,std::string& error){
    using namespace native_cell_detail;
    if(!in.camera_known||!in.cursor_known||!in.generation||in.generation!=book.generation||in.sequence<=book.sequence||
       (in.cursor&3u)||in.cursor<0x88744u||std::uint64_t(in.cursor)+in.capacity>0x200000u){error="Book155F8 current camera/arena/generation/order unavailable";return false;}
    try{
        NativeBookDrawPlan next;next.book=book;next.packets.table=in.table;next.packets.cursor=in.cursor;
        if(!update_native_current_book(tables,sqrt,in.sequence,next.book,error,&next.effects)||
           !light_native_book_grid(lighting,next.book.grid,next.book.grid_known,next.book.primitive_storage,next.book.primitive_known,error)||
           !project_native_book_grid(tables,in.camera,next.book,error))return false;
        const auto read=[&](unsigned at,unsigned width=4){
            if(at+width>next.book.primitive_storage.size())throw std::runtime_error("Book155F8 primitive read outside owner");
            for(unsigned b=0;b<width;++b)if(!next.book.primitive_known[at+b])throw std::runtime_error("Book155F8 consumed primitive unknown");
            return word(next.book.primitive_storage.data(),at,width);
        };
        const auto emit=[&](unsigned off,unsigned width,std::uint32_t value){
            const auto at=std::uint64_t(next.packets.cursor-in.cursor)+off;
            if(at+width>in.capacity)throw std::runtime_error("Book155F8 packet store exceeds current arena");
            next.packets.writes.push_back({std::uint32_t(at),value,width});
            next.packets.high_water=std::max(next.packets.high_water,std::uint32_t(at+width));
        };
        const auto draw=[&](bool base){
            std::uint32_t geometry=0;
            if(!story_read(next.book,0x1f,1,geometry))throw std::runtime_error("Book155F8 geometry unknown");
            const unsigned first=base?16:geometry?16:0;
            for(unsigned row=0;row<12;++row)for(int col=31;col>=int(first);--col){
                if(std::uint64_t(next.packets.cursor-in.cursor)+52>in.capacity)throw std::runtime_error("Book155F8 complete packet exceeds current arena");
                const unsigned xyAt[]{52*unsigned(col)+4*row,52*unsigned(col+1)+4*row,
                                      52*unsigned(col)+4*(row+1),52*unsigned(col+1)+4*(row+1)};
                std::array<std::uint32_t,4> xy{};std::uint32_t depth=0;
                for(unsigned v=0;v<4;++v){xy[v]=read(xyAt[v]);depth+=read(1716+xyAt[v]);}
                const auto x=[&](unsigned v){return std::int64_t(s16(xy[v]));};
                const auto y=[&](unsigned v){return std::int64_t(s16(xy[v]>>16));};
                const bool front=base||((x(1)-x(0))*(y(3)-y(0))-(y(1)-y(0))*(x(3)-x(0))>0);
                const auto colours=front?3432u:5148u;
                const auto c0=read(colours+4*unsigned(col)),c1=read(colours+4*unsigned(col+1));
                emit(4,4,c0);emit(16,4,c1);emit(28,4,c0);emit(40,4,c1);
                unsigned clut=0x7fe0,tpage=0x9b,u0=0,u1=31,v0=0,v1=31;
                if(base||(front&&(geometry||col>=16))){
                    clut=base?0x7ff0:0x3ff0;const unsigned column=geometry&&!base?unsigned(col):unsigned(col-16);
                    const unsigned tx=768+column*(geometry&&!base?8:16),tu=column*(geometry&&!base?16:32);
                    const unsigned ty=20*row+(base?256:0);
                    tpage=((tx&1023)>>6)|0x80|((ty&0x100)>>4)|((ty&0x200)<<2);
                    u0=tu&127;u1=(tu+(geometry&&!base?15:31))&127;v0=ty&255;v1=(ty+19)&255;
                }
                emit(14,2,clut);emit(26,2,tpage);
                for(unsigned v=0;v<4;++v){emit(12+12*v,1,(v&1)?u1:u0);emit(13+12*v,1,(v&2)?v1:v0);emit(8+12*v,4,xy[v]);}
                emit(3,1,12);emit(7,1,0x3c);
                auto bucket=s32(sar((depth>>2)-16*unsigned(col)-(base?64:128),5));
                if(bucket>256)bucket=224+s32(sar(std::uint32_t(bucket),3));
                if(bucket<0||bucket>=1024||!next.packets.table.known.test(unsigned(bucket)))throw std::runtime_error("Book155F8 depth bucket outside known current OT");
                const auto old=next.packets.table.words[unsigned(bucket)];
                emit(0,4,0x0c000000u|(old&0xffffffu));
                next.packets.table.words[unsigned(bucket)]=(old&0xff000000u)|(next.packets.cursor&0xffffffu);
                next.packets.cursor+=52;++next.packets.emitted;
                if(base)++next.base_quads;else ++next.animated_quads;
                if(front)++next.front_quads;else ++next.back_quads;
            }
        };
        auto pose=std::make_shared<NativeBookDisplayPose>();pose->generation=next.book.generation;pose->sequence=in.sequence;
        pose->animated_grid=next.book.grid;pose->animated_known=next.book.grid_known;
        std::uint32_t geometry=0;if(!story_read(next.book,0x1f,1,geometry)){error="Book155F8 display geometry unknown";return false;}
        pose->flip_geometry=std::uint8_t(geometry);pose->upper=next.book.upper_story;pose->lower=next.book.lower_story;pose->page=next.book.page;
        draw(false);
        if(!reset_native_book_grid(tables,sqrt,next.book,error)||!project_native_book_grid(tables,in.camera,next.book,error)||
           !light_native_book_grid(lighting,next.book.grid,next.book.grid_known,next.book.primitive_storage,next.book.primitive_known,error))return false;
        draw(true);
        pose->base_grid=next.book.grid;pose->base_known=next.book.grid_known;next.book.presentation=std::move(pose);
        out=std::move(next);error.clear();return true;
    }catch(const std::exception& e){error=e.what();return false;}
}
}
