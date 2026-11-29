#pragma once
#include "actor_events.h"
#include "door_program_site.h"
#include "recovered_gameplay.h"
#include <string>

namespace hp1native {
// r71/r72: the profile carries the map's OWN Door program site (bank
// script/payload, the map's three resource operands, the carrier record, the
// child record) so that every apply() revalidates the same map-derived source
// the prepare() accepted.
struct DoorControllerStartupProfile { bool ready=false; DoorProgramSite site{}; };
struct DoorControllerStartupObservation {
    // Facts from the owned live child, not admission inferred from its ID.
    bool update_admitted=false, owned_live_child_observed=false;
    std::int32_t child_actor_id=-1;
    std::uint64_t dispatch_quantum=0;
    bool category_observed=false;
    std::uint32_t category_mask_a4=0;
};
enum class DoorControllerStartupStatus {
    AppliedToBoundary, InvalidProfile, InvalidSource, InvalidActor,
    InvalidObservation, InvalidStorage, AllocationFailure, AppliedToContactBoundary,
    UnsupportedStartupBranch
};
struct DoorControllerStartupReceipt {
    std::int32_t child_actor_id=-1;
    std::uint64_t dispatch_quantum=0;
    ActorResourceReference model;
    std::array<ActorScriptEntry,14> callbacks{};
    std::uint32_t source_begin_byte=0x1590, source_boundary_byte=0x168C;
    std::uint32_t registered_records=0, registered_message_records=0;
    bool model_bound=false;
    // Boundary is BEFORE call168C->384. Not a wait or scheduler yield.
    bool category_written=false, yielded=false;
    std::uint32_t category_mask_a4_after=0;
};
bool prepare_door_controller_startup(const std::filesystem::path&,
    const CastleHubLevelRecords&,DoorControllerStartupProfile&,std::string&);
// The map's own Door child (the bank's D9 entry) only. Executes CF, local22,
// local24, typed model54 and all14 register_trigger operations, the latter
// through the ONE accessor derivation of the original ASL 0x0C handler
// (door_program_site.h derive_door_child_triggers). Both owner actor and ASL
// state must agree; all refusal paths preserve them and the receipt.
// Stops BEFORE168C: animation binding384 and pose/collision/progress F8C are
// not implemented. A4 remains its observed constructor value0. Consequently
// this prefix alone does not make the child a category10 selector candidate.
// Real enqueue remains enqueue_actor_event; no pending message is invented.
DoorControllerStartupStatus apply_door_controller_startup_prefix(
    const DoorControllerStartupProfile&,const CastleHubLevelRecords&,
    ActorInstance&,hp1_native::gameplay::ActorState&,
    const DoorControllerStartupObservation&,DoorControllerStartupReceipt&,
    std::string&);
struct DoorControllerContactBoundaryReceipt {
    std::int32_t child_actor_id=-1;
    std::uint64_t dispatch_quantum=0;
    ActorResourceReference animation;
    // r72: filled from the map's own site by apply_door_controller_to_first_contact.
    ActorScriptEntry contact_site{};
    ActorScriptEntry return_site{};
    ActorInstancePose probe;
    std::uint32_t query_flags_9c=0,query_flags_a0=0,animation_frame=0;
    bool contact_query_executed=false,category_written=false,yielded=false;
};
//384/F8C finite prefix to BEFORE1010 C0. Preserves the typed return the map's
// own child record carries (its own script index + 0x1694).
// Existing native C0 provider's140 class cannot admit this actual108 class.
DoorControllerStartupStatus apply_door_controller_to_first_contact(
    const DoorControllerStartupProfile&,const CastleHubLevelRecords&,
    ActorInstance&,hp1_native::gameplay::ActorState&,
    const DoorControllerStartupObservation&,const DoorControllerStartupReceipt&,
    DoorControllerContactBoundaryReceipt&,std::string&);
}
