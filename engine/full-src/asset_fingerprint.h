#pragma once

#include <filesystem>
#include <string>

namespace hp1native {

bool verify_checkpoint_assets(const std::filesystem::path& workspace_root,
                             std::string& error);

} // namespace hp1native
