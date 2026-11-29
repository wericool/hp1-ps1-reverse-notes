#pragma once
#include <array>
#include <cstddef>
#include <cstdint>
#include <string>
#include <vector>

namespace hp1native {
struct NativePcmAudio {
    unsigned sample_rate=0, channels=0;
    std::size_t decoded_blocks_per_channel=0;
    std::vector<std::int16_t> samples; // sample-wise interleaved; owns output bytes
};
struct NativeAdpcmHistory {std::int32_t h1=0,h2=0;};
// Same integer policy as the full asset decoder. No allocation or I/O.
bool decode_ps_adpcm_mono_block(const std::uint8_t*,NativeAdpcmHistory&,std::int16_t*)noexcept;
// Owned immutable mono lane. Loop position changes without resetting history.
// Initialize on the owner thread; subsequent reads have one exclusive producer.
class NativeAdpcmLoopDecoder {
    std::vector<std::uint8_t> encoded_;
    NativeAdpcmHistory history_;
    std::array<std::int16_t,28> block_samples_{};
    std::size_t block_=0,loop_block_=0,sample_=28;
    std::uint64_t frames_=0,wraps_=0;
    bool repeat_sample_known_=false;
    std::int16_t repeat_sample_=0;
public:
    bool initialize(std::vector<std::uint8_t>,std::uint32_t loop_begin_frames,std::string&);
    bool read(std::int16_t*,std::size_t)noexcept;
    std::uint64_t generated_frames()const noexcept{return frames_;}
    std::uint64_t decoded_wraps()const noexcept{return wraps_;}
    bool first_repeat_sample(std::int16_t& value)const noexcept{value=repeat_sample_;return repeat_sample_known_;}
    std::size_t total_frames()const noexcept{return encoded_.size()/16*28;}
};
// Asset decoding only. No emulated SPU, CPU, registers or game-time completion.
// One-shot playback ends after the first END-without-REPEAT block per channel;
// descriptor allocation padding after END is not played. Stereo ENDs must align.
// Integer, rounded predictor with saturated history is an explicit decode policy.
// Looping assets require a separately qualified loop/lifetime contract.
bool decode_ps_adpcm_one_shot(const std::vector<std::uint8_t>& raw,
    unsigned channels,unsigned sample_rate,std::size_t stereo_interleave,
    NativePcmAudio& out,std::string& error);
// Streamed (kind1) bank-4 data: the file's block flag bytes are not a playback contract (looping streams carry 2 on every
// block, one-shots 0 + final 1; 4744C rewrites them in the SPU ring), so only filter/shift are validated here.
bool decode_ps_adpcm_stream(const std::vector<std::uint8_t>& raw,
    unsigned channels,unsigned sample_rate,std::size_t stereo_interleave,
    NativePcmAudio& out,std::string& error);
}
