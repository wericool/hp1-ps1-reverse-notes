#pragma once
#include "source_actor_frame_clock.h"
#include <fstream>

namespace hp1native {
class NativeMainActorClockProfile {
    SourceActorFrameClockProfile clock_;
    bool ready_=false;
    friend bool prepare_native_main_actor_clock(const std::filesystem::path&,NativeMainActorClockProfile&,std::string&);
    friend bool plan_native_main_actor_clock(const NativeMainActorClockProfile&,std::uint64_t,std::uint64_t,
        const SourceActorFrameClock&,struct NativeMainActorClockReceipt&,std::string&);
};
struct NativeMainActorClockReceipt {
    bool stored=false;
    std::uint64_t process=0,sequence=0;
    std::uint32_t source_store=0;
    SourceActorFrameClock before,after;
};
inline bool prepare_native_main_actor_clock(const std::filesystem::path& gam,NativeMainActorClockProfile& out,std::string& error){
    NativeMainActorClockProfile next;
    if(!prepare_source_actor_frame_clock(gam,next.clock_,error))return false;
    std::ifstream input(gam,std::ios::binary);input.seekg(0x10108-0xf800);
    for(const auto expected:{0x8f821504u,0x3c010008u,0xac20ccd0u,0xaf821508u}){
        std::uint32_t word=0;
        for(unsigned b=0;b<4;++b){char byte;if(!input.get(byte)){error="Main actor clock caller source truncated";return false;}word|=std::uint32_t(std::uint8_t(byte))<<(8*b);}
        if(word!=expected){error="Main10110 actor clock source differs";return false;}
    }
    next.ready_=true;out=next;error.clear();return true;
}
// Plan against the actual retained clock. Publication stays with its owner;
// this receipt is evidence, never a second running counter.
inline bool plan_native_main_actor_clock(const NativeMainActorClockProfile& source,std::uint64_t process,
    std::uint64_t sequence,const SourceActorFrameClock& before,NativeMainActorClockReceipt& out,std::string& error){
    if(!source.ready_||!sequence||sequence==UINT64_MAX){error="Main actor clock requires original source and ordered process epoch";return false;}
    NativeMainActorClockReceipt next;next.process=process;next.sequence=sequence;next.before=next.after=before;
    if(!reset_source_actor_frame_clock(source.clock_,process,next.after,error))return false;
    next.source_store=0x10110;next.stored=true;out=next;error.clear();return true;
}
inline bool same_source_actor_frame_clock(const SourceActorFrameClock& a,const SourceActorFrameClock& b)noexcept{
    return a.initialized==b.initialized&&a.visited==b.visited&&a.owner==b.owner&&a.last_quantum==b.last_quantum&&a.value==b.value;
}
}
