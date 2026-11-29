#pragma once
#include "selected_progress_reset.h"
#include <array>
#include <bitset>
namespace hp1native {
struct SelectedSaveSlots {
    std::array<std::array<std::uint8_t,0x580>,3> bytes{};
    std::array<std::bitset<0x580>,3> known;
    std::uint64_t generation=0,last_sequence=0;
};
struct SelectedSaveStartupCall {
    std::uint64_t sequence=0;
    std::uint32_t slot_selector=0;
    bool slot_index_known=false;
    std::uint32_t slot_index=0;
};
struct SelectedSaveStartupResult {
    std::array<std::uint32_t,3> cleared_slot_addresses{};
    unsigned cleared_slots=0;
    std::uint16_t raw_77848=0,raw_7784a=0;
    std::uint32_t raw_78adc=0,source_return_site=0,source_stack_restore=0;
    bool returned=false;
    std::uint64_t sequence=0;
};
// Callable3407C fresh/new-game branch (A1=0), including earlier slot helper,
// primary56C clear, existing340C4 body, globals77848/7784A, and source return.
// BIOS memset is replaced by native byte clearing. Caller supplies current
// save/slot preimages. No assumption of fresh zero bytes, typed observation,
// source menu selection, mode, or retained33BAC branch is made here.
bool execute_selected_save_new_game(const SelectedProgressResetProfile&,
    const SelectedSaveStartupCall&,const SelectedProgressImage&,const SelectedSaveSlots&,
    SelectedProgressImage&,SelectedSaveSlots&,SelectedSaveStartupResult&,std::string&);
}
