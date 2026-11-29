#pragma once
#include "native-source-projection.h"
#include <bitset>
#include <fstream>
#include <vector>
namespace hp1native {
class NativeRigidActorOrderProfile {
    bool ready_=false;
    friend bool prepare_native_rigid_actor_order(const std::filesystem::path&,NativeRigidActorOrderProfile&,std::string&);
public:bool ready()const noexcept{return ready_;}
};
inline bool prepare_native_rigid_actor_order(const std::filesystem::path& gam,NativeRigidActorOrderProfile& out,std::string& error){
    std::ifstream f(gam,std::ios::binary);
    for(const auto& s:std::array<std::array<std::uint64_t,3>,2>{{{{0x210b0,304,11541535034868395588ull}},{{0x2183c,1440,8421734366934199748ull}}}}){
        f.seekg(std::streamoff(s[0]-0xf800));std::uint64_t h=14695981039346656037ull;
        for(unsigned i=0;i<s[1];++i){const auto b=f.get();if(b<0){error="Rigid actor order source truncated";return false;}h=(h^std::uint8_t(b))*1099511628211ull;}
        if(h!=s[2]){error="Rigid actor order source differs";return false;}
    }
    NativeRigidActorOrderProfile next;next.ready_=true;out=next;error.clear();return true;
}
struct NativeRigidProjectedVertex {std::uint32_t xy=0;std::uint16_t depth=0;};
struct NativeRigidProjectionInput {
    NativeSourceProjection projection;bool projection_known=false,count_known=false;
    unsigned count=0;
    // Original RTPT loop reads complete triples, including the final padded
    // group. Caller must borrow that exact span from its current owned DPSX.
    std::vector<std::uint8_t> bytes,known;
};
struct NativeRigidProjectionPlan {unsigned count=0;std::vector<NativeRigidProjectedVertex> vertices;};
inline bool project_native_rigid_actor(const NativeRigidActorOrderProfile& profile,const NativeRigidProjectionInput& in,NativeRigidProjectionPlan& out,std::string& error){
    const auto fail=[&](const char* s){error=s;return false;};
    if(!profile.ready()||!in.projection_known||!in.count_known||in.count>65535){return fail("Rigid projection source/current count/matrix unavailable");}
    const auto rounded=(std::uint64_t(in.count)+2)/3*3;
    if(in.bytes.size()!=in.known.size()||8*rounded>in.bytes.size()){return fail("Rigid projection rounded source triple outside owner");}
    try {
        NativeRigidProjectionPlan next;next.count=in.count;next.vertices.reserve(std::size_t(rounded));
        for(unsigned i=0;i<rounded;++i){std::array<std::int16_t,3> point{};
            for(unsigned j=0;j<3;++j){const auto at=8*i+2*j;if(!in.known[at]||!in.known[at+1]){return fail("Rigid projection consumed source coordinate unknown");}
                point[j]=native_frustum_detail::s16(std::uint32_t(in.bytes[at])|std::uint32_t(in.bytes[at+1])<<8);}
            const auto p=project_native_source_point(in.projection,point);const auto y=std::uint32_t(std::int32_t(p.y));
            const auto physical_y=native_frustum_detail::sar(y,1)+native_frustum_detail::sar(y,3);
            next.vertices.push_back({std::uint32_t(std::uint16_t(p.x))|(physical_y<<16),p.depth});
        }
        out=std::move(next);error.clear();return true;
    }catch(const std::bad_alloc&){return fail("Rigid projection native allocation refused before publication");}
}
struct NativeActorFaceKeyInput {
    std::uint16_t flags=0;bool flags_known=false;
    std::array<NativeRigidProjectedVertex,4> vertices;std::bitset<4> known;
};
struct NativeActorFaceKeyPlan {bool emits=false;unsigned depth=0,bucket=0;};
inline std::int32_t native_actor_face_area(const NativeRigidProjectedVertex& a,const NativeRigidProjectedVertex& b,const NativeRigidProjectedVertex& c){
    const auto x0=native_frustum_detail::s16(a.xy),y0=native_frustum_detail::s16(a.xy>>16);
    const auto x1=native_frustum_detail::s16(b.xy),y1=native_frustum_detail::s16(b.xy>>16);
    const auto x2=native_frustum_detail::s16(c.xy),y2=native_frustum_detail::s16(c.xy>>16);
    return native_cell_detail::s32(std::uint32_t(std::int64_t(x0)*(y1-y2)+std::int64_t(x1)*(y2-y0)+std::int64_t(x2)*(y0-y1)));
}
// Exact normal218BC..21DD0 face eligibility/key. Additional darkening
// packets keep the same bucket, including flag4. Does NOT emit a packet,
// prove a caller reached this branch, or handle A0 bit10's separate pass.
inline bool plan_native_actor_face_key(const NativeRigidActorOrderProfile& profile,const NativeActorFaceKeyInput& in,NativeActorFaceKeyPlan& out,std::string& error){
    if(!profile.ready()||!in.flags_known){error="Actor face key source/flags unknown";return false;}
    const bool quad=in.flags&0x800u,two_sided=in.flags&0x400u;const unsigned count=quad?4u:3u;
    for(unsigned i=0;i<count;++i){if(!in.known.test(i)){error="Actor face key consumed vertex unknown";return false;}}
    NativeActorFaceKeyPlan next;const auto area=native_actor_face_area(in.vertices[0],in.vertices[1],in.vertices[2]);
    if(!two_sided){
        if(!quad&&area<=0){out=next;error.clear();return true;}
        if(quad&&area<0&&native_actor_face_area(in.vertices[3],in.vertices[1],in.vertices[2])>0){out=next;error.clear();return true;}
    }
    for(unsigned i=0;i<count;++i){next.depth=std::max(next.depth,unsigned(in.vertices[i].depth));}
    if(next.depth){next.emits=true;next.bucket=next.depth<8192?next.depth>>5:224+(next.depth>>8);}
    out=next;error.clear();return true;
}
}
