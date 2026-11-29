#pragma once
#include "door_controller_startup.h"
#include "door_program_site.h"
#include "npc_floor_domain.h"
namespace hp1native {
class DoorControllerLoopProfile {
    bool ready_=false;
    std::int32_t model_=-1,animation_=-1;
    // r71/r72: the map's OWN Door program site, so the plan revalidates the same
    // map-derived child record the prepare() accepted.
    DoorProgramSite site_{};
    friend struct DoorControllerLoopAccess;
    friend bool prepare_door_controller_loop(const std::filesystem::path&,const CastleHubLevelRecords&,DoorControllerLoopProfile&,std::string&);
};
// Native companions for original fields absent from ActorInstance. Owner must
// invalidate knownness whenever another source writer changes these fields.
// Fraction is +142 (7D3BFB8 resets it), events is +114 (unconditional
// preupdate3536C overwrites it). Incoming events may be unknown/any value;
// this plan produces known events0 before trigger selection. DC is +DC.
struct DoorControllerLoopState {
    NpcFloorDomainOwnerToken owner_token;
    bool animation_fraction_known=false,animation_events_known=false,last_child_known=false;
    std::uint16_t animation_fraction=0,animation_events=0;
    std::int32_t last_child_actor_id=-1; // original DC, typed null=-1
    std::uint64_t last_update_identity=0,last_dispatch_quantum=0;
};
struct DoorControllerLoopObservation {
    bool update_admitted=false,normal_membership_owned=false;
    bool category_owned=false,admission_mask_owned=false,asl_owned=false;
    bool locals_owned=false,inboxes_owned=false,globals_owned=false,progress_owned=false;
    bool root_binding_owned=false;
    NpcFloorDomainOwnerToken owner_token;
    std::uint64_t update_identity=0,dispatch_quantum=0;
    std::int32_t child_actor_id=-1,current_root_actor_id=-1;
    std::uint32_t current_category=0,current_admission_mask=0,current_cursor_byte=0;
    std::array<std::int32_t,28> current_locals{};
    std::array<std::array<std::uint32_t,4>,14> current_inboxes{};
    std::int32_t current_global2=0,current_global4=0,current_global121=0;
    std::int8_t current_progress_scalar0=0;
    bool current_progress_bit1=false;
};
struct DoorControllerLoopReceipt {
    NpcFloorDomainOwnerToken owner_token;
    std::int32_t child_actor_id=-1,root_actor_id=-1;
    std::uint64_t update_identity=0,dispatch_quantum=0;
    std::uint32_t source_begin_byte=0,source_yield_byte=0,next_cursor_byte=0;
    std::uint32_t trigger32_before=0,trigger32_after=0;
    bool preupdate_executed=false,animation_completed=false;
    bool eligible_trigger_phase=false,globals_skip_rectangle=false;
    bool rectangle_tested=false,root_outside_rectangle=false;
    bool field81_null_write_requested=false,clear_e0_requested=false,clear_130_requested=false;
    bool yielded=false,contact_executed=false,callback_executed=false;
};
struct DoorControllerLoopPlan {
    ActorInstance actor_after;
    hp1_native::gameplay::ActorState asl_after;
    DoorControllerLoopState companion_after;
    DoorControllerLoopReceipt receipt;
};
enum class DoorControllerLoopStatus {
    Yielded,NeedChildSpawn,CallbackDue,UnsupportedNearRoot,UnsupportedBranch,
    InvalidProfile,InvalidSource,InvalidObservation,InvalidActor,InvalidPool,
    InvalidInbox,InvalidProgress,AllocationFailure
};
bool prepare_door_controller_loop(const std::filesystem::path&,
    const CastleHubLevelRecords&,DoorControllerLoopProfile&,std::string&);
// Pure atomic plan: leaves every input and output unchanged on refusal. Exact
// false bit1/selector0/localHEX16(decimal22)=null far-root branch only. Plans
// genuine3534C, eligible358BC countdown,36EC4 body and2B16F8->16F0.
// Any callback due is refused BEFORE countdown/ASL mutation. Owner commits the
// entire returned plan once, including DC/E0/130 companion requests. No C0,
// actor spawn, audio, movement, callback dispatch or full scheduler here.
DoorControllerLoopStatus plan_door_controller_loop(
    const DoorControllerLoopProfile&,const CastleHubLevelRecords&,
    const ActorInstance&,const hp1_native::gameplay::ActorState&,
    const DoorControllerLoopState&,const DoorControllerLoopObservation&,
    const NpcFloorDomainPoolObservation&,const hp1_native::gameplay::Globals&,
    const hp1_native::gameplay::ProgressState&,DoorControllerLoopPlan&,std::string&);
}
