#pragma once
#include "audio_engine_bootstrap.h"
#include <array>
#include <fstream>
namespace hp1native {
class AudioEngineShutdownProfile {
    bool ready_=false;
public:
    bool ready()const noexcept{return ready_;}
    friend bool prepare_audio_engine_shutdown(const std::filesystem::path&,AudioEngineShutdownProfile&,std::string&);
};
struct AudioEngineShutdownWrite {std::uint32_t pc=0,coordinate=0,value=0;unsigned width=4;};
struct AudioEngineShutdownSdkCall {std::uint32_t caller=0,target=0;std::array<std::uint32_t,2> arguments{};unsigned consumed_arguments=0;};
struct AudioEngineShutdownPlan {
    bool known=false,had_engine=false;
    AudioEngineRegion before_engine,after_engine;
    std::uint32_t engine_pointer_after=0;
    std::vector<AudioEngineShutdownWrite> writes;
    std::vector<AudioEngineShutdownSdkCall> sdk_calls;
    std::array<AudioEngineRegion,3> cleared;
    std::array<std::uint32_t,3> clear_callers{{0x4c658,0x4c66c,0x4c680}};
};
inline bool prepare_audio_engine_shutdown(const std::filesystem::path& gam,AudioEngineShutdownProfile& out,std::string& error){
    std::ifstream file(gam,std::ios::binary);
    constexpr std::array<std::array<std::uint64_t,3>,6> spans{{
        {{0x47c5c,0x47d0c,978326528895754028ull}},{{0x4a704,0x4a740,5124536901590196145ull}},{{0x4c63c,0x4c6ac,2485978339440657851ull}},
        {{0x10240,0x10258,16883194350566253341ull}},{{0x5b2b0,0x5b2c4,6559547853598611225ull}},{{0x5b518,0x5b52c,1759232289117866905ull}}}};
    for(const auto& s:spans){file.seekg(std::streamoff(s[0]-0xf800));std::uint64_t hash=14695981039346656037ull;
        for(auto at=s[0];at<s[1];++at){char b;if(!file.get(b)){error="Audio shutdown original source unavailable";return false;}hash=(hash^std::uint8_t(b))*1099511628211ull;}
        if(hash!=s[2]){error="Audio shutdown original source differs";return false;}
    }
    AudioEngineShutdownProfile next;next.ready_=true;out=next;error.clear();return true;
}
//Main10240/10248 ignores both old-callback returns. These setters clear
//70ADC/70AE0; they do NOT acknowledge or finish a pending disc read.
inline bool plan_audio_main_callback_detach(const AudioEngineShutdownProfile& profile,
    std::array<AudioEngineShutdownWrite,2>& out,std::string& error){
    if(!profile.ready()){error="Main audio callback source unavailable";return false;}
    out={{{0x5b2c0,0x70adc,0,4},{0x5b528,0x70ae0,0,4}}};error.clear();return true;
}
// Pure original4A704/47C5C/4C63C plan. SDK effects and their completion are
// separate native backend obligations; this function cannot certify them.
inline bool plan_audio_engine_shutdown(const AudioEngineShutdownProfile& profile,bool pointer_known,std::uint32_t pointer,
    const AudioEngineRegion& engine,AudioEngineShutdownPlan& out,std::string& error){
    if(!profile.ready()||!pointer_known){error="Audio shutdown source/current engine binding unavailable";return false;}
    if(pointer&&(engine.coordinate!=pointer||engine.bytes.size()<0x88||engine.known.size()!=engine.bytes.size())){
        error="Audio shutdown current engine storage unavailable";return false;}
    AudioEngineShutdownPlan n;n.had_engine=pointer!=0;n.before_engine=engine;n.after_engine=engine;
    const auto store=[&](unsigned pc,unsigned address,unsigned value,unsigned width=4){n.writes.push_back({pc,address,value,width});
        if(pointer&&address>=pointer&&std::uint64_t(address)+width<=std::uint64_t(pointer)+n.after_engine.bytes.size()){
            for(unsigned i=0;i<width;++i){n.after_engine.bytes[address-pointer+i]=std::uint8_t(value>>(8*i));n.after_engine.known[address-pointer+i]=1;}
        }};
    const auto sdk=[&](unsigned caller,unsigned target,unsigned count,unsigned a0=0,unsigned a1=0){n.sdk_calls.push_back({caller,target,{{a0,a1}},count});};
    if(pointer){
        store(0x4a718,pointer,0);
        sdk(0x47c6c,0x60388,1);sdk(0x47c74,0x604c8,1);sdk(0x47c7c,0x60a88,1);
        sdk(0x47c8c,0x608a8,2,0,0xffffff);sdk(0x47c94,0x5b5f8,1);
        store(0x47ca4,pointer+0x7c,7);store(0x47cac,pointer+0x80,0x105);
        store(0x47cb4,pointer+0x86,0,2);store(0x47cb8,pointer+0x84,0,2);
        store(0x47cbc,pointer+0x54,3);store(0x47cc0,pointer+0x5a,0,2);store(0x47cc4,pointer+0x58,0,2);
        sdk(0x47cc8,0x60508,1,pointer+0x54);sdk(0x47cd0,0x5fe58,1,pointer+0x7c);
        sdk(0x47cdc,0x60358,2);sdk(0x47cec,0x60b48,2,0,0xffffff);sdk(0x47cf4,0x60b78,1);
        sdk(0x4a71c,0x5b5f8,1);sdk(0x4a724,0x60ca8,0);
        store(0x4a72c,0x78798,0);
    }
    constexpr unsigned bases[]={0x78878,0x78884,0x7b5c0},sizes[]={12,20,44};
    for(unsigned i=0;i<3;++i){n.cleared[i].coordinate=bases[i];n.cleared[i].bytes.assign(sizes[i],0);n.cleared[i].known.assign(sizes[i],1);}
    constexpr unsigned pcs[]={0x4c68c,0x4c690,0x4c694,0x4c698,0x4c69c,0x4c6a0};
    constexpr unsigned globals[]={0x78898,0x7889c,0x788a0,0x788a4,0x78874,0x788a8};
    for(unsigned i=0;i<6;++i)store(pcs[i],globals[i],0);
    n.known=true;out=std::move(n);error.clear();return true;
}
}
