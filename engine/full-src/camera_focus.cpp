#include "camera_focus.h"
#include <algorithm>
#include <cstring>
#include <fstream>
#include <stdexcept>

namespace hp1native { namespace {
std::int32_t signed_bits(std::uint32_t bits) {std::int32_t n;std::memcpy(&n,&bits,4);return n;}
std::int32_t add(std::int32_t a,std::int32_t b) {return signed_bits(std::uint32_t(a)+std::uint32_t(b));}
std::int64_t asr(std::int64_t value,unsigned bits) {
    const auto scale=std::int64_t(1)<<bits;
    return value/scale-((value<0&&value%scale)?1:0);
}
std::uint64_t fnv(const std::uint8_t* p,std::size_t n) {
    std::uint64_t h=14695981039346656037ull;while(n--)h=(h^*p++)*1099511628211ull;return h;
}
std::int32_t sine(const CastleIntroFocusProfile& p,std::int32_t a) {
    const auto value=p.sine[std::uint32_t(a)&4095];
    if(value<-4096||value>4096)throw std::runtime_error("Intro sine outside source domain");
    return value;
}
} //namespace
bool prepare_castle_intro_focus(const std::filesystem::path& path,const CastleHubLevelRecords& level,
    CastleIntroFocusProfile& out,std::string& error) {
    error.clear();
    try {
        std::ifstream input(path,std::ios::binary|std::ios::ate);
        if(!input||input.tellg()!=432128)throw std::runtime_error("Intro focus original executable size/open");
        std::vector<std::uint8_t> bytes(432128);input.seekg(0);
        if(!input.read(reinterpret_cast<char*>(bytes.data()),std::streamsize(bytes.size())))
            throw std::runtime_error("Intro focus original executable read");
        if(std::memcmp(bytes.data(),"PS-X EXE",8))throw std::runtime_error("Intro focus executable header");
        struct Body {std::uint32_t pc,bytes;std::uint64_t hash;};
        const Body bodies[]={
            {0x3D884,0xDC,0x64ADD181A21DD987ull},{0x3DDE4,0x6C,0x96D58A411CE2F584ull},
            {0x3DB04,0xC,0xC2012843D92B31D5ull},{0x3DC3C,0x24,0xCE78ABB4D8D71CDEull},
            {0x3B858,0x34,0x35825E80AA3C8CF8ull},{0x40E0C,0x38,0x5F03579243E86DB1ull}};
        for(const auto& b:bodies) {
            const auto at=b.pc-0x10000+0x800;
            if(at>bytes.size()||b.bytes>bytes.size()-at||fnv(bytes.data()+at,b.bytes)!=b.hash)
                throw std::runtime_error("Intro focus original leaf changed");
        }
        if(level.scripts.size()!=64||level.waypoints.size()!=293||
           level.scripts[44].payload.size!=0x17AC||level.scripts[44].words.size()!=0x17AC/4||
           level.scripts[44].payload.offset>level.dpsx.size()||
           level.dpsx.size()-level.scripts[44].payload.offset<0x17AC||
           fnv(level.dpsx.data()+level.scripts[44].payload.offset,0x17AC)!=0xE9D4B0D2DB1EF518ull)
            throw std::runtime_error("Intro focus original script44 changed");
        for(unsigned i=56;i<=60;++i) {
            const auto& wp=level.waypoints[i];
            const auto flags=std::uint32_t(wp.raw[28])|(std::uint32_t(wp.raw[29])<<8)|
                (std::uint32_t(wp.raw[30])<<16)|(std::uint32_t(wp.raw[31])<<24);
            if(flags!=(i==59?0x10000u:0u))throw std::runtime_error("Intro smoothing/jitter flag outside subset");
        }
        CastleIntroFocusProfile p;
        for(unsigned i=0;i<4096;++i) {
            const auto at=0x6C940-0x10000+0x800+2*i;
            const auto word=std::uint16_t(std::uint16_t(bytes[at])|(std::uint16_t(bytes[at+1])<<8));
            std::memcpy(&p.sine[i],&word,2);
            if(p.sine[i]<-4096||p.sine[i]>4096)throw std::runtime_error("Intro sine table range");
        }
        p.ready=true;out=p;return true;
    } catch(const std::exception& e) {error=e.what();return false;}
}
bool finalize_castle_intro_focus(const CastleIntroFocusProfile& p,const IntroCameraPoseAction& a,
    const ActorInstancePose& previous,ActorInstancePose& out,std::string& error) {
    error.clear();
    try {
        if(!p.ready||!a.pose_valid||!a.requires_focus_adjustment||a.completed_camera_pose||
           a.child_actor_id<0||a.camera_actor_id<0||
           a.child_actor_id==a.camera_actor_id||a.source_write_byte!=0xE28||a.original_write_handler!=0x3DDA0)
            throw std::runtime_error("Qualified original six-field intro action required");
        auto pose=previous;pose.position=a.position;pose.angles_q12=a.angles_q12;
        const auto yaw=static_cast<std::int32_t>(asr(a.angles_q12[1],12));
        const auto minus_pitch=signed_bits(0u-std::uint32_t(a.angles_q12[0]));
        const auto pitch=static_cast<std::int32_t>(asr(minus_pitch,12));
        const auto horizontal=sine(p,add(pitch,1024));
        const std::array<std::int32_t,3> direction{
            static_cast<std::int32_t>(asr(std::int64_t(sine(p,yaw))*horizontal,12)),
            sine(p,pitch),
            static_cast<std::int32_t>(asr(std::int64_t(sine(p,add(yaw,1024)))*horizontal,12))};
        for(unsigned i=0;i<3;++i)pose.position[i]=add(pose.position[i],static_cast<std::int32_t>(asr(direction[i],2)));
        out=pose;return true;
    } catch(const std::exception& e) {error=e.what();return false;}
}
} //namespace hp1native
