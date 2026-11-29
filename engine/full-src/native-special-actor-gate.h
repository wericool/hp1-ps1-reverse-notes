#pragma once
#include <cstdint>
namespace hp1native {
enum class NativeSpecialAdmission { DeleteActor, SkipActor, UpdateActor };
// Exact35E68..35EB8; caller qualifies known bytes and current Special membership.
inline NativeSpecialAdmission native_special_admission(std::uint32_t flags9c,std::uint32_t flagsA0)noexcept{
    if(flags9c&4u)return NativeSpecialAdmission::DeleteActor;
    if((flagsA0&0x18000u)==0x18000u||(flagsA0&0x880u)==0x880u)return NativeSpecialAdmission::SkipActor;
    return NativeSpecialAdmission::UpdateActor;
}
}
