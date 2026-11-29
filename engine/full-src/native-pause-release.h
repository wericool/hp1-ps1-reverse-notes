#pragma once
#include "native-presentation-clock.h"
namespace hp1native {
inline bool qualify_native_pause_release(const std::filesystem::path& gam,std::string& error){
    std::ifstream file(gam,std::ios::binary);file.seekg(0x27508-0xf800);
    std::uint64_t hash=14695981039346656037ull;
    for(unsigned n=0;n<0x48;++n){const auto byte=file.get();if(byte<0){error="Pause release source truncated";return false;}hash=(hash^std::uint8_t(byte))*1099511628211ull;}
    if(hash!=10935350224276365181ull){error="Pause release source differs";return false;}
    error.clear();return true;
}
enum class NativePauseReleaseStage {InitialPoll,CheckHeld,LoopPoll,Open,Wait,Close,Returned};
struct NativePauseReleaseReceipt {
    bool active=false,returned=false,wait_started=false;
    NativePauseReleaseStage stage=NativePauseReleaseStage::InitialPoll;
    std::uint64_t scene=0,ordinal=0,iterations=0,polls=0,waits=0;
    std::uint32_t held=0;
    NativePresentationClockSnapshot wait_begin,wait_end;
};
// A continuation of ONE27028 call, not another gameplay/presentation frame.
// Polls precede each inner window. In particular, the iteration that polls a
// released Cross still performs its own3/VSync(0)/0 before testing that poll.
// Callbacks commit at their own boundaries and must retain completed effects
// on failure; this driver advances a stage only after the callback returns.
template<class Poll,class Open,class Sample,class Close>
bool advance_native_pause_release(NativePauseReleaseReceipt& r,Poll&& poll,Open&& open,Sample&& sample,Close&& close,std::string& error){
    if(!r.active||!r.scene||!r.ordinal){error="Pause release requires an actual mode identity";return false;}
    for(;;){switch(r.stage){
    case NativePauseReleaseStage::InitialPoll:
        if(!poll(0x27508,r.held,error))return false;
        ++r.polls;r.stage=NativePauseReleaseStage::CheckHeld;break;
    case NativePauseReleaseStage::CheckHeld:
        if(!(r.held&0x4000)){r.returned=true;r.stage=NativePauseReleaseStage::Returned;error.clear();return true;}
        r.stage=NativePauseReleaseStage::LoopPoll;break;
    case NativePauseReleaseStage::LoopPoll:
        if(!poll(0x27518,r.held,error))return false;
        ++r.polls;++r.iterations;r.stage=NativePauseReleaseStage::Open;break;
    case NativePauseReleaseStage::Open:
        if(!open(r.iterations,error))return false;
        r.stage=NativePauseReleaseStage::Wait;break;
    case NativePauseReleaseStage::Wait:{
        NativePresentationClockSnapshot now;if(!sample(now,error))return false;
        if(!now.initialized){error="Pause VSync has no actual registered clock";return false;}
        if(!r.wait_started){r.wait_begin=now;r.wait_started=true;++r.waits;}
        if(now.device!=r.wait_begin.device||now.callbacks<r.wait_begin.callbacks||now.sampled_ns<r.wait_begin.sampled_ns){error="Pause VSync clock changed identity or moved backwards";return false;}
        if(now.callbacks==r.wait_begin.callbacks){error.clear();return true;}
        r.wait_end=now;r.stage=NativePauseReleaseStage::Close;break;}
    case NativePauseReleaseStage::Close:
        if(!close(r.iterations,error))return false;
        r.wait_started=false;r.stage=NativePauseReleaseStage::CheckHeld;break;
    case NativePauseReleaseStage::Returned:error.clear();return true;
    }}
}
}
