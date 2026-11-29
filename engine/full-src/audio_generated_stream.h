#pragma once
#include "audio_transfer_completion.h"
namespace hp1native {
class AudioGeneratedStreamProfile {
    AudioStreamEnqueueProfile queue_;
    AudioSampleTransferProfile transfer_;
    AudioTransferContinuationProfile continuation_;
    AudioTransferCompletionProfile completion_;
    bool ready_=false;
    friend struct AudioGeneratedStreamAccess;
    friend bool prepare_audio_generated_stream(const std::filesystem::path&,AudioGeneratedStreamProfile&,std::string&);
};
struct AudioGeneratedBlockReceipt {
    std::uint32_t index=0,source_call=0,target=0,length=64,wait_call=0,wait_return=0;
    std::uint64_t queue_sequence=0,event_identity=0;
    std::vector<std::uint8_t> bytes;
};
struct AudioGeneratedStreamSnapshot {
    bool known=false,waiting=false,returned=false;
    std::uint64_t generation=0,last_sequence=0,queue_generation=0,backend_generation=0,services_generation=0;
    std::uint32_t engine_coordinate=0,ring_coordinate=0,base=0,extent=2048,submitted_blocks=0,completed_blocks=0;
    std::uint32_t next_source_address=0,return_value=0;
    std::uint64_t pending_call_sequence=0;
    std::vector<AudioGeneratedBlockReceipt> receipts;
};
class OwnedAudioGeneratedStream {
    AudioGeneratedStreamSnapshot state_;
    OwnedAudioSampleSource source_;
    std::uint64_t identity_=0;
    friend struct AudioGeneratedStreamAccess;
    friend struct AudioKind1PrefixAccess;
public:
    const AudioGeneratedStreamSnapshot& snapshot()const noexcept{return state_;}
    const AudioSampleSourceSnapshot& source_snapshot()const noexcept{return source_.snapshot();}
};
struct AudioGeneratedStreamCall {
    bool actual4A02C_entry_observed=false,current4A1C0_caller_observed=false;
    bool current_global_engine_observed=false,exclusive_source_queue_backend_observed=false;
    std::uint64_t generation=0,sequence=0;
    std::uint32_t base=0,extent=0,stack_buffer_coordinate=0;
};
bool prepare_audio_generated_stream(const std::filesystem::path&,AudioGeneratedStreamProfile&,std::string&);
// Selected real2048-byte caller. Produces64 bytes and submits first actual
// 46E14 call; source memory remains live and immutable while waiting.
bool begin_audio_generated_stream(const AudioGeneratedStreamProfile&,const AudioGeneratedStreamCall&,
    OwnedAudioStreamQueue&,const OwnedAudioSampleBackend&,const OwnedAudioTransferServices&,
    OwnedAudioGeneratedStream&,std::string&);
// One real native copied-byte transfer/event, early callback, caller return,
// actual46D08 wait pump and46DE0 head/tail test. On successful wait mutates
// the live stack pattern and submits the next64-byte block, or returns1.
// Uses the existing serialized writable-control backend policy, no hardware
// timing or audible output claim. No spin/no fake completion/no padding.
// Modern unsupported-domain failures publish none of this step's mutations.
bool advance_audio_generated_stream(const AudioGeneratedStreamProfile&,std::uint64_t sequence,
    OwnedAudioStreamQueue&,OwnedAudioSampleBackend&,OwnedAudioTransferServices&,
    OwnedAudioGeneratedStream&,std::string&);
}
