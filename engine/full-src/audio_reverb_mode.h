#pragma once
#include "audio_service_tail.h"
namespace hp1native {
class AudioReverbModeProfile {
    bool ready_=false;
    std::array<std::uint32_t,10> workspace_{},reserve_{};
    std::array<std::array<std::uint16_t,32>,10> preset_{};
    friend struct AudioServiceTailAccess;
    friend bool prepare_audio_reverb_mode(const std::filesystem::path&,AudioReverbModeProfile&,std::string&);
public:bool ready()const noexcept{return ready_;}
};
struct AudioReverbModeWrite {std::uint32_t pc=0,coordinate=0,value=0;unsigned width=0;bool control=false;};
struct AudioReverbModePlan {
    bool returned=false,mode_changed=false,preset_written=false,query_observed=false,sample_clear_requested=false;
    std::uint32_t return_value=0,query_argument=0,query_return=0,sample_clear_mode=0;
    std::size_t sample_clear_after_writes=0;
    AudioTailBackendState backend;
    std::vector<AudioReverbModeWrite> writes;
};
bool prepare_audio_reverb_mode(const std::filesystem::path&,AudioReverbModeProfile&,std::string&);
// Complete5FE58 scalar/cache/register lowering, including7/8 delay/feedback.
// A plan is NOT SDK execution. Clear-mode69F90 remains an explicit consumer
// request; no sample bytes, hardware acknowledgement or native audio is invented.
bool plan_audio_reverb_mode(const AudioReverbModeProfile&,const AudioEngineRegion& attributes,
    const AudioTailBackendState&,AudioReverbModePlan&,std::string&);
struct AudioReverbWorkspacePlan {bool returned=false;std::uint32_t old_limit=0,next_limit=0,return_value=0;std::vector<AudioReverbModeWrite> writes;};
//46C04 direct source reservation/fallback. Index outside shipped0..9 refuses
// the source's unqualified stack-table read; no arena mutation/publication.
bool plan_audio_reverb_workspace(const AudioReverbModeProfile&,std::uint32_t mode,
    const OwnedAudioAddressArena&,AudioReverbWorkspacePlan&,std::string&);
// Commit only the source software arena stores46C70/46C88 to its current
// typed owner. Does not configure DSP, clear samples or acknowledge hardware.
bool execute_audio_reverb_workspace(const AudioReverbModeProfile&,std::uint32_t mode,std::uint64_t sequence,
    OwnedAudioAddressArena&,AudioReverbWorkspacePlan&,std::string&);
}
