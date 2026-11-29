#pragma once
#include "audio_sample_transfer.h"
namespace hp1native {
class AudioSdkSeedProfile {
    bool ready_=false;
    std::array<std::uint8_t,16> bytes_{};
    friend struct AudioSampleTransferAccess;
    friend bool prepare_audio_sdk_seed(const std::filesystem::path&,AudioSdkSeedProfile&,std::string&);
};
struct AudioSdkSeedReceipt {
    bool known=false,native_materialized=false,original_pio_executed=false;
    std::uint32_t source_coordinate=0x7597C,target=0x1000,bytes_copied=0,provenance_call=0x691C8;
    std::uint64_t sequence=0,backend_generation=0,tail_generation=0;
};
bool prepare_audio_sdk_seed(const std::filesystem::path&,AudioSdkSeedProfile&,std::string&);
// Materialize the source-qualified fresh SDK16-byte initial effect in newly
// owned native sample storage before any queued transfer is consumed. This is
// a native platform replacement, not execution of original PIO/FIFO timing.
// No source DMA event/control/counter is fabricated; all other bytes stay as-is.
bool materialize_native_audio_sdk_seed(const AudioSdkSeedProfile&,std::uint64_t,
    const OwnedAudioServiceTail&,OwnedAudioSampleBackend&,AudioSdkSeedReceipt&,std::string&);
}
