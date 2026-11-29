#pragma once
#include <algorithm>
#include <cstdint>
#include <limits>
namespace hp1native {
enum class NativeEnvelopePhase : unsigned { Idle, Attack, Decay, Sustain, Release, Finished };
// Native DSP adaptation of packed ADSR fields. A rational44.1kHz control clock
// runs on the actual effect processing rate, separate from PCM pitch/gameFPS.
// Fractional step counter and phase boundaries are explicit native policy;
// obscure hardware high-rate/counter quirks are not emulated or certified.
class NativeAudioEnvelope {
    std::uint16_t a1_,a2_;std::uint32_t clock_=0,counter_=0;std::int32_t level_=0;
    NativeEnvelopePhase phase_=NativeEnvelopePhase::Idle;
    std::uint64_t ticks_=0,frames_=0;
    static std::int32_t floor15(std::int32_t value){return value>=0?value/32768:-std::int32_t((std::int64_t(-value)+32767)/32768);}
    void tick(){
        if(ticks_!=std::numeric_limits<std::uint64_t>::max())++ticks_;
        unsigned shift=0,step=0;bool decrease=false,exponential=false,frozen=false;
        switch(phase_){
        case NativeEnvelopePhase::Attack:shift=(a1_>>10)&31;step=(a1_>>8)&3;exponential=(a1_&0x8000)!=0;frozen=((a1_>>8)&127)==127;break;
        case NativeEnvelopePhase::Decay:shift=(a1_>>4)&15;decrease=exponential=true;break;
        case NativeEnvelopePhase::Sustain:shift=(a2_>>8)&31;step=(a2_>>6)&3;decrease=(a2_&0x4000)!=0;exponential=(a2_&0x8000)!=0;frozen=((a2_>>6)&127)==127;break;
        case NativeEnvelopePhase::Release:shift=a2_&31;decrease=true;exponential=(a2_&0x20)!=0;frozen=shift==31;break;
        default:return;
        }
        std::int32_t delta=decrease?-8+std::int32_t(step):7-std::int32_t(step);
        delta*=std::int32_t(1u<<(shift<11?11-shift:0));
        std::uint32_t increment=0x8000u>>(shift>11?shift-11:0);
        if(exponential&&!decrease&&level_>0x6000){
            if(shift<10)delta/=4;
            else if(shift>=11)increment/=4;
            else{delta/=2;increment/=2;}
        }else if(exponential&&decrease)delta=floor15(delta*level_);
        if(!frozen)increment=std::max(increment,1u);
        counter_+=increment;if(counter_<0x8000)return;counter_-=0x8000;
        level_=std::clamp(level_+delta,0,32767);
        if(phase_==NativeEnvelopePhase::Attack&&level_==32767){phase_=NativeEnvelopePhase::Decay;counter_=0;}
        else if(phase_==NativeEnvelopePhase::Decay&&level_<=std::int32_t(((a1_&15)+1)*0x800)){phase_=NativeEnvelopePhase::Sustain;counter_=0;}
        else if(phase_==NativeEnvelopePhase::Release&&!level_)phase_=NativeEnvelopePhase::Finished;
    }
public:
    NativeAudioEnvelope(std::uint16_t a1=0,std::uint16_t a2=0):a1_(a1),a2_(a2){}
    void key_on(){clock_=counter_=0;level_=0;ticks_=frames_=0;phase_=NativeEnvelopePhase::Attack;}
    void key_off(){if(phase_!=NativeEnvelopePhase::Idle&&phase_!=NativeEnvelopePhase::Finished){phase_=NativeEnvelopePhase::Release;counter_=0;}}
    void finish(){level_=0;phase_=NativeEnvelopePhase::Finished;}
    float sample(unsigned processing_rate){
        if(!processing_rate||phase_==NativeEnvelopePhase::Idle||phase_==NativeEnvelopePhase::Finished)return float(level_)/32768.0f;
        if(frames_!=std::numeric_limits<std::uint64_t>::max())++frames_;
        clock_+=44100;while(clock_>=processing_rate){clock_-=processing_rate;tick();}
        return float(level_)/32768.0f;
    }
    unsigned level()const{return unsigned(level_);}
    NativeEnvelopePhase phase()const{return phase_;}
    std::uint64_t ticks()const{return ticks_;}
    std::uint64_t frames()const{return frames_;}
};
}
