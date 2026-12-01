#pragma once
#include "native-title-pictures.h"
#include "tpsx_image.h"
#include <algorithm>
namespace hp1native {
struct NativePalettedImageUpload {
    std::uint32_t call_pc=0,source=0;std::array<std::uint16_t,4> rectangle{};
    std::vector<std::uint16_t> words;
};
struct NativePalettedImageSnapshot {
    bool planned=false,returned=false,gpu_published=false,atlas_published=false;
    std::uint64_t sequence=0,heap_generation=0,device=0,fence=0;
    std::uint32_t scratch=0,allocation_bytes=0,palette_read_bytes=0,pixel_read_bytes=0,rewind_argument=0,heap_after=0,return_value=0;
    std::uint32_t palette_global=0,palette_entries=0,processing=0,uploads=0;
};
struct NativePalettedImagePlan {
    NativePalettedImageSnapshot receipt;OwnedFrontEndHeap heap_after;
    NativeTitleProcessState title_after;std::vector<NativePalettedImageUpload> uploads;
};
class NativePalettedImageProfile {
    bool ready_=false;FrontEndHeapProfile heap_;
    friend bool prepare_native_paletted_image(const std::filesystem::path&,NativePalettedImageProfile&,std::string&);
    friend bool plan_native_paletted_image(const NativePalettedImageProfile&,const NativeTitlePictureCall&,std::uint64_t,
        const std::vector<std::uint8_t>&,const OwnedFrontEndHeap&,const NativeTitleProcessState&,NativePalettedImagePlan&,std::string&);
public:bool ready()const noexcept{return ready_;}
};
inline bool prepare_native_paletted_image(const std::filesystem::path& gam,NativePalettedImageProfile& out,std::string& error){
    NativePalettedImageProfile next;NativeTitlePicturesProfile source;
    if(!prepare_native_title_pictures(gam,source,error)||!prepare_front_end_heap(gam,next.heap_,error))return false;
    next.ready_=true;out=next;error.clear();return true;
}
// Entire1183C CPU/file/upload preparation. SDK DrawSync/LoadImage and host IO
// are real work in the renderer;this plan alone acknowledges none of them.
inline bool plan_native_paletted_image(const NativePalettedImageProfile& profile,const NativeTitlePictureCall& call,std::uint64_t sequence,
    const std::vector<std::uint8_t>& bytes,const OwnedFrontEndHeap& before,const NativeTitleProcessState& title,
    NativePalettedImagePlan& out,std::string& error){
    try{
        const auto& a=call.arguments;const auto width=std::int16_t(a[2]),height=std::int16_t(a[3]);const auto colours=a[1],mode=a[8];
        if(!profile.ready_||call.target!=0x1183c||!sequence||sequence<=before.snapshot().last_sequence||sequence==UINT64_MAX||
           !before.snapshot().known||before.snapshot().execution_stopped||!title.known||!title.process||
           width<=0||height<=0||(colours!=16&&colours!=256)){error="1183C needs current source heap/process and bounded positive4/8-bit image";return false;}
        const unsigned allocation=unsigned(width)*unsigned(height),read=colours==256?allocation:allocation/2;
        if(bytes.size()!=2u*colours+read||allocation<2u*colours){error="1183C exact palette/pixel reads do not fit scratch";return false;}
        NativePalettedImagePlan next;next.title_after=title;auto heap=before;auto& receipt=next.receipt;
        receipt.sequence=sequence;receipt.heap_generation=before.snapshot().generation;receipt.allocation_bytes=allocation;
        receipt.palette_read_bytes=2*colours;receipt.pixel_read_bytes=read;receipt.palette_entries=colours;receipt.processing=mode;
        FrontEndHeapCall hc;hc.observed=true;hc.source_address=0x107d4;hc.argument=allocation;hc.sequence=sequence;hc.generation=receipt.heap_generation;FrontEndHeapResult returned;
        if(!execute_front_end_heap(profile.heap_,hc,heap,returned,error))return false;
        receipt.scratch=returned.value;
        if(returned.division_break||receipt.scratch<before.snapshot().lower||std::uint64_t(receipt.scratch)+allocation>before.snapshot().upper){error="1183C scratch outside source RAM heap";return false;}
        std::vector<std::uint8_t> scratch(allocation),known(allocation,0);
        const auto alias=[&](unsigned offset,unsigned count){
            for(auto* buffer:{&next.title_after.vectors,&next.title_after.projected}){
                if(buffer->bytes.size()!=buffer->known.size())throw std::runtime_error("1183C title RAM backing differs");
                const auto start=std::max<std::uint64_t>(receipt.scratch+offset,buffer->coordinate);
                const auto end=std::min<std::uint64_t>(std::uint64_t(receipt.scratch)+offset+count,std::uint64_t(buffer->coordinate)+buffer->bytes.size());
                for(auto at=start;at<end;++at){buffer->bytes[at-buffer->coordinate]=scratch[at-receipt.scratch];buffer->known[at-buffer->coordinate]=known[at-receipt.scratch];}
            }
        };
        std::copy_n(bytes.begin(),2*colours,scratch.begin());std::fill_n(known.begin(),2*colours,1);
        for(unsigned j=0;j<colours;++j){auto word=unsigned(scratch[2*j])|(unsigned(scratch[2*j+1])<<8);
            if(mode!=2&&mode!=3&&word==0x8000){word=0;scratch[2*j]=scratch[2*j+1]=0;}
            if(mode==1||mode==2){const unsigned at=(mode==1?512:0)+2*j;next.title_after.palette_bytes[at]=std::uint8_t(word);next.title_after.palette_bytes[at+1]=std::uint8_t(word>>8);next.title_after.palette_known[at]=next.title_after.palette_known[at+1]=1;receipt.palette_global=mode==1?0x7b810:0x7b610;}
        }
        alias(0,2*colours);
        const auto upload=[&](unsigned pc,unsigned x,unsigned y,unsigned w,unsigned h,unsigned offset){
            x&=65535;y&=65535;w&=65535;h&=65535;
            const auto length=std::uint64_t(w)*h*2;
            if(!w||!h||x+w>1024||y+h>512||std::uint64_t(offset)+length>scratch.size())throw std::runtime_error("1183C LoadImage exceeds current VRAM/scratch");
            NativePalettedImageUpload u;u.call_pc=pc;u.source=receipt.scratch+offset;u.rectangle={std::uint16_t(x),std::uint16_t(y),std::uint16_t(w),std::uint16_t(h)};
            u.words.reserve(std::size_t(w)*h);for(unsigned j=0;j<length;j+=2){if(!known[offset+j]||!known[offset+j+1])throw std::runtime_error("1183C LoadImage consumed unknown scratch");u.words.push_back(std::uint16_t(unsigned(scratch[offset+j])|(unsigned(scratch[offset+j+1])<<8)));}next.uploads.push_back(std::move(u));
        };
        upload(0x119f0,a[6],a[7],colours,1,0);
        std::copy_n(bytes.begin()+2*colours,read,scratch.begin());std::fill_n(known.begin(),read,1);alias(0,read);
        const unsigned wordWidth=colours==256?unsigned(width)/2:unsigned(width)/4;unsigned cursor=0;
        if(mode==2){
            upload(0x11b54,a[4],a[5],wordWidth,unsigned(height),0);
            for(unsigned row=0;row<unsigned(height);++row)upload(0x11ba4,a[4],a[5]+256+row,wordWidth,1,(unsigned(height)-1-row)*512);
            receipt.rewind_argument=receipt.scratch-512u; //actual11BD0 delay-slot decrement,not scratch base!
        }else if(mode==3){
            for(unsigned col=0;col<2;++col)for(unsigned row=0;row<3;++row){
                for(int dy=1;dy>=0;--dy)for(int dx=1;dx>=0;--dx)upload(0x11ac4,a[4]+128*col+unsigned(dx),a[5]+68*row+unsigned(dy),wordWidth,64,cursor);
                cursor+=wordWidth*128;
            }
            receipt.rewind_argument=receipt.scratch+cursor;
        }else{upload(0x11bf4,a[4],a[5],wordWidth,unsigned(height),0);receipt.rewind_argument=receipt.scratch;}
        hc.source_address=0x1082c;hc.argument=receipt.rewind_argument;hc.sequence=sequence+1;
        if(!execute_front_end_heap(profile.heap_,hc,heap,returned,error))return false;
        receipt.return_value=returned.value;receipt.heap_after=heap.snapshot().frontier;receipt.uploads=unsigned(next.uploads.size());receipt.planned=true;
        next.heap_after=std::move(heap);out=std::move(next);error.clear();return true;
    }catch(const std::exception& ex){error=std::string("1183C preparation: ")+ex.what();return false;}
}
// Exact physical right-half address mapping used by the current native TPSX
// asset owner. Descriptor data and all untouched bytes/knownness survive.
inline bool compose_native_paletted_uploads(const TpsxImage& before,const std::vector<NativePalettedImageUpload>& uploads,TpsxImage& out,std::string& error){
    if(!valid_tpsx_image_extent(before)){error="Paletted uploads require actual current atlas";return false;}
    try{auto image=before;
        for(const auto& upload:uploads){const auto& r=upload.rectangle;
            if(r[0]<512||r[0]+r[2]>1024||r[1]+r[3]>512)throw std::runtime_error("Title1183C atlas write outside right-half owner");
            for(unsigned y=0;y<r[3];++y)for(unsigned x=0;x<r[2];++x){const unsigned sx=r[0]+x,sy=r[1]+y,at=(sy+512*((sx-512)/256))*512+2*((sx-512)%256);
                if(at+2>image.page.size()){if(image.page_known.empty())image.page_known.assign(image.page.size(),1);image.page.resize(4*0x20000);image.page_known.resize(image.page.size(),0);image.rows=4;}
                const auto word=upload.words[y*r[2]+x];image.page[at]=std::uint8_t(word);image.page[at+1]=std::uint8_t(word>>8);
                if(!image.page_known.empty())image.page_known[at]=image.page_known[at+1]=1;
            }
        }
        out=std::move(image);error.clear();return true;
    }catch(const std::exception& ex){error=ex.what();return false;}
}
inline bool compose_native_paletted_image(const TpsxImage& before,const NativePalettedImagePlan& plan,TpsxImage& out,std::string& error){
    if(!plan.receipt.planned){error="1183C atlas requires planned uploads";return false;}
    return compose_native_paletted_uploads(before,plan.uploads,out,error);
}

}
