#pragma once
#include "native-story-book.h"
#include "native-distance12c.h"
#include "tpsx_image.h"
namespace hp1native {
class NativeStoryTextureProfile {
    bool ready_=false;
    friend bool prepare_native_story_texture(const std::filesystem::path&,NativeStoryTextureProfile&,std::string&);
public:bool ready()const noexcept{return ready_;}
};
inline bool prepare_native_story_texture(const std::filesystem::path& gam,NativeStoryTextureProfile& out,std::string& error){
    NativeDistance12CProfile signature;if(!prepare_native_distance12c(gam,signature,error))return false;
    NativeStoryTextureProfile next;next.ready_=true;out=next;error.clear();return true;
}
struct NativeStoryTextureCursor {std::uint64_t generation=0,serial=0;};
struct NativeStoryTexturePlan {
    TpsxImage image;NativeStoryTextureCursor cursor;
    unsigned loads=0,copies=0;bool changed=false;
};
// Exact closed124A0 image/CLUT rectangles and14400/14450 MoveImage effects,
// composed into the SAME native right-half TPSX storage. Padding and raw STP
// survive copies;newly extended storage stays unknown until a real upload.
inline bool compose_native_story_texture(const NativeStoryTextureProfile& profile,const NativeStoryBookSnapshot& book,
    const TpsxImage& before,const NativeStoryTextureCursor& cursor,NativeStoryTexturePlan& out,std::string& error){
    if(!profile.ready()||!book.initialized||!book.generation||!valid_tpsx_image_extent(before)||
       (cursor.generation&&cursor.generation!=book.generation)||(!cursor.generation&&cursor.serial)||cursor.serial>book.texture_transfers.size()){
        error="Story texture current profile/book/image/consumption owner unavailable";return false;
    }
    try{
        std::uint64_t sequence=0;
        for(std::size_t i=0;i<book.texture_transfers.size();++i){const auto& event=book.texture_transfers[i];
            if(event.serial!=std::uint64_t(i)+1||!event.sequence||event.sequence<sequence||event.sequence>book.sequence)throw std::runtime_error("Story texture journal is stale or unordered");
            sequence=event.sequence;
        }
        NativeStoryTexturePlan next;next.image=before;next.cursor={book.generation,cursor.serial};
        const auto offset=[](unsigned x,unsigned y){return (y+512*((x-512)/256))*512+2*((x-512)%256);};
        const auto extend=[&]{if(next.image.page.size()<4*0x20000u){if(next.image.page_known.empty())next.image.page_known.assign(next.image.page.size(),1);next.image.page.resize(4*0x20000u);next.image.page_known.resize(next.image.page.size(),0);next.image.rows=4;}};
        const auto put=[&](unsigned x,unsigned y,unsigned value){const auto at=offset(x,y);next.image.page[at]=std::uint8_t(value);next.image.page[at+1]=std::uint8_t(value>>8);if(!next.image.page_known.empty())next.image.page_known[at]=next.image.page_known[at+1]=1;};
        for(std::uint64_t i=cursor.serial;i<book.texture_transfers.size();++i){const auto& event=book.texture_transfers[std::size_t(i)];extend();
            using Op=NativeStoryTextureOperation;
            if(event.operation==Op::UpperToLower||event.operation==Op::LowerToUpper){
                if(event.image)throw std::runtime_error("Story copy must consume current image bytes,not another asset");
                const unsigned sourceY=event.operation==Op::UpperToLower?0:256,destY=256-sourceY;
                for(unsigned y=0;y<256;++y)for(unsigned x=0;x<256;++x){const auto src=offset(768+x,sourceY+y),dst=offset(768+x,destY+y);
                    for(unsigned b=0;b<2;++b){next.image.page[dst+b]=next.image.page[src+b];if(!next.image.page_known.empty())next.image.page_known[dst+b]=next.image.page_known[src+b];}}
                ++next.copies;
            }else{
                const bool page=event.operation==Op::LoadPage;
                if(!page&&event.operation!=Op::LoadUpper&&event.operation!=Op::LoadLower)throw std::runtime_error("Story texture operation outside recovered calls");
                const auto& image=event.image;const unsigned width=page?32:512,height=page?32:240;
                if(!image||image->kind!=(page?NativeStoryImageKind::Page:NativeStoryImageKind::Story)||image->width!=width||image->height!=height||image->indices.size()!=width*height)throw std::runtime_error("Story image upload asset/CLUT extent unavailable");
                const unsigned x=page?704:768,y=page?256:event.operation==Op::LoadUpper?0:256;
                const unsigned paletteX=page?512:768,paletteY=page?511:y+255;
                for(unsigned c=0;c<256;++c)put(paletteX+c,paletteY,image->palette[c]);
                for(unsigned row=0;row<height;++row)for(unsigned col=0;col<width/2;++col){const auto at=row*width+2*col;put(x+col,y+row,unsigned(image->indices[at])|(unsigned(image->indices[at+1])<<8));}
                ++next.loads;
            }
            next.cursor.serial=event.serial;next.changed=true;
        }
        out=std::move(next);error.clear();return true;
    }catch(const std::exception& e){error=e.what();return false;}
}
}
