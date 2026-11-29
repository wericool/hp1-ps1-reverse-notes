#pragma once
#include "audio_resource_manager.h"
namespace hp1native {
struct AudioBankGroupSnapshot {
    bool known=false,allocated=false,partial_failure=false,sample_bound=false;
    std::uint64_t generation=0,manager_generation=0,last_sequence=0;
    std::uint32_t bank=0,sample_index=0,descriptor_coordinate=0,logical_frequency_raw=0,binding_return_value=0,binding_return_instruction=0;
    std::uint32_t selected_member_coordinate=0;
    std::uint32_t requested_channels=0,completed_channels=0,root_coordinate=0,return_value=0,source_return_instruction=0;
    // Read-only capability for a real queued/physical kind0 member after4B158
    // cleared its root. This is NOT an allocated/live group or a new root.
    bool detached_member=false;
};
class OwnedAudioBankGroup {
    AudioBankGroupSnapshot state_;
    friend struct AudioResourceManagerAccess;
public: const AudioBankGroupSnapshot& snapshot()const noexcept{return state_;}
};
// Exact4B1A8 logical-list allocation with preserved partial consumption.
// Current typed native engine availability replaces global78798 admission;
// no physical voice/key-on, descriptor binding, priority0 or new heap allocation.
bool allocate_audio_bank_group(const AudioResourceManagerProfile&,std::uint64_t generation,std::uint64_t sequence,
    unsigned channels,const OwnedAudioServiceTail&,OwnedAudioResourceManager&,OwnedAudioBankGroup&,std::string&);
// Same4B1A8 list/field algorithm, qualified third kind1 manager78880/capacity16.
// Logical reservation only; no descriptor, commands, physical claim or backend work.
bool allocate_audio_scene_group(const AudioResourceManagerProfile&,std::uint64_t generation,std::uint64_t sequence,
    unsigned channels,const OwnedAudioServiceTail&,OwnedAudioResourceManager&,OwnedAudioBankGroup&,std::string&,unsigned manager_index=2);
struct AudioGroupChannelSelection {bool known=false,grew=false;std::uint32_t raw_return=0;};
// Source4B2BC: locate an unreserved group member or grow it from SAME free list.
// Query itself does not set reservation flag8 or enqueue/start any sound.
bool select_audio_group_channel(const AudioResourceManagerProfile&,std::uint64_t sequence,
    const OwnedAudioServiceTail&,const OwnedAudioBankGroup&,OwnedAudioResourceManager&,
    AudioGroupChannelSelection&,std::string&);
// Source4B448 pure lookup; index is narrowed to signed16, -1 returns group root.
// Output coordinate is diagnostic/source data, not an unqualified voice capability.
bool resolve_audio_group_member(const AudioResourceManagerProfile&,const OwnedAudioBankGroup&,
    const OwnedAudioResourceManager&,std::int32_t index,std::uint32_t&,std::string&);
// Same source 0x4B448 walk for a group that is already live in the manager records
// (actor group created earlier, no retained OwnedAudioBankGroup receipt). The root is
// bounded to a slot of the same current logical arena. Source4B448 compares root
// against visited node+12; it never reads root+8 or root+12 merely for authority.
// Required source-read bytes remain knownness checked; the lookup is read-only.
bool resolve_audio_group_member_at_root(const AudioResourceManagerProfile&,const OwnedAudioResourceManager&,
    std::uint32_t root,std::int32_t index,std::uint32_t&,std::string&);
// r607: a group receipt for a group that is ALREADY live in the manager records (actor +BC, created by an earlier 0x3879C/0x4CE6C).
// Authority comes from the records (root inside the logical records, root+8 == manager, root+12 == root); no list/record change.
// r607: source 0x4B0D4 (via 0x4CEAC, actor deletion with +BC): walk the group from its root through the +4 links; every member
// (+12 == root) gets +12 = 0, is unlinked (0x47774) and prepended to the manager free list +0x10 (0x4774C); stops after +0x3D members.
// A member with an active voice (+0x3A != 0) would enqueue the 0x478E4 stop command: refused (not composed).
bool release_audio_group(const AudioResourceManagerProfile&,std::uint64_t sequence,const OwnedAudioServiceTail&,
    OwnedAudioResourceManager&,std::uint32_t root,unsigned& released,std::string&);
bool adopt_audio_live_group(const AudioResourceManagerProfile&,const OwnedAudioResourceManager&,std::uint64_t generation,
    std::uint32_t root,OwnedAudioBankGroup&,std::string&);
struct AudioStreamOpenPrefix {
    bool known=false,returned=false;
    std::uint32_t record_coordinate=0,identifier=0,raw_return=0,next_source_pc=0;
};
// Source47148..47208: source command-record creation, NOT mode/IO completion.
bool prepare_audio_stream_open_prefix(const AudioResourceManagerProfile&,AudioEngineRegion&,
    std::uint32_t argument5,std::uint32_t argument6,AudioStreamOpenPrefix&,std::string&);
struct NativeSoundDescriptorSelection;
struct AudioKind1StreamBindReceipt {
    bool known=false,needs_open=false,bound=false;
    std::uint32_t member=0,service=0,argument5=0,argument6=0;
};
// Source4B56C..4B6C8, then source4B6C8..4B780 after qualified open result.
bool prepare_audio_kind1_stream_bind(const AudioResourceManagerProfile&,std::uint64_t sequence,
    const OwnedAudioBankGroup&,std::uint32_t member,const NativeSoundDescriptorSelection&,
    OwnedAudioResourceManager&,OwnedAudioStreamingServices&,AudioKind1StreamBindReceipt&,std::string&);
bool finish_audio_kind1_stream_bind(const AudioResourceManagerProfile&,std::uint64_t sequence,
    const AudioStreamOpenPrefix&,OwnedAudioResourceManager&,OwnedAudioStreamingServices&,
    AudioKind1StreamBindReceipt&,std::string&);
class OwnedAudioBankLoadPrefix;class OwnedAudioBankHeaders;class OwnedAudioSampleBackend;class OwnedAudioBankUploadEntry;
// Read-only reacquisition of an ALREADY bound actual kind0 mono member.
// Requires its live root OR actual released mono queue/physical authority,
// and a unique descriptor in retained headers; no group is reallocated.
// does not rerun binding or alter logical/physical/sample state.
bool adopt_bound_audio_bank_member(const AudioResourceManagerProfile&,std::uint64_t generation,std::uint64_t sequence,
    const OwnedAudioBankHeaders&,const OwnedAudioBankLoadPrefix&,const OwnedAudioResourceManager&,
    std::uint32_t member,OwnedAudioBankGroup&,std::string&,const class OwnedAudioMenuBank* menu=nullptr,const AudioEngineRegion* physical=nullptr);
// Fresh single-member sample20 binding4B56C, from current real retained bank.
// Caller selection is a native API input, NOT a proven game request/command.
bool bind_audio_bank_group_sample(const AudioResourceManagerProfile&,std::uint64_t sequence,unsigned bank,std::int32_t index,
    const OwnedAudioBankLoadPrefix&,const OwnedAudioBankHeaders&,const OwnedAudioSampleBackend&,const OwnedAudioBankUploadEntry&,
    const OwnedAudioServiceTail&,OwnedAudioResourceManager&,OwnedAudioBankGroup&,std::string&);
// Read-only descriptor view of actual retained regions; intervening bytes UNKNOWN.
bool build_retained_audio_bank_metadata(const OwnedAudioBankLoadPrefix&,const class OwnedAudioMenuBank*,AudioEngineRegion&,std::string&);

}
