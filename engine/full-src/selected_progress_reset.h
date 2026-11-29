#pragma once
#include "levelsetup_prefix.h"
namespace hp1native {
class SelectedProgressResetProfile {
    bool ready_=false;
    friend bool prepare_selected_progress_reset(const std::filesystem::path&,SelectedProgressResetProfile&,std::string&);
    friend bool apply_selected_progress_reset(const SelectedProgressResetProfile&,
        const struct SelectedProgressResetCall&,const SelectedProgressImage&,
        SelectedProgressImage&,struct SelectedProgressResetShared&,struct SelectedProgressResetResult&,std::string&);
};
struct SelectedProgressResetCall {
    bool observed=false;
    std::uint32_t source_address=0;
    std::uint32_t argument_s1=0;
    std::uint64_t sequence=0;
};
struct SelectedProgressResetShared {
    bool known=false;
    std::uint32_t raw_78adc=0;
};
struct SelectedProgressResetResult {
    std::uint32_t source_next=0;
    bool new_game_keys_written=false;
    std::uint64_t sequence=0;
};
bool prepare_selected_progress_reset(const std::filesystem::path&,SelectedProgressResetProfile&,std::string&);
// Original340C4..34158, after earlier save-slot helper. Preserves all bytes that
// the original does not write, including backup and GP row identity. No front-end,
// earlier stored-record reset, later globals77848/7784A or33BAC execution claim.
// Raw view only: caller must bind updated typed progression from the resulting
// known bytes before observing it through observe_selected_progress_image.
bool apply_selected_progress_reset(const SelectedProgressResetProfile&,
    const SelectedProgressResetCall&,const SelectedProgressImage& before,
    SelectedProgressImage& after,SelectedProgressResetShared&,SelectedProgressResetResult&,std::string&);
}
