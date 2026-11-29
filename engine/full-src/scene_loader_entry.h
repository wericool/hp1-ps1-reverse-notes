#pragma once
#include <array>
#include <cstdint>
#include <filesystem>
#include <string>
#include <vector>
namespace hp1native {
struct SceneLoaderEntryWrite {
    std::uint32_t pc=0,address=0,value=0;
    unsigned width=0;
};
struct SceneLoaderEntryResult {
    std::array<std::uint32_t,4> arguments{};
    std::array<std::uint8_t,32> finu_template{};
    std::string filename;
    std::uint8_t special_scene=0;
    std::vector<SceneLoaderEntryWrite> writes;
};
class SceneLoaderEntryProfile {
    bool ready_=false;
    std::array<std::uint8_t,32> template_{};
    friend bool prepare_scene_loader_entry(const std::filesystem::path&,SceneLoaderEntryProfile&,std::string&);
    friend bool execute_scene_loader_entry(const SceneLoaderEntryProfile&,
        const std::array<std::uint32_t,4>&,SceneLoaderEntryResult&,std::string&);
};
bool prepare_scene_loader_entry(const std::filesystem::path&,SceneLoaderEntryProfile&,std::string&);
// Actual17874..179E8 argument-dependent resets and filename selection.
// Windows formatting/copy/append adapter replaces SDK string functions.
// Qualified arguments remain the caller's obligation. Earlier mode-dependent
// language pointer capture, wait/open/read and application of global writes
// are separate operations. Unsupported A3 retains an old global string in the
// original; refuse it rather than invent that missing preimage.
bool execute_scene_loader_entry(const SceneLoaderEntryProfile&,
    const std::array<std::uint32_t,4>&,SceneLoaderEntryResult&,std::string&);
}
