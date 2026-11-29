#pragma once

#include <cstdint>
#include <string>

namespace hp1native {

struct NativeCheckpoint {
    std::uint64_t play_seconds = 0;
};

enum class CheckpointLoadStatus {
    Missing,
    Loaded,
    RecoveredBackup,
    Invalid,
    IoFailure,
};

CheckpointLoadStatus load_native_checkpoint(const std::wstring& path,
                                            NativeCheckpoint& checkpoint,
                                            std::string& error);

bool save_native_checkpoint(const std::wstring& path,
                            const NativeCheckpoint& checkpoint,
                            std::string& error);

} // namespace hp1native
