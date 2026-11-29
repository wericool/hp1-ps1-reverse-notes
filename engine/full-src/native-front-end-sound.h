#pragma once
#include <cstdint>
namespace hp1native {
// ASL opcode 0xD0 request on audio manager 0 (front-end manager); native policy, see native-actor-sound-start99.h.
struct NativeFrontEndSoundRequest {
    std::uint64_t quantum_sequence=0;
    std::uint32_t runtime=0,slot=0;
    std::uint32_t manager=0,bank=0;
    std::int32_t raw_id=0;
    std::uint32_t volume=0;std::int32_t pitch_word=0;
    // Windows policy group: the latest matching start is its current desired
    // single-channel state. E1 updates volume/revision without a new start.
    // A PCM consumer must apply that change without restarting the sample.
    std::uint64_t volume_revision=0;
    // r607 item 100: E5 (0x385DC command 4) replaces the pitch word of the playing channel; applied without a restart.
    std::uint64_t pitch_revision=0;
    // Item 82: the one-shot's native voice reported its actual natural end (the 49778 / 48450 analogue: the channel is no longer
    // active, so 0x121 answers -1 and the next actor pass stores B8 = 0 as 3684C does).
    bool completed=false;
    // Same-world native restart of a source-owned group. The backend request
    // retains that group so later channel-0 updates use the same native voice.
    bool source_group_known=false;
    std::uint32_t source_group=0;
};
}
