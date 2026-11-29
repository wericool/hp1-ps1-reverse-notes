#pragma once
#include "actor_collision_context.h"
#include "player_ground_motion.h"
namespace hp1native {
class ActorPrimaryContactFieldsProfile {
    bool ready_=false;
    friend struct ActorPrimaryContactFieldsAccess;
    friend bool prepare_actor_primary_contact_fields(const std::filesystem::path&,ActorPrimaryContactFieldsProfile&,std::string&);
};
struct ActorPrimaryContactFieldsReceipt {
    std::int32_t actor_id=-1;
    std::uint64_t binding_generation=0,written_bytes=0;
    NpcFloorDomainOwnerToken before_owner,after_owner;
    std::uint16_t flags_before=0,flags_after=0;
    std::int16_t wall_angle_before=0,wall_angle_after=0;
    bool wall_known_before=false,wall_known_after=false;
    bool flags_written=false,wall_angle_written=false;
    std::uint32_t wall_store_address=0;
};
bool prepare_actor_primary_contact_fields(const std::filesystem::path& original_executable,
    ActorPrimaryContactFieldsProfile&,std::string&);
// Mirror only the actual successful static post-ASL contact step. The caller
// admits that phase and supplies the actual previous contact flags observation.
// Query profile must match current actor flags/dimensions. Current primary
// binding, ownership, floor/flag/wall aliases are validated before commit.
// No query or pose/floor change occurs here. No wall scan and hits with100000
// retain wall knownness; source4437C/442E4/4326C establish it only when reached.
// Contact flags knownness is represented by raw bytes6/7; ActorInstance has no
// separate semantic flag-known bit. Unknown old flag observation refuses.
// Field33 (not31) reads LH primary+24 then <<12 at3CD80/3CD8C.
bool commit_actor_primary_contact_fields(const ActorPrimaryContactFieldsProfile&,
    const ActorPrimaryCollisionObservation& current_primary,NpcFloorDomainOwnerToken after_owner,
    bool actual_successful_phase_observed,const PlayerGroundCollisionProfile& actual_query,
    const PlayerGroundContactState& actual_old_contact,bool old_contact_flags_observed,
    const PlayerGroundContactStep& actual_step,ActorInstance&,
    NativeActorCollisionSnapshot&,ActorPrimaryContactFieldsReceipt&,std::string&);
}
