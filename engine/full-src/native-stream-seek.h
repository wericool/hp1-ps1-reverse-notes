#pragma once
#include "native_audio_decode.h"
#include <algorithm>
namespace hp1native {
// Backend adaptation: source offsets are2048 encoded file bytes, split between stereo lanes.
// Decode before slicing to retain predictor history; rotate the loop when seeking inside it.
inline bool seek_native_stream_pcm(NativePcmAudio& pcm,std::uint32_t sector,bool looping,std::uint64_t& loopBegin,std::string& error){
    if((pcm.channels!=1&&pcm.channels!=2)||pcm.samples.size()%pcm.channels){error="Stream seek PCM layout unavailable";return false;}
    const auto frames=pcm.samples.size()/pcm.channels;
    const auto encodedOffset=std::uint32_t(sector<<11); // Original32-bit SLL11 wraps before address addition.
    const auto start=std::uint64_t(encodedOffset/pcm.channels/16u)*28u;
    if(start>=frames||(looping&&loopBegin>=frames)){error="Stream seek or loop outside decoded asset";return false;}
    if(!start)return true;
    const auto lanes=pcm.channels;
    if(looping&&start>=loopBegin){
        const auto first=pcm.samples.begin()+std::size_t(loopBegin)*lanes;
        std::rotate(first,pcm.samples.begin()+std::size_t(start)*lanes,pcm.samples.end());
        pcm.samples.erase(pcm.samples.begin(),first);loopBegin=0;
    }else{
        pcm.samples.erase(pcm.samples.begin(),pcm.samples.begin()+std::size_t(start)*lanes);
        if(looping)loopBegin-=start;
    }
    error.clear();return true;
}
}
