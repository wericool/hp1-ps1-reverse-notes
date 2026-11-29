#pragma once
#include "npc_timer_rearm.h"
namespace hp1native {
// Original following-visit kinds after the q90 rearm. The source wrapper358BC
// visits slot5 type10 every admitted frame: 35AA8/35AAC decrements the key,
// 35AC4 uses UNSIGNED key<3 and 35ACC uses UNSIGNED key<2. The decremented key
// alone selects what happens next.
enum class NpcFollowVisitKind {
    // Decremented key >= 3: quiet visit, clock/body/normal-tail, no callback.
    OrdinaryVisit,
    // Decremented key == 2: callback80 is dispatched WITHOUT any rearm, so no
    // external 5D1D8 return is consumed and the timer is not rewritten.
    CallbackOnlyVisit,
    // Decremented key <= 1: the 35AD8 rearm service is reached. Its return is
    // an unowned platform seam, so the visit is NOT committed.
    RearmBoundaryPending,
    // The clip clock reached its final frame, so the body reaches the unowned
    // 5D1D8 draw seam (RA 3B38C) before any new value. Not committed.
    AnimationEndBoundaryPending
};
class NpcTimerVisitProfile {
    bool ready_=false;
    // This map's own NPC program bank and its resolved model/first/second clip.
    NpcBankDiscovery bank_;
    std::array<std::uint32_t,16> callback80_{};
    friend bool prepare_npc_timer_visit(const std::filesystem::path&,const CastleHubLevelRecords&,const ActorArchive&,NpcTimerVisitProfile&,std::string&);
    friend bool plan_npc_timer_visit(const NpcTimerVisitProfile&,const ActorArchive&,const NpcFirstAnimationPlan&,const NpcQuietLoopState&,
        const NpcAnimationRestartState&,const NpcTimerRearmReceipt&,std::uint64_t,std::uint32_t,const PlayerAnimationClock&,const ActorInstance&,const NativeNormalActorContext&,
        const hp1_native::gameplay::ActorState&,const ActorInstance&,const hp1_native::gameplay::ProgressState&,
        const ModelTextureOverlay&,const NpcTimerRearmObservation&,struct NpcTimerVisitPlan&,std::string&);
};
struct NpcTimerVisitReceipt {
    bool ready=false,executed=false,source114_known=false,source130_known=false;
    std::uint64_t quantum=0,generation=0,owner=0,lifetime=0;
    std::uint32_t key_before=0,key_after=0;
    // Pending boundaries keep the source-side decremented key and the clock the
    // original reached, but the actor is not published from them.
    PlayerAnimationClock clock;
    std::array<std::uint32_t,3> journal_counts{};
    NpcFollowVisitKind kind=NpcFollowVisitKind::OrdinaryVisit;
};
struct NpcTimerVisitPlan {
    ActorInstance actor;
    NativeNormalActorContext normal;
    hp1_native::gameplay::ActorState script;
    ModelTextureOverlay resources;
    NpcTimerVisitReceipt receipt;
    NpcTimerRearmReceipt boundary;
};
bool prepare_npc_timer_visit(const std::filesystem::path&,const CastleHubLevelRecords&,const ActorArchive&,NpcTimerVisitProfile&,std::string&);
// One genuine following visit after the q90 rearm, or an honest pending
// boundary when the original needs an unowned platform return. The 34E64
// reverse restore that precedes it is executed by the caller, not here.
bool plan_npc_timer_visit(const NpcTimerVisitProfile&,const ActorArchive&,const NpcFirstAnimationPlan&,const NpcQuietLoopState&,
    const NpcAnimationRestartState&,const NpcTimerRearmReceipt&,std::uint64_t previous_quantum,std::uint32_t previous_key,const PlayerAnimationClock& previous_clock,
    const ActorInstance&,const NativeNormalActorContext&,
    const hp1_native::gameplay::ActorState&,const ActorInstance&,const hp1_native::gameplay::ProgressState&,
    const ModelTextureOverlay&,const NpcTimerRearmObservation&,NpcTimerVisitPlan&,std::string&);
// Stable report name for the executed or pending following-visit kind.
const char* npc_follow_visit_kind_name(NpcFollowVisitKind) noexcept;
}