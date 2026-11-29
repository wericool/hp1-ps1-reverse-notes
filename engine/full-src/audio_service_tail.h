#pragma once
#include "audio_service_records.h"
#include "audio_address_arena.h"
namespace hp1native {
// Native state of the relevant audio controls, never a guest MMIO executor.
// A real audio renderer/transfer adapter must consume this state separately.
struct AudioTailBackendState {
    std::uint32_t shift=0,sdk_list_coordinate=0,reverb_enabled=0,reverb_gate=0;
    std::uint32_t workspace=0,mode=0,delay=0,feedback=0,callback=0;
    bool shift_known=false,list_binding_known=false,enabled_known=false,gate_known=false;
    bool workspace_known=false,mode_known=false,delay_known=false,feedback_known=false,callback_known=false;
    std::uint16_t volume_left=0,volume_right=0;
    bool volumes_known=false;
    // Current halfword controls relative to SDK register base7593C, not RAM.
    std::array<std::uint16_t,256> registers{};
    std::array<std::uint8_t,256> register_known{};
    // Ordered current SDK allocator entries for69A30. Bounded capture ends at
    // the supplied extent; absent terminator refuses if traversal reaches it.
    std::vector<std::array<std::uint32_t,2>> sdk_entries;
    std::vector<std::array<std::uint8_t,2>> sdk_entry_known;
};
// source_address identifies the recovered callee, not the individual SH PC.
struct AudioServiceTailWrite {std::uint32_t source_address=0,register_offset=0;std::uint16_t value=0;};
class AudioServiceTailProfile {
    FrontEndHeapProfile heap_;
    std::uint32_t workspace1_=0;
    std::array<std::uint16_t,32> preset1_{};
    std::array<std::uint32_t,10> reserve_{};
    bool ready_=false;
    friend struct AudioServiceTailAccess;
    friend bool prepare_audio_service_tail(const std::filesystem::path&,AudioServiceTailProfile&,std::string&);
};
struct AudioServiceTailInput {
    bool current_prefix_observed=false,exclusive_stable_backend_observed=false;
    bool current_tables_match_shipped_observed=false,current_arena_binding_observed=false;
    std::uint64_t generation=0,prefix_generation=0,heap_generation=0,arena_generation=0,sequence=0;
    AudioTailBackendState backend;
};
struct AudioServiceTailSnapshot {
    bool known=false,returned=false;
    std::uint64_t generation=0,last_sequence=0,prefix_generation=0;
    // JR returns to the caller's actual RA, which this capture does not own.
    // next_source_address remains0 on return; last_completed records JR delay.
    std::uint32_t next_source_address=0,last_completed_source_address=0,return_value=0,reserve_return_value=0;
    std::uint32_t enable_return_value=0,preset_return_value=0;
    AudioEngineRegion engine,ring;
    AudioTailBackendState backend;
    std::vector<AudioServiceTailWrite> register_writes;
};
class OwnedAudioServiceTail {
    friend class NativeAudioStartupContext;
    AudioServiceTailSnapshot state_;
    friend struct AudioStreamingServicesAccess;
    friend struct AudioResourceManagerAccess;
    friend struct AudioBankLoadPrefixAccess;
    friend struct AudioKind1PrefixAccess;
    friend struct AudioKind1VoiceAccess;
    friend struct AudioKind1IRQAccess;
    friend struct AudioServiceTailAccess;
public:const AudioServiceTailSnapshot& snapshot()const noexcept{return state_;}
};
bool prepare_audio_service_tail(const std::filesystem::path&,AudioServiceTailProfile&,std::string&);
// Complete47B64..47C58 after a normal source-qualified24record prefix.
// Native current backend/control/list/table captures are explicit; real query
// failure preserves prior preset caches and caller continues. Atomic refusal
// for unknown required inputs/storage/order is modern policy. Ring payload is
// sparse, and callback registration does not deliver events/play audio.
bool execute_audio_service_tail(const AudioServiceTailProfile&,const AudioServiceTailInput&,
    const OwnedAudioServiceRecords&,OwnedFrontEndHeap&,OwnedAudioAddressArena&,
    OwnedAudioServiceTail&,std::string&);
}
