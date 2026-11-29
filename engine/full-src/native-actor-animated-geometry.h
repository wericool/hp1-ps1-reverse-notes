#pragma once
#include "native-rigid-actor-order.h"
#include "native-actor-light-gte.h"
#include "player_pose.h"
#include "native-actor-environment-uv.h"
namespace hp1native {
class NativeActorAnimatedGeometryProfile {
    bool ready_=false;
    friend bool prepare_native_actor_animated_geometry(const std::filesystem::path&,NativeActorAnimatedGeometryProfile&,std::string&);
public:bool ready()const noexcept{return ready_;}
};
inline bool prepare_native_actor_animated_geometry(const std::filesystem::path& gam,NativeActorAnimatedGeometryProfile& out,std::string& error){
    std::ifstream f(gam,std::ios::binary);f.seekg(0x20630-0xf800);std::uint64_t h=14695981039346656037ull;
    for(unsigned j=0;j<0xa80;++j){const auto v=f.get();if(v<0){error="Animated geometry source truncated";return false;}h=(h^std::uint8_t(v))*1099511628211ull;}
    if(h!=9581007788196343858ull){error="Animated geometry source differs";return false;}NativeActorEnvironmentUvProfile uv;if(!prepare_native_actor_environment_uv(gam,uv,error))return false;NativeActorAnimatedGeometryProfile next;next.ready_=true;out=next;error.clear();return true;
}
struct NativeActorAnimatedGeometryInput {
    bool count_known=false,projection_known=false,light_known=false,pose_known=false,keep_first=false;
    bool environment=false;unsigned count=0;NativeSourceProjection projection;NativeActorLightState light;std::uint8_t colour_code=0;
    std::vector<std::uint8_t> vertices,vertex_known,normals,normal_known;
    // The exact group-matrix stream selected/evaluated by the animation owner.
    // Group0 may bypass it; this stream then starts at the following group.
    std::vector<PlayerGroupMatrix> pose;
};
struct NativeActorAnimatedGeometryStore {unsigned kind=0,index=0;std::uint32_t value=0;unsigned width=4;}; //0depth,1XY,2RGB,3UVhalfword
struct NativeActorAnimatedGeometryPlan {
    unsigned count=0,projection_triples=0,colour_triples=0,projection_boundaries=0,colour_boundaries=0;
    std::vector<NativeRigidProjectedVertex> vertices;std::vector<std::uint32_t> colours;
    std::vector<std::uint16_t> environment_uv;
    std::vector<NativeActorAnimatedGeometryStore> stores;
};
inline NativeSourceProjection compose_native_actor_group(const NativeSourceProjection& base,const PlayerGroupMatrix& group){
    auto next=base;next.rotation=native_gte_matrix_product(base.rotation,group.rotation);
    for(unsigned row=0;row<3;++row){std::int64_t mac=std::int64_t(native_cell_detail::s32(base.translation[row]))*4096;
        for(unsigned k=0;k<3;++k)mac+=std::int64_t(base.rotation[3*row+k])*group.translation[k];
        next.translation[row]=std::uint32_t(native_cell_detail::floor12(mac));}
    return next;
}
//20630..20B3C and ordinary20B3C..210B0, consuming already selected pose matrices.
// Every triple store is retained, including overlaps and the final speculative
// tail. Unused final lookahead matrix/GTE scratch is not published by this API.
// A0bit10 also computes2202C UV halfwords before each NCT/NCDT triple.
inline bool plan_native_actor_animated_geometry(const NativeActorAnimatedGeometryProfile& profile,const NativeActorAnimatedGeometryInput& in,NativeActorAnimatedGeometryPlan& out,std::string& error){
    const auto fail=[&](const char* why){error=why;return false;};
    if(!profile.ready()||!in.count_known||!in.projection_known||!in.light_known||!in.pose_known||in.count>65535)return fail("Animated geometry current source/count/pose/light unavailable");
    if(in.vertices.size()!=in.vertex_known.size()||in.normals.size()!=in.normal_known.size())return fail("Animated geometry backing/knownness differs");
    try{
        const auto read=[](const auto& bytes,const auto& known,std::uint64_t at,unsigned n){std::uint32_t v=0;if(at+n>bytes.size())throw std::runtime_error("Animated geometry triple outside owned source");for(unsigned j=0;j<n;++j){if(!known[at+j])throw std::runtime_error("Animated geometry consumed source byte unknown");v|=std::uint32_t(bytes[at+j])<<(8*j);}return v;};
        NativeActorAnimatedGeometryPlan next;next.count=in.count;
        for(unsigned pass=0;pass<2;++pass){const auto& bytes=pass?in.normals:in.vertices;const auto& known=pass?in.normal_known:in.vertex_known;unsigned cursor=0,poseIndex=0;
            auto projection=in.projection;auto llm=in.light.llm;
            const auto group=[&](){if(poseIndex>=in.pose.size())throw std::runtime_error("Animated geometry consumed pose group unavailable");const auto& g=in.pose[poseIndex++];if(pass)llm=native_gte_matrix_product(in.light.llm,g.rotation);else projection=compose_native_actor_group(in.projection,g);};
            if(!in.keep_first)group();
            while(cursor<in.count){
                if(pass){next.colours.resize(std::max(next.colours.size(),std::size_t(cursor)+3));++next.colour_triples;}
                else{next.vertices.resize(std::max(next.vertices.size(),std::size_t(cursor)+3));++next.projection_triples;}
                if(pass&&in.environment){next.environment_uv.resize(std::max(next.environment_uv.size(),std::size_t(cursor)+3));for(unsigned j=0;j<3;++j){std::array<std::int16_t,3> normal{};for(unsigned k=0;k<3;++k)normal[k]=native_frustum_detail::s16(read(bytes,known,8ull*(cursor+j)+2*k,2));const auto uv=native_actor_environment_uv(in.projection.rotation,normal);next.environment_uv[cursor+j]=uv;next.stores.push_back({3,cursor+j,uv,2});}}
                for(unsigned j=0;j<3;++j){std::array<std::int16_t,3> point{};for(unsigned k=0;k<3;++k)point[k]=native_frustum_detail::s16(read(bytes,known,8ull*(cursor+j)+2*k,2));
                    if(pass){const auto rgb=native_actor_nct(in.light,llm,point);next.colours[cursor+j]=rgb[0]|(std::uint32_t(rgb[1])<<8)|(std::uint32_t(rgb[2])<<16)|(std::uint32_t(in.colour_code)<<24);next.stores.push_back({2,cursor+j,next.colours[cursor+j]});}
                    else{const auto v=project_native_source_point(projection,point);const auto y=std::uint32_t(std::int32_t(v.y));next.vertices[cursor+j]={std::uint32_t(std::uint16_t(v.x))|((native_frustum_detail::sar(y,1)+native_frustum_detail::sar(y,3))<<16),v.depth};next.stores.push_back({0,cursor+j,v.depth});next.stores.push_back({1,cursor+j,next.vertices[cursor+j].xy});}
                }
                const auto countdown=read(bytes,known,8ull*cursor+6,2);const auto advance=countdown<4?countdown:3u;
                if(countdown<4){if(pass)++next.colour_boundaries;else ++next.projection_boundaries;}
                cursor+=advance;
                if(countdown<4&&cursor<in.count)group();
            }
        }
        out=std::move(next);error.clear();return true;
    }catch(const std::exception& e){error=e.what();return false;}
}
}
