#pragma once
#include <array>
#include <cstdint>
#include <filesystem>
#include <string>

namespace hp1native {
struct SourceAngleTable {
    std::array<std::int16_t,1025> values{};
    bool ready=false;
};
// Original EU ratan2 data at6FE14, not a generated floating-point approximation.
bool load_source_angle_table(const std::filesystem::path&,SourceAngleTable&,std::string& error);
// Native arithmetic port of5D734..5D8A4. Result uses4096 units/revolution and
// remains signed like the original. Callers mask&FFF when their source does.
// INT_MIN negation/table addressing is outside the admitted domain; refusal
// leaves angle unchanged. No CPU, memory-map, or emulator dependency.
bool source_atan2(const SourceAngleTable&,std::int32_t x,std::int32_t z,
                  std::int32_t& angle) noexcept;
}
