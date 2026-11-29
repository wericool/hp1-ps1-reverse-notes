#pragma once
#include "door_controller_loop.h"
namespace hp1native {
class DoorType32CallbackProfile {
    DoorControllerLoopProfile loop_;
    bool ready_=false;
    friend struct DoorType32CallbackAccess;
    friend bool prepare_door_type32_callback(const std::filesystem::path&,const CastleHubLevelRecords&,DoorType32CallbackProfile&,std::string&);
};
struct DoorType32CallbackReceipt {
    DoorControllerLoopReceipt loop;
    ActorScriptEntry callback{49,0x1564/4,0x90364};
    ActorScriptEntry selected_return{49,0x16F0/4,0x904F0};
    std::array<std::uint32_t,4> trigger_before{},trigger_after{};
    std::uint32_t flags_a0_before=0,flags_a0_after=0;
    bool callback_selected=false,callback_executed=false,typed_return_consumed=false;
    bool type32_disabled=false,timer_rearmed=false;
};
struct DoorType32CallbackPlan {
    ActorInstance actor_after;
    hp1_native::gameplay::ActorState asl_after;
    DoorControllerLoopState companion_after;
    DoorType32CallbackReceipt receipt;
};
enum class DoorType32CallbackStatus {
    Yielded,InvalidProfile,InvalidObservation,InvalidActor,InvalidLoopAdmission,
    OtherCallbackDue,NeedChildSpawn,UnsupportedBranch,UnsupportedNearRoot,AllocationFailure
};
bool prepare_door_type32_callback(const std::filesystem::path&,
    const CastleHubLevelRecords&,DoorType32CallbackProfile&,std::string&);
// Exact natural type32 expiry BEFORE count4096 decrement, cursor16F0 only.
// Reuses immutable r2 admission validation on the ACTUAL input: no counter,
// event or yield is injected, ignored or altered to obtain admission.
// Pure atomic plan: true358BC selection -> typedreturn16F0 ->1564/1568/1570
// -> original far main -> genuine16F8. Result A0=410080, record0type/count0.
// Frozen r2 does not admit this postcallback state; later loops are separate.
DoorType32CallbackStatus plan_door_type32_callback(
    const DoorType32CallbackProfile&,const CastleHubLevelRecords&,
    const ActorInstance&,const hp1_native::gameplay::ActorState&,
    const DoorControllerLoopState&,const DoorControllerLoopObservation&,
    const NpcFloorDomainPoolObservation&,const hp1_native::gameplay::Globals&,
    const hp1_native::gameplay::ProgressState&,DoorType32CallbackPlan&,std::string&);
}
