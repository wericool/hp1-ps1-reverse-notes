#pragma once
#include "native-game-over-entry.h"
#include "native-source-image.h"
#include "native-graphics-colour.h"
namespace hp1native {
// Read-only evidence from the private Main caller, never entry admission by
// construction. The candidate remains inactive until the UI frame role joins.
struct NativeMode8EntryReceipt {
    bool attempted=false,failed=false,common_prepared=false,entry_returned=false,tail_prepared=false;
    std::string phase,error;
    std::uint64_t process=0,ordinal=0,common_sequence=0,tail_sequence=0;
    std::uint32_t old_scene=0,new_scene=0,heap_before=0,heap_reclaimed=0,heap_after=0;
    std::uint32_t map=0,stamp_77608=0;
    std::uint8_t selection_77b78=0;
    NativeSourceImageSnapshot image;
    NativeGraphicsColourPlan clear_colour;
    NativeGameOverEntryPlan control;
};
}
