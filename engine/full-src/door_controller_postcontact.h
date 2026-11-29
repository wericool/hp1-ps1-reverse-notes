#pragma once
#include "door_controller_startup.h"
#include "door_program_site.h"
#include "native_actor_contacts.h"
#include "actor_registry.h"
namespace hp1native {
class DoorControllerPostcontactProfile {
    bool ready_=false;
    std::int32_t model_=-1,animation_=-1;
    DoorProgramSite site_{};
    friend struct DoorControllerPostcontactAccess;
    friend bool prepare_door_controller_postcontact(const std::filesystem::path&,const CastleHubLevelRecords&,DoorControllerPostcontactProfile&,std::string&);
};
struct DoorControllerPostcontactObservation {
    bool owned_update_admitted=false,first_c0_applied=false;
    bool globals_owned=false,progress_owned=false;
    // Original actor+14 is the inherited first waypoint, distinct from native
    // parent_actor_id provenance. Actual static actor4 has no waypoints.
    bool waypoint_first_field14_known=false,waypoint_first_present=false;
    bool category_observed=false;
    std::uint32_t current_category=0;
    std::int32_t child_actor_id=-1;
    std::uint64_t dispatch_quantum=0,first_c0_identity=0;
    std::uint32_t first_c0_source_byte=0;
    NpcFloorDomainOwnerToken current_owner_token;
};
struct DoorControllerPostcontactReceipt {
    std::int32_t child_actor_id=-1;
    std::uint64_t dispatch_quantum=0,first_c0_identity=0;
    NpcFloorDomainOwnerToken collision_owner_token;
    std::uint32_t source_begin_byte=0x1014,source_boundary_byte=0x169C;
    bool original_first_c0_consumed=false,conditional_c0_executed=false;
    bool category_write_requested=false,category_dirty_requested=false;
    std::uint32_t category_after=0;
    bool progress_bit1_observed=false;
    std::int32_t global121_before=0,global121_after=0;
    //170 must genuinely detach this NORMAL member and insert it before the
    // caller's current camera binding; this finite stage stops before170.
    bool normal_reorder_required=false,yielded=false;
};
struct DoorControllerFirstYieldObservation {
    bool category10_commit_observed=false,category_dirty_commit_observed=false;
    bool source170_reorder_committed=false,owned_update_admitted=false;
    std::uint64_t dispatch_quantum=0,first_c0_identity=0;
    std::int32_t child_actor_id=-1,current_camera_actor_id=-1;
    std::uint32_t reorder_source_byte=0;
};
struct DoorControllerFirstYieldReceipt {
    std::int32_t child_actor_id=-1;
    std::uint64_t dispatch_quantum=0;
    std::uint32_t source_yield_byte=0,next_cursor_byte=0;
    bool source170_committed=false,yielded=false;
    std::uint16_t wait=0;
};
enum class DoorControllerPostcontactStatus {
    AppliedToReorderBoundary,Yielded,InvalidProfile,InvalidSource,
    InvalidActor,InvalidObservation,InvalidCollision,InvalidProgress,
    UnsupportedContactOutcome,InvalidReorder,AllocationFailure
};
bool prepare_door_controller_postcontact(const std::filesystem::path&,
    const CastleHubLevelRecords&,DoorControllerPostcontactProfile&,std::string&);
//1014 consumes the already-applied genuine first1010 result; never queries C0.
//Qualified exact floor5641/surface0 path only. Any other outcome refuses.
//Applies owned pose/locals/selector160/global121/137 effect; returns A4=10 and
//dirty producer requests. Owner must commit them before source170/first8A.
//No list edit, category sidecar edit, yield, audio or global12 change here.
DoorControllerPostcontactStatus apply_door_controller_postcontact(
    const DoorControllerPostcontactProfile&,const CastleHubLevelRecords&,
    ActorInstance&,hp1_native::gameplay::ActorState&,
    const NativeActorFloorContactResult&,const NativeActorCollisionSnapshot& current,
    const DoorControllerPostcontactObservation&,hp1_native::gameplay::Globals&,
    const hp1_native::gameplay::ProgressState&,DoorControllerPostcontactReceipt&,std::string&);
//Only after genuine170 resumes ASL at16A0 and owned category/dirty commit. Verifies
//the whole current reciprocal NORMAL list and child immediately before camera.
DoorControllerPostcontactStatus apply_door_controller_first_yield(
    const DoorControllerPostcontactProfile&,const CastleHubLevelRecords&,
    ActorInstance&,hp1_native::gameplay::ActorState&,
    const DoorControllerPostcontactReceipt&,const DoorControllerFirstYieldObservation&,
    const NpcFloorDomainPoolObservation&,DoorControllerFirstYieldReceipt&,std::string&);
}
