#pragma once
#include "native-source-projection.h"
#include <fstream>
#include <vector>

namespace hp1native {
class NativeMapDepthProjectionProfile {
    bool ready_=false;
    friend bool prepare_native_map_depth_projection(const std::filesystem::path&,NativeMapDepthProjectionProfile&,std::string&);
public:
    bool ready()const noexcept{return ready_;}
};
inline bool prepare_native_map_depth_projection(const std::filesystem::path& gam,NativeMapDepthProjectionProfile& out,std::string& error){
    std::ifstream file(gam,std::ios::binary);
    for(const auto& span:std::array<std::array<std::uint64_t,3>,2>{{{{0x56390,0x25c,5527223226952607749ull}},{{0x10604,40,5120274308338873346ull}}}}){
        file.seekg(std::streamoff(span[0]-0xf800));std::uint64_t hash=14695981039346656037ull;
        for(unsigned i=0;i<span[1];++i){const auto byte=file.get();if(byte<0){error="Map depth projection source truncated";return false;}hash=(hash^std::uint8_t(byte))*1099511628211ull;}
        if(hash!=span[2]){error="Map depth projection original source differs";return false;}
    }
    NativeMapDepthProjectionProfile next;next.ready_=true;out=next;error.clear();return true;
}
struct NativeMapDepthProjectionInput {
    NativeSourceProjection projection;
    bool projection_known=false,count_known=false,limits_known=false,fog_words_known=false,far_colour_known=false;
    unsigned count=0;
    std::int32_t near_clip=0,far_clip=0,screen_y_limit=0,fog_near=0;
    std::uint32_t fog_shift_word=0; // actual7D2F8, transformed by source563F0..563F8
    std::array<std::int32_t,3> far_colour{};
    std::vector<std::uint8_t> vertices,vertex_known,colours,colour_known;
};
struct NativeMapDepthProjectedVertex {std::uint32_t xy=0,depth_clip=0,colour=0;};
struct NativeMapDepthProjectionPlan {
    std::vector<NativeMapDepthProjectedVertex> vertices;
    unsigned fogged=0,black=0;
};
namespace native_map_depth_detail {
inline std::int64_t wrap44(std::int64_t value)noexcept{
    const auto bits=std::uint64_t(value)&((1ull<<44)-1);
    return bits&(1ull<<43)?std::int64_t(bits)-(1ll<<44):std::int64_t(bits);
}
inline std::uint8_t dpcs(std::uint8_t colour,std::int32_t far_colour,std::uint32_t intensity)noexcept{
    using namespace native_cell_detail;
    const auto base=std::int64_t(colour)*65536;
    const auto difference=s32(std::uint32_t(floor12(wrap44(std::int64_t(far_colour)*4096-base))));
    const auto step=std::max(-32768,std::min(32767,difference));
    const auto mac=s32(std::uint32_t(floor12(wrap44(base+std::int64_t(std::int16_t(std::uint16_t(intensity)))*step))));
    return std::uint8_t(std::max(0,std::min(255,s32(sar(std::uint32_t(mac),4)))));
}
}
// Entire56390..565EC retained outputs: actual RTPS, clip/depth words and
// original DPCS RGB/CODE. Count0 still executes one vertex. The next8-byte
// prefetch needs owner extent, but its unused values and vertex padding may
// remain unknown. No guest CPU, global mutation or shader approximation.
inline bool project_native_map_depth(const NativeMapDepthProjectionProfile& profile,const NativeMapDepthProjectionInput& in,
    NativeMapDepthProjectionPlan& out,std::string& error){
    const auto fail=[&](const char* message){error=message;return false;};
    if(!profile.ready()||!in.projection_known||!in.count_known||!in.limits_known||!in.fog_words_known||in.count>65535)
        return fail("Map depth projection current source/count/limits/fog words unavailable");
    const auto count=std::max(1u,in.count);
    if(in.vertices.size()!=in.vertex_known.size()||in.colours.size()!=in.colour_known.size()||
       8ull*(count+1)>in.vertices.size()||4ull*count>in.colours.size())return fail("Map depth projection vertex/prefetch/colour owner extent differs");
    try{
        using namespace native_cell_detail;
        NativeMapDepthProjectionPlan next;next.vertices.reserve(count);
        const auto shift=(in.fog_shift_word+1u)>>1;
        for(unsigned i=0;i<count;++i){
            std::array<std::int16_t,3> point{};
            for(unsigned j=0;j<3;++j){const auto at=8*i+2*j;
                if(!in.vertex_known[at]||!in.vertex_known[at+1])return fail("Map depth projection consumed vertex unknown");
                point[j]=s16(std::uint32_t(in.vertices[at])|(std::uint32_t(in.vertices[at+1])<<8));}
            const auto p=project_native_source_point(in.projection,point);
            const auto x=std::uint32_t(std::uint16_t(p.x)),source_y=std::uint32_t(std::uint16_t(p.y));
            const auto y=(source_y>>3)+(source_y>>1);
            NativeMapDepthProjectedVertex vertex;vertex.xy=(y<<16)+x;
            const auto flags=(std::int32_t(p.depth)<in.near_clip?16u:0u)|(in.far_clip<std::int32_t(p.depth)?32u:0u)|
                ((511u<x?1u:0u)<<(x>>15))|((in.screen_y_limit<std::int32_t(y)?1u:0u)<<((y>>15)+2));
            vertex.depth_clip=(std::uint32_t(p.depth)<<8)|flags;
            const auto delta=std::uint32_t(p.depth)-std::uint32_t(in.fog_near);
            if(s32(delta)>=0&&!(std::int32_t(p.depth)<in.far_clip)){vertex.colour=0;++next.black;}
            else{
                for(unsigned j=0;j<3;++j)if(!in.colour_known[4*i+j])return fail("Map depth projection consumed colour unknown");
                if(s32(delta)<0){vertex.colour=0xff000000u;for(unsigned j=0;j<3;++j)vertex.colour|=std::uint32_t(in.colours[4*i+j])<<(8*j);}
                else{
                    if(!in.far_colour_known)return fail("Map depth projection consumed far colour unknown");
                    auto intensity=(delta<<3)>>(shift&31);
                    if(shift&1u){intensity+=intensity>>2;intensity+=intensity>>4;intensity+=intensity>>8;}
                    const auto code_mask=std::uint8_t(((intensity&0xff0u)^0xff0u)>>4);
                    if(code_mask!=255&&!in.colour_known[4*i+3])return fail("Map depth projection consumed CODE unknown");
                    const auto code=code_mask==255?255u:unsigned(code_mask|in.colours[4*i+3]);
                    vertex.colour=std::uint32_t(code)<<24;
                    for(unsigned j=0;j<3;++j)vertex.colour|=std::uint32_t(native_map_depth_detail::dpcs(in.colours[4*i+j],in.far_colour[j],intensity))<<(8*j);
                    ++next.fogged;
                }
            }
            next.vertices.push_back(vertex);
        }
        out=std::move(next);error.clear();return true;
    }catch(const std::bad_alloc&){return fail("Map depth projection host output allocation refused");}
}
}
