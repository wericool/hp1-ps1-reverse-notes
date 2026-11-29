#pragma once
#include "audio_key_command.h"
namespace hp1native {
class AudioReverbMaskProfile {
 bool ready_=false;
 friend struct AudioReverbMaskAccess;
 friend bool prepare_audio_reverb_mask(const std::filesystem::path&,AudioReverbMaskProfile&,std::string&);
};
struct AudioReverbMaskPair {std::array<std::uint16_t,2> value{};std::array<bool,2> known{};};
struct AudioReverbMaskRead {std::uint32_t pc=0,coordinate=0;std::uint16_t value=0;bool native_control=false;};
struct AudioReverbMaskPlan {
 bool returned=false,buffered_route=false;
 std::uint32_t mode=0,requested_mask=0,return_value=0;
 AudioKeyCommandControls commands;
 AudioReverbMaskPair pair;
 std::vector<AudioReverbMaskRead> reads;
 std::vector<AudioKeyCommandWrite> writes;
};
bool prepare_audio_reverb_mask(const std::filesystem::path&,AudioReverbMaskProfile&,std::string&);
// Complete60B48 wrapper/fixedCC-CD pair in6A160, all modes, exact raw return.
// Immutable exclusive typed current controls, no SDK/device/frame execution.
// Initial CD->CC reads require known values even if mode8 replaces them.
bool plan_audio_reverb_mask(const AudioReverbMaskProfile&,unsigned,std::uint32_t,
 const AudioKeyCommandControls&,const AudioReverbMaskPair&,AudioReverbMaskPlan&,std::string&);
}
