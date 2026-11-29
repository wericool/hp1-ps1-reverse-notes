#pragma once
#include "particle_boot.h"
#include "native-source-projection.h"
namespace hp1native {
struct NativeCounterEffectQuad {
    std::array<std::array<std::int16_t,2>,4> xy{};
    std::array<std::array<std::uint8_t,3>,4> colour{};
    std::array<std::uint32_t,4> source_colour_words{};bool source_colour_words_known=false;
    std::uint16_t depth=0;
    unsigned bucket=0,counter=0,first_point=0;
};
struct NativeCounterEffectFrame {
    bool known=false;
    std::uint64_t process=0,pool_generation=0,update=0,sequence=0,source_view_sequence=0;
    NativeSourceProjection camera;
    std::vector<NativeCounterEffectQuad> quads;
    unsigned active=0,projected=0,culled=0;
};
inline bool same_native_counter_camera(const NativeSourceProjection& a,const NativeSourceProjection& b){
    return a.rotation==b.rotation&&a.translation==b.translation&&a.focal==b.focal&&a.offset_x==b.offset_x&&a.offset_y==b.offset_y;
}
// Original51A24/51D44: one detached candidate. The caller commits the pool and
// presentation frame together once per source presentation tick, never per draw.
inline bool plan_native_counter_effects(const ParticleBootSnapshot& pool,const NativeSourceProjection& camera,
    ParticleBootSnapshot& output,NativeCounterEffectFrame& frame,std::string& error){
    using namespace native_cell_detail;
    if(!pool.known||!pool.generation){error="Counter effects require the actual known particle owner";return false;}
    auto next=pool;NativeCounterEffectFrame planned;planned.known=true;planned.pool_generation=pool.generation;planned.camera=camera;
    for(unsigned number=0;number<next.counters.size();++number){
        auto& record=next.counters[number];
        const auto read=[&](unsigned at,unsigned count,std::uint32_t& value){value=0;
            if(at>record.bytes.size()||count>record.bytes.size()-at)return false;
            for(unsigned k=0;k<count;++k){if(!record.known.test(at+k))return false;value|=std::uint32_t(record.bytes[at+k])<<(8*k);}return true;};
        const auto store=[&](unsigned at,unsigned count,std::uint32_t value){for(unsigned k=0;k<count;++k){record.bytes[at+k]=std::uint8_t(value>>(8*k));record.known.set(at+k);}};
        std::uint32_t active=0,count=0;
        if(!read(0x234,4,active)){error="Counter active word unknown";return false;}
        if(!active)continue;
        ++planned.active;
        if(!read(0x230,4,count)||(count>20||(count&1u))){error="Counter point count outside completed paired0..20 domain";return false;}
        for(unsigned i=20-count;i<20;++i){
            std::array<std::uint32_t,3> position{};
            for(unsigned k=0;k<3;++k)if(!read(16*i+4*k,4,position[k])){error="Counter source point unknown";return false;}
            auto local=camera;local.translation=translated(camera.rotation,camera.translation,position);
            const auto point=project_native_source_point(local,{0,0,0});
            for(unsigned k=0;k<3;++k){std::uint32_t value=0;
                if(!read(0x1e0+4*i+k,1,value)){error="Counter source colour unknown";return false;}
                store(0x1e0+4*i+k,1,value>40?value-40:0);
            }
            const auto y=std::uint32_t(std::int32_t(point.y));const auto converted=s16(sar(y,1)+sar(y,3));
            store(0x140+4*i,2,std::uint16_t(point.x));store(0x142+4*i,2,std::uint16_t(converted));
            store(0x190+4*i,4,point.depth);++planned.projected;
        }
        for(unsigned first=22-count;first<18;first+=2){
            NativeCounterEffectQuad quad;quad.counter=number;quad.first_point=first;
            unsigned sum=0;
            for(unsigned k=0;k<4;++k){std::uint32_t depth=0;
                if(!read(0x190+4*(first+k),4,depth)){error="Counter projected depth unknown";return false;}sum+=depth;}
            quad.depth=std::uint16_t(sum>>2);
            if(quad.depth<256){++planned.culled;continue;}
            unsigned clip=0;
            for(unsigned k=0;k<4;++k){std::uint32_t packed=0;
                if(!read(0x140+4*(first+k),4,packed)){error="Counter projected coordinate unknown";return false;}
                const auto x=s16(packed),y=s16(packed>>16);quad.xy[k]={x,y};
                clip+=(x<0?1u:0u)+(x>=512?16u:0u)+(y<0?256u:0u)+(y>=410?4096u:0u);
            }
            if(clip&0x4444u){++planned.culled;continue;}
            for(unsigned k=0;k<4;++k){std::uint32_t packed=0;
                if(!read(0x1e0+4*(first+k),4,packed)){error="Counter packet colour word unknown";return false;}
                quad.source_colour_words[k]=packed;
                for(unsigned c=0;c<3;++c)quad.colour[k][c]=std::uint8_t(packed>>(8*c));
            }
            quad.source_colour_words_known=true;
            quad.bucket=(quad.depth>>5)<=256u?(quad.depth>>5):224u+(quad.depth>>8);
            planned.quads.push_back(quad);
        }
    }
    output=std::move(next);frame=std::move(planned);error.clear();return true;
}
}
