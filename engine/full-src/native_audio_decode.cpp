#include "native_audio_decode.h"
#include <algorithm>
#include <array>
#include <limits>
#include <new>
#include <utility>
#include <string>

namespace hp1native {
namespace {
// C++17 negative signed shifts are implementation-defined; spell out floor division.
std::int32_t floor_pow2(std::int32_t value,unsigned bits) {
    const std::int32_t divisor=std::int32_t(1)<<bits;
    return value>=0?value/divisor:-((-value+divisor-1)/divisor);
}
}
bool decode_ps_adpcm_mono_block(const std::uint8_t* raw,NativeAdpcmHistory& history,std::int16_t* out)noexcept{
    if(!raw||!out||history.h1 < -32768||history.h1>32767||history.h2 < -32768||history.h2>32767)return false;
    const unsigned filter=raw[0]>>4,shift=raw[0]&15;
    if(filter>4||shift>12)return false;
    constexpr std::array<int,5> f0{{0,60,115,98,122}},f1{{0,0,-52,-55,-60}};
    for(unsigned sample=0;sample<28;++sample){
        const unsigned packed=raw[2+sample/2];
        auto nibble=std::int32_t((sample&1)?packed>>4:packed&15);if(nibble>=8)nibble-=16;
        auto value=floor_pow2(nibble*4096,shift)+floor_pow2(history.h1*f0[filter]+history.h2*f1[filter]+32,6);
        value=std::clamp(value,std::int32_t(-32768),std::int32_t(32767));
        history.h2=history.h1;history.h1=value;out[sample]=std::int16_t(value);
    }
    return true;
}
bool NativeAdpcmLoopDecoder::initialize(std::vector<std::uint8_t> encoded,std::uint32_t begin,std::string& error){
    if(encoded.empty()||encoded.size()>64u*1024u*1024u||encoded.size()%16||begin%28||begin>=encoded.size()/16*28){
        error="ADPCM loop needs complete mono blocks and an actual block-aligned loop region";return false;
    }
    for(std::size_t at=0;at<encoded.size();at+=16)if((encoded[at]>>4)>4||(encoded[at]&15)>12){
        error="ADPCM loop has unsupported filter/shift";return false;
    }
    NativeAdpcmLoopDecoder next;next.encoded_=std::move(encoded);next.loop_block_=begin/28;
    *this=std::move(next);error.clear();return true;
}
bool NativeAdpcmLoopDecoder::read(std::int16_t* out,std::size_t count)noexcept{
    if(!out||!count||encoded_.empty()||count>std::numeric_limits<std::uint64_t>::max()-frames_)return false;
    for(std::size_t n=0;n<count;++n){
        if(sample_==28){
            if(block_==encoded_.size()/16){
                if(wraps_==std::numeric_limits<std::uint64_t>::max())return false;
                block_=loop_block_;++wraps_;
            }
            if(!decode_ps_adpcm_mono_block(encoded_.data()+block_*16,history_,block_samples_.data()))return false;
            ++block_;sample_=0;
            if(wraps_==1&&!repeat_sample_known_){repeat_sample_=block_samples_[0];repeat_sample_known_=true;}
        }
        out[n]=block_samples_[sample_++];
    }
    frames_+=count;return true;
}
static bool decode_ps_adpcm(const std::vector<std::uint8_t>& raw,
    unsigned channels,unsigned sample_rate,std::size_t stereo_interleave,
    NativePcmAudio& out,std::string& error,bool check_flags);
bool decode_ps_adpcm_one_shot(const std::vector<std::uint8_t>& raw,
    unsigned channels,unsigned sample_rate,std::size_t stereo_interleave,
    NativePcmAudio& out,std::string& error) {
    return decode_ps_adpcm(raw,channels,sample_rate,stereo_interleave,out,error,true);
}
bool decode_ps_adpcm_stream(const std::vector<std::uint8_t>& raw,
    unsigned channels,unsigned sample_rate,std::size_t stereo_interleave,
    NativePcmAudio& out,std::string& error) {
    return decode_ps_adpcm(raw,channels,sample_rate,stereo_interleave,out,error,false);
}
static bool decode_ps_adpcm(const std::vector<std::uint8_t>& raw,
    unsigned channels,unsigned sample_rate,std::size_t stereo_interleave,
    NativePcmAudio& out,std::string& error,bool check_flags) {
    if((channels!=1&&channels!=2)||sample_rate<1000||sample_rate>192000||raw.empty()
       ||raw.size()>64u*1024u*1024u||raw.size()%(16u*channels)!=0) {
        error="Unsupported or truncated PS-ADPCM asset";return false;
    }
    if(channels==2&&(stereo_interleave==0||stereo_interleave%16!=0
       ||stereo_interleave>raw.size()/2||raw.size()%(2*stereo_interleave)!=0)) {
        error="Unqualified stereo PS-ADPCM chunk layout";return false;
    }
    const std::size_t stored_blocks=raw.size()/(16u*channels);
    const auto block_offset=[&](std::size_t block,unsigned channel){
        const auto mono=block*16;
        return channels==1?mono:(mono/stereo_interleave)*(2*stereo_interleave)+channel*stereo_interleave+mono%stereo_interleave;
    };
    std::size_t blocks=stored_blocks;
    if(check_flags){
        // SPU END without REPEAT stops after the marked block. Descriptor
        // allocation length may include later padding; it is not an END marker.
        // Loop-start alone only records a repeat address and does not repeat.
        for(unsigned channel=0;channel<channels;++channel){
            std::size_t end=0;
            for(std::size_t block=0;block<stored_blocks;++block){
                const auto offset=block_offset(block,channel);const auto flags=raw[offset+1];
                if(flags&~5u){error="One-shot PS-ADPCM has REPEAT or reserved flags before END";return false;}
                if(flags&1u){end=block+1;break;}
            }
            if(!end){error="One-shot PS-ADPCM has no END block";return false;}
            if(channel&&end!=blocks){error="One-shot stereo PS-ADPCM channel END positions differ";return false;}
            blocks=end;
        }
    }
    try {
        NativePcmAudio decoded;decoded.channels=channels;decoded.sample_rate=sample_rate;
        decoded.decoded_blocks_per_channel=blocks;decoded.samples.resize(blocks*28u*channels);
        for(unsigned channel=0;channel<channels;++channel) {
            NativeAdpcmHistory history;
            for(std::size_t block=0;block<blocks;++block) {
                const std::size_t offset=block_offset(block,channel);
                const unsigned filter=raw[offset]>>4,shift=raw[offset]&15,flags=raw[offset+1];
                if(filter>4||shift>12) {
                    error="PS-ADPCM filter, shift or one-shot END/loop flags unsupported (channel "+std::to_string(channel)+" block "+std::to_string(block)+"/"+std::to_string(blocks)+" filter "+std::to_string(filter)+" shift "+std::to_string(shift)+" flags "+std::to_string(flags)+")";return false;
                }
                std::array<std::int16_t,28> blockSamples{};
                if(!decode_ps_adpcm_mono_block(raw.data()+offset,history,blockSamples.data()))return false;
                for(unsigned sample=0;sample<28;++sample)decoded.samples[(block*28+sample)*channels+channel]=blockSamples[sample];
            }
        }
        out=std::move(decoded);error.clear();return true;
    } catch(const std::bad_alloc&) {error="Native audio decode allocation failed";return false;}
}
}
