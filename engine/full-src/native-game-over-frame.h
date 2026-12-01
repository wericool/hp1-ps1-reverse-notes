#pragma once
#include "native-game-over-check.h"
#include "native-source-image.h"
namespace hp1native {
struct NativeGameOverFrameReceipt {
    bool planned=false,effects_returned=false,cpu_published=false,failed=false;
    std::uint64_t process=0,ordinal=0,sequence=0;
    std::uint32_t scene_owner=0,return_value=0;
    unsigned labels=0,glyphs=0,picture_strips=0,sounds=0,fade_calls=0;
    NativeModePadEdgesReceipt pad;
    NativeGameOverCheckPlan control;
    NativeSourceImageSnapshot image;
    std::vector<std::uint32_t> picture_commands;
};
}
