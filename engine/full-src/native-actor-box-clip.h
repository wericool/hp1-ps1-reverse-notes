#pragma once
#include "native-source-projection.h"
#include "native-actor-light-gte.h"
#include <bitset>
#include <fstream>
namespace hp1native {
class NativeActorBoxProfile {
    bool ready_=false;
    friend bool prepare_native_actor_box(const std::filesystem::path&,NativeActorBoxProfile&,std::string&);
public:bool ready()const noexcept{return ready_;}
};
inline bool prepare_native_actor_box(const std::filesystem::path& gam,NativeActorBoxProfile& out,std::string& error){
    std::ifstream f(gam,std::ios::binary);f.seekg(0x1f96c-0xf800);std::uint64_t hash=14695981039346656037ull;
    for(unsigned i=0;i<1240;++i){const auto b=f.get();if(b<0){error="Actor box source truncated";return false;}hash=(hash^std::uint8_t(b))*1099511628211ull;}
    if(hash!=9714729599736179726ull){error="Actor box source differs";return false;}
    NativeActorBoxProfile next;next.ready_=true;out=next;error.clear();return true;
}
struct NativeActorBoxInput {
    std::array<std::uint8_t,32> camera{},actor{};std::bitset<32> camera_known,actor_known;
    std::array<std::uint8_t,72> header{};std::bitset<72> header_known;
    bool projection_known=false;std::uint16_t focal=0;
    std::int32_t offset_x=0,offset_y=0;
};
struct NativeActorBoxPlan {
    NativeSourceProjection composed;
    std::array<NativeSourceProjectedPoint,9> points;
    std::uint32_t common_mask=0;
    bool clipped=false;
};
// Actual1F96C..1FE44 consumed matrix/projection/clip results. No guest RAM,
// scratchpad, CPU/GTE registers or instruction interpreter exists in this port.
// Header point0 is the lighting depth; ONLY corners1..8 enter the clip AND.
inline bool plan_native_actor_box(const NativeActorBoxProfile& profile,const NativeActorBoxInput& in,NativeActorBoxPlan& out,std::string& error){
    const auto fail=[&](const char* s){error=s;return false;};
    if(!profile.ready()||!in.projection_known){return fail("Actor box requires proved source and current projection");}
    try {
        const auto read=[](const auto& bytes,const auto& known,unsigned at,unsigned n){std::uint32_t v=0;
            for(unsigned i=0;i<n;++i){if(!known.test(at+i)){throw "Actor box consumed source byte unknown";}v|=std::uint32_t(bytes[at+i])<<(8*i);}return v;};
        std::array<std::int16_t,9> cameraR{},actorR{};std::array<std::int32_t,3> cameraT{},actorT{};
        for(unsigned i=0;i<9;++i){cameraR[i]=native_frustum_detail::s16(read(in.camera,in.camera_known,2*i,2));actorR[i]=native_frustum_detail::s16(read(in.actor,in.actor_known,2*i,2));}
        for(unsigned i=0;i<3;++i){cameraT[i]=native_cell_detail::s32(read(in.camera,in.camera_known,20+4*i,4));actorT[i]=native_cell_detail::s32(read(in.actor,in.actor_known,20+4*i,4));}
        NativeActorBoxPlan next;next.composed.rotation=native_gte_matrix_product(cameraR,actorR);
        next.composed.focal=in.focal;next.composed.offset_x=in.offset_x;next.composed.offset_y=in.offset_y;
        std::array<std::int16_t,3> high{},low{};
        for(unsigned i=0;i<3;++i){const auto t=std::int64_t(actorT[i]),magnitude=t<0?-t:t;const auto sign=t<0?-1:1;
            high[i]=native_frustum_detail::s16(std::uint32_t(sign*(magnitude>>15)));low[i]=native_frustum_detail::s16(std::uint32_t(sign*(magnitude&32767)));}
        for(unsigned row=0;row<3;++row){std::int64_t mh=0,ml=std::int64_t(cameraT[row])*4096;
            for(unsigned j=0;j<3;++j){mh+=std::int64_t(cameraR[3*row+j])*high[j];ml+=std::int64_t(cameraR[3*row+j])*low[j];}
            next.composed.translation[row]=std::uint32_t(ml>>12)+(std::uint32_t(mh)<<3);
        }
        next.common_mask=255;
        for(unsigned p=0;p<9;++p){std::array<std::int16_t,3> point{};
            for(unsigned j=0;j<3;++j){point[j]=native_frustum_detail::s16(read(in.header,in.header_known,8*p+2*j,2));}
            auto& result=next.points[p];result=project_native_source_point(next.composed,point);
            if(p){const auto mask=(result.x<0?1u:0)|(result.x>=512?2u:0)|(result.y<0?4u:0)|(result.y>=410?8u:0)|
                (result.depth<512?16u:0)|(result.depth>63488?32u:0);next.common_mask&=mask;}
        }
        next.clipped=next.common_mask!=0;out=next;error.clear();return true;
    }catch(const char* s){return fail(s);}
}
}
