#include "source_audio_spatial.h"
#include <cstring>
#include <fstream>
#include <limits>
#include <stdexcept>

namespace hp1native {
namespace {
bool fail(std::string& error,const char* message) {error=message;return false;}
std::int32_t signed_bits(std::uint32_t bits) {std::int32_t v;std::memcpy(&v,&bits,4);return v;}
std::int32_t signed_half(std::uint32_t bits) {
    const auto v=bits&65535u;return v<32768u?static_cast<std::int32_t>(v):static_cast<std::int32_t>(v)-65536;
}
std::int32_t floor_shift(std::int32_t value,unsigned bits) {
    const auto divisor=std::int64_t(1)<<bits;
    return static_cast<std::int32_t>(value>=0?std::int64_t(value)/divisor:
        -((-std::int64_t(value)+divisor-1)/divisor));
}
}
bool prepare_source_audio_spatial(const std::filesystem::path& path,SourceAudioSpatialProfile& out,std::string& error) {
    try {
        std::ifstream source(path,std::ios::binary|std::ios::ate);
        if(!source||source.tellg()!=432128)return fail(error,"Source audio spatial executable size/open differs");
        std::vector<std::uint8_t> bytes(432128);source.seekg(0);
        if(!source.read(reinterpret_cast<char*>(bytes.data()),static_cast<std::streamsize>(bytes.size())))
            return fail(error,"Source audio spatial executable read failed");
        std::uint64_t hash=14695981039346656037ull;
        for(auto byte:bytes)hash=(hash^byte)*1099511628211ull;
        if(hash!=0x01AC5FBD8197D1C9ull)return fail(error,"Source audio spatial Europe EnFrDe full source differs");
        SourceAudioSpatialProfile value;
        const auto half=[&](std::size_t address) {
            const auto offset=address-0xf800;
            return static_cast<std::int16_t>(signed_half(std::uint32_t(bytes[offset])|(std::uint32_t(bytes[offset+1])<<8)));
        };
        for(unsigned i=0;i<4096;++i)value.sine_[i]=half(0x6c940+i*2);
        for(unsigned i=0;i<192;++i)value.sqrt_[i]=half(0x70f8c+i*2);
        value.ready_=true;out=value;error.clear();return true;
    } catch(const std::exception& ex) {error=ex.what();return false;}
}
bool update_source_audio_listener(const SourceAudioSpatialProfile& profile,const ActorInstance* camera,
    std::uint64_t owner,std::uint64_t generation,std::uint64_t quantum,
    SourceAudioListener& out,std::string& error) {
    if(!profile.ready_||!owner||!generation)return fail(error,"Source audio listener requires qualified current camera owner");
    if(out.known&&(out.owner!=owner||generation<out.generation||quantum<out.quantum))
        return fail(error,"Source audio listener observation is stale or foreign");
    if(!camera) {error.clear();return true;}
    if(camera->actor_id<0)return fail(error,"Source audio listener camera has no native identity");
    const auto ax=signed_half(static_cast<std::uint32_t>(floor_shift(camera->pose.angles_q12[0],12)));
    const auto ay=signed_half(static_cast<std::uint32_t>(floor_shift(camera->pose.angles_q12[1],12)));
    const auto sine=[&](std::int32_t index) {return std::int32_t(profile.sine_[std::uint32_t(index)&4095u]);};
    const auto cx=sine(-ax+1024);
    const std::array<std::int32_t,3> offset{{floor_shift(sine(ay)*cx,14),floor_shift(sine(-ax),2),floor_shift(sine(ay+1024)*cx,14)}};
    SourceAudioListener value;value.known=true;value.owner=owner;value.generation=generation;value.quantum=quantum;
    value.camera_actor_id=camera->actor_id;value.angles={{static_cast<std::int16_t>(ax),static_cast<std::int16_t>(ay)}};
    for(unsigned i=0;i<3;++i)value.position[i]=signed_bits(std::uint32_t(camera->pose.position[i])-std::uint32_t(offset[i]));
    out=value;error.clear();return true;
}
bool source_audio_distance(const SourceAudioSpatialProfile& profile,const SourceAudioListener& listener,
    const std::array<std::int32_t,3>& position,std::uint32_t& out,std::string& error) {
    if(!profile.ready_||!listener.known||!listener.owner||!listener.generation)
        return fail(error,"Source audio distance requires actual known listener");
    std::uint64_t sum=0;
    for(unsigned i=0;i<3;++i) {
        const auto delta=signed_bits(std::uint32_t(position[i])-std::uint32_t(listener.position[i]));
        const auto component=floor_shift(delta,i==1?5:6);
        if(component<-32768||component>32767)return fail(error,"Source audio distance wide IR wrapping is unqualified");
        sum+=std::uint64_t(std::int64_t(component)*component);
    }
    if(sum>std::uint64_t(std::numeric_limits<std::int32_t>::max()))
        return fail(error,"Source audio distance square overflow is unqualified");
    const auto value=static_cast<std::uint32_t>(sum);
    if(!value) {out=0;error.clear();return true;}
    unsigned leading=0;for(auto bits=value;!(bits&0x80000000u);bits<<=1)++leading;
    const auto even=leading&~1u;const int shift=24-static_cast<int>(even);
    const auto normalized=shift<0?value<<static_cast<unsigned>(-shift):value>>static_cast<unsigned>(shift);
    if(normalized<64||normalized>=256)return fail(error,"Source audio sqrt normalized table index differs");
    const auto q=static_cast<std::uint32_t>(std::int32_t(profile.sqrt_[normalized-64]));
    const int exponent=(19-static_cast<int>(even))>=0?(19-static_cast<int>(even))/2:
        -((static_cast<int>(even)-19+1)/2);
    out=exponent>=0?q<<static_cast<unsigned>(exponent):q>>static_cast<unsigned>(-exponent);
    error.clear();return true;
}
bool source_audio_raw32_request_scalars(const SourceAudioSpatialProfile& profile,
    const ActorInstance& actor,const SourceAudioListener& listener,std::uint64_t owner,
    std::uint64_t generation,std::uint64_t quantum,SourceAudioRequestScalars& out,std::string& error) {
    if(!owner||!generation||actor.actor_id<0||!actor.normal_defaults_initialized
       ||actor.construction_pool!=ActorInstance::ConstructionPool::Normal
       ||!source_audio_listener_owned_at(listener,owner,generation,quantum))
        return fail(error,"Source99 scalars require current normal actor/listener ownership");
    SourceAudioRequestScalars value;
    if(!source_audio_distance(profile,listener,actor.pose.position,value.distance,error))return false;
    value.volume=(127u*actor.raw_c0)>>7;
    const auto pitch=actor.raw_c1<128?std::int32_t(actor.raw_c1):std::int32_t(actor.raw_c1)-256;
    value.pitch=pitch*64; // Actual99 incoming0: signed byte range is inside source clamp.
    value.outside_range=!(value.distance<static_cast<std::uint32_t>(actor.raw_b4));
    out=value;error.clear();return true;
}
}
