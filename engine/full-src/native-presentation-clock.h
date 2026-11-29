#pragma once
#include <array>
#include <chrono>
#include <cstdint>
#include <filesystem>
#include <fstream>
#include <string>
namespace hp1native {
// Native platform time input. Production uses steady_clock; finite research
// can replay RECORDED monotonic observations through the same cold constructor.
// There is deliberately no setter for the source counter or its phase.
class NativePresentationTimeSource {
public:
    virtual ~NativePresentationTimeSource()=default;
    virtual bool read_nanoseconds(std::uint64_t&,std::string&)=0;
};
class NativeSteadyPresentationTime final:public NativePresentationTimeSource {
public:bool read_nanoseconds(std::uint64_t& out,std::string& error)override{
    const auto ns=std::chrono::duration_cast<std::chrono::nanoseconds>(std::chrono::steady_clock::now().time_since_epoch()).count();
    if(ns<0){error="Native presentation monotonic epoch unavailable";return false;}out=std::uint64_t(ns);error.clear();return true;
}};
class NativePresentationClockProfile {
    bool ready_=false;
    friend bool prepare_native_presentation_clock(const std::filesystem::path&,NativePresentationClockProfile&,std::string&);
public:bool ready()const noexcept{return ready_;}
};
inline bool prepare_native_presentation_clock(const std::filesystem::path& gam,NativePresentationClockProfile& out,std::string& error){
    std::ifstream file(gam,std::ios::binary);if(!file){error="Presentation clock original source unavailable";return false;}
    const std::array<std::array<std::uint64_t,3>,3> spans{{{{0x53ec0,100,8373785281055063855ull}},{{0x53f24,52,14221006975715933651ull}},{{0x10634,8,3689914161697098388ull}}}};
    for(const auto& s:spans){file.seekg(std::streamoff(s[0]-0xf800));std::uint64_t hash=14695981039346656037ull;for(unsigned n=0;n<s[1];++n){const auto c=file.get();if(c<0){error="Presentation clock source truncated";return false;}hash=(hash^std::uint8_t(c))*1099511628211ull;}if(hash!=s[2]){error="Presentation clock source differs";return false;}}
    NativePresentationClockProfile next;next.ready_=true;out=next;error.clear();return true;
}
struct NativePresentationClockSnapshot {
    bool initialized=false;
    std::uint64_t device=0,epoch_ns=0,sampled_ns=0,callbacks=0,revision=0;
    std::uint32_t counter_78afc=0;
    // Only the unconditional53EC0 counter prefix is consumed here. The
    // loading79190/53E3C rendering callback is still a separate obligation.
    bool whole_vblank_callback_completed=false;
};
class OwnedNativePresentationClock {
    NativePresentationClockSnapshot state_;
    friend bool initialize_native_presentation_clock(const NativePresentationClockProfile&,std::uint64_t,std::uint64_t,OwnedNativePresentationClock&,std::string&);
    friend bool sample_native_presentation_clock(const NativePresentationClockProfile&,std::uint64_t,std::uint64_t,OwnedNativePresentationClock&,std::string&);
public:
    OwnedNativePresentationClock()=default;
    OwnedNativePresentationClock(const OwnedNativePresentationClock&)=delete;
    OwnedNativePresentationClock& operator=(const OwnedNativePresentationClock&)=delete;
    OwnedNativePresentationClock(OwnedNativePresentationClock&&)noexcept=default;
    OwnedNativePresentationClock& operator=(OwnedNativePresentationClock&&)noexcept=default;
    const NativePresentationClockSnapshot& snapshot()const noexcept{return state_;}
};
inline bool initialize_native_presentation_clock(const NativePresentationClockProfile& profile,std::uint64_t device,std::uint64_t epoch,OwnedNativePresentationClock& out,std::string& error){
    if(!profile.ready()||!device||out.snapshot().initialized){error="Presentation clock needs qualified fresh native registration";return false;}
    NativePresentationClockSnapshot next;next.initialized=true;next.device=device;next.epoch_ns=next.sampled_ns=epoch;next.revision=1; // source53F3C counter :=0
    out.state_=next;error.clear();return true;
}
inline bool sample_native_presentation_clock(const NativePresentationClockProfile& profile,std::uint64_t device,std::uint64_t now,OwnedNativePresentationClock& out,std::string& error){
    const auto& old=out.snapshot();if(!profile.ready()||!old.initialized||old.device!=device||now<old.sampled_ns||old.revision==UINT64_MAX){error="Presentation time observation is foreign,backwards or exhausted";return false;}
    // PAL logical50Hz is the explicit native platform replacement for the
    // VSync callback service. It is NOT the host monitor refresh count, actor
    // clock, simulated process budget, or a historical PS1 timing assertion.
    const auto due=(now-old.epoch_ns)/20000000ull;auto next=old;
    next.counter_78afc+=std::uint32_t(due-old.callbacks);next.callbacks=due;next.sampled_ns=now;++next.revision;out.state_=next;error.clear();return true;
}
}
