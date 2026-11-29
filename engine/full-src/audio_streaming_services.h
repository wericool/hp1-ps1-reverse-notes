#pragma once
#include "audio_service_tail.h"
#include "audio_bank_headers.h"
namespace hp1native {
class AudioStreamingServicesProfile {
    FrontEndHeapProfile heap_;
    AudioAddressArenaProfile arena_;
    bool ready_=false;
    friend struct AudioStreamingServicesAccess;
    friend bool prepare_audio_streaming_services(const std::filesystem::path&,AudioStreamingServicesProfile&,std::string&);
};
struct AudioStreamingServicesCall {
    bool actual4A4A0_entry_observed=false,current_global_engine_binding_observed=false;
    bool exclusive_current_heap_arena_engine_observed=false;
    // 0 denotes an externally observed leaf call; the selected4A6DC caller
    // requires its actual shipped count2 and outer4C580 caller observation.
    std::uint32_t caller_address=0,outer_caller_address=0,count=0;
    std::uint64_t generation=0,tail_generation=0,heap_generation=0,arena_generation=0,sequence=0;
};
struct AudioStreamingServiceWrite {std::uint32_t source_address=0,coordinate=0,value=0;};
struct AudioStreamingServicesSnapshot {
    bool known=false,returned=false,source_allocation_failed=false,caller_resumed=false,headers_factory_executed=false;
    std::uint64_t generation=0,tail_generation=0,heap_generation=0,arena_generation=0,last_sequence=0;
    std::uint32_t count=0,completed_services=0,source_loop_index=0,return_value=0;
    std::uint32_t next_source_address=0,caller_address=0,outer_caller_address=0;
    AudioEngineRegion engine,records;
    // Allocated source memory is genuinely owned but UNINITIALIZED; zero
    // vector storage with known mask0 must never become a ready sample source.
    std::vector<AudioEngineRegion> buffers;
    // Current owners of the SEPARATE4C618/4C630 allocations. The caller-return
    // snapshot remains a historical factory receipt. These are not extra pool
    // entries and never change engine94/count or the contiguous records span.
    std::uint64_t room_transfer_generation=0,room_heap_generation=0,room_factory_sequence=0;
    AudioEngineRegion room_record,room_buffer;
    std::vector<AudioStreamingServiceWrite> writes;
};
inline bool audio_room_transfer_owned(const AudioStreamingServicesSnapshot& s)noexcept{
    return s.known&&s.returned&&s.room_transfer_generation&&s.room_factory_sequence&&
        s.room_factory_sequence<=s.last_sequence&&s.room_heap_generation==s.heap_generation;
}
inline bool audio_streaming_service_owned(const AudioStreamingServicesSnapshot& s,std::uint32_t coordinate)noexcept{
    const bool pooled=coordinate>=s.records.coordinate&&(coordinate-s.records.coordinate)%104==0&&
        std::uint64_t(coordinate-s.records.coordinate)+104<=s.records.bytes.size();
    return pooled||(audio_room_transfer_owned(s)&&coordinate&&coordinate==s.room_record.coordinate&&
        s.room_record.bytes.size()==104&&s.room_record.known.size()==104);
}
template<class Snapshot,class Visitor>
inline void visit_audio_streaming_buffers(Snapshot& s,Visitor visit){
    for(auto& buffer:s.buffers)visit(buffer);
    if(audio_room_transfer_owned(s)&&!s.room_buffer.bytes.empty())visit(s.room_buffer);
}
class OwnedAudioStreamingServices {
    friend class NativeAudioStartupContext;
    AudioStreamingServicesSnapshot state_;
    friend struct AudioStreamingServicesAccess;
    friend struct AudioResourceManagerAccess;
    friend struct AudioBankLoadPrefixAccess;
    friend struct AudioKind1PrefixAccess;
    friend struct AudioKind1VoiceAccess;
    friend struct AudioKind1IRQAccess;
public:const AudioStreamingServicesSnapshot& snapshot()const noexcept{return state_;}
};
bool prepare_audio_streaming_services(const std::filesystem::path&,AudioStreamingServicesProfile&,std::string&);
// Whole4A4A0, private current tail-engine mutation and actual heap/arena
// calls. Preserves normal source allocator failure partial effects; unknown
// or unsupported native RAM/count<=64 domains refuse atomically as policy.
// Source buffers are not filled; no disc callback, byte upload or voices.
bool execute_audio_streaming_services(const AudioStreamingServicesProfile&,const AudioStreamingServicesCall&,
    OwnedAudioServiceTail&,OwnedFrontEndHeap&,OwnedAudioAddressArena&,OwnedAudioStreamingServices&,std::string&);
// Private successful selected caller receipt -> actual4A6E4..4A700 stores
// AC=60,A8=0 and raw return60 to4C588. No public observation can mint this
// continuation without the private whole helper execution above.
bool resume_audio_engine_after_streaming_services(const AudioStreamingServicesProfile&,std::uint64_t sequence,
    OwnedAudioServiceTail&,const OwnedFrontEndHeap&,const OwnedAudioAddressArena&,OwnedAudioStreamingServices&,std::string&);
// Private resumed4C588 continuation -> real five-header factory; current heap
// includes actual service allocations. Does not mint caller readiness from
// public Booleans or reset either allocation frontier.
bool execute_audio_bank_headers_after_engine(const AudioBankHeadersProfile&,std::uint64_t headers_generation,
    std::uint64_t sequence,const OwnedAudioServiceTail&,OwnedFrontEndHeap&,OwnedAudioStreamingServices&,
    OwnedAudioBankHeaders&,std::string&);
}
