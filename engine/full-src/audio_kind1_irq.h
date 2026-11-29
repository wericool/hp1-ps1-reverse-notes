#pragma once
#include "audio_kind1_voice.h"
namespace hp1native {
class AudioKind1IRQProfile {
    bool ready_=false;
    friend struct AudioKind1IRQAccess;
    friend bool prepare_audio_kind1_irq(const std::filesystem::path&,AudioKind1IRQProfile&,std::string&);
};
// Current platform/SDK captures, not shipped-table-as-current inference.
// Callback75978 is distinct from the owned DMA callback75974/46EF8.
struct AudioIRQDriverCapture {
    bool exclusive_current_observed=false,callback_known=false;
    bool current_driver_binding_observed=false,irq9_callback_known=false,active_known=false;
    bool mask_binding_known=false,mask_known=false,cached_mask_known=false;
    std::uint32_t callback=0,driver_coordinate=0,driver_target=0,irq9_callback=0,mask_coordinate=0;
    std::uint16_t active=0,mask=0,cached_mask=0;
};
struct AudioKind1IRQCall {
    std::uint64_t generation=0,sequence=0;
    AudioIRQDriverCapture current;
};
struct AudioKind1IRQWrite {
    std::uint32_t pc=0,coordinate=0,value=0;
    std::uint8_t width=4;
    // Source register offsets are typed controls, never guest MMIO execution.
    bool control=false;
};
struct AudioKind1IRQSnapshot {
    bool known=false,returned=false,execution_stopped=false,driver_registration_executed=false;
    bool immediate_control_ack_policy=false;
    std::uint64_t generation=0,last_sequence=0,prefix_generation=0,voice_generation=0,backend_generation=0;
    std::uint32_t next_source_address=0,return_value=0,address_argument=0,address_return=0,callback_return=0,control_return=0;
    AudioIRQDriverCapture current;
    AudioTailBackendState controls;
    AudioEngineRegion engine;
    std::vector<AudioKind1IRQWrite> writes;
};
class OwnedAudioKind1IRQ {
    friend class NativeAudioStartupContext;
    AudioKind1IRQSnapshot state_;
    friend struct AudioKind1IRQAccess;
    friend struct AudioResourceManagerAccess;
public:const AudioKind1IRQSnapshot& snapshot()const noexcept{return state_;}
};
bool prepare_audio_kind1_irq(const std::filesystem::path&,AudioKind1IRQProfile&,std::string&);
// Private4A258 -> actual60C68/6987C/currentIRQ9callback registration,
// native writable-control acknowledgment60388(3), engine initializedflag,
// auxC/manager4 and real kind1 return1 to4AEA0. No constructor continuation
// or callback event delivery is invented. Original unit0 BREAK is recorded;
// hardware timeout/diagnostic and alternate driver targets are unsupported.
bool execute_audio_kind1_irq(const AudioKind1IRQProfile&,const AudioKind1IRQCall&,
    OwnedAudioKind1Voice&,OwnedAudioKind1Prefix&,OwnedAudioServiceTail&,
    OwnedAudioStreamingServices&,OwnedAudioSampleBackend&,OwnedAudioKind1IRQ&,std::string&);
}
