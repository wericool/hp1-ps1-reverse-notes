#pragma once
#include "native-mode5-map-packets.h"
#include <stdexcept>
namespace hp1native {
// Upper bytes of interpolated RGB words are never written by1D184 and never
// consumed by the GPU. Carry opaque preimages explicitly when available;
// otherwise their unknownness propagates,never an invented known zero.
struct NativeMode5NearPadding {std::array<std::uint8_t,2> colour_high{};std::bitset<2> known;};
struct NativeMode5NearWrite {std::uint32_t offset=0,value=0;unsigned width=0,known=0;};
struct NativeMode5NearPlan {
    NativeOrderingTable table;std::vector<std::uint32_t> controls;
    std::vector<NativeMode5NearWrite> writes;
    std::uint32_t cursor=0,high_water=0;unsigned marked=0,attempts=0,triangles=0,quads=0;
    bool completed=false;
};
// Complete inline1D184..1DF20,including speculative payload stores before
// NCLIP culling,cleared facebit20,triangle/quad expansion and source OT links.
// Pure scalar source projection/interpolation;no guestCPU/GTE/GPU runtime.
inline bool plan_native_mode5_near(const NativeMode5MapProfile& profile,const NativeMode5ProjectionInput& projection,
    const NativeMode5PacketInput& input,const NativeMode5PacketPlan& ordinary,std::uint32_t cursor,std::uint32_t capacity,
    const NativeOrderingTable& table,const NativeMode5NearPadding& padding,NativeMode5NearPlan& out,std::string& error){
    const auto fail=[&](const char* why){error=why;return false;};
    if(!profile.ready()||input.faces.size()!=ordinary.controls.size()||(cursor&3u)||std::uint64_t(cursor)+capacity>0x200000u)return fail("Mode5 near requires qualified source batch and bounded current arena");
    try{NativeMode5NearPlan next;next.table=table;next.controls=ordinary.controls;next.cursor=cursor;
        const auto emit=[&](unsigned off,unsigned width,std::uint32_t value,unsigned known){const auto at=std::uint64_t(next.cursor-cursor)+off;if(at+width>capacity)throw std::runtime_error("Mode5 near speculative/packet store exceeds source arena");next.writes.push_back({std::uint32_t(at),value,width,known});next.high_water=std::max(next.high_water,std::uint32_t(at+width));};
        const auto s32=[](std::uint32_t v){return native_cell_detail::s32(v);};
        const auto sar=[&](std::uint32_t v,unsigned n){return s32(native_frustum_detail::sar(v,n));};
        const auto interpolate=[&](std::int32_t a,std::int32_t b,std::uint32_t w){return std::uint32_t(a)+std::uint32_t(sar(std::uint32_t(std::uint64_t(std::uint32_t(b)-std::uint32_t(a))*w),12));};
        const auto point=[&](unsigned index){if(index>=input.vertices.size()||index>=input.vertex_known.size()||!input.vertex_known[index]||8ull*index+6>projection.bytes.size()||projection.bytes.size()!=projection.known.size())throw std::runtime_error("Mode5 near vertex outside known source inputs");std::array<std::int16_t,3> p{};for(unsigned j=0;j<3;++j){const auto at=8*index+2*j;if(!projection.known[at]||!projection.known[at+1])throw std::runtime_error("Mode5 near consumed source vertex unknown");p[j]=native_frustum_detail::s16(unsigned(projection.bytes[at])|(unsigned(projection.bytes[at+1])<<8));}return p;};
        const auto colour=[&](unsigned index){if(index>=input.colours.size()||index>=input.colour_known.size()||!input.colour_known[index])throw std::runtime_error("Mode5 near consumed source colour unknown");return input.colours[index];};
        const auto xy=[&](const NativeSourceProjectedPoint& p){const auto y=sar(std::uint32_t(std::int32_t(p.y)),1)+sar(std::uint32_t(std::int32_t(p.y)),3);return std::uint32_t(std::uint16_t(p.x))+(std::uint32_t(y)<<16);};
        const auto area=[](const auto& p){std::array<NativeRigidProjectedVertex,3> v{};for(unsigned j=0;j<3;++j)v[j].xy=std::uint16_t(p[j].x)|(std::uint32_t(std::uint16_t(p[j].y))<<16);return native_actor_face_area(v[0],v[1],v[2]);};
        if(ordinary.near_count){if(!projection.projection_known||!projection.count_known||!projection.limits_known)return fail("Mode5 near source projection unavailable");
            for(unsigned f=0;f<input.faces.size();++f){auto control=next.controls[f];if(!(control&0x100000u))continue;++next.marked;control&=~0x100000u;next.controls[f]=control;const auto& face=input.faces[f];const unsigned count=control&0x8000000u?4u:3u;std::uint32_t depth=0;
                for(unsigned j=0;j<count;++j){if(!face.known.test(2*j)||!face.known.test(2*j+1)||face.indices[j]>=input.vertices.size()||face.indices[j]>=input.vertex_known.size()||!input.vertex_known[face.indices[j]])return fail("Mode5 near face index/depth unknown");const auto value=input.vertices[face.indices[j]].depth_clip;if(s32(depth)<s32(value))depth=value;}
                auto key=sar(depth,13);if(key>256)key=sar(std::uint32_t(key),3)+224;if(control&0x2000000u)++key;if(control&0x10000000u)key+=4;
                if(key<0||key>=1024||!next.table.known.test(unsigned(key)))return fail("Mode5 near OT bucket/head outside known current table");
                const auto descriptor=control&65535u;if(descriptor>=input.descriptors.size()||descriptor>=input.descriptor_known.size())return fail("Mode5 near descriptor outside current source owner");const auto& d=input.descriptors[descriptor];const auto& dk=input.descriptor_known[descriptor];
                const auto uv=[&](unsigned slot){const unsigned offsets[4]{0,4,8,10};const auto at=offsets[slot];if(!dk[at]||!dk[at+1])throw std::runtime_error("Mode5 near source UV unknown");return std::uint16_t(unsigned(d[at])|(unsigned(d[at+1])<<8));};
                const auto attribute=[&](unsigned at){if(!dk[at]||!dk[at+1])throw std::runtime_error("Mode5 near emitted CLUT/TPAGE unknown");return unsigned(d[at])|(unsigned(d[at+1])<<8);};
                const auto link=[&](unsigned bytes,unsigned command){if(std::uint64_t(next.cursor-cursor)+bytes>capacity)throw std::runtime_error("Mode5 near emitted packet extent exceeds arena");emit(3,1,bytes/4-1,1);emit(7,1,command,1);const auto old=next.table.words[unsigned(key)];emit(0,4,((bytes/4-1)<<24)|(old&0xffffffu),15);next.table.words[unsigned(key)]=(old&0xff000000u)|(next.cursor&0xffffffu);next.cursor+=bytes;};
                for(unsigned sub=count==4?2u:1u;sub;--sub){++next.attempts;std::array<unsigned,3> slots=sub==2?std::array<unsigned,3>{1,3,2}:std::array<unsigned,3>{0,1,2};const auto behind=[&](unsigned slot){return bool(input.vertices[face.indices[slot]].depth_clip&16u);};
                    const bool a=behind(slots[0]),b=behind(slots[1]),c=behind(slots[2]);const bool crossing=a!=b||a!=c;
                    if(a==b&&a!=c)slots={slots[2],slots[0],slots[1]};else if(a==c&&a!=b)slots={slots[1],slots[2],slots[0]};
                    std::array<unsigned,3> indices{face.indices[slots[0]],face.indices[slots[1]],face.indices[slots[2]]};std::array<std::array<std::int16_t,3>,3> p{point(indices[0]),point(indices[1]),point(indices[2])};std::array<std::uint32_t,3> rgb{colour(indices[0]),colour(indices[1]),colour(indices[2])};std::array<std::uint16_t,3> tex{uv(slots[0]),uv(slots[1]),uv(slots[2])};
                    std::array<std::uint32_t,2> weights{4096,4096};if(crossing){const auto z0=sar(input.vertices[indices[0]].depth_clip,8);const auto numerator=s32(0u-(std::uint32_t(z0-1024)<<12));for(unsigned j=0;j<2;++j){const auto denominator=sar(input.vertices[indices[j+1]].depth_clip,8)-z0;if(!denominator||(numerator==INT32_MIN&&denominator==-1))return fail("Mode5 near original division trap");weights[j]=std::uint32_t(std::int64_t(numerator)/denominator);}}
                    std::array<std::array<std::int16_t,3>,2> intersection{};std::array<std::uint32_t,2> colours{};std::array<std::uint16_t,2> coords{};
                    for(unsigned j=0;j<2;++j){for(unsigned k=0;k<3;++k){intersection[j][k]=native_frustum_detail::s16(interpolate(p[0][k],p[j+1][k],weights[j]));const auto v=interpolate((rgb[0]>>(8*k))&255u,(rgb[j+1]>>(8*k))&255u,weights[j]);colours[j]|=(v&255u)<<(8*k);}colours[j]|=std::uint32_t(padding.colour_high[j])<<24;for(unsigned k=0;k<2;++k){const auto v=interpolate((tex[0]>>(8*k))&255u,(tex[j+1]>>(8*k))&255u,weights[j]);coords[j]|=std::uint16_t((v&255u)<<(8*k));}}
                    if(!behind(slots[0])){std::array<NativeSourceProjectedPoint,3> screen{project_native_source_point(projection.projection,p[0]),project_native_source_point(projection.projection,intersection[0]),project_native_source_point(projection.projection,intersection[1])};
                        emit(4,4,rgb[0],15);emit(16,4,colours[0],padding.known.test(0)?15:7);emit(28,4,colours[1],padding.known.test(1)?15:7);emit(12,2,tex[0],3);emit(24,2,coords[0],3);emit(36,2,coords[1],3);emit(26,2,attribute(6),3);emit(14,2,attribute(2),3);emit(8,4,xy(screen[0]),15);emit(20,4,xy(screen[1]),15);emit(32,4,xy(screen[2]),15);
                        if(area(screen)>=0||(control&0x4000000u)){link(40,(control&0x20000000u)?0x36:0x34);++next.triangles;}}
                    if(crossing&&!behind(slots[1])){std::array<NativeSourceProjectedPoint,3> screen{project_native_source_point(projection.projection,p[2]),project_native_source_point(projection.projection,p[1]),project_native_source_point(projection.projection,intersection[1])};
                        emit(4,4,rgb[2],15);emit(16,4,rgb[1],15);emit(28,4,colours[1],padding.known.test(1)?15:7);emit(40,4,colours[0],padding.known.test(0)?15:7);emit(8,4,xy(screen[0]),15);emit(20,4,xy(screen[1]),15);emit(32,4,xy(screen[2]),15);
                        if(area(screen)<0||(control&0x4000000u)){const auto fourth=project_native_source_point(projection.projection,intersection[0]);emit(12,2,tex[2],3);emit(24,2,tex[1],3);emit(36,2,coords[1],3);emit(48,2,coords[0],3);emit(26,2,attribute(6),3);emit(14,2,attribute(2),3);emit(44,4,xy(fourth),15);link(52,(control&0x20000000u)?0x3e:0x3c);++next.quads;}}
                }
            }
        }
        next.completed=true;out=std::move(next);error.clear();return true;
    }catch(const std::exception& e){error=e.what();return false;}
}
}
