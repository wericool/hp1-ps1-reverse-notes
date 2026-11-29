#pragma once
#include "native-menu-text.h"
#include "process_frame_budget.h"
namespace hp1native {
// Session supplies actual paused input/state. World evaluates2B698 after HUD
// privately and publishes state,source text packets and motor words together.
struct NativePausedMenuFrame {
    NativeOptionsState state;NativeAudioOptions audio;NativeSaveMenuResult calls;
    const ProcessFrameBudgetProfile* budget_profile=nullptr;
    std::uint64_t sequence=0;bool completed=false;
    unsigned labels=0,glyphs=0,sprites=0;
};
}
