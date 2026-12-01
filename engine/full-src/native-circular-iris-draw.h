#pragma once
#include "camera_pose.h"
#include "native-black-fade-draw.h"
#include "native-scene-fade.h"

namespace hp1native {
// 28C9C/29088 construct the same F4 and G4 pairs. 32 pairs and their final
// DR_MODE are inserted at the head of OT[0]; GP+BE8 is never written here.
inline bool plan_native_circular_iris_draw(const NativeSceneFadeProfile& source,
    const SourceCameraTables& tables,const NativeBlackFadeDrawInput& in,std::uint32_t callback,
    NativeBlackFadeDrawPlan& out,std::string& error){
    constexpr unsigned segments=32, pair_bytes=60, total_bytes=segments*pair_bytes+12;
    const bool opening=callback==0x29088;
    if(!source.ready()||!tables.ready||(!opening&&callback!=0x28c9c)||!in.phase_known||!in.frame_known||
       in.index>1||in.table!=0x7f1a0+4096*in.index||(in.cursor&3)||(in.packet.coordinate&3)||
       in.packet.bytes.size()!=in.packet.known.size()||in.cursor<in.packet.coordinate||
       std::uint64_t(in.cursor)+total_bytes>std::uint64_t(in.packet.coordinate)+in.packet.bytes.size()||
       std::uint64_t(in.packet.coordinate)+in.packet.bytes.size()>0x200000){
        error="Circular iris requires original phase, sine table, OT and selected packet arena";return false;
    }
    const auto signed_word=[](std::uint32_t v){std::int32_t s;std::memcpy(&s,&v,4);return s;};
    const auto half=[](std::int32_t v){const auto low=std::uint32_t(v)&65535u;return low<32768?int(low):int(low)-65536;};
    const auto shift=[](std::int32_t v,unsigned n){return v>=0?v>>n:-int((std::uint64_t(-std::int64_t(v))+((1u<<n)-1))>>n);};
    const auto scaled=[&](unsigned radius,std::int16_t trig){
        return shift(signed_word(radius*std::uint32_t(std::int32_t(trig))),13);
    };
    using Point=std::array<std::int32_t,2>;
    struct Sample {Point middle,outer,inner;};
    std::array<Sample,segments+1> points{};
    // 28CD0..28DD0 computes 41 stack samples; subsequent packet reads stop at sample32.
    for(unsigned i=0;i<points.size();++i){
        const auto sin=tables.eye_sine[(i*128)&4095],cos=tables.eye_sine[(i*128+1024)&4095];
        const auto point=[&](int x,int y){return Point{{256+x+shift(half(x),1),120+y}};};
        auto& p=points[i];
        p.middle=point(scaled(256u-in.phase,sin),scaled(256u-in.phase,cos));
        p.outer=point(shift(sin,4),shift(cos,4));
        p.inner=signed_word(in.phase)<192?point(scaled(192u-in.phase,sin),scaled(192u-in.phase,cos)):Point{{256,120}};
    }
    try{
        NativeBlackFadeDrawPlan p;p.packet=in.packet;p.cursor=in.cursor;p.head=in.head;
        const auto put=[&](unsigned pc,unsigned at,unsigned value,unsigned width){
            native_finu_detail::put(p.packet,at-p.packet.coordinate,value,width,pc,p.writes);
        };
        const auto link=[&](unsigned pc,unsigned head_pc,unsigned at,unsigned words){
            put(pc,at,(words<<24)|(p.head&0xffffff),4);
            p.head=(p.head&0xff000000)|(at&0xffffff);
            p.writes.push_back({head_pc,in.table,p.head,4});++p.packets;
        };
        const unsigned delta=opening?0x3ec:0;
        for(unsigned i=0;i<segments;++i){
            const auto& a=points[i];const auto& b=points[i+1];
            const unsigned flat=p.cursor,gouraud=flat+24;
            put(0x28e10+delta,flat+3,5,1);put(0x28e34+delta,flat+7,0x2a,1);
            for(unsigned c=0;c<3;++c)put(0x28e38+4*c+delta,flat+4+c,255,1);
            const auto vertex=[&](unsigned pc,unsigned at,const Point& xy){
                put(pc+delta,at,xy[0],2);put(pc+12+delta,at+2,xy[1],2);
            };
            vertex(0x28e54,flat+8,a.middle);vertex(0x28e6c,flat+12,b.middle);
            vertex(0x28e84,flat+16,a.outer);vertex(0x28e9c,flat+20,b.outer);
            link(0x28ec0+delta,0x28ed4+delta,flat,5);
            put(0x28edc+delta,gouraud+3,8,1);put(0x28ee4+delta,gouraud+7,0x3a,1);
            for(unsigned color=0;color<4;++color)
                for(unsigned channel=0;channel<3;++channel)
                    put(0x28ee8+12*color+4*channel+delta,gouraud+4+8*color+channel,color<2?255:0,1);
            vertex(0x28f28,gouraud+8,a.middle);vertex(0x28f40,gouraud+16,b.middle);
            vertex(0x28f58,gouraud+24,a.inner);vertex(0x28f70,gouraud+32,b.inner);
            link(0x28f90+delta,0x28fa8+delta,gouraud,8);
            p.cursor+=pair_bytes;
        }
        // 5D138(0,1,0x40,NULL) writes a two-word subtractive draw mode.
        put(0x5d14c,p.cursor+3,2,1);put(0x5d168,p.cursor+4,0xe1000240,4);put(0x5d1c0,p.cursor+8,0,4);
        const unsigned tail_delta=opening?0x3d4:0;
        link(0x29044+tail_delta,0x2905c+tail_delta,p.cursor,2);
        p.cursor+=12;p.writes.push_back({0x29074+tail_delta,0x78e80+4*in.index,p.cursor,4});
        p.known=true;out=std::move(p);error.clear();return true;
    }catch(const std::exception& e){error=std::string("Circular iris source packets: ")+e.what();return false;}
}
}
