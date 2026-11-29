#pragma once
#include "npc_animation_restart.h"
#include "model_texture_overlay.h"
namespace hp1native {
class NpcPaletteCallbackProfile {
    bool ready_=false;
    // This map's own NPC program bank and its resolved model/first/second clip.
    NpcBankDiscovery bank_;
    std::array<std::array<std::uint32_t,12>,2> clip_headers_{};
    std::array<std::uint8_t,0x68> model_header_{};
    std::array<ActorSourceSpan,2> clip_spans_{};
    ActorSourceSpan model_span_{};
    std::vector<std::array<std::uint8_t,12>> original_descriptors_;
    std::vector<std::vector<std::uint16_t>> original_faces_;
    friend bool prepare_npc_palette_callback(const std::filesystem::path&,const CastleHubLevelRecords&,const ActorArchive&,NpcPaletteCallbackProfile&,std::string&);
    friend bool plan_npc_palette_callback(const NpcPaletteCallbackProfile&,const ActorArchive&,const NpcFirstAnimationPlan&,const NpcQuietLoopState&,
        const NpcAnimationRestartState&,const ActorInstance&,const NativeNormalActorContext&,const hp1_native::gameplay::ActorState&,const ActorInstance&,
        const hp1_native::gameplay::ProgressState&,const ModelTextureOverlay&,const struct NpcPaletteCallbackObservation&,struct NpcPaletteCallbackPlan&,std::string&);
};
struct NpcPaletteCallbackObservation : NpcQuietLoopObservation {
    std::uint64_t resource_owner=0,resource_lifetime=0;
    bool current_resource_history=false;
};
struct NpcPaletteCallbackReceipt {
    bool ready=false,source114_known=false,source130_known=false;
    std::uint64_t quantum=0,generation=0,owner=0,lifetime=0;
    PlayerAnimationClock clock;
    std::array<std::uint32_t,3> journal_counts{};
};
struct NpcPaletteCallbackPlan {
    ActorInstance actor;
    NativeNormalActorContext normal;
    hp1_native::gameplay::ActorState script;
    ModelTextureOverlay resources;
    NpcPaletteCallbackReceipt receipt;
};
bool prepare_npc_palette_callback(const std::filesystem::path&,const CastleHubLevelRecords&,const ActorArchive&,NpcPaletteCallbackProfile&,std::string&);
// Exact q89 update/callback80(three42270)/BC B2/body-yield/normal-tail.
// Atomic CPU plan. Does not upload/draw or execute q90/unowned rearm draw.
bool plan_npc_palette_callback(const NpcPaletteCallbackProfile&,const ActorArchive&,const NpcFirstAnimationPlan&,const NpcQuietLoopState&,
    const NpcAnimationRestartState&,const ActorInstance&,const NativeNormalActorContext&,const hp1_native::gameplay::ActorState&,const ActorInstance&,
    const hp1_native::gameplay::ProgressState&,const ModelTextureOverlay&,const NpcPaletteCallbackObservation&,NpcPaletteCallbackPlan&,std::string&);
}
