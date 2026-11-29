#pragma once
#include "audio_service_tail.h"
namespace hp1native {
class AudioStreamEnqueueProfile {
    bool ready_=false;
    friend struct AudioStreamEnqueueAccess;
    friend bool prepare_audio_stream_enqueue(const std::filesystem::path&,AudioStreamEnqueueProfile&,std::string&);
};
struct AudioStreamQueueSnapshot {
    bool known=false,pending_transfer=false,returned=false,return_value_known=false;
    std::uint64_t generation=0,last_sequence=0,tail_generation=0;
    std::uint32_t return_value=0,next_source_address=0,pending_node=0;
    // Actual5FDA8 argument followed by60AB8 source/rounded-length arguments.
    // These are coordinates, not dereferenced host pointers or data receipts.
    std::uint64_t pending_call_sequence=0;
    std::uint32_t pending_resume_address=0;
    std::uint32_t pending_spu_coordinate=0,pending_source_coordinate=0,pending_length=0;
    AudioEngineRegion engine,ring;
};
class OwnedAudioStreamQueue {
    friend class NativeAudioStartupContext;
    friend struct AudioResourceManagerAccess;
    AudioStreamQueueSnapshot state_;
    friend struct AudioStreamEnqueueAccess;
    friend struct AudioTransferContinuationAccess;
    friend struct AudioTransferCompletionAccess;
public:const AudioStreamQueueSnapshot& snapshot()const noexcept{return state_;}
};
struct AudioStreamQueueBinding {
    bool current_tail_binding_observed=false,exclusive_stable_regions_observed=false;
    std::uint64_t generation=0,tail_generation=0,sequence=0;
};
struct AudioStreamEnqueueInput {
    bool actual46E14_call_observed=false,current_service_identity_known=false;
    bool current_global_engine_binding_observed=false;
    std::uint64_t generation=0,sequence=0;
    std::uint32_t service_coordinate=0,service_identity=0;
    std::uint32_t source_coordinate=0,spu_coordinate=0,length=0;
};
bool prepare_audio_stream_enqueue(const std::filesystem::path&,AudioStreamEnqueueProfile&,std::string&);
bool bind_audio_stream_queue(const AudioStreamEnqueueProfile&,const AudioStreamQueueBinding&,
    const OwnedAudioServiceTail&,OwnedAudioStreamQueue&,std::string&);
// Actual46E14 caller stores/branches. Busy or deferred paths return their raw
// V0. Immediate path stops before executing5FDA8 and keeps the source's live
// critical counter and partial writes. A backend must perform both actual
// address/size transfer helpers before the source46ED4 continuation can resume.
// No successful transfer, sample contents, event, padding or completion invented.
bool enqueue_audio_stream(const AudioStreamEnqueueProfile&,const AudioStreamEnqueueInput&,
    OwnedAudioStreamQueue&,std::string&);
}
