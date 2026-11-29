#pragma once
#include "native-scene-fade.h"
#include "native-finu-glyph.h"
namespace hp1native {
class NativeBlackFadeDrawProfile {
    bool ready_=false;
    friend bool prepare_native_black_fade_draw(const std::filesystem::path&,NativeBlackFadeDrawProfile&,std::string&);
public:bool ready()const noexcept{return ready_;}
};
inline bool prepare_native_black_fade_draw(const std::filesystem::path& gam,NativeBlackFadeDrawProfile& out,std::string& error){
    // Entire284F4 and actual SetDrawMode helper5D138 (including delay slots).
    std::ifstream f(gam,std::ios::binary);if(!f){error="Black fade original unavailable";return false;}
    const std::array<std::array<std::uint64_t,3>,5> spans{{
        {{0x284f4,0x28734,2763460121849743685ull}},{{0x5d138,0x5d1d8,13336057173350408620ull}},
        {{0x10710,0x10750,6647131460598552362ull}},{{0x2a280,0x2a2c8,14264111258236261038ull}},
        {{0x101b8,0x10208,5358008078698379081ull}}}};
    for(const auto& s:spans){f.seekg(std::streamoff(s[0]-0xf800));std::uint64_t h=14695981039346656037ull;
        for(auto at=s[0];at<s[1];++at){const auto c=f.get();if(c<0){error="Black fade source truncated";return false;}h=(h^std::uint8_t(c))*1099511628211ull;}
        if(h!=s[2]){error="Black fade source differs";return false;}}
    NativeBlackFadeDrawProfile next;next.ready_=true;out=next;error.clear();return true;
}
struct NativeBlackFadeDrawInput {
    bool phase_known=false,frame_known=false;std::uint32_t phase=0;
    unsigned index=0;std::uint32_t table=0,cursor=0,head=0;
    FinuRegion packet;
};
struct NativeBlackFadeDrawPlan {
    FinuRegion packet;std::vector<FinuWrite> writes;
    std::uint32_t cursor=0,head=0,scratch_gp_be8=0;unsigned packets=0;
    bool known=false,scratch_written=false;
};
// Original284F4 writes into the selected shared arena and OT bucket0. Negative
// phases consume only BDC, and must not require an arena or manufacture writes.
inline bool plan_native_black_fade_draw(const NativeBlackFadeDrawProfile& profile,const NativeBlackFadeDrawInput& in,NativeBlackFadeDrawPlan& out,std::string& error){
    if(!profile.ready()||!in.phase_known){error="Black fade source/phase unknown";return false;}
    try{
        NativeBlackFadeDrawPlan p;p.packet=in.packet;p.cursor=in.cursor;p.head=in.head;
        if(!(in.phase&0x80000000u)){
            const bool solid=in.phase>=256;const unsigned bytes=solid?16:28;
            if(!in.frame_known||in.index>1||in.table!=0x7f1a0+4096*in.index||in.cursor%4||in.packet.coordinate%4||
               in.packet.bytes.size()!=in.packet.known.size()||in.cursor<in.packet.coordinate||
               std::uint64_t(in.cursor)+bytes>std::uint64_t(in.packet.coordinate)+in.packet.bytes.size()||
               std::uint64_t(in.packet.coordinate)+in.packet.bytes.size()>0x200000){error="Black fade selected packet/OT backing unavailable";return false;}
            const auto a=in.cursor;
            const auto scalar=[&](unsigned pc,unsigned at,unsigned v){p.writes.push_back({pc,at,v,4});};
            const auto put=[&](unsigned pc,unsigned offset,unsigned v,unsigned width){native_finu_detail::put(p.packet,a-p.packet.coordinate+offset,v,width,pc,p.writes);};
            scalar(solid?0x2853c:0x28610,0x781e0,a);
            put(solid?0x28540:0x28614,3,3,1);put(solid?0x2854c:0x28620,7,solid?0x60:0x62,1);
            put(solid?0x28558:0x2862c,8,0,2);put(solid?0x28564:0x28638,10,0,2);
            put(solid?0x28570:0x28644,12,512,2);put(solid?0x2857c:0x28650,14,256,2);
            put(solid?0x28588:0x2865c,6,solid?0:in.phase,1);put(solid?0x2858c:0x28660,5,solid?0:in.phase,1);put(solid?0x28590:0x28664,4,solid?0:in.phase,1);
            put(solid?0x285b4:0x28688,0,0x03000000u|(p.head&0xffffff),4);
            p.head=(p.head&0xff000000u)|(a&0xffffff);scalar(solid?0x285cc:0x286a0,in.table,p.head);p.packets=1;p.cursor=a+16;
            if(!solid){
                scalar(0x286b4,0x781e0,p.cursor);
                put(0x5d14c,19,2,1);put(0x5d168,20,0xe1000348,4);put(0x5d1c0,24,0,4);
                put(0x286e0,16,0x02000000u|(p.head&0xffffff),4);
                p.head=(p.head&0xff000000u)|((a+16)&0xffffff);scalar(0x286f8,in.table,p.head);p.cursor+=12;p.packets=2;
            }
            p.scratch_written=true;p.scratch_gp_be8=p.cursor;
            scalar(0x28714,0x781e0,p.cursor);scalar(0x28718,0x78e80+4*in.index,p.cursor);
        }
        p.known=true;out=std::move(p);error.clear();return true;
    }catch(const std::exception& e){error=std::string("Black fade284F4: ")+e.what();return false;}
}
}
