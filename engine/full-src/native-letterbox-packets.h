#pragma once
#include <array>
#include <cstdint>
#include <filesystem>
#include <fstream>
#include <string>
#include <vector>
namespace hp1native {
// Scalar30498 and its exact opaque-black, OT1 calls to2B258. This plan
// deliberately does not claim the other HUD callbacks inside30394.
inline std::uint32_t native_letterbox_step(std::uint32_t current,bool active,std::uint32_t update_clock){
    if(!active){if(std::int32_t(current)<=0)return current;current-=4;return std::int32_t(current)<0?0u:current;}
    if(update_clock<5)current=32;
    if(std::int32_t(current)<32)current+=4;
    if(std::int32_t(current)>=33)current=32;
    return current;
}
class NativeLetterboxProfile {
    bool ready_=false;
    friend bool prepare_native_letterbox(const std::filesystem::path&,NativeLetterboxProfile&,std::string&);
public:bool ready()const noexcept{return ready_;}
};
inline bool prepare_native_letterbox(const std::filesystem::path& gam,NativeLetterboxProfile& out,std::string& error){
    std::ifstream file(gam,std::ios::binary);if(!file){error="Letterbox original source unavailable";return false;}
    const std::array<std::array<std::uint64_t,3>,2> spans{{{{0x30498,0x11c,5370768919816847540ull}},{{0x2b258,0xfc,4369975766296029102ull}}}};
    for(const auto& span:spans){file.seekg(std::streamoff(span[0]-0xf800));std::uint64_t h=14695981039346656037ull;for(unsigned n=0;n<span[1];++n){const auto v=file.get();if(v<0){error="Letterbox original source truncated";return false;}h=(h^std::uint8_t(v))*1099511628211ull;}if(h!=span[2]){error="Letterbox original source differs";return false;}}
    NativeLetterboxProfile next;next.ready_=true;out=next;error.clear();return true;
}
struct NativeLetterboxWrite {std::uint32_t pc=0,address=0,value=0;unsigned width=0;};
struct NativeLetterboxInput {
    std::uint32_t current=0,update_clock=0,book_chapter=0;
    bool active=false,book_chapter_known=false,frame_known=false;
    std::uint32_t cursor=0,buffer_base=0,buffer_bytes=0,table_coordinate=0,head1=0;
    unsigned index=0;
};
struct NativeLetterboxPlan {
    std::vector<NativeLetterboxWrite> writes;
    std::uint32_t current=0,cursor=0,head1=0;
    unsigned packets=0;bool known=false;
};
inline bool plan_native_letterbox(const NativeLetterboxProfile& profile,const NativeLetterboxInput& in,NativeLetterboxPlan& out,std::string& error){
    if(!profile.ready()){error="Letterbox source unqualified";return false;}
    try{NativeLetterboxPlan next;next.current=in.current;next.cursor=in.cursor;next.head1=in.head1;
        const auto put=[&](unsigned pc,unsigned address,std::uint32_t value,unsigned width){next.writes.push_back({pc,address,value,width});};
        bool draw=true;
        if(!in.active){if(std::int32_t(next.current)<=0)draw=false;else{next.current-=4;put(0x304c0,0x789b0,next.current,4);if(std::int32_t(next.current)<0){next.current=0;put(0x304d0,0x789b0,0,4);}}}
        else{if(in.update_clock<5){next.current=32;put(0x304f8,0x789b0,32,4);}if(std::int32_t(next.current)<32){next.current+=4;put(0x30518,0x789b0,next.current,4);}if(std::int32_t(next.current)>=33){next.current=32;put(0x3053c,0x789b0,32,4);}}
        if(draw){
            if(!in.book_chapter_known){error="Letterbox consumed book chapter78EA8 unknown";return false;}
            next.packets=in.book_chapter==255?2:1;
            if(!in.frame_known||in.index>1||in.table_coordinate!=0x7f1a0+4096*in.index||(in.cursor&3u)||(in.buffer_base&3u)||in.cursor<in.buffer_base||std::uint64_t(in.buffer_base)+in.buffer_bytes>0x200000u||std::uint64_t(in.cursor)+24u*next.packets>std::uint64_t(in.buffer_base)+in.buffer_bytes){error="Letterbox selected packet backing/OT unavailable";return false;}
            const auto rectangle=[&](std::uint32_t y,std::uint32_t height){const auto p=next.cursor;const auto top=y-height;
                put(0x2b2a8,p+3,5,1);put(0x2b2b0,p+7,0x28,1);
                put(0x2b2c0,p+20,512,2);put(0x2b2c4,p+12,512,2);
                put(0x2b2d0,p+14,top,2);put(0x2b2d4,p+10,top,2);
                put(0x2b2d8,p+4,0,1);put(0x2b2dc,p+5,0,1);put(0x2b2e0,p+6,0,1);
                put(0x2b2f4,p+16,0,2);put(0x2b2f8,p+8,0,2);put(0x2b2fc,p+22,y,2);put(0x2b300,p+18,y,2);
                put(0x2b31c,p,0x05000000u|(next.head1&0xffffffu),4);
                next.head1=(next.head1&0xff000000u)|(p&0xffffffu);put(0x2b330,in.table_coordinate+4,next.head1,4);
                next.cursor+=24;put(0x2b350,0x78e80+4*in.index,next.cursor,4);
            };
            rectangle(256,next.current<<1);if(in.book_chapter==255)rectangle(next.current,next.current);
        }
        next.known=true;out=std::move(next);error.clear();return true;
    }catch(const std::exception& ex){error=std::string("Letterbox packet transaction: ")+ex.what();return false;}
}
}
