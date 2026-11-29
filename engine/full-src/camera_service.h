#pragma once
#include "actor_instances.h"
#include <string>

namespace hp1native {

class CameraBindingLeafProfile {
    bool ready_=false;
    friend bool prepare_camera_binding_leaves(const std::filesystem::path&,CameraBindingLeafProfile&,std::string&);
public:
    bool ready() const noexcept {return ready_;}
};
bool prepare_camera_binding_leaves(const std::filesystem::path&,CameraBindingLeafProfile&,std::string&);
// Own map's finite Harry-created camera startup, not its later camera ASL FSM.
struct CastleCameraServiceProfile {
    bool ready=false;
    ActorScriptEntry root_entry, camera_entry;
    ActorD9Descriptor camera_spawn;
    std::uint32_t root_bind_word=0, camera_bind_word=0, camera_order_word=0;
    std::uint32_t player_bind_word=0;
    std::uint32_t camera_continuation_word=0, max_active_actors=0;
    std::string camera_debug_name;
    std::int32_t root_actor_id=-1;
    CameraBindingLeafProfile binding_leaves;
};
struct CameraServiceBindings {
    std::int32_t root_actor_id=-1;   // original78A1C, Harry B4
    std::int32_t camera_actor_id=-1; // original78A28, camera C6
    std::int32_t player_actor_id=-1; // original78A30, Harry C7
    struct CameraWrite {
        enum class Producer { Unknown, SceneReset, C6, B4, C7 } producer=Producer::Unknown;
        std::uint64_t sequence=0;
        std::int32_t actor_id=-1;
        ActorScriptEntry source;
        std::uint64_t owner=0,generation=0,quantum=0;
    } camera_write{},root_write{},player_write{};
};
struct NativeActorRegistry;
struct ActorOrderState { std::int32_t head_actor_id=-1; }; // original78A34
enum class CameraBindCall { RootB4, CameraC6, PlayerC7, HarryRootB4=RootB4, CameraChildC6=CameraC6, HarryPlayerC7=PlayerC7 };
enum class CameraOrderCall { CameraAfterRootEC, ActorBeforeCamera170 };
enum class CameraServiceStatus {
    Ok, RetryTargetMissing, InvalidProfile, InvalidSource, InvalidActor,
    InvalidOrder, UnsupportedSelfTarget, UnsupportedListBoundary, AllocationFailure
};
struct CameraServiceCallResult {
    CameraServiceStatus status=CameraServiceStatus::Ok;
    std::int32_t caller_actor_id=-1, target_actor_id=-1;
    std::uint32_t resume_word=0;
    bool bound=false, reordered=false, retry=false;
};

// Verifies the exact original opcode tables/leaf bodies, Harry's D9 descriptor,
// Camera debug header and B4/C6/C7/EC source sites. EURO1 is read as data only.
bool prepare_castle_camera_service(const std::filesystem::path& original_executable,
    const CastleHubLevelRecords&, CastleCameraServiceProfile&, std::string& error);

// Map-only discovery of the qualified unique Harry creator. No binding/spawn.
bool prepare_harry_camera_creation(const CastleHubLevelRecords&,CastleCameraServiceProfile&,std::string&);
CameraServiceStatus reset_camera_binding_leaves(const CameraBindingLeafProfile&,CameraServiceBindings&,std::string&);
// An unsupported restore preserves cached ID storage but invalidates affected
// receipts. No invented null binding: CA changes camera/player;127 root/player.
CameraServiceStatus invalidate_camera_binding_restore(std::uint32_t opcode,CameraServiceBindings&,std::string&);

// Native reset of these three source binding slots (36D20/30/48 only), not
// execution of the entire original scene-reset routine. Old actor flags remain.
CameraServiceStatus reset_camera_service_bindings(const CastleCameraServiceProfile&,
    CameraServiceBindings&,std::string& error);

// C6 binds the actual initialized camera actor and ORs9C with08000000. B4
// binds the actual Harry root actor and ORs9C with800. Neither modifies pose.
// C7 binds the actual player actor at78A30, with no flag or pose change.
// Historical first-map leaf test adapter. Production uses the cursor/constructor
// checked startup API below; this adapter refuses other map profiles.
CameraServiceStatus apply_camera_binding(const CastleCameraServiceProfile&,
    CameraBindCall, ActorInstance&, CameraServiceBindings&, CameraServiceCallResult&,
    std::string& error);

// EC inserts caller AFTER root in next(+C) traversal;170 inserts caller BEFORE
// camera. The owned vector represents the complete active, uniquely-IDed list.
// A missing binding is original retry: flags2, resume at the same opcode. Success
// resumes after that opcode. A structural refusal changes no actor/list state.
// EC's unguarded null-successor write is outside this finite supported service.
CameraServiceStatus apply_camera_order(const CastleCameraServiceProfile&,
    const CastleHubLevelRecords&, CameraOrderCall, const ActorScriptEntry& call_site,
    std::int32_t caller_actor_id, const CameraServiceBindings&,
    std::vector<ActorInstance>&, ActorOrderState&, CameraServiceCallResult&,
    std::string& error);

struct CameraStartupAdmission {
    bool update_admitted=false;
    std::uint64_t owner=0,generation=0,quantum=0;
    std::int32_t actor_id=-1;
    ActorScriptEntry source;
};
class CameraStartupState {
    bool constructed_=false,ordered_=false;
    std::uint64_t owner_=0,generation_=0,quantum_=0;
    std::int32_t root_=-1,camera_=-1;
    ActorScriptEntry root_entry_,camera_entry_;
    std::uint32_t root_cursor_=0,camera_cursor_=0,camera_metadata_=0;
    bool player_bound_=false,root_bound_=false,camera_bound_=false;
    friend bool begin_harry_camera_startup(const CastleCameraServiceProfile&,const CastleHubLevelRecords&,const CameraStartupAdmission&,NativeActorRegistry&,CameraStartupState&,std::string&);
    friend CameraServiceStatus enter_camera_startup_prologue(const CastleCameraServiceProfile&,const CastleHubLevelRecords&,const CameraStartupAdmission&,NativeActorRegistry&,CameraStartupState&,std::string&);
    friend CameraServiceStatus apply_camera_startup_binding(const CastleCameraServiceProfile&,const CastleHubLevelRecords&,CameraBindCall,const CameraStartupAdmission&,NativeActorRegistry&,CameraStartupState&,CameraServiceBindings&,CameraServiceCallResult&,std::string&);
    friend CameraServiceStatus order_camera_startup(const CastleCameraServiceProfile&,const CastleHubLevelRecords&,const CameraStartupAdmission&,NativeActorRegistry&,CameraStartupState&,const CameraServiceBindings&,CameraServiceCallResult&,std::string&);
public:
    std::int32_t root_id() const noexcept {return root_;}
    std::int32_t camera_id() const noexcept {return camera_;}
    bool ordered() const noexcept {return ordered_;}
    std::uint32_t camera_metadata() const noexcept {return camera_metadata_;}
};
// Actual owned D9 commit initializes private birth/cursor state. These finite
// APIs translate this creator window only; admission does not execute prior Harry
// code or imply complete camera FSM. All refusals preserve output/state/pool.
bool begin_harry_camera_startup(const CastleCameraServiceProfile&,const CastleHubLevelRecords&,const CameraStartupAdmission&,NativeActorRegistry&,CameraStartupState&,std::string&);
CameraServiceStatus enter_camera_startup_prologue(const CastleCameraServiceProfile&,const CastleHubLevelRecords&,const CameraStartupAdmission&,NativeActorRegistry&,CameraStartupState&,std::string&);
CameraServiceStatus apply_camera_startup_binding(const CastleCameraServiceProfile&,const CastleHubLevelRecords&,CameraBindCall,const CameraStartupAdmission&,NativeActorRegistry&,CameraStartupState&,CameraServiceBindings&,CameraServiceCallResult&,std::string&);
CameraServiceStatus order_camera_startup(const CastleCameraServiceProfile&,const CastleHubLevelRecords&,const CameraStartupAdmission&,NativeActorRegistry&,CameraStartupState&,const CameraServiceBindings&,CameraServiceCallResult&,std::string&);
} // namespace hp1native
