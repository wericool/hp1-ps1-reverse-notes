#pragma once
#include "door_controller_loop.h"
namespace hp1native {
class DoorPostType32LoopProfile {
    DoorControllerLoopProfile source_;
    bool ready_=false;
    friend struct DoorPostType32LoopAccess;
    friend bool prepare_door_post_type32_loop(const std::filesystem::path&,const CastleHubLevelRecords&,DoorPostType32LoopProfile&,std::string&);
};
enum class DoorPostType32LoopStatus {
    Yielded,InvalidProfile,InvalidObservation,InvalidActor,InvalidLoopAdmission,
    OtherCallbackDue,NeedChildSpawn,UnsupportedBranch,UnsupportedNearRoot,AllocationFailure
};
bool prepare_door_post_type32_loop(const std::filesystem::path&,
    const CastleHubLevelRecords&,DoorPostType32LoopProfile&,std::string&);
// Exact postcallback A0=410080, record0type/count0, cursor16F0. Pure atomic
// current admission -> preupdate/trigger scan -> far main ->16F8 yield16F0.
// Full actual observations validated; no counter shadow/rearm/ignored callback.
DoorPostType32LoopStatus plan_door_post_type32_loop(
    const DoorPostType32LoopProfile&,const CastleHubLevelRecords&,
    const ActorInstance&,const hp1_native::gameplay::ActorState&,
    const DoorControllerLoopState&,const DoorControllerLoopObservation&,
    const NpcFloorDomainPoolObservation&,const hp1_native::gameplay::Globals&,
    const hp1_native::gameplay::ProgressState&,DoorControllerLoopPlan&,std::string&);
}
