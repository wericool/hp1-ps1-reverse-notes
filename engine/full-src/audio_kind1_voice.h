#pragma once
#include "audio_kind1_prefix.h"
namespace hp1native {
class AudioKind1VoiceProfile {
    FrontEndHeapProfile heap_;
    bool ready_=false;
    friend struct AudioKind1VoiceAccess;
    friend bool prepare_audio_kind1_voice(const std::filesystem::path&,AudioKind1VoiceProfile&,std::string&);
};
struct AudioKind1VoiceSnapshot {
    bool known=false,voice_acquired=false,keyon_requested=false;
    std::uint64_t generation=0,prefix_generation=0,records_generation=0,heap_generation=0,last_sequence=0;
    std::uint32_t physical_coordinate=0,physical_index=0,physical_mask=0,acquire_return_value=0,next_source_address=0;
    AudioEngineRegion engine,physical_records,logical_record;
    std::vector<AudioResourceManagerWrite> writes;
};
class OwnedAudioKind1Voice {
    friend class NativeAudioStartupContext;
    AudioKind1VoiceSnapshot state_;
    friend struct AudioKind1VoiceAccess;
    friend struct AudioKind1IRQAccess;
    friend struct AudioResourceManagerAccess;
public:const AudioKind1VoiceSnapshot& snapshot()const noexcept{return state_;}
};
bool prepare_audio_kind1_voice(const std::filesystem::path&,AudioKind1VoiceProfile&,std::string&);
// Private completed firstkind1 producer4A1C8 -> actual107D4(76), source
// logical sparse stores, actual47F28 on the genuine current24-record pool,
// start/loop/pitch11025/zero-volumes and4808C keyon request. Stops4A258,
// before SDK IRQ9/control initialization and any frame/backend voice output.
// Original records are the immutable earlier pool producer; output takes
// current pool ownership onward. Nothing assumes physical voice ordinal0.
bool execute_audio_kind1_voice(const AudioKind1VoiceProfile&,std::uint64_t generation,std::uint64_t sequence,
    const OwnedAudioServiceRecords&,OwnedAudioKind1Prefix&,OwnedFrontEndHeap&,OwnedAudioServiceTail&,
    OwnedAudioStreamingServices&,OwnedAudioKind1Voice&,std::string&);
}
