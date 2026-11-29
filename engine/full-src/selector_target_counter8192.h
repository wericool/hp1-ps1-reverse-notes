#pragma once
#include "selector_target_message_continuation.h"
#include "selector_target_scene.h"
#include "selector_target_route.h"
#include "native_actor_contacts.h"

namespace hp1native {
class SelectorTargetCounter8192Profile {
    bool ready_=false;
    // Map-derived scene site (selector_target_scene.h); read through the friend
    // accessor. The former index26/actor63 and 0x3F8/0x86264 literals are gone.
    SelectorTargetSceneSite scene_;
    // THIS map's own scene-entry waypoint route (selector_target_route.h), read
    // from the actor's first..last chain; the former literal 156..158 is gone.
    std::int32_t route_first_=-1,route_last_=-1;
    friend bool prepare_selector_target_counter8192(const std::filesystem::path&,
        const CastleHubLevelRecords&,SelectorTargetCounter8192Profile&,std::string&);
    friend struct SelectorTargetCounter8192Access;
};
struct SelectorTargetAnimation68Command {
    std::int32_t animation_index=-1;
    std::uint32_t dpsx_offset=0,total_frames=0,source_store_byte=0;
};
struct SelectorTargetCounter8192Observations {
    NpcFloorDomainOwnerToken owner_token;
    std::uint64_t observed_quantum=0;
    bool waypoint_links_observed=false,backup_observed=false;
    bool shared137_known=false,global12_known=false;
    std::uint32_t shared137=0,global12=0;
    // Actual native current-root selector and eight owned current pose words.
    // Unknown padding raw bits remain copied with their knownness metadata.
    bool current_root_selector_observed=false,current_root_pose_observed=false;
    std::int32_t current_root_actor_id=-1;
    // Root supplies this actual untouched normal-constructor lifetime proof.
    // The module does not infer writer history from current zero storage.
    bool constructor_collision_observed=false,no_intervening_collision_writers=false;
};
enum class SelectorTargetCounter8192Status {
    Yielded,NotAdmitted,UnqualifiedSource,InvalidActor,InvalidState,
    AwaitingNextQuantum,InvalidQuantum,UnknownObservations,UnsupportedRoute,
    InvalidReturnStack,InvalidCurrentDomain,CollisionRefusal
};
struct SelectorTargetCounter8192Result {
    bool yielded=false;
    std::uint32_t source_byte=0,mandatory_c0_byte=0;
    std::uint64_t quantum=0;
    ActorInstance actor_after;
    SelectorTargetStartupState prefix_after;
    SelectorTargetMessageState message_after;
    SelectorTargetMessageReturnStack return_stack_after;
    NativeActorFloorContactResult collision;
    std::uint32_t global12_after=0,global5_after=0,global6_after=0,global148_after=0;
    std::uint32_t global6_transient=0;
    SelectorTargetAnimation68Command animation68;
};
bool prepare_selector_target_counter8192(const std::filesystem::path&,
    const CastleHubLevelRecords&,SelectorTargetCounter8192Profile&,std::string& error);
// Pure atomic plan through actual near-root first yield324. Requires genuine
// current complete domain and real mandatory260C0 provider success. Source
// transformations of the query member (F6/hold/yield) occur in a local snapshot.
// Caller commits result after confirming the owner token is still current.
// Committed message_after.last_quantum/prefix_after.source_byte prevent a repeat.
// No root consumer, animation clock, callback completion or global12 decrement.
SelectorTargetCounter8192Status plan_selector_target_counter8192(
    const SelectorTargetCounter8192Profile&,const CastleHubLevelRecords&,
    const NativeActorContactsProfile&,const NpcFloorDomainProfile&,const TerrainCollision&,
    bool update_admitted,std::uint64_t quantum,const ActorInstance& current_actor,
    const SelectorTargetStartupState&,const SelectorTargetMessageState&,
    const SelectorTargetMessageReturnStack&,const ActorInstance& current_root,
    const SelectorTargetCounter8192Observations&,const NpcFloorDomainPoolObservation&,
    const NativeActorCollisionSnapshot&,SelectorTargetCounter8192Result&,std::string& error);
} // namespace hp1native
