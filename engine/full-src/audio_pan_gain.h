#pragma once
#include <array>
#include <cstdint>
#include <filesystem>
#include <string>

namespace hp1native {
template<class T> struct AudioGainKnown { T value{}; bool known{}; };
struct AudioGainIdentity {
    std::uint64_t owner{}, audio_lifetime{}, voice_id{};
};
struct AudioGainHardware {
    bool presence_known{}, present{};
    std::uint64_t owner{}, allocation_id{}, allocation_generation{};
    AudioGainKnown<std::int16_t> left{}, right{};
    AudioGainKnown<std::uint32_t> dirty{};
};
struct AudioGainVoice {
    AudioGainIdentity identity{};
    std::uint64_t observation_generation{}, last_command_sequence{};
    AudioGainKnown<std::uint8_t> state{}, channel_count{}, volume{};
    AudioGainKnown<std::uint32_t> flags{}, scale_left{}, scale_right{}, pan_left{}, pan_right{};
    std::array<AudioGainHardware,2> channels{};
};
struct AudioGainEnvironment {
    std::uint64_t owner{}, audio_lifetime{}, observation_generation{};
    AudioGainKnown<std::uint32_t> manager_mode{}, manager_gain{}, engine_gain{}, engine_pan_mode{}, engine_slew_control{};
};
struct AudioGainCommand {
    AudioGainIdentity voice{};
    std::uint64_t observation_generation{}, sequence{};
    bool actual_ordered_dispatch{};
    std::uint16_t opcode{}; // 9 or 10, packet opaque halfword is not interpreted.
    std::uint32_t word4{}, word8{};
};
struct AudioGainPlan {
    AudioGainVoice next{};
    std::uint8_t hardware_calls{}, hardware_write_mask{};
    bool logical_pan_written{}, volume_written{}, flags_written{};
};
class AudioPanGainProfile {
public: bool ready() const noexcept { return ready_; }
private:
    bool ready_{};
    friend bool prepare_audio_pan_gain(const std::filesystem::path&,AudioPanGainProfile&,std::string&);
};
// Facts of qualified constructor stores, NOT substitutes for current observations.
struct AudioGainConstructorFacts {
    static constexpr std::uint32_t manager_gain=128, engine_gain=4096, engine_slew_control=0;
    static constexpr std::uint32_t voice_scale_left=128, voice_scale_right=128;
};
bool prepare_audio_pan_gain(const std::filesystem::path&,AudioPanGainProfile&,std::string&);
// Atomic candidate only. Caller publishes after validating the actual dispatch receipt.
// No allocation, registry stamping, PCM routing, queue consumption or platform calls.
bool plan_audio_pan_gain(const AudioPanGainProfile&,const AudioGainVoice&,
    const AudioGainEnvironment&,const AudioGainCommand&,AudioGainPlan&,std::string&);
}
