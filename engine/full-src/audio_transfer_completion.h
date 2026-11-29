#pragma once
#include "audio_transfer_continuation.h"
namespace hp1native {
class AudioTransferCompletionProfile {
    bool ready_=false;
    friend struct AudioTransferCompletionAccess;
    friend bool prepare_audio_transfer_completion(const std::filesystem::path&,AudioTransferCompletionProfile&,std::string&);
};
// Explicit current externally observed service preimages. This capture does
// not prove that the whole disc/resource constructor ran or invent unknowns.
struct AudioTransferServiceCapture {bool current_observed=false;AudioEngineRegion region;};
struct AudioTransferServicesSnapshot {
    bool known=false;std::uint64_t generation=0,last_sequence=0;
    std::vector<AudioEngineRegion> regions;
};
class OwnedAudioTransferServices {
    AudioTransferServicesSnapshot state_;
    friend struct AudioTransferCompletionAccess;
public:const AudioTransferServicesSnapshot& snapshot()const noexcept{return state_;}
};
struct AudioTransferCompletionCall {
    bool current_queue_and_backend_observed=false,current_global_engine_observed=false;
    bool exclusive_services_observed=false;
    std::uint64_t queue_generation=0,backend_generation=0,services_generation=0,sequence=0;
};
struct AudioTransferCompletionResult {
    bool returned=false,deferred=false,started_next=false,sdk_delay_selected=false;
    std::uint32_t return_value=0,next_source_address=0,selected_node=0;
};
bool prepare_audio_transfer_completion(const std::filesystem::path&,AudioTransferCompletionProfile&,std::string&);
bool capture_audio_transfer_services(const AudioTransferCompletionProfile&,std::uint64_t generation,std::uint64_t sequence,
    const std::vector<AudioTransferServiceCapture>&,OwnedAudioTransferServices&,std::string&);
// Native copied-byte event -> selected69478 writable-control clear -> current
// callback46EF8. Other callbacks/NULL diagnostic are explicit unsupported
// domains, never fabricated completion. Actual SDK IRQ hardware is separate.
bool deliver_audio_transfer_completion(const AudioTransferCompletionProfile&,const AudioTransferCompletionCall&,
    OwnedAudioSampleBackend&,OwnedAudioStreamQueue&,OwnedAudioTransferServices&,AudioTransferCompletionResult&,std::string&);
// Complete46D08 selected pump to return or actual5FDA8 boundary, including
// source46CA0 scan and matchingservice20/34 accounting. One event per call.
bool pump_audio_transfer_completion(const AudioTransferCompletionProfile&,const AudioTransferCompletionCall&,
    OwnedAudioSampleBackend&,OwnedAudioStreamQueue&,OwnedAudioTransferServices&,AudioTransferCompletionResult&,std::string&);
}
