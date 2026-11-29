#pragma once
#include "native-black-fade-draw.h"
#include "native-scene-entry-order.h"

namespace hp1native {
class NativeDoorIrisDrawProfile {
    bool ready_=false;
    std::array<std::array<std::int16_t,2>,11> points_{};
    friend bool prepare_native_door_iris_draw(const std::filesystem::path&,NativeDoorIrisDrawProfile&,std::string&);
    friend bool plan_native_door_iris_draw(const NativeDoorIrisDrawProfile&,const struct NativeDoorIrisDrawInput&,NativeBlackFadeDrawPlan&,std::string&);
};
inline bool prepare_native_door_iris_draw(const std::filesystem::path& gam,NativeDoorIrisDrawProfile& out,std::string& error){
    NativeSceneEntryOrderProfile source;if(!prepare_native_scene_entry_order(gam,source,error))return false;
    std::ifstream f(gam,std::ios::binary);f.seekg(0x781fc-0xf800);NativeDoorIrisDrawProfile next;
    for(auto& point:next.points_)for(auto& component:point){const auto lo=f.get(),hi=f.get();if(lo<0||hi<0){error="Door iris original contour unavailable";return false;}
        const auto v=unsigned(lo)|(unsigned(hi)<<8);component=std::int16_t(v<32768?int(v):int(v)-65536);}
    next.ready_=true;out=next;error.clear();return true;
}
struct NativeDoorIrisDrawInput : NativeBlackFadeDrawInput {
    bool count_known=false;std::uint32_t count=0; // SAME actual GP1E64 producer
};
// Entire29AE0..2A0C0 with actual5D138. Original11-point DATA contour;
// unsupported counts beyond that owned immutable extent refuse. Phase uses
// LHU and signed16 truncation, not the black fade's signed32/opaque branches.
inline bool plan_native_door_iris_draw(const NativeDoorIrisDrawProfile& profile,const NativeDoorIrisDrawInput& in,
    NativeBlackFadeDrawPlan& out,std::string& error){
    if(!profile.ready_||!in.phase_known||!in.count_known||in.count>profile.points_.size()||!in.frame_known||in.index>1||
       in.table!=0x7f1a0+4096*in.index||in.cursor%4||in.packet.coordinate%4||in.packet.bytes.size()!=in.packet.known.size()||
       in.cursor<in.packet.coordinate||std::uint64_t(in.cursor)+72*in.count+12>std::uint64_t(in.packet.coordinate)+in.packet.bytes.size()||
       std::uint64_t(in.packet.coordinate)+in.packet.bytes.size()>0x200000){error="Door iris requires actual phase/count/selected arena/OT";return false;}
    try{
        NativeBlackFadeDrawPlan p;p.packet=in.packet;p.head=in.head;p.cursor=in.cursor;
        const auto half=[](std::int32_t v){const auto low=std::uint32_t(v)&65535u;return low<32768?std::int32_t(low):std::int32_t(low)-65536;};
        const auto shift=[](std::int32_t v,unsigned n){return v>=0?v>>n:-std::int32_t((std::uint64_t(-std::int64_t(v))+((1u<<n)-1))>>n);};
        const auto scalar=[&](unsigned pc,unsigned at,unsigned v){p.writes.push_back({pc,at,v,4});};
        const auto put=[&](unsigned pc,unsigned at,std::int32_t v,unsigned width){native_finu_detail::put(p.packet,at-p.packet.coordinate,std::uint32_t(v),width,pc,p.writes);};
        const auto get=[&](unsigned at,unsigned width){std::uint32_t v=0;for(unsigned j=0;j<width;++j)v|=std::uint32_t(p.packet.bytes[at-p.packet.coordinate+j])<<(8*j);return v;};
        const auto h=[&](unsigned at){return half(std::int32_t(get(at,2)));};
        const auto vertical=[&](std::int32_t v){v=half(v);return shift(v,1)+shift(v,3)+128;};
        const auto link=[&](unsigned pc,unsigned headPc,unsigned a){
            put(pc,a,std::int32_t((get(a,4)&0xff000000u)|(p.head&0xffffffu)),4);
            p.head=(p.head&0xff000000u)|(a&0xffffffu);scalar(headPc,in.table,p.head);++p.packets;
        };
        const auto scale=std::max(0,std::min(256,half(256-std::int32_t(in.phase&65535u))));
        for(unsigned i=0;i<in.count;++i){
            const auto first=i==0?0u:i==in.count-1?in.count-2:i-1;
            const auto second=i==0?1u:i==in.count-1?i:i+1;
            const auto& a=profile.points_[first];const auto& b=profile.points_[second];
            unsigned t=p.cursor+34;
            put(0x29bc4,t-31,8,1);put(0x29bc8,t-27,0x3a,1);
            const std::array<unsigned,12> colorA{{28,29,30,20,21,22,12,13,14,4,5,6}};
            for(unsigned j=0;j<colorA.size();++j)put(0x29bcc+4*j,t-colorA[j],255,1);
            put(0x29c10,t-26,shift(scale*a[0],10),2);put(0x29c2c,t-24,shift(-scale*a[1],10),2);
            put(0x29c4c,t-18,shift(scale*b[0],10),2);
            put(0x29c68,t-24,h(t-24)*2,2);put(0x29c70,t-26,h(t-26)*2,2);
            put(0x29c80,t-16,shift(-scale*b[1],10),2);
            put(0x29c94,t-18,h(t-18)*2,2);put(0x29c98,t-16,h(t-16)*2,2);
            put(0x29ca4,t-10,a[0],2);put(0x29cb4,t-8,-a[1],2);put(0x29cc0,t-2,b[0],2);
            put(0x29cd0,t-18,std::int32_t(get(t-18,2))+256,2);
            put(0x29cdc,t-26,std::int32_t(get(t-26,2))+256,2);put(0x29ce8,t-10,std::int32_t(get(t-10,2))+256,2);
            put(0x29cf4,t,-b[1],2);put(0x29d10,t-24,vertical(h(t-24)),2);
            put(0x29d28,t-16,vertical(h(t-16)),2);put(0x29d50,t-8,vertical(h(t-8)),2);
            put(0x29d60,t-2,std::int32_t(get(t-2,2))+256,2);put(0x29d74,t,vertical(-b[1]),2);
            if(h(t-10)<-256)put(0x29d78,t-10,-256,2);
            if(h(t-10)>640)put(0x29d90,t-10,640,2);
            if(h(t-2)<-256)put(0x29da8,t-2,-256,2);
            if(h(t-2)>640)put(0x29dc0,t-2,640,2);
            if(h(t-8)<-256)put(0x29dd8,t-8,-256,2);
            if(h(t-8)>511)put(0x29df0,t-8,511,2);
            if(h(t)<-256)put(0x29e08,t,-256,2);
            if(h(t)>511)put(0x29e20,t,511,2);
            link(0x29e44,0x29e58,p.cursor);p.cursor+=36;t+=36;
            put(0x29e5c,t-31,8,1);put(0x29e60,t-27,0x3a,1);
            for(unsigned j=0;j<6;++j)put(0x29e64+4*j,t-colorA[j],0,1);
            for(unsigned j=6;j<12;++j)put(0x29e64+4*j,t-colorA[j],255,1);
            put(0x29ea8,t-10,shift(scale*a[0],10),2);put(0x29eac,t-26,h(t-10),2);
            put(0x29ec8,t-8,shift(-scale*a[1],10),2);put(0x29ecc,t-24,h(t-8),2);
            put(0x29ee4,t-2,shift(scale*b[0],10),2);put(0x29ee8,t-18,h(t-2),2);
            put(0x29f14,t,shift(-scale*b[1],10),2);put(0x29f18,t-16,h(t),2);
            put(0x29f1c,t-10,h(t-10)*2,2);put(0x29f2c,t-8,h(t-8)*2,2);put(0x29f38,t,h(t)*2,2);put(0x29f44,t-2,h(t-2)*2,2);
            put(0x29f50,t-18,std::int32_t(get(t-18,2))+256,2);put(0x29f68,t-26,std::int32_t(get(t-26,2))+256,2);
            put(0x29f78,t-10,std::int32_t(get(t-10,2))+256,2);
            put(0x29fa0,t-24,vertical(h(t-24)),2);put(0x29fa4,t-16,vertical(h(t-16)),2);
            put(0x29fc0,t-2,std::int32_t(get(t-2,2))+256,2);put(0x29fcc,t-8,vertical(h(t-8)),2);put(0x29fec,t,vertical(h(t)),2);
            link(0x2a008,0x2a028,p.cursor);p.cursor+=36;
        }
        put(0x5d14c,p.cursor+3,2,1);put(0x5d168,p.cursor+4,std::int32_t(0xe1000240u),4);put(0x5d1c0,p.cursor+8,0,4);
        // SetDrawMode's tag is linked using the current high byte, just like
        // both G4 packets. The OT store is24 bytes after the packet store.
        put(0x2a074,p.cursor,std::int32_t((get(p.cursor,4)&0xff000000u)|(p.head&0xffffffu)),4);
        p.head=(p.head&0xff000000u)|(p.cursor&0xffffffu);scalar(0x2a08c,in.table,p.head);++p.packets;
        p.cursor+=12;scalar(0x2a0a4,0x78e80+4*in.index,p.cursor);p.known=true;out=std::move(p);error.clear();return true;
    }catch(const std::exception& e){error=std::string("Door iris29AE0: ")+e.what();return false;}
}
}
