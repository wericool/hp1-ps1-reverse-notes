#pragma once
#include "native_audio_startup.h"
#include "native-world-text-window.h"
#include <cstdio>
namespace hp1native {
struct NativeTextSpeechRequest {std::uint64_t revision=0;std::uint32_t sample=0;bool start=false;};
struct NativeTextSpeechStatus {
    bool enabled=false,paused=false,failed=false;
    std::uint64_t prepared=0,starts=0,natural_ends=0,cancellations=0,destructions=0;
    std::uint64_t processed_frames=0,significant_samples=0;
    std::uint64_t source_starts=0,source_queries_finished=0,source_declines=0;
    std::uint32_t last_finished_sample=0;
    std::array<NativeSpeechPlaybackSnapshot,2> lanes;
    NativeAudioDeviceSnapshot device;
};
// Canonical source mode queues actual manager1 start/query/stop; its common
// source scheduler owns physical playback and completion. The legacy path is
// the Native Windows replacement of text-window platform start/query/stop.
// No original group/SDK/IRQ success is represented. Dry mono one-shot, source
// request gain127/128 and descriptor nominal rate; reverb/ADSR remain open.
// Logical requests publish with actor transactions. Physical Start happens
// only at the successful world/presentation boundary chosen by the session.
class NativeTextSpeechOwner {
    struct Lane {
        std::uint64_t consumed=0,frozen_revision=0;
        NativeSpeechVoiceId voice;
        bool source=false;
        std::uint32_t sample=0;
        NativeTextVoiceObservation terminal=NativeTextVoiceObservation::Stopped;
        NativeTextVoiceObservation frozen=NativeTextVoiceObservation::Stopped;
    };
    std::array<Lane,2> lanes_;
    bool enabled_=false,paused_=false,failed_=false,observer_=false;
    NativeTextSpeechStatus stats_;
    bool release_lane(NativeAudioStartupContext& audio,unsigned index,const char* scene,std::string& error){
        auto& lane=lanes_[index];
        if(lane.source){
            bool active=false;
            if(!audio.query_source_text_speech(index,active,error))return false;
            if(active){if(!audio.stop_source_text_speech(index,error))return false;++stats_.cancellations;}
            else{++stats_.source_queries_finished;stats_.last_finished_sample=lane.sample;}
            lane.terminal=active?NativeTextVoiceObservation::Stopped:NativeTextVoiceObservation::Finished;
            std::printf("SOURCE_TEXT_SPEECH_END scene=%s lane=%u sample=%u source_query_finished=%u source_queue_stop=%u\n",scene,index,lane.sample,unsigned(!active),unsigned(active));
            lane.source=false;return true;
        }
        if(!lane.voice.native.value)return true;
        NativeSpeechPlaybackSnapshot before;
        if(!audio.native_speech_snapshot(lane.voice,before,error)){failed_=true;return false;}
        NativeSpeechReleaseReceipt receipt;
        if(!audio.release_native_speech(lane.voice,receipt,error)){failed_=true;return false;}
        ++stats_.destructions;
        if(before.processing_observed){stats_.processed_frames+=before.processing.valid_frames;stats_.significant_samples+=before.processing.significant_output_samples;}
        lane.terminal=receipt.natural_end?NativeTextVoiceObservation::Finished:NativeTextVoiceObservation::Stopped;
        if(receipt.natural_end){++stats_.natural_ends;stats_.last_finished_sample=lane.sample;}
        else ++stats_.cancellations;
        std::printf("NATIVE_TEXT_SPEECH_END scene=%s lane=%u revision=%llu sample=%u owner=%llu voice=%llu natural=%u cancelled=%u destroyed=%u backend_failed=%u\n",scene,index,
            static_cast<unsigned long long>(lane.consumed),lane.sample,static_cast<unsigned long long>(lane.voice.native.owner),static_cast<unsigned long long>(lane.voice.native.value),
            unsigned(receipt.natural_end),unsigned(!receipt.natural_end),unsigned(receipt.destroyed),unsigned(receipt.backend_failed));
        lane.voice={};
        if(receipt.backend_failed){failed_=true;error="Native text speech was destroyed after backend failure";return false;}
        return true;
    }
public:
    std::array<NativeTextSpeechRequest,2> requests; // the ONLY logical request authority; stage copies before publication
    bool enabled()const noexcept{return enabled_;}
    bool enable(NativeAudioStartupContext& audio,bool observer,std::string& error){
        if(enabled_){if(observer_==observer)return true;error="Native speech diagnostics cannot change after enabling";return false;}
        NativeSpeechRetirementReceipt receipt;
        if(!audio.inspect_native_speech_retirement(receipt,error)||receipt.submitted())return false;
        observer_=observer;enabled_=true;stats_.device=receipt.device();error.clear();return true;
    }
    static bool query(void* user,bool dialogue,std::uint64_t revision,NativeTextVoiceObservation& out){
        const auto& self=*static_cast<NativeTextSpeechOwner*>(user);const auto index=dialogue?0u:1u;
        if(!self.enabled_||self.failed_||!revision||self.requests[index].revision!=revision)return false;
        const auto& lane=self.lanes_[index];
        if(revision>lane.consumed){out=NativeTextVoiceObservation::Pending;return true;}
        if(revision!=lane.frozen_revision)return false;
        out=lane.frozen;return true;
    }
    // Once per NEW world update, not again for a suspended host slice.
    bool capture(NativeAudioStartupContext& audio,std::string& error){
        if(!enabled_)return true;
        if(failed_){error="Native text speech owner has failed";return false;}
        for(unsigned index=0;index<lanes_.size();++index){auto& lane=lanes_[index];
            lane.frozen_revision=lane.consumed;lane.frozen=lane.terminal;
            if(lane.source){bool active=false;if(!audio.query_source_text_speech(index,active,error)){failed_=true;return false;}
                lane.frozen=active?NativeTextVoiceObservation::Playing:NativeTextVoiceObservation::Finished;continue;}
            if(!lane.voice.native.value)continue;
            NativeSpeechPlaybackSnapshot value;
            if(!audio.native_speech_snapshot(lane.voice,value,error)){failed_=true;return false;}
            if(value.native.state==NativeAudioState::Failed||value.native.backend_error){failed_=true;error="Native speech callback reported backend failure";return false;}
            if(value.native.state==NativeAudioState::Finished&&value.native.stream_ended)lane.frozen=NativeTextVoiceObservation::Finished;
            else if(value.native.state==NativeAudioState::Cancelled)lane.frozen=NativeTextVoiceObservation::Stopped;
            else lane.frozen=value.native.buffer_started?NativeTextVoiceObservation::Playing:NativeTextVoiceObservation::Pending;
        }
        return true;
    }
    bool publish(NativeAudioStartupContext& audio,const char* scene,std::string& error){
        if(!enabled_)return true;
        if(failed_){error="Native text speech owner has failed";return false;}
        for(unsigned index=0;index<lanes_.size();++index){auto& lane=lanes_[index];const auto& request=requests[index];
            if(lane.source){bool active=false;if(!audio.query_source_text_speech(index,active,error)){failed_=true;return false;}
                if(!active&&!release_lane(audio,index,scene,error)){failed_=true;return false;}}
            if(lane.voice.native.value){
                NativeSpeechPlaybackSnapshot value;
                if(!audio.native_speech_snapshot(lane.voice,value,error)){failed_=true;return false;}
                if(value.native.state==NativeAudioState::Failed||value.native.backend_error){failed_=true;error="Native speech callback reported backend failure";return false;}
                if(value.native.state==NativeAudioState::Finished||value.native.state==NativeAudioState::Cancelled){if(!release_lane(audio,index,scene,error))return false;}
            }
            if(request.revision==lane.consumed)continue;
            if(request.revision<lane.consumed){failed_=true;error="Native speech request sequence regressed";return false;}
            if(!release_lane(audio,index,scene,error))return false;
            if(request.start&&audio.uses_source_text_speech()){
                bool admitted=false;
                if(!audio.start_source_text_speech(index,request.sample,error,&admitted)){failed_=true;return false;}
                lane.source=admitted;lane.sample=request.sample;
                if(admitted){++stats_.starts;++stats_.source_starts;}
                else{lane.terminal=NativeTextVoiceObservation::Stopped;++stats_.source_declines;}
            }else if(request.start){
                if(!audio.submit_native_speech(index,request.sample,127.0f/128.0f,lane.voice,error,observer_)){failed_=true;return false;}
                lane.sample=request.sample;++stats_.prepared;
                if(paused_&&!audio.pause_native_speech(lane.voice,true,error)){failed_=true;return false;}
                if(!audio.start_native_speech(lane.voice,error)){failed_=true;return false;}
                ++stats_.starts;
                std::printf("NATIVE_TEXT_SPEECH_START scene=%s lane=%u revision=%llu sample=%u owner=%llu voice=%llu paused=%u\n",scene,index,
                    static_cast<unsigned long long>(request.revision),request.sample,static_cast<unsigned long long>(lane.voice.native.owner),
                    static_cast<unsigned long long>(lane.voice.native.value),unsigned(paused_));
            }else lane.terminal=NativeTextVoiceObservation::Stopped;
            lane.consumed=request.revision;
        }
        error.clear();return true;
    }
    bool pause(NativeAudioStartupContext& audio,bool paused,std::string& error){
        if(!enabled_){error.clear();return true;}
        if(paused_==paused){error.clear();return true;}
        for(auto& lane:lanes_){if(!lane.voice.native.value)continue;
            NativeSpeechPlaybackSnapshot value;if(!audio.native_speech_snapshot(lane.voice,value,error))return false;
            if(value.native.state==NativeAudioState::Finished||value.native.state==NativeAudioState::Cancelled)continue;
            if(!audio.pause_native_speech(lane.voice,paused,error)){
                if(!audio.native_speech_snapshot(lane.voice,value,error)||value.native.state!=NativeAudioState::Finished)return false;
            }
        }
        paused_=paused;error.clear();return true;
    }
    bool stop(NativeAudioStartupContext& audio,const char* scene,std::string& error){
        if(!enabled_){error.clear();return true;}
        bool ok=true;
        for(unsigned index=0;index<lanes_.size();++index){
            if(!release_lane(audio,index,scene,error))ok=false;
            lanes_[index].consumed=requests[index].revision;lanes_[index].terminal=NativeTextVoiceObservation::Stopped;
        }
        return ok;
    }
    NativeTextSpeechStatus status(const NativeAudioStartupContext& audio)const{
        auto result=stats_;result.enabled=enabled_;result.paused=paused_;result.failed=failed_;
        if(!enabled_)return result;
        bool live=false;std::string why;
        for(unsigned index=0;index<lanes_.size();++index){
            if(lanes_[index].voice.native.value&&audio.native_speech_snapshot(lanes_[index].voice,result.lanes[index],why)){
                result.device=result.lanes[index].device;live=true;
            }
        }
        if(audio.uses_source_text_speech()){
            NativeSourceAudioOutputSnapshot source;
            if(audio.source_audio_frame_output_snapshot(source,why))result.device=source.device;
            else result.failed=true;
        }else if(!live){
            NativeSpeechRetirementReceipt receipt;
            if(audio.inspect_native_speech_retirement(receipt,why))result.device=receipt.device();
            else{NativeSourceRetirementReceipt source;if(audio.inspect_source_retirement(source,why))result.device=source.device();}
        }
        return result;
    }
};
}
