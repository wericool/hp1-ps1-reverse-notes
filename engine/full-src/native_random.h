#pragma once
#include <cstdint>
namespace hp1native {
// Native platform-library replacement. Sequence/seed order of retail BIOS
// startup is not qualified; caller explicitly seeds this logical host state.
struct NativeRandomState {bool ready=false;std::uint32_t value=0;std::uint64_t draws=0;};
void seed_native_random(std::uint32_t seed,NativeRandomState&) noexcept;
bool next_native_random15(NativeRandomState&,std::uint32_t&) noexcept;
// Original1FB/3B458 unsigned Q12 index step. Count0/1 retains the
// floored current index; count2 toggles without RNG; larger counts draw once.
// Caller qualifies source/table lookup and commits its own animation transaction.
// This scalar does not execute a lookup, animation command or yield.
bool next_native_distinct_index_q12(std::uint32_t count_q12,
    std::uint32_t current_q12,NativeRandomState&,std::uint32_t&) noexcept;
}
