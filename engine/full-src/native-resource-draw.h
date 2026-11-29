#pragma once
#include "native-source-projection.h"
#include "scene_resource_buffers.h"
#include "native-ordering-frame.h"
#include <fstream>
namespace hp1native {
class NativeResourceDrawProfile {
    bool ready_=false;SourceCameraTables tables_;std::array<std::int16_t,9> base_{};
    friend bool prepare_native_resource_draw(const std::filesystem::path&,NativeResourceDrawProfile&,std::string&);
public:bool ready()const noexcept{return ready_;}const auto& tables()const noexcept{return tables_;}const auto& basis()const noexcept{return base_;}
};
inline bool prepare_native_resource_draw(const std::filesystem::path& gam,NativeResourceDrawProfile& out,std::string& error){
    std::ifstream file(gam,std::ios::binary);
    for(const auto& span:std::array<std::array<std::uint64_t,3>,2>{{{{0x45f84,2136,5818364890915524147ull}},{{0x78774,32,17303879379161386949ull}}}}){
        file.seekg(std::streamoff(span[0]-0xf800));std::uint64_t h=14695981039346656037ull;for(unsigned j=0;j<span[1];++j){const auto v=file.get();if(v<0){error="Resource45F84 source truncated";return false;}h=(h^std::uint8_t(v))*1099511628211ull;}if(h!=span[2]){error="Resource45F84 source/basis differs";return false;}
    }
    NativeResourceDrawProfile next;if(!load_source_camera_tables(gam,next.tables_,error))return false;
    file.seekg(0x78774-0xf800);for(auto& v:next.base_){const auto lo=file.get(),hi=file.get();if(lo<0||hi<0){error="Resource78774 basis truncated";return false;}v=native_frustum_detail::s16(unsigned(lo)|(unsigned(hi)<<8));}next.ready_=true;out=std::move(next);error.clear();return true;
}
struct NativeResourceDrawPoint {std::array<std::uint8_t,8> bytes{},known{};};
struct NativeResourceDrawFace {std::array<std::uint8_t,20> bytes{},known{};};
struct NativeResourceDrawColours {
    // targetR,previousR,targetG,previousG,targetB,previousB,refreshFrames.
    inline static constexpr std::array<std::uint32_t,7> addresses{0x7d340,0x7d344,0x7d348,0x7d34c,0x7c7a8,0x7c7ac,0x7c6f0};
    std::array<std::uint32_t,7> words{};std::bitset<7> known;
};
struct NativeResourceDrawInput {
    bool resource_known=false,geometry_known=false;std::uint32_t resource=0,marker_yaw=0,marker_height=0,angle_word=0;
    std::array<std::uint32_t,3> eye{};NativeSourceProjection camera;
    std::uint32_t vertex_count=0,face_count=0;std::vector<NativeResourceDrawPoint> vertices;std::vector<NativeResourceDrawFace> faces;
    SceneResourcePacketBuffer buffer;NativeOrderingTable table;std::uint32_t table_coordinate=0;
    NativeResourceDrawColours colours;
};
struct NativeResourceDrawWrite {std::uint32_t pc=0,address=0,value=0;unsigned width=0;};
struct NativeResourceDrawPlan {
    bool known=false,skipped_null=false,caller_skipped=false;std::uint32_t marker=0,resource=0,scene_owner=0;std::uint64_t view_sequence=0;SceneResourcePacketBuffer buffer;NativeOrderingTable table;NativeResourceDrawColours colours;
    NativeSourceProjection projection;std::vector<std::uint32_t> projected_xy;std::vector<std::uint8_t> clip;
    std::vector<NativeResourceDrawWrite> writes;unsigned colour_rows=0,quads=0,triangles=0,culled=0;
};
// Whole45F84, captured actual model/current camera, selected initialized
// 7C7CC/D0 buffer and colour preimages. Does not manufacture467DC/46810
// completion or alias an ordinary current primitive cursor. All faces link
// at OT1022;52byte slots remain fixed even when the face is culled.
inline bool plan_native_resource_draw(const NativeResourceDrawProfile& profile,const NativeResourceDrawInput& in,NativeResourceDrawPlan& out,std::string& error){
    if(!profile.ready()||!in.resource_known){error="Resource draw source/current marker resource unavailable";return false;}
    try{
        NativeResourceDrawPlan next;next.resource=in.resource;next.table=in.table;next.colours=in.colours;
        if(!in.resource){next.known=next.skipped_null=true;out=std::move(next);error.clear();return true;}
        const unsigned rounded=(in.vertex_count+2)/3*3;
        if(!in.geometry_known||!in.vertex_count||in.vertex_count>192||!in.face_count||in.face_count>140||in.vertices.size()<rounded||in.faces.size()!=in.face_count||in.buffer.bytes.size()!=0x1c70||in.buffer.known.size()!=0x1c70||!in.buffer.coordinate||(in.buffer.coordinate&3u)||std::uint64_t(in.buffer.coordinate&0x1fffffffu)+0x1c70>0x200000||!in.table_coordinate||(in.table_coordinate&3u)||!in.table.known.test(1022)){error="Resource draw model/rounded scratch/buffer/OT preimages unavailable";return false;}
        next.buffer=in.buffer;
        const auto read=[](const auto& source,unsigned at,unsigned width){std::uint32_t v=0;for(unsigned j=0;j<width;++j){if(!source.known.at(at+j))throw std::runtime_error("Resource draw consumed model byte unknown");v|=std::uint32_t(source.bytes.at(at+j))<<(8*j);}return v;};
        const auto need=[&](unsigned key){if(!next.colours.known.test(key))throw std::runtime_error("Resource draw consumed colour word unknown");return next.colours.words[key];};
        const auto global=[&](unsigned pc,unsigned key,std::uint32_t value){next.writes.push_back({pc,NativeResourceDrawColours::addresses[key],value,4});next.colours.words[key]=value;next.colours.known.set(key);};
        const auto store=[&](unsigned pc,unsigned at,std::uint32_t value){if(std::uint64_t(at)+4>next.buffer.bytes.size())throw std::runtime_error("Resource draw store exceeds selected fixed buffer");next.writes.push_back({pc,next.buffer.coordinate+at,value,4});for(unsigned j=0;j<4;++j){next.buffer.bytes[at+j]=std::uint8_t(value>>(8*j));next.buffer.known[at+j]=1;}};
        if(need(1)!=need(0)||need(3)!=need(2)||need(5)!=need(4)){
            const auto r=need(0),g=need(2),b=need(4);global(0x460ac,6,2);global(0x460b4,1,r);global(0x460bc,3,g);global(0x460c4,5,b);
        }
        if(need(6)){
            global(0x460e0,6,next.colours.words[6]-1);const auto colour=(native_cell_detail::sar(need(0),12)&255)|((native_cell_detail::sar(need(2),12)&255)<<8)|((native_cell_detail::sar(need(4),12)&255)<<16);
            for(unsigned n=0;n<in.face_count;++n){const bool quad=read(in.faces[n],18,2)&0x800u;store(quad?0x46194:0x461a0,n*52+4,colour|(quad?0x2c000000u:0x24000000u));++next.colour_rows;}
        }
        auto basis=profile.basis();const auto angle=(in.marker_yaw+native_cell_detail::sar(in.angle_word,12))&4095u;const auto sine=std::uint32_t(std::int32_t(profile.tables().eye_sine[angle]))*2u,cosine=std::uint32_t(std::int32_t(profile.tables().eye_sine[(angle+1024)&4095]))*2u;
        basis[0]=basis[8]=native_frustum_detail::s16(cosine);basis[2]=native_frustum_detail::s16(0u-sine);basis[6]=native_frustum_detail::s16(sine);
        next.projection=in.camera;auto position=in.eye;position[1]+=in.marker_height-512;next.projection.translation=native_cell_detail::translated(in.camera.rotation,in.camera.translation,position);
        for(unsigned row=0;row<3;++row)for(unsigned col=0;col<3;++col){std::int64_t sum=0;for(unsigned k=0;k<3;++k)sum+=std::int64_t(in.camera.rotation[3*row+k])*basis[3*k+col];next.projection.rotation[3*row+col]=std::int16_t(std::clamp<std::int64_t>(native_cell_detail::floor12(sum),-32768,32767));}
        next.projected_xy.reserve(rounded);next.clip.reserve(rounded);
        for(unsigned n=0;n<rounded;++n){std::array<std::int16_t,3> point;for(unsigned axis=0;axis<3;++axis)point[axis]=native_frustum_detail::s16(read(in.vertices[n],2*axis,2));const auto p=project_native_source_point(next.projection,point);const auto x=std::uint16_t(p.x);const auto rawY=std::uint32_t(std::int32_t(p.y));const auto physicalY=native_cell_detail::sar(rawY,1)+native_cell_detail::sar(rawY,2);
            next.projected_xy.push_back(std::uint32_t(x)+(physicalY<<16));next.clip.push_back(std::uint8_t((p.x<0?2u:p.x>511?1u:0u)|(p.y<0?8u:p.y>383?4u:0u)|(p.depth<512?16u:0u)));
        }
        for(unsigned n=0;n<in.face_count;++n){const auto& face=in.faces[n];const bool quad=read(face,18,2)&0x800u;const unsigned count=quad?4:3;std::array<unsigned,4> indices{};unsigned mask=63;
            for(unsigned j=0;j<count;++j){indices[j]=read(face,8+2*j,2);if(indices[j]>=in.vertex_count)throw std::runtime_error("Resource face vertex outside current logical model");mask&=next.clip[indices[j]];}
            if(mask){++next.culled;continue;}
            for(unsigned j=0;j<count;++j)store((quad?0x46674:0x46724)+4*j,n*52+8+8*j,next.projected_xy[indices[j]]);
            const auto old=next.table.words[1022];store(quad?0x466a0:0x4674c,n*52,((quad?9u:7u)<<24)|(old&0xffffffu));const auto head=(old&0xff000000u)|((next.buffer.coordinate+n*52)&0xffffffu);next.table.words[1022]=head;next.writes.push_back({quad?0x466b4u:0x46760u,in.table_coordinate+0xff8,head,4});quad?++next.quads:++next.triangles;
        }
        next.known=true;out=std::move(next);error.clear();return true;
    }catch(const std::exception& ex){error=ex.what();return false;}
}
}
