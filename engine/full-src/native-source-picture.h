#pragma once
#include "native-finu-glyph.h"
namespace hp1native {
class NativeSourcePictureProfile {
    bool ready_=false,indexed_ready_=false;
    friend bool prepare_native_source_picture(const std::filesystem::path&,NativeSourcePictureProfile&,std::string&);
    friend bool prepare_native_indexed_source_picture(const std::filesystem::path&,NativeSourcePictureProfile&,std::string&);
public:bool ready()const noexcept{return ready_;}
    bool indexed_ready()const noexcept{return indexed_ready_;}
};
inline bool prepare_native_source_picture(const std::filesystem::path& gam,NativeSourcePictureProfile& out,std::string& error){
    std::ifstream f(gam,std::ios::binary);
    for(const auto& span:std::array<std::array<std::uint64_t,3>,2>{{{{0x11d4c,0x310,10921489311187723207ull}},{{0x5d138,0xa0,13336057173350408620ull}}}}){
        f.seekg(std::streamoff(span[0]-0xf800));std::uint64_t h=14695981039346656037ull;
        for(unsigned j=0;j<span[1];++j){const int c=f.get();if(c<0){error="Source picture11D4C truncated";return false;}h=(h^std::uint8_t(c))*1099511628211ull;}
        if(h!=span[2]){error="Source picture11D4C differs";return false;}
    }
    NativeSourcePictureProfile next;next.ready_=true;out=next;error.clear();return true;
}
inline bool prepare_native_indexed_source_picture(const std::filesystem::path& gam,NativeSourcePictureProfile& out,std::string& error){
    NativeSourcePictureProfile next;if(!prepare_native_source_picture(gam,next,error))return false;
    std::ifstream file(gam,std::ios::binary);file.seekg(0x5d218-0xf800);std::uint64_t hash=14695981039346656037ull;
    for(unsigned n=0;n<24;++n){const int c=file.get();if(c<0){error="Indexed picture5D218 source truncated";return false;}hash=(hash^std::uint8_t(c))*1099511628211ull;}
    if(hash!=7134440655206303940ull){error="Indexed picture5D218 source differs";return false;}
    next.indexed_ready_=true;out=next;error.clear();return true;
}
struct NativeSourcePictureInput {
    bool arguments_known=false,frame_known=false;
    std::uint32_t depth=16,ordering_slot=0,width=0,height=0;
    std::uint32_t source_x=0,source_y=0,screen_x=0,screen_y=0,u_offset=0;
    std::uint32_t clut_x=0,clut_y=0,semi_mode=0,shade=128; // CLUT args unused by actual16-bit branch.
    unsigned index=0;std::uint32_t table=0,cursor=0,head=0;
    FinuRegion packet;
};
struct NativeSourcePicturePlan {
    bool returned=false;unsigned strips=0;
    FinuRegion packet;std::vector<FinuWrite> writes;
    std::uint32_t cursor=0,head=0;
};
// Shared11D4C packet body. The indexed entry additionally qualifies actual
//5D218; the original public16-bit admission remains separate below. Neither
//branch creates a Main/GPU receipt or loads image/palette data.
inline bool plan_native_source_picture_branch(const NativeSourcePictureProfile& profile,const NativeSourcePictureInput& in,
    NativeSourcePicturePlan& out,std::string& error){
    if(!profile.ready()||!in.arguments_known||(in.depth!=16&&(!profile.indexed_ready()||(in.depth!=4&&in.depth!=8)))){
        error="Source picture requires qualified11D4C/depth and indexed5D218 where consumed";return false;}
    const auto mode=in.depth==16?2u:in.depth==8?1u:0u;
    const auto strip=mode==2?64u:mode==1?128u:256u;
    const auto shift=2u-mode;
    const auto offsetWord=shift?((in.u_offset>>shift)|((in.u_offset&0x80000000u)?(~0u<<(32-shift)):0u)):in.u_offset;
    const auto clut=mode==2?0u:((in.clut_y<<6)|((in.clut_x>>4)&63u))&65535u;
    try{
        NativeSourcePicturePlan next;next.packet=in.packet;next.cursor=in.cursor;next.head=in.head;
        if(!in.width||(in.width&0x80000000u)){next.returned=true;out=std::move(next);error.clear();return true;}
        if(!in.frame_known||in.index>1||in.ordering_slot>=1024||in.table!=0x7f1a0+4096*in.index||
           in.width>1024||in.cursor%4||in.packet.coordinate%4||in.cursor<in.packet.coordinate||
           in.packet.bytes.size()!=in.packet.known.size()||std::uint64_t(in.packet.coordinate)+in.packet.bytes.size()>0x200000||
           std::uint64_t(in.cursor)+32*((in.width+strip-1)/strip)>std::uint64_t(in.packet.coordinate)+in.packet.bytes.size()){
            error="Source picture11D4C current OT/packet owner or bounded width unavailable";return false;
        }
        const auto scalar=[&](unsigned pc,unsigned at,std::uint32_t value){next.writes.push_back({pc,at,value,4});};
        auto sourceX=in.depth==8?0u:in.source_x,pageX=in.source_x,screenX=in.screen_x,remaining=in.width;
        const auto slot=in.table+4*in.ordering_slot;
        while(remaining&&!(remaining&0x80000000u)){
            const auto a=next.cursor;const auto put=[&](unsigned pc,unsigned offset,std::uint32_t v,unsigned width){native_finu_detail::put(next.packet,a-in.packet.coordinate+offset,v,width,pc,next.writes);};
            put(0x11e6c,3,4,1);put(0x11e74,7,0x64,1);put(0x11e78,8,screenX,2);
            put(0x11e80,16,std::min(remaining,strip),2);put(0x11e84,10,in.screen_y&65535,2);
            put(0x11e94,12,sourceX+in.u_offset,1);put(0x11ea8,18,in.height-1u,2);
            put(0x11eb4,6,in.shade&255,1);put(0x11ec0,5,in.shade&255,1);put(0x11ec8,14,clut,2);put(0x11ecc,4,in.shade&255,1);put(0x11ed8,13,in.source_y&255,1);
            auto u=(sourceX+in.u_offset)&255;while(u>=strip){u-=strip;put(0x11ee8,12,u,1);}
            if(in.semi_mode)put(0x11f18,7,0x66,1);
            put(0x11f4c,0,0x04000000u|(next.head&0xffffff),4);
            next.head=(next.head&0xff000000u)|(a&0xffffff);scalar(0x11f64,slot,next.head);
            const auto abr=(in.semi_mode?in.semi_mode-1u:0u)&3u;
            const auto page=(mode<<7)|(abr<<5)|(((pageX+offsetWord)&1023)>>6)|((in.source_y&0x100)>>4)|((in.source_y&0x200)<<2);
            put(0x5d14c,23,2,1);put(0x5d168,24,0xe1000200u|(page&0x9ff),4);put(0x5d1c0,28,0,4);
            put(0x11fe4,20,0x02000000u|(next.head&0xffffff),4);
            next.head=(next.head&0xff000000u)|((a+20)&0xffffff);scalar(0x11ff8,slot,next.head);
            next.cursor+=32;scalar(0x12014,0x78e80+4*in.index,next.cursor);
            sourceX+=strip;pageX+=64;screenX+=strip;remaining-=strip;++next.strips;
        }
        next.returned=true;out=std::move(next);error.clear();return true;
    }catch(const std::exception& ex){error=std::string("Source picture11D4C: ")+ex.what();return false;}
}
inline bool plan_native_source_picture(const NativeSourcePictureProfile& profile,const NativeSourcePictureInput& in,
    NativeSourcePicturePlan& out,std::string& error){
    if(in.depth!=16){error="Source picture requires qualified11D4C and known16-bit arguments";return false;}
    return plan_native_source_picture_branch(profile,in,out,error);
}
inline bool plan_native_indexed_source_picture(const NativeSourcePictureProfile& profile,const NativeSourcePictureInput& in,
    NativeSourcePicturePlan& out,std::string& error){
    if(!profile.indexed_ready()||(in.depth!=4&&in.depth!=8)){error="Indexed picture requires actual5D218 and known4/8-bit arguments";return false;}
    return plan_native_source_picture_branch(profile,in,out,error);
}

}
