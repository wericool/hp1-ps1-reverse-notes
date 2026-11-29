#pragma once
#include "tpsx_image.h"
#include <filesystem>
namespace hp1native {
bool load_tpsx_wad(const std::filesystem::path&,TpsxImage&,std::string&);
}
