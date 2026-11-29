#pragma once
#include "native_original_reverb.h"
namespace hp1native {
// Actual host format must be stereo float44100. Windows submix SRC handles
// outer device rates; these source39tap FIRs perform the22.05kHz conversion.
class NativeOriginalReverbProcessor {
    NativeOriginalReverb kernel_;
    std::array<std::array<float,2>,39> input_{},output_{};
    unsigned cursor_=0;bool half_phase_=false;
    inline static constexpr std::array<int,39> coefficients_{{
        -1,0,2,0,-10,0,35,0,-103,0,266,0,-616,0,1332,0,-2960,0,10246,16384,
        10246,0,-2960,0,1332,0,-616,0,266,0,-103,0,35,0,-10,0,2,0,-1}};
    std::array<float,2> fir(const std::array<std::array<float,2>,39>& history,float scale) const noexcept {
        std::array<float,2> value{};
        for(unsigned j=0;j<39;++j){const auto& sample=history[(cursor_+39-j)%39];
            const float gain=float(coefficients_[j])*scale/32768.0f;
            value[0]+=sample[0]*gain;value[1]+=sample[1]*gain;}
        return value;
    }
public:
    bool configure(std::uint32_t workspace,const std::array<std::uint16_t,32>& words){
        if(!kernel_.configure(workspace,words))return false;
        input_={};output_={};cursor_=0;half_phase_=false;return true;
    }
    void set_writes_enabled(bool enabled) noexcept {kernel_.set_writes_enabled(enabled);}
    void reset_history() noexcept {kernel_.reset_history();input_={};output_={};cursor_=0;half_phase_=false;}
    std::uint64_t ticks() const noexcept {return kernel_.ticks();}
    std::uint64_t writes() const noexcept {return kernel_.writes();}
    bool process(float left,float right,std::array<float,2>& result) noexcept {
        if(!std::isfinite(left)||!std::isfinite(right)||!kernel_.history_samples())return false;
        input_[cursor_]={{left,right}};
        std::array<float,2> sample{};
        if(!half_phase_){const auto down=fir(input_,1);if(!kernel_.process_tick(down[0],down[1],sample))return false;}
        output_[cursor_]=sample;result=fir(output_,2);
        cursor_=(cursor_+1)%39;half_phase_=!half_phase_;return true;
    }
};
}
