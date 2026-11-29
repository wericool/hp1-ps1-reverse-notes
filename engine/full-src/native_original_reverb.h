#pragma once
#include <array>
#include <cmath>
#include <cstdint>
#include <limits>
#include <new>
#include <utility>
#include <vector>

namespace hp1native {
// Owned native delay/filter kernel for the original 32-parameter configuration.
// One stereo tick is 1/22050 s; hosting/resampling must enforce that cadence.
// Float history with signed16-range saturation on writes; not quantized PS1 RAM,
// alternating hardware L/R cycles, FIR, integer rounding or MMIO emulation.
class NativeOriginalReverb {
    std::array<std::uint16_t,32> words_{};
    std::vector<float> history_;
    std::uint32_t cursor_=0;
    std::uint64_t ticks_=0,writes_=0;
    bool writes_enabled_=true;
    static float coefficient(std::uint16_t raw) noexcept {
        const auto value=raw>=0x8000?std::int32_t(raw)-0x10000:std::int32_t(raw);
        return float(value)/32768.0f;
    }
    std::size_t index(std::int64_t offset) const noexcept {
        const auto size=std::int64_t(history_.size());
        auto at=(std::int64_t(cursor_)+offset)%size;
        if(at<0)at+=size;
        return std::size_t(at);
    }
    std::int64_t displacement(unsigned field) const noexcept {return std::int64_t(words_[field])*4;}
    float read(std::int64_t offset) const noexcept {return history_[index(offset)];}
    static void increment(std::uint64_t& value) noexcept {if(value!=std::numeric_limits<std::uint64_t>::max())++value;}
    void write(std::int64_t offset,float sample) noexcept {
        if(!writes_enabled_)return;
        history_[index(offset)]=sample<-1?-1:sample>32767.0f/32768.0f?32767.0f/32768.0f:sample;
        increment(writes_);
    }
    void reflection(float input,unsigned destination,unsigned source) noexcept {
        const auto target=displacement(destination);
        const auto previous=read(target-1);
        write(target,(input+read(displacement(source))*coefficient(words_[7])-previous)*coefficient(words_[2])+previous);
    }
    float comb(unsigned channel) const noexcept {
        float value=0;
        for(unsigned j=0;j<4;++j){const unsigned field=j<2?12+2*j:20+2*(j-2);
            value+=coefficient(words_[3+j])*read(displacement(field+channel));}
        return value;
    }
    float all_pass(float input,unsigned destination,unsigned delay,unsigned gain) noexcept {
        const auto address=displacement(destination);
        const auto tap=address-displacement(delay);
        const auto value=input-coefficient(words_[gain])*read(tap);
        write(address,value);
        // Read after the write: zero/wrapped delay can alias the destination.
        return value*coefficient(words_[gain])+read(tap);
    }
public:
    // Workspace units determine delay history length; no guest memory access.
    // Reject vIIR=-8000: documented hardware quirk is outside this float policy.
    bool configure(std::uint32_t workspace,const std::array<std::uint16_t,32>& words) {
        if(workspace>0xFFFF||words[2]==0x8000)return false;
        const auto samples=std::size_t(0x10000-workspace)*4;
        try {
            std::vector<float> fresh(samples,0);
            history_=std::move(fresh);words_=words;cursor_=0;ticks_=0;writes_=0;writes_enabled_=true;
            return true;
        }catch(const std::bad_alloc&){return false;}
    }
    void set_writes_enabled(bool enabled) noexcept {writes_enabled_=enabled;}
    void reset_history() noexcept {
        for(auto& sample:history_)sample=0;
        cursor_=0;ticks_=0;writes_=0;
    }
    bool writes_enabled() const noexcept {return writes_enabled_;}
    std::uint64_t ticks() const noexcept {return ticks_;}
    std::uint64_t writes() const noexcept {return writes_;}
    std::size_t history_samples() const noexcept {return history_.size();}
    std::uint32_t cursor() const noexcept {return cursor_;}
    bool process_tick(float left,float right,std::array<float,2>& output) noexcept {
        if(history_.empty()||!std::isfinite(left)||!std::isfinite(right))return false;
        const float l=left*coefficient(words_[30]),r=right*coefficient(words_[31]);
        if(writes_enabled_){
            reflection(l,10,16);reflection(r,11,17);
            reflection(l,18,25);reflection(r,19,24);
        }
        float lout=comb(0),rout=comb(1);
        lout=all_pass(lout,26,0,8);rout=all_pass(rout,27,0,8);
        lout=all_pass(lout,28,1,9);rout=all_pass(rout,29,1,9);
        output={{lout,rout}};
        cursor_=(cursor_+1)%std::uint32_t(history_.size());increment(ticks_);
        return true;
    }
};
}
