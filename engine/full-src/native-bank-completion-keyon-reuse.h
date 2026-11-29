#pragma once
#include "native_audio_startup.h"
namespace hp1native {
// Original487AC/48450 can retire a completed bank member before a later
//47F28/480C4 reuses its physical slot in the same callback. A new KEYON
// requires both the exact source detach and the old native EOF/release.
inline bool source_completed_bank_keyon_reuse(const NativeSourceAudioOutputVoice& voice,
    const std::vector<AudioBankCompletionEvent>& events,std::uint32_t keyon,std::uint32_t keyoff){
    const auto& prior=voice.prepared;
    if(voice.clock||voice.stream||!prior.source_keyon_consumed||prior.physical_index>=24)return false;
    const auto mask=1u<<prior.physical_index;if(!(keyon&mask)||(keyoff&mask))return false;
    const auto& native=prior.native;const auto& processing=prior.processing;
    const bool eof=!native.looping&&native.state==NativeAudioState::Finished&&native.stream_ended&&native.buffer_consumed;
    const bool released=voice.source_keyoff_consumed&&processing.release_requested;
    if((!eof&&!released)||processing.envelope_phase!=NativeEnvelopePhase::Finished||processing.envelope_level)return false;
    unsigned matches=0;
    for(const auto& event:events)if(event.physical==prior.physical_coordinate){
        if(!event.detached||event.logical!=voice.logical_member||event.previous_envelope||event.requeued||event.flag_skipped)return false;
        ++matches;
    }
    return matches==1;
}
}
