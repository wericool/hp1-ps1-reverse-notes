#pragma once
#include "audio_sample_transfer.h"
namespace hp1native {
class AudioTransferContinuationProfile {
    bool ready_=false;
    friend struct AudioTransferContinuationAccess;
    friend bool prepare_audio_transfer_continuation(const std::filesystem::path&,AudioTransferContinuationProfile&,std::string&);
};
struct AudioTransferContinuationCall {
    bool current_transfer_and_queue_observed=false,exclusive_queue_observed=false;
    std::uint64_t queue_generation=0,transfer_generation=0,backend_generation=0,sequence=0;
};
bool prepare_audio_transfer_continuation(const std::filesystem::path&,AudioTransferContinuationProfile&,std::string&);
// After OWNED helpers returned:46ED4 decrements engine30/returns wrapped result;
// callback46FCC publishes head/returns0; pump46DC8 publishes head/returns size.
// No new completion event, callback dispatch or head scan is fabricated.
bool resume_audio_transfer_caller(const AudioTransferContinuationProfile&,
    const AudioTransferContinuationCall&,const OwnedAudioSampleTransfer&,
    const OwnedAudioSampleBackend&,OwnedAudioStreamQueue&,std::string&);
}
