#pragma once
#include "native-rigid-actor-order.h"
#include "native-ordering-frame.h"
namespace hp1native {
class NativeMode5MapProfile {
    bool ready_=false;
    friend bool prepare_native_mode5_map(const std::filesystem::path&,NativeMode5MapProfile&,std::string&);
public:bool ready()const noexcept{return ready_;}
};
inline bool prepare_native_mode5_map(const std::filesystem::path& gam,NativeMode5MapProfile& out,std::string& error){
    std::ifstream f(gam,std::ios::binary);
    for(const auto& span:std::array<std::array<std::uint64_t,3>,5>{{{{0x57f28,1492,16089364673420322457ull}},{{0x10604,40,5120274308338873346ull}},{{0x1cf34,568,4938045133578752514ull}},{{0x10000,36,14079593397272207165ull}},{{0x1d16c,3508,280175586932374405ull}}}}){
        f.seekg(std::streamoff(span[0]-0xf800));std::uint64_t hash=14695981039346656037ull;
        for(unsigned i=0;i<span[1];++i){const auto b=f.get();if(b<0){error="Map mode5 source truncated";return false;}hash=(hash^std::uint8_t(b))*1099511628211ull;}
        if(hash!=span[2]){error="Map mode5 source differs";return false;}
    }
    NativeMode5MapProfile next;next.ready_=true;out=next;error.clear();return true;
}
// Original boot1001C->10604 writes these fixed Europe renderer constants.
// The mode5 first instruction is patched from239 to410; GP+1500 is1024.
// These are source configuration, not a second mutable process-global owner.
inline constexpr std::int32_t native_mode5_boot_near=1024,native_mode5_boot_y_limit=410;
struct NativeMode5ProjectedVertex {std::uint32_t xy=0,depth_clip=0;};
struct NativeMode5ProjectionInput {
    NativeSourceProjection projection;bool projection_known=false,limits_known=false,count_known=false;
    unsigned count=0;std::int32_t near_clip=0,far_clip=0,screen_y_limit=0;
    std::vector<std::uint8_t> bytes,known;
};
struct NativeMode5ProjectionPlan {std::vector<NativeMode5ProjectedVertex> vertices;};
// Complete57F28..5804C retained outputs. The source issues one RTPS even for
// count0, and prefetches the following8-byte vertex. Prefetch and padding are
// dead for the retained result; their owner extent, not known values, matters.
inline bool project_native_mode5_map(const NativeMode5MapProfile& profile,const NativeMode5ProjectionInput& in,NativeMode5ProjectionPlan& out,std::string& error){
    const auto fail=[&](const char* s){error=s;return false;};
    if(!profile.ready()||!in.projection_known||!in.limits_known||!in.count_known||in.count>65535){return fail("Map mode5 projection current source/count/limits unknown");}
    const auto count=std::max(1u,in.count);
    if(in.bytes.size()!=in.known.size()||8ull*(count+1)>in.bytes.size()){return fail("Map mode5 vertex/prefetch extent outside owner");}
    try{NativeMode5ProjectionPlan next;next.vertices.reserve(count);
        for(unsigned i=0;i<count;++i){std::array<std::int16_t,3> point{};
            for(unsigned j=0;j<3;++j){const auto at=8*i+2*j;if(!in.known[at]||!in.known[at+1])return fail("Map mode5 consumed vertex unknown");point[j]=native_frustum_detail::s16(std::uint32_t(in.bytes[at])|std::uint32_t(in.bytes[at+1])<<8);}
            const auto p=project_native_source_point(in.projection,point);
            // Source extracts both XY halves UNSIGNED before the physical Y
            // compression. Its negative logical Y behavior must be retained.
            const auto x=std::uint32_t(std::uint16_t(p.x)),logical_y=std::uint32_t(std::uint16_t(p.y));
            const auto y=(logical_y>>1)+(logical_y>>3);
            const auto flags=(std::int32_t(p.depth)<in.near_clip?16u:0u)|(in.far_clip<std::int32_t(p.depth)?32u:0u)|
                ((511u<x?1u:0u)<<(x>>15))|((in.screen_y_limit<std::int32_t(y)?1u:0u)<<((y>>15)+2));
            next.vertices.push_back({(y<<16)+x,(std::uint32_t(p.depth)<<8)|flags});
        }
        out=std::move(next);error.clear();return true;
    }catch(const std::bad_alloc&){return fail("Map mode5 projection allocation refused before publication");}
}
struct NativeMode5FaceKeyInput {
    std::uint32_t control=0;bool control_known=false;
    std::array<NativeMode5ProjectedVertex,4> vertices{};std::bitset<4> known;
};
struct NativeMode5FaceKeyPlan {bool emits=false,deferred_near=false;std::uint32_t control=0;unsigned bucket=0;};
// Full5804C..584FC control decisions. Near-crossing faces mark control bit20
// and defer to caller1D184..1DF20; this routine does not clip them itself.
inline bool plan_native_mode5_face_key(const NativeMode5MapProfile& profile,const NativeMode5FaceKeyInput& in,NativeMode5FaceKeyPlan& out,std::string& error){
    if(!profile.ready()||!in.control_known){error="Map mode5 face source/control unknown";return false;}
    const unsigned flags=in.control>>24,count=flags&8u?4u:3u;std::uint32_t common=63,any=0,depth=0;
    for(unsigned i=0;i<count;++i){if(!in.known.test(i)){error="Map mode5 consumed face vertex unknown";return false;}
        const auto v=in.vertices[i].depth_clip;common&=v;any|=v;if(native_cell_detail::s32(depth)<native_cell_detail::s32(v))depth=v;}
    NativeMode5FaceKeyPlan next;next.control=in.control;
    if(common&63u){out=next;error.clear();return true;}
    if(any&16u){next.control|=0x100000u;next.deferred_near=true;out=next;error.clear();return true;}
    if(!(flags&4u)){
        std::array<NativeRigidProjectedVertex,4> v{};for(unsigned i=0;i<count;++i)v[i].xy=in.vertices[i].xy;
        const auto a=native_actor_face_area(v[0],v[1],v[2]);
        if((count==3&&a<0)||(count==4&&a<0&&native_actor_face_area(v[3],v[1],v[2])>0)){out=next;error.clear();return true;}
    }
    auto key=std::uint32_t(native_frustum_detail::sar(depth,13));if(key>=256)key=(key>>3)+224;
    const auto layer=(in.control>>16)&3u;if(layer)key=layer&2u?512u:key+512u;
    if(flags&0x12u){++key;if(flags&0x10u)key+=3;}
    if(key>=1024){error="Map mode5 computed OT key outside source table";return false;}
    next.emits=true;next.bucket=key;out=next;error.clear();return true;
}
struct NativeMode5Face {
    std::array<std::uint16_t,4> indices{};std::uint32_t control=0;std::bitset<12> known;
};
struct NativeMode5PacketInput {
    std::vector<NativeMode5ProjectedVertex> vertices;std::vector<std::uint8_t> vertex_known;
    std::vector<NativeMode5Face> faces;
    std::vector<std::uint32_t> colours;std::vector<std::uint8_t> colour_known;
    std::vector<std::array<std::uint8_t,12>> descriptors,descriptor_known;
    NativeOrderingTable table;std::uint32_t cursor=0;std::uint32_t capacity=0;bool cursor_known=false;
};
struct NativeMode5PacketPlan {
    NativeOrderingTable table;std::vector<std::uint32_t> controls;
    // Packet words followed by original terminal near-count word. The terminal
    // occupies backing but is NOT included in the returned cursor advance.
    std::vector<std::uint32_t> words;std::vector<NativeMode5FaceKeyPlan> keys;
    std::uint32_t cursor=0,near_count=0;
};
// Native serialization of the complete5804C batch, including tag high-byte
// preservation, source colour masking, UV store widths and near mutations.
// Caller must authenticate this cursor/OT against its shared arena owner.
inline bool plan_native_mode5_packets(const NativeMode5MapProfile& profile,const NativeMode5PacketInput& in,NativeMode5PacketPlan& out,std::string& error){
    const auto fail=[&](const char* s){error=s;return false;};
    if(!profile.ready()||!in.cursor_known||in.faces.empty()||in.cursor%4||in.cursor<0x88744||std::uint64_t(in.cursor)+in.capacity>0x200000||in.vertices.size()!=in.vertex_known.size()||in.colours.size()!=in.colour_known.size()||in.descriptors.size()!=in.descriptor_known.size())return fail("Map mode5 packet source/owner extent unavailable");
    try{NativeMode5PacketPlan next;next.table=in.table;next.cursor=in.cursor;
        for(const auto& f:in.faces){NativeMode5FaceKeyInput key;key.control=f.control;key.control_known=true;
            for(unsigned i=8;i<12;++i)if(!f.known.test(i))return fail("Map mode5 face control unknown");
            const unsigned count=f.control&0x8000000u?4u:3u;
            for(unsigned i=0;i<count;++i){if(!f.known.test(2*i)||!f.known.test(2*i+1)||f.indices[i]>=in.vertices.size()||!in.vertex_known[f.indices[i]])return fail("Map mode5 face projection index unavailable");key.vertices[i]=in.vertices[f.indices[i]];key.known.set(i);}
            NativeMode5FaceKeyPlan plan;if(!plan_native_mode5_face_key(profile,key,plan,error))return false;
            next.controls.push_back(plan.control);next.keys.push_back(plan);
            if(plan.deferred_near)++next.near_count;
            if(!plan.emits)continue;
            const unsigned size=count==4?13u:10u,id=f.control&65535u;
            if(std::uint64_t(next.cursor-in.cursor)+4ull*(size+1)>in.capacity||!next.table.known.test(plan.bucket))return fail("Map mode5 packet backing/OT head unknown");
            if(id>=in.descriptors.size())return fail("Map mode5 descriptor outside current owner");
            for(unsigned i=0;i<(count==4?12u:10u);++i)if(!in.descriptor_known[id][i])return fail("Map mode5 consumed descriptor unknown");
            std::vector<std::uint32_t> words(size,0);const auto old=next.table.words[plan.bucket];words[0]=(old&0xffffffu)|((size-1)<<24);
            for(unsigned i=0;i<count;++i){const auto v=f.indices[i];if(v>=in.colours.size()||!in.colour_known[v])return fail("Map mode5 consumed colour unknown");words[2+3*i]=in.vertices[v].xy;words[1+3*i]=in.colours[v];}
            words[1]=(words[1]&0xffffffu)|((count==4?0x3cu:0x34u)|((f.control>>28)&2u))<<24;
            const auto& d=in.descriptors[id];const auto word=[&](unsigned at){return native_cell_detail::word(d.data(),at);};
            words[3]=word(0);words[6]=word(4);words[9]=word(8)&65535u;if(count==4)words[12]=word(8)>>16;
            next.table.words[plan.bucket]=(old&0xff000000u)|(next.cursor&0xffffffu);next.cursor+=4*size;
            next.words.insert(next.words.end(),words.begin(),words.end());
        }
        if(std::uint64_t(next.cursor-in.cursor)+4>in.capacity)return fail("Map mode5 terminal near-count outside owner");
        next.words.push_back(next.near_count);out=std::move(next);error.clear();return true;
    }catch(const std::bad_alloc&){return fail("Map mode5 packet allocation refused before publication");}
}
}
