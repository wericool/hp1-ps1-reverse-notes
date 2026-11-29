#pragma once
#include "npc_palette_callback.h"
namespace hp1native {
class NpcTimerRearmProfile {
    bool ready_=false;
    // This map's own NPC program bank and its resolved model/first/second clip.
    NpcBankDiscovery bank_;
    std::array<std::uint32_t,16> callback80_{};
    std::array<std::array<std::uint32_t,12>,2> clip_headers_{};
    std::array<std::uint8_t,0x68> model_header_{};
    std::array<ActorSourceSpan,2> clip_spans_{};
    ActorSourceSpan model_span_{};
    std::vector<std::array<std::uint8_t,12>> original_descriptors_;
    std::vector<std::vector<std::uint16_t>> original_faces_;
    friend bool prepare_npc_timer_rearm(const std::filesystem::path&,const CastleHubLevelRecords&,const ActorArchive&,NpcTimerRearmProfile&,std::string&);
    friend bool plan_npc_timer_rearm(const NpcTimerRearmProfile&,const ActorArchive&,const NpcFirstAnimationPlan&,const NpcQuietLoopState&,
        const NpcAnimationRestartState&,const NpcPaletteCallbackReceipt&,const ActorInstance&,const NativeNormalActorContext&,
        const hp1_native::gameplay::ActorState&,const ActorInstance&,const hp1_native::gameplay::ProgressState&,
        const ModelTextureOverlay&,const struct NpcTimerRearmObservation&,std::uint32_t,struct NpcTimerRearmPlan&,std::string&);
};
// Original 35AC4/35ACC use the UNSIGNED decremented key; original 35AE0..35B28
// use a SIGNED truncation-toward-zero remainder. The two never mix.
enum class NpcTimerNextBoundary { OrdinaryVisit, CallbackOnlyVisit, RearmVisit };
struct NpcTimerRearmReceipt {
    bool ready=false,source114_known=false,source130_known=false;
    std::uint64_t quantum=90,generation=0,owner=0,lifetime=0;
    std::uint64_t random_draws_before=0,random_draws_after=0;
    std::uint32_t raw_return=0,signed_return=0,rearm_timer=0,decremented_key=0;
    PlayerAnimationClock clock;
    std::array<std::uint32_t,3> journal_counts{};
    NpcTimerNextBoundary next_boundary=NpcTimerNextBoundary::OrdinaryVisit;
};
struct NpcTimerRearmObservation : NpcPaletteCallbackObservation {
    bool random_observed=false;
    std::uint64_t random_before_draws=0;
    NpcStartupRandomProvenance random_provenance=NpcStartupRandomProvenance::Unobserved;
};
struct NpcTimerRearmPlan {
    ActorInstance actor;
    NativeNormalActorContext normal;
    hp1_native::gameplay::ActorState script;
    ModelTextureOverlay resources;
    NpcTimerRearmReceipt receipt;
    NativeRandomState random_after;
};
bool prepare_npc_timer_rearm(const std::filesystem::path&,const CastleHubLevelRecords&,const ActorArchive&,NpcTimerRearmProfile&,std::string&);
// Exact q90 slot5 visit: 35AA8/35AAC unsigned key decrement, 35AD8 platform
// return, original signed B60B60B7 remainder+2 timer, ALWAYS dispatched
// callback80, three 42270, BC B2, body yield and normal tail. The rearmed
// timer is written at 35B28 and is never overwritten by the callback.
// q91 and later source visits are NOT executed here.
bool plan_npc_timer_rearm(const NpcTimerRearmProfile&,const ActorArchive&,const NpcFirstAnimationPlan&,const NpcQuietLoopState&,
    const NpcAnimationRestartState&,const NpcPaletteCallbackReceipt&,const ActorInstance&,const NativeNormalActorContext&,
    const hp1_native::gameplay::ActorState&,const ActorInstance&,const hp1_native::gameplay::ProgressState&,
    const ModelTextureOverlay&,const NpcTimerRearmObservation&,std::uint32_t,NpcTimerRearmPlan&,std::string&);
// Owned native platform-return policy: one private-copy RNG draw replaces the
// external 5D1D8 service. Retail BIOS seed/order/sequence is not claimed.
bool plan_npc_timer_rearm_native_random(const NpcTimerRearmProfile&,const ActorArchive&,const NpcFirstAnimationPlan&,const NpcQuietLoopState&,
    const NpcAnimationRestartState&,const NpcPaletteCallbackReceipt&,const ActorInstance&,const NativeNormalActorContext&,
    const hp1_native::gameplay::ActorState&,const ActorInstance&,const hp1_native::gameplay::ProgressState&,
    const ModelTextureOverlay&,const NpcTimerRearmObservation&,const NativeRandomState&,NpcTimerRearmPlan&,std::string&);
}