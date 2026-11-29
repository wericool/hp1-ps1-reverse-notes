#pragma once
#include "native-actor-camera-bind.h"
#include "camera_pose.h"
namespace hp1native {
class NativeActorDirectionProfile {
    bool ready_=false;std::array<std::int16_t,4096> sine_{};
    friend bool prepare_native_actor_direction(const std::filesystem::path&,NativeActorDirectionProfile&,std::string&);
    friend bool native_actor_direction(const NativeActorDirectionProfile&,std::int32_t,const hp1_native::gameplay::ActorState&,std::int32_t&);
};
inline bool prepare_native_actor_direction(const std::filesystem::path& gam,NativeActorDirectionProfile& out,std::string& error){
    NativeActorCameraBindProfile source;if(!prepare_native_actor_camera_bind(gam,source,error))return false;
    SourceCameraTables tables;if(!load_source_camera_tables(gam,tables,error))return false;
    std::uint64_t hash=14695981039346656037ULL;
    for(auto value:tables.eye_sine){const auto bits=std::uint16_t(value);hash=(hash^std::uint8_t(bits))*1099511628211ULL;hash=(hash^std::uint8_t(bits>>8))*1099511628211ULL;}
    if(hash!=0x52C6C7DA4062244DULL){error="Actor direction original sine table differs";return false;}
    NativeActorDirectionProfile next;next.sine_=tables.eye_sine;next.ready_=true;out=next;return true;
}
// Source3D884/3D8D8/3D904. Index masks remove dependence on the upper angle byte.
inline bool native_actor_direction(const NativeActorDirectionProfile& source,std::int32_t selector,
    const hp1_native::gameplay::ActorState& actor,std::int32_t& out){
    if(!source.ready_||selector<150||selector>152)return false;
    for(unsigned b=0;b<3;++b)if(actor.rotation_known[b]!=1||(selector!=151&&actor.rotation_known[4+b]!=1))return false;
    const auto pitch=((0u-actor.rotation_words[0])>>12)&4095u;
    if(selector==151){out=source.sine_[pitch];return true;}
    const auto yaw=(actor.rotation_words[1]>>12)&4095u;
    const auto x=std::int32_t(source.sine_[(yaw+(selector==152?1024u:0u))&4095u]);
    const auto y=std::int32_t(source.sine_[(pitch+1024u)&4095u]);
    const auto product=std::int64_t(x)*y;
    out=std::int32_t(product>=0?product/4096:-((-product+4095)/4096));return true;
}
}
