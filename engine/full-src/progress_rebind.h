#pragma once
#include "levelsetup_prefix.h"
#include "mode_progression.h"
namespace hp1native {
// Re-observe canonical bytes after the real caller already executed16D58.
bool bind_selected_progress_after_mode(const ModeProgressionResult&,const SelectedProgressImage&,std::uint64_t,
    OwnedSelectedProgressImage&,hp1_native::gameplay::ProgressState&,hp1_native::gameplay::ProgressAllocation&,std::string&);
// Derive current row/cursors using native16D58 and re-read canonical known
// save bytes into typed progression. No zero initialization can qualify missing
// bytes. Caller still supplies real current mode/table/retained cursor inputs.
bool rebind_selected_progress(const ModeProgressionProfile&,const ModeProgressionInput&,
    const SelectedProgressImage&,std::uint64_t,
    OwnedSelectedProgressImage&,hp1_native::gameplay::ProgressState&,
    hp1_native::gameplay::ProgressAllocation&,ModeProgressionResult&,std::string&);
}
