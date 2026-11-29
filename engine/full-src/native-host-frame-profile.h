#pragma once
#include <array>
#include <chrono>
#include <cstdlib>
#include <cstdio>
#include <cstdint>
namespace hp1native {
class NativeHostSectionProfile {
 using Clock=std::chrono::steady_clock;const char* name_;std::uint64_t frame_;bool enabled_;Clock::time_point begin_{};
public:
 NativeHostSectionProfile(const char* name,std::uint64_t frame):name_(name),frame_(frame),enabled_(std::getenv("HP1_PROFILE_SOURCE_GPU")!=nullptr){if(enabled_)begin_=Clock::now();}
 ~NativeHostSectionProfile(){if(enabled_)std::fprintf(stderr,"SOURCE_GPU_SECTION frame=%llu %s_ms=%.6f\n",static_cast<unsigned long long>(frame_),name_,std::chrono::duration<double,std::milli>(Clock::now()-begin_).count());}
};
//Optional host wall timings only; never a source clock,gate or scheduling input.
class NativeHostFrameProfile {
 using Clock=std::chrono::steady_clock;
 bool enabled_;std::uint64_t frame_;Clock::time_point begin_{};std::array<double,14> ms_{};
 struct Scope {NativeHostFrameProfile& p;unsigned phase;Clock::time_point begin{};Scope(NativeHostFrameProfile& owner,unsigned id):p(owner),phase(id){if(p.enabled_)begin=Clock::now();}~Scope(){if(p.enabled_)p.ms_[phase]+=std::chrono::duration<double,std::milli>(Clock::now()-begin).count();}};
public:
 NativeHostFrameProfile(bool gpu,std::uint64_t frame):enabled_(gpu&&std::getenv("HP1_PROFILE_SOURCE_GPU")),frame_(frame){if(enabled_)begin_=Clock::now();}
 template<class F>bool run(unsigned phase,F&& fn){Scope scope(*this,phase);return fn();}
 ~NativeHostFrameProfile(){if(!enabled_)return;const auto total=std::chrono::duration<double,std::milli>(Clock::now()-begin_).count();
  std::fprintf(stderr,"SOURCE_GPU_HOST_TIMING frame=%llu total_ms=%.6f",static_cast<unsigned long long>(frame_),total);const char* names[]{"cpu","visibility","capture_begin","counters","capture_end","draw_sync","audio","gpu_begin","font","snapshot","packet_draw","gpu_finish","actors","windows"};for(unsigned i=0;i<ms_.size();++i)std::fprintf(stderr," %s_ms=%.6f",names[i],ms_[i]);std::fprintf(stderr," source_clocks_unchanged=1\n");
 }
};
}
