#pragma once
#include "native-story-book.h"
#include "camera_pose.h"
#include "native-distance12c.h"
#include <cstring>
namespace hp1native {
inline std::int32_t book_s16(std::uint32_t x){return (x&65535u)<32768u?std::int32_t(x&65535u):std::int32_t(x&65535u)-65536;}
inline std::int32_t book_s32(std::uint32_t x){std::int32_t r;std::memcpy(&r,&x,4);return r;}
inline std::uint32_t book_asr(std::uint32_t x,unsigned n){return (x>>n)|((x&0x80000000u)?(~std::uint32_t(0)<<(32-n)):0u);}
inline std::int32_t book_product12(std::int32_t a,std::int32_t b){return book_s32(book_asr(std::uint32_t(std::int64_t(a)*b),12));}
struct NativeBookUpdateEffects {std::array<std::uint32_t,4> calls{},arguments{};unsigned count=0;};
inline bool book_shape_144a0(const SourceCameraTables& tables,const NativeDistance12CProfile& sqrt,std::int32_t x,std::int32_t& out){
    if(!tables.ready||x<-32768||x>32767)return false;
    const auto sine=std::int32_t(tables.eye_sine[std::uint32_t(x)&4095u]);
    if(x>=-1024&&x<=1024){auto input=sine*4096;if(input<0)input=-input;std::uint32_t result=0;if(!native_sqrt_5e2e4_word(sqrt,std::uint32_t(input),result))return false;out=std::int32_t(result);}
    else out=((sine<0?-sine:sine)>>1)+2048;
    return true;
}
// Internal14544 helper on a private candidate: the opaque fourth halves stay
//untouched. At amplitude0 the shape value cannot affect Y.
inline bool reset_native_book_grid(const SourceCameraTables& tables,const NativeDistance12CProfile& sqrt,NativeStoryBookSnapshot& book,std::string& error){
    std::uint32_t amplitude=0;
    if(!tables.ready||book.grid.size()!=3432||book.grid_known.size()!=3432||!story_read(book,0x16,2,amplitude)){error="Book14544 current amplitude/grid unavailable";return false;}
    const auto put=[&](unsigned at,std::uint16_t v){for(unsigned b=0;b<2;++b){book.grid[at+b]=std::uint8_t(v>>(8*b));book.grid_known[at+b]=1;}};
    for(unsigned row=0;row<13;++row)for(unsigned column=0;column<33;++column){
        const auto at=8*(33*row+column);const auto x=-2048+128*std::int32_t(column),z=-768+128*std::int32_t(row);std::int32_t shape=0;
        if(amplitude&&!book_shape_144a0(tables,sqrt,x,shape)){error="Book14544 shape source unavailable";return false;}
        put(at,std::uint16_t(x));put(at+2,std::uint16_t(book_product12(shape,book_s16(amplitude))));put(at+4,std::uint16_t(z));
    }
    return true;
}
inline bool native_book_story_image(const std::shared_ptr<const NativeStoryImage>& image){return image&&image->kind==NativeStoryImageKind::Story&&image->width==512&&image->height==240&&image->indices.size()==512*240&&image->rgba.size()==512*240*4;}
// Source14CA8. Typed native image+CLUT transfers replace device operations;
//all changes remain private until the complete source function returns.
inline bool update_native_current_book(const SourceCameraTables& tables,const NativeDistance12CProfile& sqrt,std::uint64_t sequence,NativeStoryBookSnapshot& book,std::string& error,NativeBookUpdateEffects* effects=nullptr){
    error.clear();std::uint32_t flipping=0,closing=0,angle=0,geometry=0,grid=0;
    if(!tables.ready||!book.initialized||!book.loaded||!book.story||!book.page||sequence<=book.sequence||book.grid.size()!=3432||book.grid_known.size()!=3432||
       !story_read(book,0x1d,1,flipping)||!story_read(book,0x20,1,closing)||!story_read(book,0x14,2,angle)||!story_read(book,0x1f,1,geometry)||!story_read(book,0x24,4,grid)||!grid){error="Book current update owner/consumed state unavailable";return false;}
    try{
        auto next=book;NativeBookUpdateEffects calls;
        const auto get=[&](unsigned at,unsigned width,std::uint32_t& out){if(!story_read(next,at,width,out)){error="Book14CA8 consumed scalar unknown";return false;}return true;};
        const auto event=[&](unsigned pc,unsigned arg){calls.calls[calls.count]=pc;calls.arguments[calls.count++]=arg;};
        if(flipping){
            if(!closing){angle=std::uint16_t(angle+(geometry?64:4+book_s16(angle)/10));story_put(next,0x14,2,angle);}
            else{
                if(book_s16(angle)==2048){std::uint32_t chapter=0;
                    if(!get(0x10,4,chapter)||!next.story_chapter_known||next.story_chapter!=chapter||!native_book_story_image(next.story)){error="Book14208(2) current chapter image unavailable";return false;}
                    next.upper_story=next.story;event(0x14208,2);story_put(next,0x1e,1,0);
                    if(!record_native_story_texture(next,NativeStoryTextureOperation::LoadUpper,next.story,sequence,error))return false;
                }
                angle=std::uint16_t(angle-(geometry?64:4+book_s16(angle)/10));story_put(next,0x14,2,angle);
            }
        }
        auto signedAngle=book_s16(angle);
        if(!closing){
            if(signedAngle){std::uint32_t amplitude=0;if(!get(0x16,2,amplitude))return false;if(book_s16(amplitude)<224)story_put(next,0x16,2,amplitude+28);}
            if(signedAngle>1536){std::uint32_t amplitude=0;if(!get(0x18,2,amplitude))return false;if(book_s16(amplitude))story_put(next,0x1a,2,224);}
            if(signedAngle>2048){std::uint32_t copy=0;if(!get(0x1e,1,copy))return false;
                story_put(next,0x14,2,2048);story_put(next,0x1f,1,0);angle=2048;geometry=0;
                if(copy==1){
                    if(!native_book_story_image(next.lower_story)){error="Book14400 lower source image/CLUT not loaded";return false;}
                    next.upper_story=next.lower_story;event(0x14400,0);story_put(next,0x1e,1,0);
                    if(!record_native_story_texture(next,NativeStoryTextureOperation::LowerToUpper,{},sequence,error))return false;
                    std::uint32_t amplitude=0;if(!get(0x18,2,amplitude))return false;if(book_s16(amplitude))story_put(next,0x1a,2,224);
                    story_put(next,0x18,2,224);story_put(next,0x14,2,0);story_put(next,0x1d,1,0);angle=0;
                }
            }
        }
        if(closing==1){
            if(geometry&&book_s16(angle)<800){std::uint32_t amplitude=0;if(!get(0x16,2,amplitude))return false;if(book_s16(amplitude)){const auto value=std::uint16_t(amplitude-20);story_put(next,0x16,2,book_s16(value)<0?0:value);}}
            if(book_s16(angle)<0){
                story_put(next,0x14,2,0);story_put(next,0x1d,1,0);story_put(next,0x1e,1,0);angle=0;
                if(geometry){event(0x14c10,1);story_put(next,0x1e,1,0);story_put(next,0x20,1,0);story_put(next,0x16,2,0);story_put(next,0x18,2,0);story_put(next,0x1a,2,0);
                    if(!reset_native_book_grid(tables,sqrt,next,error))return false;
                    story_put(next,0x21,1,0);
                }
            }
        }
        if(!get(0x1f,1,geometry)||!get(0x14,2,angle)){return false;}signedAngle=book_s16(angle);
        const auto put=[&](unsigned at,std::int32_t value){const auto v=std::uint16_t(value);for(unsigned b=0;b<2;++b){next.grid[at+b]=std::uint8_t(v>>(8*b));next.grid_known[at+b]=1;}};
        if(geometry){
            const auto cosine=std::int32_t(tables.eye_sine[(std::uint32_t(signedAngle)+1024)&4095u]),sine=std::int32_t(tables.eye_sine[std::uint32_t(signedAngle)&4095u]);
            for(unsigned row=0;row<13;++row)for(unsigned column=17;column<33;++column){const auto at=8*(33*row+column);const auto distance=std::int32_t(column-16);put(at,book_s32(book_asr(std::uint32_t(cosine),5))*distance);put(at+2,book_s32(book_asr(std::uint32_t(sine),6))*distance);}
        }else{
            std::uint32_t left=0,right=0;if(!get(0x1a,2,left)||!get(0x18,2,right))return false;
            for(unsigned row=0;row<13;++row){std::int32_t first=signedAngle,second=first,x=0,y=0;
                for(unsigned column=0;column<33;++column){const auto at=8*(33*row+column);std::int32_t shape=0;
                    if(column<=16){
                        if(!next.grid_known[at]||!next.grid_known[at+1]){error="Book nonflip consumed left X unknown";return false;}
                        const auto value=book_s16(std::uint32_t(next.grid[at])|(std::uint32_t(next.grid[at+1])<<8));
                        if(left&&!book_shape_144a0(tables,sqrt,value,shape)){error="Book left shape source unavailable";return false;}
                        put(at+2,book_product12(shape,book_s16(left)));
                    }else{
                        const auto sine=std::int32_t(tables.eye_sine[std::uint32_t(first)&4095u]),cosine=std::int32_t(tables.eye_sine[(std::uint32_t(second)+1024)&4095u]);
                        first+=signedAngle;x+=book_s32(book_asr(std::uint32_t(cosine),5));y+=book_s16(std::uint16_t(sine/104));
                        if(y<0){y=0;}second+=signedAngle;if(second>2048)second=2048;if(first>2500)first=2500;
                        put(at,x);put(at+2,y);
                        if(right&&!book_shape_144a0(tables,sqrt,book_s16(std::uint16_t(x)),shape)){error="Book right shape source unavailable";return false;}
                        const auto height=book_product12(shape,book_s16(right));if(book_s16(std::uint16_t(y))<height)put(at+2,height);
                    }
                }
            }
        }
        next.sequence=sequence;book=std::move(next);if(effects)*effects=calls;return true;
    }catch(const std::exception& e){error=e.what();return false;}
}
inline bool update_native_current_book(const SourceCameraTables& tables,std::uint64_t sequence,NativeStoryBookSnapshot& book,std::string& error){return update_native_current_book(tables,NativeDistance12CProfile{},sequence,book,error);}
//156F8 ordering with a modern backend: retain the animated pose, then14544
//restores the canonical game grid. Display FPS never ticks this state again.
inline bool present_native_current_book(const SourceCameraTables& tables,const NativeDistance12CProfile& sqrt,std::uint64_t sequence,NativeStoryBookSnapshot& book,std::string& error){
    try{
        auto next=book;if(!update_native_current_book(tables,sqrt,sequence,next,error))return false;
        auto pose=std::make_shared<NativeBookDisplayPose>();pose->generation=next.generation;pose->sequence=sequence;
        pose->animated_grid=next.grid;pose->animated_known=next.grid_known;std::uint32_t geometry=0;
        if(!story_read(next,0x1f,1,geometry)){error="Book display geometry unknown";return false;}
        pose->flip_geometry=std::uint8_t(geometry);pose->upper=next.upper_story;pose->lower=next.lower_story;pose->page=next.page;
        if(!reset_native_book_grid(tables,sqrt,next,error))return false;
        pose->base_grid=next.grid;pose->base_known=next.grid_known;next.presentation=std::move(pose);book=std::move(next);return true;
    }catch(const std::exception& e){error=e.what();return false;}
}
}
