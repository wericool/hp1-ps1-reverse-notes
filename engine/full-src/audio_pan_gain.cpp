#include "audio_pan_gain.h"
#include <fstream>
#include <vector>
#include <cstring>
#include <limits>

namespace hp1native {
namespace {
bool fail(std::string& e,const char* m) {e=m;return false;}
std::uint32_t mul32(std::uint32_t a,std::uint32_t b) {return static_cast<std::uint32_t>(static_cast<std::uint64_t>(a)*b);}
std::uint32_t asr(std::uint32_t x,unsigned n) {return (x>>n)|((x&0x80000000u)?(~std::uint32_t{}<<(32-n)):0u);}
std::int32_t signed_half(std::uint32_t x) {return (x&0x8000u)?static_cast<std::int32_t>(x&0xffffu)-65536:static_cast<std::int32_t>(x&0xffffu);}
std::int16_t half(std::uint32_t x) {return static_cast<std::int16_t>(signed_half(x));}
std::int16_t polarity(std::int16_t x,std::uint32_t mode) {return mode==2?x:half(static_cast<std::uint32_t>(x<0?-static_cast<std::int32_t>(x):x));}
std::int16_t slew(std::int16_t desired,std::int16_t old) {
    auto d=static_cast<std::int32_t>(desired),o=static_cast<std::int32_t>(old);
    if(d<o&&d+256<o)d=o-256;
    else if(o<d&&o<d-256)d=o+256;
    return half(static_cast<std::uint32_t>(d));
}
bool same(const AudioGainIdentity&a,const AudioGainIdentity&b) {return a.owner==b.owner&&a.audio_lifetime==b.audio_lifetime&&a.voice_id==b.voice_id;}
}
bool prepare_audio_pan_gain(const std::filesystem::path& path,AudioPanGainProfile& out,std::string& e) {
    std::ifstream f(path,std::ios::binary|std::ios::ate);
    if(!f||f.tellg()!=432128)return fail(e,"Europe full GAM size/open differs");
    std::vector<std::uint8_t> b(432128);f.seekg(0);
    if(!f.read(reinterpret_cast<char*>(b.data()),static_cast<std::streamsize>(b.size()))||std::memcmp(b.data(),"PS-X EXE",8))return fail(e,"Europe full GAM read/header differs");
    std::uint64_t h=14695981039346656037ull;for(auto x:b)h=(h^x)*1099511628211ull;
    if(h!=0x01AC5FBD8197D1C9ull)return fail(e,"Europe full GAM hash differs");
    auto word=[&](std::uint32_t a){std::uint32_t x{};for(unsigned i=0;i<4;++i)x|=static_cast<std::uint32_t>(b[a-0xf800+i])<<(i*8);return x;};
    if(word(0x6b978)!=0x488c4||word(0x6b97c)!=0x48a78||word(0x4a5fc)!=0xac4300c0||word(0x4a604)!=0xac4000bc||word(0x4addc)!=0x24130080||word(0x4ae08)!=0xae130028||word(0x4ae0c)!=0xae13002c||word(0x4ae5c)!=0xae22005c)return fail(e,"Gain table/constructor literal guard differs");
    AudioPanGainProfile p;p.ready_=true;out=p;e.clear();return true;
}
bool plan_audio_pan_gain(const AudioPanGainProfile& p,const AudioGainVoice& v,const AudioGainEnvironment& g,
 const AudioGainCommand& c,AudioGainPlan& out,std::string& e) {
    if(!p.ready())return fail(e,"Qualified full GAM profile required");
    if(!v.identity.owner||!v.identity.audio_lifetime||!v.identity.voice_id||!same(v.identity,c.voice)||g.owner!=v.identity.owner||g.audio_lifetime!=v.identity.audio_lifetime)return fail(e,"Owned voice/audio lifetime binding differs");
    if(!v.observation_generation||g.observation_generation!=v.observation_generation||c.observation_generation!=v.observation_generation||!c.actual_ordered_dispatch||v.last_command_sequence==std::numeric_limits<std::uint64_t>::max()||c.sequence!=v.last_command_sequence+1)return fail(e,"Current observation/actual command order required");
    if(c.opcode!=9&&c.opcode!=10)return fail(e,"Only actual commands 9/10 recovered");
    if(!v.state.known||v.state.value>3)return fail(e,"Known recovered voice state required");
    AudioGainPlan n;n.next=v;n.next.last_command_sequence=c.sequence;
    if(c.opcode==9) {n.next.volume={static_cast<std::uint8_t>(c.word4&255),true};n.volume_written=true;}
    else {n.next.pan_left={c.word4,true};n.next.pan_right={c.word8,true};n.logical_pan_written=true;}
    if(!v.state.value) {out=n;e.clear();return true;}
    if(!v.channel_count.known||v.channel_count.value>2)return fail(e,"Known bounded channel count 0..2 required");
    if(c.opcode==10&&!v.flags.known)return fail(e,"Pan nonzero state reads flags");
    if(v.channel_count.value) {
        if(!g.manager_mode.known||g.manager_mode.value!=1)return fail(e,"Current manager mode1 required");
        if(!g.manager_gain.known||!g.engine_gain.known||!g.engine_pan_mode.known||!v.scale_left.known||!v.scale_right.known||!n.next.volume.known||!n.next.pan_left.known||!n.next.pan_right.known)return fail(e,"Current gain/pan inputs unknown");
        if(c.opcode==10&&!g.engine_slew_control.known)return fail(e,"Current pan slew control unknown");
        if(v.channel_count.value==2&&v.channels[0].presence_known&&v.channels[1].presence_known&&v.channels[0].present&&v.channels[1].present&&v.channels[0].allocation_id==v.channels[1].allocation_id)return fail(e,"Aliased hardware slots require separate sequential qualification");
        const auto base=asr(mul32(mul32(g.manager_gain.value,n.next.volume.value)>>7,g.engine_gain.value),12);
        const auto desired_l=polarity(half(mul32(asr(mul32(base,v.scale_left.value),7),n.next.pan_left.value)),g.engine_pan_mode.value);
        const auto desired_r=polarity(half(mul32(asr(mul32(base,v.scale_right.value),7),n.next.pan_right.value)),g.engine_pan_mode.value);
        for(unsigned i=0;i<v.channel_count.value;++i) {
            auto& h=n.next.channels[i];const auto& old=v.channels[i];
            if(!old.presence_known)return fail(e,"Hardware NULL/owned presence unknown");
            if(old.present&&(old.owner!=v.identity.owner||!old.allocation_id||!old.allocation_generation||!old.left.known||!old.right.known))return fail(e,"Owned cache pair unknown/stale");
            auto l=desired_l,r=desired_r;
            if(c.opcode==10&&g.engine_slew_control.value==0&&(v.flags.value&0x40)) {l=slew(l,old.present?old.left.value:0);r=slew(r,old.present?old.right.value:0);}
            if(v.channel_count.value>=2) {if(i==0)r=0;else l=0;}
            ++n.hardware_calls;
            if(!old.present)continue;
            std::uint32_t dirty_bits=(old.left.value!=l?1u:0u)|(old.right.value!=r?2u:0u);
            if(dirty_bits&&!old.dirty.known)return fail(e,"Changed cache reads current dirty word");
            if(dirty_bits) {h.dirty.value|=dirty_bits;n.hardware_write_mask|=static_cast<std::uint8_t>(1u<<i);}
            h.left={l,true};h.right={r,true};
        }
    }
    if(c.opcode==10) {n.next.flags.value|=0x40;n.flags_written=true;}
    out=n;e.clear();return true;
}
}
