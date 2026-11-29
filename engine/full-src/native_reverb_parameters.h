#pragma once
#include <cstdint>
#include <cstddef>
namespace hp1native {
// Win10 XAudio2FX native reverb packed ABI, primary Microsoft xaudio2fx.h.
// Separate explicit diagnostic policy; not an original game/SPU room preset.
#pragma pack(push,1)
struct NativeReverbParameters {
    float wet_dry_mix=100;
    std::uint32_t reflections_delay=5;
    std::uint8_t reverb_delay=5,rear_delay=5,side_delay=5;
    std::uint8_t position_left=6,position_right=6,matrix_left=27,matrix_right=27;
    std::uint8_t early_diffusion=8,late_diffusion=8,low_eq_gain=8,low_eq_cutoff=4,high_eq_gain=8,high_eq_cutoff=4;
    float room_filter_frequency=5000,room_filter_main=0,room_filter_hf=0;
    float reflections_gain=0,reverb_gain=0,decay_time=1,density=100,room_size=100;
    std::int32_t disable_late_field=0;
};
#pragma pack(pop)
static_assert(sizeof(NativeReverbParameters)==57);
static_assert(offsetof(NativeReverbParameters,room_filter_frequency)==21);
static_assert(offsetof(NativeReverbParameters,disable_late_field)==53);
}
