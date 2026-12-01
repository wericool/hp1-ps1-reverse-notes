#pragma once
#include "native-main-pad-boot.h"
#include "native-main-text-reset.h"
#include "native-main-resource-allocation.h"
#include "tpsx_load_prefix.h"
#include "process_frame_budget.h"
namespace hp1native {
// Unpublished Main10170..10198 resources; no actor pool, camera/actor return,
// mode-entry acknowledgement or GPU receipt. The retained Main coordinator
// must complete real269C4/common lifetime before publishing this transaction.
struct NativeMode8MainTailPlan {
    bool planned=false;
    std::uint32_t scene_owner=0;
    std::uint64_t process=0,sequence=0,finish_sequence=0;
    OwnedFrontEndHeap heap;
    OwnedTpsxLoadPrefix texture;
    OwnedProcessFrameBudget process_after;
    NativeMainPadBootReceipt pad;
    NativeTextWindow dialogue,narration;
    NativeMainTextResetReceipt text;
    NativeTextureEffectBootReceipt effects;
    OwnedParticleBoot particles;
    OwnedParticleTemplates templates;
    NativePacketArenasReceipt arenas;
    OwnedNativePacketStorage packets;
};
}
