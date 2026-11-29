#pragma once
#include "levelsetup_prefix.h"
#include "front_end_heap.h"
namespace hp1native {
class ProgressBackupProfile {
    bool ready_=false;
    friend struct ProgressBackupAccess;
    friend bool prepare_progress_backup(const std::filesystem::path&,ProgressBackupProfile&,std::string&);
};
struct ProgressBackupCall {
    bool observed=false;
    std::uint32_t source_address=0;
    std::uint64_t generation=0,sequence=0;
};
struct ProgressBackupResult {
    bool returned=false;
    std::uint32_t bytes_copied=0,source_return=0,return_value=0,stores=0;
    std::uint64_t sequence=0;
};
bool prepare_progress_backup(const std::filesystem::path&,ProgressBackupProfile&,std::string&);
// Actual42030: copy all580hex primary bytes/masks to backup, then store4000hex
// at backup+560hex (=source82F00). Unknown bytes remain unknown, never zeroed.
// This is the data leaf, not interpreter86 dispatch or scheduler admission.
bool execute_progress_backup(const ProgressBackupProfile&,const ProgressBackupCall&,
    const SelectedProgressImage&,SelectedProgressImage&,ProgressBackupResult&,std::string&);
}
