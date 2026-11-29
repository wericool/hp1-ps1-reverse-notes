#pragma once
#include "native-actor-normal-packets.h"
#include "native-actor-light-gte.h"
namespace hp1native {
class NativeGroundShadowProfile {
    bool ready_=false;std::array<std::int16_t,4096> sine_{};std::array<std::array<std::int16_t,3>,4> points_{};
    friend bool prepare_native_ground_shadows(const std::filesystem::path&,NativeGroundShadowProfile&,std::string&);
public:bool ready()const noexcept{return ready_;}std::int16_t sine(unsigned index)const noexcept{return sine_[index&4095u];}const auto& points()const noexcept{return points_;}
};
inline bool prepare_native_ground_shadows(const std::filesystem::path& gam,NativeGroundShadowProfile& out,std::string& error){
    std::ifstream f(gam,std::ios::binary);NativeGroundShadowProfile next;
    for(const auto& span:std::array<std::array<std::uint64_t,3>,2>{{{{0x2225c,2184,16716632202179494775ull}},{{0x220e8,372,15300945970780591998ull}}}}){f.seekg(std::streamoff(span[0]-0xf800));std::uint64_t h=14695981039346656037ull;for(unsigned j=0;j<span[1];++j){const auto v=f.get();if(v<0){error="Ground shadow original code truncated";return false;}h=(h^std::uint8_t(v))*1099511628211ull;}if(h!=span[2]){error="Ground shadow original code differs";return false;}}
    const auto half=[&](){const auto lo=f.get(),hi=f.get();if(lo<0||hi<0)throw std::runtime_error("Ground shadow original data truncated");return native_frustum_detail::s16(unsigned(lo)|(unsigned(hi)<<8));};
    try{f.seekg(0x6c940-0xf800);for(auto& v:next.sine_)v=half();f.seekg(0x77ae0-0xf800);for(auto& point:next.points_){for(auto& v:point)v=half();(void)half();}next.ready_=true;out=std::move(next);error.clear();return true;}catch(const std::exception& ex){error=ex.what();return false;}
}
// Whole220E8: preserve32-bit MULT/ADDU/SUBU wrap and SH/reloaded signed halves.
inline std::array<std::int16_t,9> native_ground_shadow_rotation(const NativeGroundShadowProfile& p,std::uint32_t yaw,std::uint32_t nx,std::uint32_t ny,std::uint32_t nz,std::uint32_t scale){
    const auto sar=[](std::uint32_t v,unsigned n){return native_frustum_detail::sar(v,n);};const auto sh=[](std::uint32_t v){return native_frustum_detail::s16(v);};
    const auto s=std::uint32_t(std::int32_t(p.sine(yaw))),c=std::uint32_t(std::int32_t(p.sine(yaw+1024)));
    const auto cosScale=sar(c*scale,12),sinScale=sar(s*scale,12);const auto t5=nx*scale,t6=ny*scale,t7=nz*scale;const auto t2=cosScale*ny;
    std::array<std::int16_t,9> r{};r[5]=sh(sar(cosScale*nx-sinScale*nz,12));const auto a0=std::uint32_t(std::int32_t(r[5]));const auto t0=sar(sinScale*ny,12),v0=std::uint32_t(std::int32_t(sh(t0)));
    r[2]=sh(sar(0u-t2,12));const auto a=std::uint32_t(std::int32_t(r[2]));r[8]=sh(t0);r[1]=sh(sar(t5,12));r[4]=sh(sar(t6,12));r[7]=sh(sar(t7,12));r[0]=sh(sar(a0*nz-v0*ny,12));r[3]=sh(sar(v0*nx-a*nz,12));r[6]=sh(sar(a*ny-a0*nx,12));return r;
}
struct NativeGroundShadowInput {
    enum Known{A0,Flags9c,Radius,FloorKind,FloorFlags,PlaneYaw,FloorY,Position,Yaw,Surface,Camera,Cursor,Count};std::bitset<Count> known;
    std::uint32_t flags_a0=0,flags_9c=0,radius=0;std::uint8_t floor_kind=0;std::uint16_t floor_flags=0;std::int16_t plane_yaw=0;
    std::uint32_t floor_y=0,cached_y=0,yaw_q12=0;std::array<std::uint32_t,3> position{};std::array<std::int8_t,3> surface_normal{};
    NativeSourceProjection camera;NativeOrderingTable table;std::uint32_t cursor=0,capacity=0;
    std::array<std::uint8_t,12> descriptor{},descriptor_known{};
};
enum class NativeGroundShadowOutcome{Invisible,Flags,Radius,FloorKind,FloorFlags,Plane,Screen,Depth,Drawn};
struct NativeGroundShadowPlan {
    NativeActorNormalPacketPlan packets;NativeGroundShadowOutcome outcome=NativeGroundShadowOutcome::Invisible;
    std::array<NativeRigidProjectedVertex,4> vertices{};std::array<std::int16_t,9> rotation{};NativeSourceProjection composed;std::uint32_t scale=0;unsigned bucket=0;
};
inline bool plan_native_ground_shadow(const NativeGroundShadowProfile& profile,const NativeGroundShadowInput& in,NativeGroundShadowPlan& out,std::string& error){
    const auto fail=[&](const char* why){error=why;return false;};if(!profile.ready())return fail("Ground shadow profile unavailable");
    try{NativeGroundShadowPlan next;next.packets.cursor=in.cursor;next.packets.table=in.table;const auto done=[&](NativeGroundShadowOutcome why){next.outcome=why;out=std::move(next);error.clear();return true;};const auto need=[&](unsigned field){if(!in.known.test(field))throw std::runtime_error("Ground shadow consumed scalar unknown: "+std::to_string(field));};
        need(in.A0);if(in.flags_a0&0x800u)return done(NativeGroundShadowOutcome::Invisible);need(in.Flags9c);if((in.flags_9c&0x1000024u)!=0x20)return done(NativeGroundShadowOutcome::Flags);need(in.Radius);if(in.radius<512)return done(NativeGroundShadowOutcome::Radius);need(in.FloorKind);if((in.floor_kind&15u)==14)return done(NativeGroundShadowOutcome::FloorKind);need(in.FloorFlags);if(!(in.floor_flags&3u))return done(NativeGroundShadowOutcome::FloorFlags);need(in.PlaneYaw);if(in.plane_yaw==-1)return done(NativeGroundShadowOutcome::Plane);
        for(unsigned field:{in.FloorY,in.Position,in.Yaw,in.Surface,in.Camera})need(field);
        const auto sar=[](std::uint32_t v,unsigned n){return native_frustum_detail::sar(v,n);};const auto s32=[](std::uint32_t v){return native_cell_detail::s32(v);};auto position=in.position;position[1]=s32(in.cached_y)<s32(in.floor_y)?in.cached_y:in.floor_y;const auto height=in.position[1]-position[1];auto scale=(in.radius<<8)>>12;if(s32(height)>0){auto shrink=4096u-height;if(s32(shrink)<2048)shrink=2048;scale=sar(scale*shrink,12);}next.scale=scale;
        const auto nx=std::uint32_t(std::int32_t(in.surface_normal[0])),ny=std::uint32_t(std::int32_t(in.surface_normal[1])),nz=std::uint32_t(std::int32_t(in.surface_normal[2]));const auto sine=std::uint32_t(std::int32_t(profile.sine(std::uint16_t(in.plane_yaw)))),cosine=std::uint32_t(std::int32_t(profile.sine(std::uint16_t(in.plane_yaw)+1024)));
        next.rotation=native_ground_shadow_rotation(profile,sar(in.yaw_q12,12),sar(nz*sine+nx*cosine,7),ny<<5,sar(nz*cosine-nx*sine,7),scale);next.composed=in.camera;next.composed.rotation=native_gte_matrix_product(in.camera.rotation,next.rotation);
        std::array<std::int16_t,3> high{},low{};for(unsigned j=0;j<3;++j){const std::int64_t v=s32(position[j]),m=v<0?-v:v,sign=v<0?-1:1;high[j]=native_frustum_detail::s16(std::uint32_t(sign*(m>>15)));low[j]=native_frustum_detail::s16(std::uint32_t(sign*(m&32767)));}
        for(unsigned row=0;row<3;++row){std::int64_t hi=0,lo=std::int64_t(s32(in.camera.translation[row]))*4096;for(unsigned k=0;k<3;++k){hi+=std::int64_t(in.camera.rotation[3*row+k])*high[k];lo+=std::int64_t(in.camera.rotation[3*row+k])*low[k];}next.composed.translation[row]=std::uint32_t(native_cell_detail::floor12(lo))+(std::uint32_t(hi)<<3);}
        for(unsigned j=0;j<4;++j){const auto v=project_native_source_point(next.composed,profile.points()[j]);next.vertices[j]={std::uint32_t(std::uint16_t(v.x))|((sar(std::uint32_t(std::int32_t(v.y)),1)+sar(std::uint32_t(std::int32_t(v.y)),3))<<16),v.depth};}
        need(in.Cursor);if((in.cursor&3u)||in.cursor<0x88744u||std::uint64_t(in.cursor)+in.capacity>0x200000u)return fail("Ground shadow SAME bounded source arena unavailable");
        const auto emit=[&](unsigned at,unsigned width,std::uint32_t value){if(std::uint64_t(at)+width>in.capacity)throw std::runtime_error("Ground shadow speculative store outside SAME arena");next.packets.writes.push_back({at,value,width});next.packets.high_water=std::max(next.packets.high_water,at+width);};
        const auto desc=[&](unsigned at){if(!in.descriptor_known[at]||!in.descriptor_known[at+1])throw std::runtime_error("Ground shadow consumed descriptor unknown");return std::uint32_t(in.descriptor[at])|(std::uint32_t(in.descriptor[at+1])<<8);};
        emit(22,2,desc(6));emit(14,2,desc(2));unsigned outsideX=0,outsideY=0,sum=0;for(const auto& v:next.vertices){outsideX+=std::uint16_t(v.xy)>=512;outsideY+=std::uint16_t(v.xy>>16)>=410;sum+=v.depth;}if(outsideX==4||outsideY==4)return done(NativeGroundShadowOutcome::Screen);if((sum>>2)<512)return done(NativeGroundShadowOutcome::Depth);
        emit(12,2,desc(10));emit(20,2,desc(8));emit(28,2,desc(4));emit(36,2,desc(0));for(unsigned j=0;j<3;++j)emit(8+8*j,4,next.vertices[j].xy);emit(3,1,9);emit(7,1,0x2f);emit(32,4,next.vertices[3].xy);
        auto bucket=sum>>7;if(bucket>=257)bucket=(sum>>10)+224;next.bucket=bucket;if(bucket>=1024||!in.table.known.test(bucket))return fail("Ground shadow current OT head unknown");const auto old=in.table.words[bucket];emit(0,4,0x09000000u|(old&0xffffffu));next.packets.table.words[bucket]=(old&0xff000000u)|(in.cursor&0xffffffu);if(in.capacity<40)return fail("Ground shadow final cursor exceeds SAME arena");next.packets.cursor+=40;next.packets.emitted=1;return done(NativeGroundShadowOutcome::Drawn);
    }catch(const std::exception& ex){error=ex.what();return false;}
}
}
