#pragma once
#include "camera_pose.h"
#include <algorithm>
#include <cstring>
#include <vector>
namespace hp1native {
namespace native_frustum_detail {
inline std::int32_t s32(std::uint32_t v){std::int32_t out;std::memcpy(&out,&v,4);return out;}
inline std::int16_t s16(std::uint32_t v){const auto h=std::uint16_t(v);std::int16_t out;std::memcpy(&out,&h,2);return out;}
inline std::uint32_t sar(std::uint32_t v,unsigned n){return(v>>n)|((v&0x80000000u)?(~0u<<(32-n)):0u);}
inline std::uint32_t mul12(std::uint32_t a,std::uint32_t b){return sar(a*b,12);}
}
// Original5DF44, scalar PsyQ rotation constructor. Separate from5DD04 and
// from transposing a rolled view. Tables must come from admitted original data.
inline bool native_sdk_rotation_5df44(const SourceCameraTables& tables,const std::array<std::int16_t,3>& angle,
    std::array<std::int16_t,9>& out,std::string& error){
    using namespace native_frustum_detail;error.clear();if(!tables.ready){error="SDK rotation source tables unavailable";return false;}
    std::array<std::uint32_t,3> sine{},cosine{};
    for(unsigned axis=0;axis<3;++axis){const auto value=std::int32_t(angle[axis]),magnitude=value<0?-value:value;
        const auto& pair=tables.sdk_sine_cosine[std::uint32_t(magnitude)&4095];
        if(pair[0]<-4096||pair[0]>4096||pair[1]<-4096||pair[1]>4096){error="SDK rotation trigonometric value outside admitted range";return false;}
        sine[axis]=std::uint32_t(value<0?-std::int32_t(pair[0]):pair[0]);cosine[axis]=std::uint32_t(std::int32_t(pair[1]));}
    const auto sx=sine[0],sy=sine[1],sz=sine[2],cx=cosine[0],cy=cosine[1],cz=cosine[2];
    const auto a=mul12(sx,sy),b=mul12(sy,cx);
    const std::array<std::uint32_t,9> words{mul12(cy,cz),mul12(a,cz)-mul12(sz,cx),mul12(b,cz)+mul12(sx,sz),
        mul12(sz,cy),mul12(a,sz)+mul12(cx,cz),mul12(b,sz)-mul12(sx,cz),0u-sy,mul12(sx,cy),mul12(cx,cy)};
    std::array<std::int16_t,9> next;for(unsigned i=0;i<9;++i)next[i]=s16(words[i]);out=next;return true;
}
//13AB8 uses signed ASR of the LOW32 product; large u16 products can be negative.
inline std::uint32_t native_source_focal_word(std::uint16_t height,std::uint16_t scale)noexcept{
    return native_frustum_detail::sar(std::uint32_t(height)*scale,8);
}
inline std::uint16_t native_source_asl_focal_scale(std::uint32_t q12)noexcept{
    return std::uint16_t(native_frustum_detail::sar(q12,12));
}
struct NativeFrustumInput {
    std::array<std::uint8_t,32> inverse{},inverse_known{};
    std::uint32_t focal=0;bool focal_known=false;
    // Five source VECTOR stack preimages. Transform writes XYZ, never pad.
    std::array<std::uint8_t,80> point_preimage{},point_known{};
};
struct NativeFrustumWrite {
    std::uint32_t address=0,value=0;std::uint8_t known=0;
};
struct NativeFrustumPlan {
    std::vector<NativeFrustumWrite> writes;
    std::array<std::uint8_t,80> points{},point_known{};
    std::array<std::uint32_t,4> bounds{},portal_directions{}; // minX,minZ,maxX,maxZ /Lx,Lz,Rx,Rz
    std::uint32_t fallback=0;
};
// Complete1A114 scalar effects, using portable matrix arithmetic for the
// admitted5FA58 MVMVA(sf12, RT,V0,TR) MAC results. Does not execute an emulator.
// Copied padding retains its explicit unknown mask; no invented known zeros.
inline bool plan_native_source_frustum(const NativeFrustumInput& in,NativeFrustumPlan& out,std::string& error){
    using namespace native_frustum_detail;error.clear();
    if(!in.focal_known){error="Original focal word unknown";return false;}
    for(unsigned i=0;i<32;++i)if(i<18||i>=20){if(in.inverse_known[i]!=1){error="Original inverse matrix field unknown";return false;}}
    for(auto k:in.point_known)if(k>1){error="Frustum point preimage known mask invalid";return false;}
    const auto word=[&](unsigned at,unsigned n){std::uint32_t v=0;for(unsigned i=0;i<n;++i)v|=std::uint32_t(in.inverse[at+i])<<(8*i);return v;};
    std::array<std::int16_t,9> rotation;std::array<std::uint32_t,3> translation;
    for(unsigned i=0;i<9;++i)rotation[i]=s16(word(2*i,2));
    for(unsigned i=0;i<3;++i)translation[i]=sar(word(20+4*i,4),1);
    NativeFrustumPlan next;next.points=in.point_preimage;next.point_known=in.point_known;
    const auto put=[&](unsigned point,unsigned axis,std::uint32_t v){for(unsigned b=0;b<4;++b){next.points[16*point+4*axis+b]=std::uint8_t(v>>(8*b));next.point_known[16*point+4*axis+b]=1;}};
    const auto get=[&](unsigned point,unsigned axis){std::uint32_t v=0;for(unsigned b=0;b<4;++b)v|=std::uint32_t(next.points[16*point+4*axis+b])<<(8*b);return v;};
    const auto mask=[&](unsigned point,unsigned axis){std::uint8_t v=0;for(unsigned b=0;b<4;++b)v|=next.point_known[16*point+4*axis+b]<<b;return v;};
    const std::array<std::array<std::int16_t,3>,5> local{{{0,0,0},{-25600,12000,s16(in.focal*50u)},
        {25600,12000,s16(in.focal*50u)},{25600,-12000,s16(in.focal*50u)},{-25600,-12000,s16(in.focal*50u)}}};
    for(unsigned point=0;point<5;++point)for(unsigned row=0;row<3;++row){
        std::int64_t sum=std::int64_t(s32(translation[row]))*4096;
        for(unsigned col=0;col<3;++col)sum+=std::int64_t(rotation[3*row+col])*local[point][col];
        // A44-bit wrap changes the sf12 MAC read by2^32, so its low word is
        // exactly this one floor shift +U32 reduction. IR/FLAG are not consumed
        // by source1A114 (5FA58 writes FLAG only to an unused stack word).
        const auto shifted=sum>=0?sum/4096:-((-sum+4095)/4096);put(point,row,std::uint32_t(shifted));
    }
    const auto emit=[&](std::uint32_t at,std::uint32_t value,std::uint8_t known=15){next.writes.push_back({at,value,known});};
    const auto copy=[&](unsigned point,std::uint32_t at){for(unsigned axis=0;axis<4;++axis)emit(at+4*axis,get(point,axis),mask(point,axis));};
    copy(0,0x791bc);
    next.bounds={get(0,0),get(0,2),get(0,0),get(0,2)};
    emit(0x7ba10,next.bounds[0]);emit(0x7ba20,next.bounds[2]);emit(0x7ba18,next.bounds[1]);emit(0x7ba28,next.bounds[3]);
    for(unsigned i=1;i<5;++i){const auto x=get(i,0),z=get(i,2);
        if(s32(x)<s32(next.bounds[0])){next.bounds[0]=x;emit(0x7ba10,x);}
        if(s32(z)<s32(next.bounds[1])){next.bounds[1]=z;emit(0x7ba18,z);}
        if(s32(next.bounds[2])<s32(x)){next.bounds[2]=x;emit(0x7ba20,x);}
        if(s32(next.bounds[3])<s32(z)){next.bounds[3]=z;emit(0x7ba28,z);}
    }
    emit(0x77ab4,0);
    for(unsigned i=0;i<4;++i){next.bounds[i]<<=1;emit(std::array<std::uint32_t,4>{0x7ba10,0x7ba18,0x7ba20,0x7ba28}[i],next.bounds[i]);}
    next.bounds[0]-=2048;next.bounds[1]-=2048;next.bounds[2]+=2048;next.bounds[3]+=2048;
    for(unsigned i=0;i<4;++i)emit(std::array<std::uint32_t,4>{0x7ba10,0x7ba18,0x7ba20,0x7ba28}[i],next.bounds[i]);
    bool nonnegative=true,nonpositive=true;
    for(unsigned i=1;i<5;++i){const auto j=i==4?1:i+1;
        const auto area=(get(j,0)-get(i,0))*(get(i,2)-get(0,2))-(get(i,0)-get(0,0))*(get(j,2)-get(i,2));
        nonnegative=nonnegative&&s32(area)>=0;nonpositive=nonpositive&&s32(area)<=0;}
    if(nonnegative||nonpositive){next.fallback=1;emit(0x77ab4,1);}
    if(!next.fallback){
        for(unsigned i=1;i<5;++i){put(i,0,get(i,0)-get(0,0));put(i,2,get(i,2)-get(0,2));}
        unsigned right=1,left=1;copy(1,0x791ac);copy(1,0x7919c);
        for(unsigned i=2;i<5;++i){
            if(s32(get(left,0)*get(i,2)-get(i,0)*get(left,2))<0){left=i;copy(i,0x7919c);}
            if(s32(get(right,0)*get(i,2)-get(i,0)*get(right,2))>0){right=i;copy(i,0x791ac);}
        }
        emit(0x7919c,get(left,0)<<1);emit(0x791a0,get(left,1)<<1);emit(0x791a4,get(left,2)<<1);
        emit(0x791ac,get(right,0)<<1);emit(0x791b0,get(right,1)<<1);emit(0x791b4,get(right,2)<<1);
        next.portal_directions={get(left,0)<<1,get(left,2)<<1,get(right,0)<<1,get(right,2)<<1};
    }
    out=std::move(next);return true;
}
}
