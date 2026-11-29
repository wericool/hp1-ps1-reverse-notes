#pragma once
#include "audio_kind1_irq.h"
namespace hp1native {
// Closed NativeAudioStartupContext domain, not a universal owner/lease factory.
// Reconcile duplicated native views of the one canonical source engine after
// a genuine drained transfer. No original source write/event is fabricated.
bool synchronize_audio_irq_engine_views(std::uint64_t sequence,OwnedAudioKind1IRQ&,OwnedAudioKind1Prefix&,
    OwnedAudioKind1Voice&,OwnedAudioServiceTail&,OwnedAudioStreamingServices&,OwnedAudioSampleBackend&,std::string&);
struct AudioIRQClockEventResult {
    bool returned=false;
    std::uint32_t old_position=0,next_position=0,counter=0,address_argument=0,address_return=0,return_value=0;
    std::uint64_t sequence=0;
};
// Native source47D0C arithmetic/control kernel. Event provenance and dispatch
// belong to the real native registry; this leaf alone does not mint an event.
// Selected current native alignment/acknowledgement policy only.
// Independent pending sample-copy events are preserved, never acknowledged.
bool execute_audio_irq_clock_event(const AudioKind1IRQProfile&,std::uint64_t sequence,
    OwnedAudioKind1IRQ&,OwnedAudioKind1Prefix&,OwnedAudioKind1Voice&,
    OwnedAudioServiceTail&,OwnedAudioStreamingServices&,OwnedAudioSampleBackend&,
    AudioIRQClockEventResult&,std::string&);
}
