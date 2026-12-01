#pragma once
#include "native-save-input-owner.h"
#include "native-save-menu.h"
#include "audio_menu_bank.h"
namespace hp1native {
// The ordered 318B8 calls are distinct from the subsequent 25104 handler.
struct NativeLoadMenuDrawReceipt {
    bool returned=false;
    std::uint64_t process=0,ordinal=0,sequence=0,backdrop_sequence=0;
    std::uint32_t scene=0,state_before=0,state_after=0;
    unsigned labels=0,glyphs=0,sprites=0;
    std::int32_t drawn_slot=-1,selected_slot=-1;
    AudioMenuSoundReceipt sound;
    NativeSaveInputOwnerReceipt input;
    NativeSaveMenuResult calls;
};
struct NativeLoadMenuPendingDraw {
    NativeLoadMenuDrawReceipt receipt;
    const NativeSaveFileMenuBackend* backend=nullptr;
    SelectedSaveSlots slots;
    SelectedProgressImage progress;
    NativeSaveMenuState menu;
    std::int32_t selected=-1;
    std::uint32_t pressed=0,pad_kind=0;
    std::uint64_t clock=0,ordering_revision=0;
    bool staged=false,visual_published=false,sound_first=false,slot_child=false;
    unsigned sound_stage=0;
    std::array<std::uint32_t,3> sound_store_pc{};
    NativeSaveMenuResult draw_calls;
};
}
