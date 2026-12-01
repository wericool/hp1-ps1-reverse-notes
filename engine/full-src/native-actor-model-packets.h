#pragma once
#include "native-actor-normal-packets.h"
#include "native-actor-environment-uv.h"
namespace hp1native {
// 21440..21838 writes this TPAGE into every emitted reflection triangle or quad.
inline constexpr std::uint16_t native_actor_reflection_tpage=0x3f;
class NativeActorEnvironmentPacketProfile {
    bool ready_=false;
    friend bool prepare_native_actor_environment_packets(const std::filesystem::path&,NativeActorEnvironmentPacketProfile&,std::string&);
public:bool ready()const noexcept{return ready_;}
};
inline bool prepare_native_actor_environment_packets(const std::filesystem::path& gam,NativeActorEnvironmentPacketProfile& out,std::string& error){
    std::ifstream f(gam,std::ios::binary);f.seekg(0x21440-0xf800);std::uint64_t h=14695981039346656037ull;
    for(unsigned j=0;j<1020;++j){const auto v=f.get();if(v<0){error="Environment packet source truncated";return false;}h=(h^std::uint8_t(v))*1099511628211ull;}
    if(h!=14442680096369479106ull){error="Environment packet source differs";return false;}NativeActorEnvironmentPacketProfile next;next.ready_=true;out=next;error.clear();return true;
}
// Borrowed current input views are consumed synchronously, never retained.
struct NativeActorModelPacketInput {
    const NativeActorNormalPacketInput* normal=nullptr;
    const std::vector<std::uint16_t>* environment_uv=nullptr;
    const std::vector<std::uint8_t>* environment_known=nullptr;
    bool environment=false,environment_flag_known=false,pass_flags_known=false;
    std::uint8_t pass_flags=0;
};
struct NativeActorModelPacketPlan {
    NativeActorNormalPacketPlan packets;
    unsigned environment_packets=0,normal_packets=0,pending_environment_resources=0;
};
//21440..21838 prepass ONLY. It precedes2183C even when134zero skipsnormal.
inline bool plan_native_actor_environment_packets(const NativeRigidActorOrderProfile& normalProfile,const NativeActorEnvironmentPacketProfile& profile,const NativeActorModelPacketInput& source,NativeActorNormalPacketPlan& out,std::string& error){
    const auto fail=[&](const char* why){error=why;return false;};
    if(!normalProfile.ready()||!profile.ready()||!source.normal||!source.environment_flag_known||!source.environment||!source.pass_flags_known)return fail("Environment packet source/pass flags unavailable");
    const auto& in=*source.normal;if(!in.cursor_known||(in.cursor&3u)||in.cursor<0x88744u||std::uint64_t(in.cursor)+in.capacity>0x200000u||in.faces.empty()||in.faces.size()>0xffffffu||in.vertices.size()!=in.vertex_known.size())return fail("Environment packet bounded source arena/geometry unavailable");
    try{NativeActorNormalPacketPlan next;next.cursor=in.cursor;next.table=in.table;
        const auto emit=[&](unsigned offset,unsigned width,std::uint32_t value){const auto at=std::uint64_t(next.cursor-in.cursor)+offset;if(at+width>in.capacity)throw std::runtime_error("Environment speculative packet store exceeds SAME arena");next.writes.push_back({std::uint32_t(at),value,width});next.high_water=std::max(next.high_water,std::uint32_t(at+width));};
        for(const auto& face:in.faces){if(!face.known.test(10)||!face.known.test(11))return fail("Environment face flags unknown");if((source.pass_flags&2u)&&(face.flags&8u)){next.keys.push_back({});continue;}
            const bool quad=face.flags&0x800u,twoSided=face.flags&0x400u;const unsigned count=quad?4:3;NativeActorFaceKeyInput key;key.flags_known=true;key.flags=face.flags;key.known.set();
            for(unsigned j=0;j<count;++j){if(!face.known.test(2*j)||!face.known.test(2*j+1)||face.indices[j]>=in.vertices.size()||!in.vertex_known[face.indices[j]])return fail("Environment consumed projected vertex unknown");key.vertices[j]=in.vertices[face.indices[j]];}
            const auto area=native_actor_face_area(key.vertices[0],key.vertices[1],key.vertices[2]);const bool culled=!twoSided&&(!quad?area<=0:area<0&&native_actor_face_area(key.vertices[3],key.vertices[1],key.vertices[2])>0);
            if(culled){if(quad)emit(8,4,key.vertices[0].xy);next.keys.push_back({});continue;}
            for(unsigned j=0;j<count;++j)emit(8+12*j,4,key.vertices[j].xy);
            NativeActorFaceKeyPlan selected;if(!plan_native_actor_face_key(normalProfile,key,selected,error))return false;if(!selected.emits){next.keys.push_back(selected);continue;}
            if((source.pass_flags&2u)?(face.flags&1u):(source.pass_flags&4u))selected.bucket+=512;
            if(selected.bucket>=1024||!next.table.known.test(selected.bucket)){return fail("Environment OT head unknown/outside current owner");}next.keys.push_back(selected);
            for(unsigned j=0;j<count;++j){const auto vertex=face.indices[j];if(!source.environment_uv||!source.environment_known||source.environment_uv->size()!=source.environment_known->size()||vertex>=source.environment_uv->size()||!source.environment_known->at(vertex))return fail("Environment UV producer halfword unknown");emit(12+12*j,2,source.environment_uv->at(vertex));}
            emit(26,2,native_actor_reflection_tpage);emit(14,2,0x503c);
            for(unsigned j=1;j<count;++j){emit(4+12*j,4,0x00808080);}emit(4,4,quad?0x3e808080u:0x36808080u);const auto old=next.table.words[selected.bucket];emit(0,4,old|(quad?0x0c000000u:0x09000000u));next.table.words[selected.bucket]=next.cursor;next.cursor+=quad?52:40;++next.emitted;if(std::uint64_t(next.cursor-in.cursor)>in.capacity)return fail("Environment packet cursor exceeds SAME arena");
        }
        out=std::move(next);error.clear();return true;
    }catch(const std::exception& e){error=e.what();return false;}
}
// Whole model packet suffix: optional reflection prepass, then normal2183C.
// Both plans are fallible before any caller storage mutation.
inline bool plan_native_actor_model_packets(const NativeRigidActorOrderProfile& normalProfile,const NativeActorEnvironmentPacketProfile& environmentProfile,const NativeActorModelPacketInput& source,NativeActorModelPacketPlan& out,std::string& error){
    if(!source.normal||!source.environment_flag_known){error="Model packet current A0 branch unavailable";return false;}
    try{NativeActorModelPacketPlan next;NativeActorNormalPacketInput normal=*source.normal;
        if(source.environment){NativeActorNormalPacketPlan env;if(!plan_native_actor_environment_packets(normalProfile,environmentProfile,source,env,error))return false;next.environment_packets=env.emitted;next.pending_environment_resources=env.emitted;next.packets=std::move(env);const auto consumed=next.packets.cursor-normal.cursor;normal.cursor=next.packets.cursor;normal.capacity-=consumed;normal.table=next.packets.table;}
        NativeActorNormalPacketPlan ordinary;if(!plan_native_actor_normal_packets(normalProfile,normal,ordinary,error))return false;
        if(!source.environment){next.normal_packets=ordinary.emitted;next.packets=std::move(ordinary);}
        else{const auto offset=normal.cursor-source.normal->cursor;next.normal_packets=ordinary.emitted;if(ordinary.high_water)next.packets.high_water=std::max(next.packets.high_water,offset+ordinary.high_water);next.packets.cursor=ordinary.cursor;next.packets.table=ordinary.table;next.packets.fade_pattern=ordinary.fade_pattern;next.packets.shadow_packets=ordinary.shadow_packets;next.packets.black_clut_packets=ordinary.black_clut_packets;next.packets.emitted+=ordinary.emitted;next.packets.keys.insert(next.packets.keys.end(),ordinary.keys.begin(),ordinary.keys.end());for(auto w:ordinary.writes){w.offset+=offset;next.packets.writes.push_back(w);}}
        out=std::move(next);error.clear();return true;
    }catch(const std::exception& e){error=e.what();return false;}
}
}
