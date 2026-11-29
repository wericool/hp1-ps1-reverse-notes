#pragma once
#include "audio_bank_load_prefix.h"
#include "audio_bank_group.h"
#include "audio_manager_queue.h"
namespace hp1native {
class AudioMenuBankProfile {
    FrontEndHeapProfile heap_;bool ready_=false;
    friend struct AudioBankLoadPrefixAccess;
    friend bool prepare_audio_menu_bank(const std::filesystem::path&,AudioMenuBankProfile&,std::string&);
};
struct AudioMenuBankEntryCall {
    bool current_file_bytes_observed=false,exclusive_heap_and_headers_observed=false;
    std::uint64_t generation=0,heap_generation=0,headers_generation=0,sequence=0;
};
struct AudioMenuMainOptionsContinuation {
    bool known=false;
    std::uint64_t source_sequence=0,owner_sequence=0;
    std::array<std::uint32_t,4> sources{};
    AudioEngineRegion before_engine,after_engine;
};
struct AudioMenuBankSnapshot {
    AudioMenuMainOptionsContinuation main_options;
    bool known=false,pending_upload=false,heap_rewound=false,loader_returned=false;
    std::uint64_t generation=0,heap_generation=0,headers_generation=0,last_sequence=0;
    std::uint32_t declared_allocation_bytes=0,available_payload_bytes=0,sample_coordinate=0,sample_bytes=0;
    std::uint32_t next_source_address=0,caller_after_upload=0,group_root=0;
    // Captured only at the genuine4D708 return, after upload/rewind/group.
    std::uint64_t return_audio_sequence=0,return_tail_generation=0;
    std::uint32_t completed_heap_frontier=0,completed_sample_frontier=0;
    AudioEngineRegion returned_engine,returned_ring,returned_header;
    AudioSampleBankLayout sample_layout;
    AudioEngineRegion chunk;std::vector<AudioBankMetadataWrite> writes;
};
class OwnedAudioMenuBank {
    AudioMenuBankSnapshot state_;
    OwnedFrontEndHeap return_heap_;
    std::shared_ptr<std::atomic_bool> sample_lifetime_;
    friend struct AudioBankLoadPrefixAccess;
    friend class NativeAudioStartupContext;
public:const AudioMenuBankSnapshot& snapshot()const noexcept{return state_;}
};
bool prepare_audio_menu_bank(const std::filesystem::path&,AudioMenuBankProfile&,std::string&);
// Original Main10088..100C8 selects FETHUND for modes2/6/11/13, FESOUND otherwise.
bool select_audio_menu_bank_file(const AudioMenuBankProfile&,std::uint32_t mode,std::string& filename,std::string& error);
// After immutable selected bank0 file bytes are supplied: original4D728 allocation,
// actual three4D748 flags/lengths and4CCA8 bank0 header, STOP before4A740.
// Original file I/O completion, sample upload, heap rewind and two-channel
// group creation are distinct pending continuations; none is fabricated here.
bool begin_audio_menu_bank(const AudioMenuBankProfile&,const AudioMenuBankEntryCall&,
    const std::vector<std::uint8_t>& file_bytes,OwnedFrontEndHeap&,OwnedAudioBankHeaders&,
    OwnedAudioMenuBank&,std::string&);
// Common menu recipe, then4CDD0 bank0 mapping. Root+8/unwritten fields retain
// current knownness; group/channel play through4CD3C is a separate boundary.
bool build_audio_menu_request(const AudioMenuBankProfile&,const OwnedAudioBankHeaders&,unsigned kind,
    const AudioSoundRequestCapture&,AudioSoundRequestCapture&,std::uint32_t& bank_count_return,
    std::vector<AudioBankMetadataWrite>&,std::string&);
bool begin_audio_menu_bank_upload(const AudioMenuBankProfile&,std::uint64_t generation,std::uint64_t sequence,
    const OwnedAudioServiceTail&,const OwnedAudioStreamingServices&,const OwnedFrontEndHeap&,
    const OwnedAudioBankHeaders&,OwnedAudioMenuBank&,OwnedAudioBankUploadEntry&,std::string&);
bool borrow_audio_menu_sample_source(const AudioMenuBankProfile&,std::uint64_t,std::uint64_t,
    const OwnedAudioMenuBank&,const OwnedAudioBankUploadEntry&,const OwnedAudioStreamQueue&,OwnedAudioSampleSource&,std::string&);
bool resume_and_mutate_audio_menu_table(const AudioTransferContinuationProfile&,std::uint64_t,
    const OwnedAudioSampleTransfer&,const OwnedAudioSampleBackend&,OwnedAudioStreamQueue&,OwnedAudioBankHeaders&,
    OwnedAudioMenuBank&,OwnedAudioBankUploadEntry&,OwnedAudioServiceTail&,OwnedAudioStreamingServices&,std::string&);
bool finish_audio_menu_postwait(const AudioTransferCompletionProfile&,std::uint64_t,OwnedAudioBankUploadEntry&,
    OwnedAudioMenuBank&,OwnedAudioStreamQueue&,OwnedAudioSampleBackend&,OwnedAudioTransferServices&,
    OwnedAudioServiceTail&,OwnedAudioStreamingServices&,std::string&);
bool rewind_completed_audio_menu_bank(const AudioMenuBankProfile&,std::uint64_t,const OwnedAudioBankUploadEntry&,
    const OwnedAudioStreamQueue&,const OwnedAudioSampleBackend&,OwnedFrontEndHeap&,OwnedAudioMenuBank&,std::string&);

// Explicit predecessor: the real menu return, never a rewritten4C634 receipt.
bool execute_audio_bank_load_prefix_after_menu_bytes(const AudioBankLoadPrefixProfile&,const AudioBankLoadPrefixCall&,
    const std::vector<std::uint8_t>&,const OwnedAudioMenuBank&,const OwnedAudioServiceTail&,
    const OwnedAudioStreamingServices&,OwnedFrontEndHeap&,OwnedAudioBankHeaders&,OwnedAudioBankLoadPrefix&,std::string&);
bool begin_audio_bank_upload_after_menu(const AudioBankLoadPrefixProfile&,std::uint64_t,std::uint64_t,
    const OwnedAudioMenuBank&,const OwnedAudioServiceTail&,const OwnedAudioStreamingServices&,
    const OwnedFrontEndHeap&,OwnedAudioBankHeaders&,OwnedAudioBankLoadPrefix&,OwnedAudioBankUploadEntry&,std::string&);
struct AudioMenuSoundReceipt {
    bool known=false,source_refused=false;
    std::uint64_t last_sequence=0;
    std::uint32_t member=0,channel=0xffffffffu,channel_selection_writes=0;
    std::int32_t raw_return=-1;
    AudioSoundParameterReceipt parameters;
    AudioSoundStartReceipt start;
    std::vector<AudioBankMetadataWrite> request_writes;
};
//4CD3C ->4B2BC ->4BEEC on the original shared group, through real478E4.
// Produces source commands only; physical allocation/key-on occurs in4A334.
bool enqueue_audio_menu_sound(const AudioResourceManagerProfile&,std::uint64_t,const OwnedAudioMenuBank&,
    const OwnedAudioBankHeaders&,const OwnedAudioBankUploadEntry&,const OwnedAudioServiceTail&,
    OwnedAudioStreamingServices&,OwnedAudioResourceManager&,AudioSoundRequestCapture&,AudioMenuSoundReceipt&,std::string&);

}
