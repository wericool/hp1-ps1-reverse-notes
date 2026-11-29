#pragma once
#include "audio_bank_headers.h"
#include "audio_bank_data.h"
#include "audio_resource_manager.h"
#include "audio_transfer_completion.h"
namespace hp1native {
class AudioBankLoadPrefixProfile {
    FrontEndHeapProfile heap_;
    bool ready_=false;
    friend struct AudioBankLoadPrefixAccess;
    friend bool prepare_audio_bank_load_prefix(const std::filesystem::path&,AudioBankLoadPrefixProfile&,std::string&);
};
struct AudioBankLoadPrefixCall {
    bool actual17F30_entry_observed=false,current_selected_archive_read_observed=false;
    bool current_engine_binding_observed=false,exclusive_heap_and_headers_observed=false;
    std::uint64_t generation=0,heap_generation=0,headers_generation=0,engine_generation=0,sequence=0;
    std::uint32_t engine_coordinate=0;
};
struct AudioBankMetadataWrite {std::uint32_t source_address=0,coordinate=0,value=0;std::uint8_t width=4;};
struct AudioBankLoadPrefixSnapshot {
    bool known=false,pending_upload=false,heap_rewind_performed=false;
    std::uint64_t generation=0,heap_generation=0,headers_generation=0,last_sequence=0;
    std::uint32_t next_source_address=0,pending_caller_address=0;
    std::uint64_t completed_caller_generation=0,completed_menu_generation=0;
    std::uint32_t completed_caller_frontier=0;
    std::uint32_t pending_index=0,pending_count=0,pending_table_coordinate=0;
    std::uint32_t pending_sample_coordinate=0,pending_length=0;
    std::uint32_t auxiliary_coordinate=0,directory_coordinate=0;
    bool auxiliary_coordinate_known=false,directory_coordinate_known=false;
    // Only the actually read declared XSPS bytes are known. Rounded suffix
    // has no backing here; future byte transport must qualify it separately.
    AudioEngineRegion chunk;
    AudioBankLayout original_layout;
    std::vector<AudioBankMetadataWrite> writes;
};
class OwnedAudioBankLoadPrefix {
    friend class NativeAudioStartupContext;
    AudioBankLoadPrefixSnapshot state_;
    std::shared_ptr<std::atomic_bool> sample_lifetime_;
    friend struct AudioBankLoadPrefixAccess;
public:const AudioBankLoadPrefixSnapshot& snapshot()const noexcept{return state_;}
};
bool prepare_audio_bank_load_prefix(const std::filesystem::path&,AudioBankLoadPrefixProfile&,std::string&);
// Selected map adapter actually reads the WAD file, allocates107D4 declared
// XSPS size, copies declared bytes and executes4C97C/4CC7C metadata effects.
// Stops BEFORE actual4CCA8 if needed. Native file selection/read is explicit
// modern adapter policy; original10CDC archive-cursor history is not proven.
// Private headers from the factory and private fresh engine identity required.
// Unknown source padding never fabricated. Atomic native refusal is policy,
// not original rollback. No upload/header sample mutation or voice admission.
bool execute_audio_bank_load_prefix(const AudioBankLoadPrefixProfile&,const AudioBankLoadPrefixCall&,
    const std::filesystem::path& wad,const OwnedAudioEngineBootstrap&,OwnedFrontEndHeap&,
    OwnedAudioBankHeaders&,OwnedAudioBankLoadPrefix&,std::string&);
// Current private completed4C560..638 caller, not the historical bootstrap image.
// Selected WAD/read binding still requires explicit external observation.
bool execute_audio_bank_load_prefix_after_caller(const AudioBankLoadPrefixProfile&,const AudioBankLoadPrefixCall&,
    const std::filesystem::path& wad,const OwnedAudioCallerReturn&,const OwnedAudioServiceTail&,
    const OwnedAudioStreamingServices&,OwnedFrontEndHeap&,OwnedAudioBankHeaders&,OwnedAudioBankLoadPrefix&,std::string&);
// Same original metadata kernel/current caller, using immutable selected-WAD
// bytes supplied by its native owner. No IO/heap/header success is synthesized.
// The current owner still binds source entry/engine/exclusivity; stops before
// sample upload. The full host WAD layout adapter remains modern policy.
bool execute_audio_bank_load_prefix_after_caller_bytes(const AudioBankLoadPrefixProfile&,const AudioBankLoadPrefixCall&,
    const std::vector<std::uint8_t>& wad,const OwnedAudioCallerReturn&,const OwnedAudioServiceTail&,
    const OwnedAudioStreamingServices&,OwnedFrontEndHeap&,OwnedAudioBankHeaders&,OwnedAudioBankLoadPrefix&,std::string&);
struct AudioBankUploadEntrySnapshot {
    bool known=false,waiting_for_first_pump=false,first_wait_finished=false,sample_reserved=false,enqueue_started=false,arena_exhausted=false,transfer_caller_returned=false,table_mutated=false,postwait_finished=false,event_delivered=false;
    std::uint64_t generation=0,prefix_generation=0,headers_generation=0,heap_generation=0,last_sequence=0;
    std::uint32_t index=0,count=0,header_coordinate=0,table_coordinate=0,source_coordinate=0,length=0;
    std::uint32_t next_source_address=0,pending_loader_return=0;
    AudioEngineRegion engine,ring;
    std::uint64_t tail_generation=0;
    std::uint32_t pump_return_value=0,wait_return_value=0,sample_target=0,rounded_length=0;
    std::uint64_t arena_generation=0;
    std::uint32_t expected_sample_frontier=0;
    std::uint32_t postwait_return=0,callee_return=0,wrapper_return=0;
    std::vector<AudioBankMetadataWrite> writes;
};
class OwnedAudioBankUploadEntry {
    AudioBankUploadEntrySnapshot state_;
    std::shared_ptr<std::atomic_bool> sample_lifetime_;
    friend struct AudioBankLoadPrefixAccess;
public: const AudioBankUploadEntrySnapshot& snapshot()const noexcept{return state_;}
    bool currently_valid()const noexcept{return state_.known&&sample_lifetime_&&sample_lifetime_->load(std::memory_order_acquire);}
};
// Actual4CCA8 wrapper count/table stores -> selector0/nonNULLengine branch.
// Stops4A7A8 before the first46DE0 pump/wait. No successful upload is minted.
bool begin_audio_bank_upload(const AudioBankLoadPrefixProfile&,std::uint64_t generation,std::uint64_t sequence,
    const OwnedAudioCallerReturn&,const OwnedAudioServiceTail&,const OwnedAudioStreamingServices&,
    const OwnedFrontEndHeap&,OwnedAudioBankHeaders&,OwnedAudioBankLoadPrefix&,OwnedAudioBankUploadEntry&,std::string&);
// Selected current private idle-transport domain: actually pump46D08 via
// reviewed native completion helper, then exact46DE0 head/tail comparison.
// Pending events/transfer frames need separate delivery/resume and refuse here.
bool advance_audio_bank_first_wait(const AudioTransferCompletionProfile&,std::uint64_t sequence,
    OwnedAudioBankUploadEntry&,OwnedAudioServiceTail&,OwnedAudioStreamingServices&,
    OwnedAudioStreamQueue&,OwnedAudioSampleBackend&,OwnedAudioTransferServices&,std::string&);
// First actual selected-map bank: genuine prewait ->46B88 reservation and
//46E14 enqueue. Stops at actual5FDA8 byte helper for immediate transfer.
bool reserve_and_enqueue_first_audio_bank(const AudioAddressArenaProfile&,const AudioStreamEnqueueProfile&,
    std::uint64_t sequence,OwnedAudioBankUploadEntry&,OwnedAudioAddressArena&,OwnedAudioStreamQueue&,
    OwnedAudioServiceTail&,OwnedAudioStreamingServices&,std::string&);
// Borrow current actually-read chunk bytes for the genuine pending bank helper.
// Rounded suffix outside the declared read remains unknown, never FINU/zero.
bool borrow_audio_bank_sample_source(const AudioBankLoadPrefixProfile&,std::uint64_t generation,std::uint64_t sequence,
    const OwnedAudioBankLoadPrefix&,const OwnedAudioBankUploadEntry&,const OwnedAudioStreamQueue&,OwnedAudioSampleSource&,std::string&);
// Actual46ED4 caller return followed by4A7EC..4A8C4 table/header effects,
// BEFORE actual copied-byte event delivery/postwait. No fakeDone ordering.
bool resume_and_mutate_audio_bank_table(const AudioTransferContinuationProfile&,std::uint64_t sequence,
    const OwnedAudioSampleTransfer&,const OwnedAudioSampleBackend&,OwnedAudioStreamQueue&,
    OwnedAudioBankHeaders&,OwnedAudioBankLoadPrefix&,OwnedAudioBankUploadEntry&,
    OwnedAudioServiceTail&,OwnedAudioStreamingServices&,std::string&);
// Deliver the genuine copied event at the selected serialized postwait point,
// then actual46D08 pump +46DE0 condition. Normal single-bank path returns
// header pointer from4A740 and raw0 from4CCA8. No hardware timing claim.
bool finish_audio_bank_postwait(const AudioTransferCompletionProfile&,std::uint64_t sequence,
    OwnedAudioBankUploadEntry&,OwnedAudioBankLoadPrefix&,OwnedAudioStreamQueue&,
    OwnedAudioSampleBackend&,OwnedAudioTransferServices&,OwnedAudioServiceTail&,OwnedAudioStreamingServices&,std::string&);
// Actual parent18058..1809C: genuine first-bank return -> optionalsecond
// wrapper entry, preserving current arena/queue. No duplicate cold initialize.
bool begin_second_audio_bank(const AudioBankLoadPrefixProfile&,std::uint64_t generation,std::uint64_t sequence,
    const OwnedAudioBankUploadEntry& first,const OwnedAudioServiceTail&,const OwnedAudioStreamingServices&,
    const OwnedAudioAddressArena&,const OwnedFrontEndHeap&,OwnedAudioBankHeaders&,OwnedAudioBankLoadPrefix&,
    OwnedAudioBankUploadEntry& second,std::string&);
// After ALL requested banks really returned, actual180A0->1082C(savedS5).
// Invalidates every sample borrow and retains only metadata/table prefix.
bool rewind_completed_audio_bank_loader(const AudioBankLoadPrefixProfile&,std::uint64_t sequence,
    const OwnedAudioBankUploadEntry& last, const OwnedAudioStreamQueue&,const OwnedAudioSampleBackend&,
    OwnedFrontEndHeap&,OwnedAudioBankLoadPrefix&,const std::vector<OwnedAudioSampleSource*>&,std::string&);
}
