#pragma once
#include "audio_engine_bootstrap.h"
#include <cstring>
namespace hp1native {
class NativeRuntimeGainProfile {
    bool ready_=false;
public:
    bool ready()const noexcept{return ready_;}
    friend bool prepare_native_runtime_gain(const std::filesystem::path&,NativeRuntimeGainProfile&,std::string&);
};
inline bool prepare_native_runtime_gain(const std::filesystem::path& gam,NativeRuntimeGainProfile& out,std::string& error){
    FrontEndHeapProfile source;if(!prepare_front_end_heap(gam,source,error)){return false;}
    NativeRuntimeGainProfile next;next.ready_=true;out=next;return true;
}
struct NativeRuntimeGainWrite {std::uint32_t source_pc=0,offset=0,value=0;unsigned width=0;};
struct NativeRuntimeGainPlan {AudioEngineRegion after;std::vector<NativeRuntimeGainWrite> writes;};
// Entire4C2FC..4C454. Exact wrapped SLL/subtract and signed comparisons,
// source flag90 bit4, per-channel slew and ordered SH/flag OR writes.
inline bool native_runtime_audio_gain(const NativeRuntimeGainProfile& profile,bool slot_known,
    const AudioEngineRegion& before,std::uint32_t a0,std::uint32_t a1,
    NativeRuntimeGainPlan& out,std::string& error){
    const auto refuse=[&](const char* why){error=why;return false;};
    if(!profile.ready()||!slot_known){return refuse("Runtime gain actual engine slot/source unknown");}
    NativeRuntimeGainPlan next;next.after=before;
    if(!before.coordinate){out=std::move(next);error.clear();return true;}
    const auto segment=before.coordinate&0xe0000000u;
    if((before.coordinate&3)||(segment!=0&&segment!=0x80000000u&&segment!=0xa0000000u)||
       std::uint64_t(before.coordinate&0x1fffffffu)+0x94>0x200000u||before.bytes.size()!=before.known.size()){
        return refuse("Runtime gain current engine extent unavailable");
    }
    const auto read=[&](unsigned at,unsigned size,std::uint32_t& value){
        if(at>before.bytes.size()||size>before.bytes.size()-at){return false;}
        value=0;for(unsigned b=0;b<size;++b){if(!before.known[at+b]){return false;}value|=std::uint32_t(before.bytes[at+b])<<(8*b);}return true;
    };
    std::uint32_t enable=0;if(!read(0x80,4,enable)){return refuse("Runtime gain consumed field80 unknown");}
    if(!enable){out=std::move(next);error.clear();return true;}
    std::uint32_t mode=0,leftBits=0,rightBits=0;
    if(!read(0x90,4,mode)||!read(0x84,2,leftBits)||!read(0x86,2,rightBits)){
        return refuse("Runtime gain consumed mode/channel half unknown");
    }
    const auto signed32=[](std::uint32_t bits){std::int32_t value;std::memcpy(&value,&bits,4);return value;};
    const auto halfWord=[](std::uint32_t bits){return(bits&0x8000u)?bits|0xffff0000u:bits;};
    const std::array<std::uint32_t,2> previous{{halfWord(leftBits),halfWord(rightBits)}};
    std::array<std::uint32_t,2> target{{a0<<8,a1<<8}};
    for(unsigned channel=0;channel<2;++channel){auto& value=target[channel];const auto old=previous[channel];
        if(mode&4u){
            // NEG(INT_MIN) wraps and remains negative, so SLTI takes the
            // source no-clamp branch. Host abs() would be incorrect here.
            const auto magnitude=(value&0x80000000u)?0u-value:value;
            if(signed32(magnitude)>=2049){
                value=(value&0x80000000u)?0xfffff800u:0x800u;
                if(signed32(value)<signed32(old)&&signed32(value-512u)<signed32(old)){value=old-512u;}
            }
        }else if(signed32(old)<signed32(value)&&signed32(old)<signed32(value-512u)){
            value=old+512u;
        }
    }
    const auto put=[&](unsigned pc,unsigned at,unsigned size,std::uint32_t value){
        next.writes.push_back({pc,at,value,size});
        for(unsigned b=0;b<size;++b){next.after.bytes[at+b]=std::uint8_t(value>>(8*b));next.after.known[at+b]=1;}
    };
    std::uint32_t flags=0;bool flagsRead=false;
    for(unsigned channel=0;channel<2;++channel){
        if(previous[channel]==target[channel]){continue;}
        if(!flagsRead){if(!read(0x7c,4,flags)){return refuse("Runtime gain required dirty flags unknown");}flagsRead=true;}
        put(channel?0x4c444u:0x4c424u,0x84+2*channel,2,target[channel]);flags|=channel?4u:2u;
        put(channel?0x4c44cu:0x4c42cu,0x7c,4,flags);
    }
    out=std::move(next);error.clear();return true;
}
}
