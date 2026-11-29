#pragma once
#include "camera_service.h"
#include "camera_program_site.h"
#include "source_angles.h"
#include "terrain_collision.h"
#include <array>
#include <string>

namespace hp1native {

// Original ordinary Camera helper978..A84, called at1230 via11FC when!(global2&1).
// This is a finite native terrain-clearance service, not the camera ASL FSM.
class CameraReleaseClearanceProfile {
public:
    bool ready=false;
    ActorScriptEntry camera_entry;
    std::array<std::int16_t,4096> sine{}; // original6C940
    bool qualified() const noexcept {return ready&&source_qualified_;}
    const CameraProgramSite& source_site() const noexcept {return source_site_;}
    bool matches_source(const CastleHubLevelRecords&) const;
private:
    bool source_qualified_=false;
    std::uint64_t source_digest_=0;
    CameraProgramSite source_site_;
    friend bool prepare_camera_release_clearance(const std::filesystem::path&,
        const CastleHubLevelRecords&,CameraReleaseClearanceProfile&,std::string&);
};
enum class CameraReleaseClearanceStatus {
    Ok, InvalidProfile, InvalidSource, InvalidCamera, IncompleteNormalList,
    InvalidContext, UnsupportedPhysicsFlags, UnsupportedDynamicCandidate,
    TerrainRefusal, ArithmeticFailure, IterationLimit
};
struct CameraReleaseCollisionState {
    std::int32_t floor_height=0, floor_auxiliary_height=0;
    // Static +14/+1C and dynamic +18/+1D are independently written by C0.
    std::int32_t floor_dynamic_auxiliary_height=0;
    std::uint8_t floor_surface=14, floor_auxiliary_surface=14, wall_material=14;
    std::uint8_t floor_dynamic_auxiliary_surface=14;
    std::uint16_t flags=0;
    std::int16_t floor_piece=-2, wall_angle=-1;
    std::int32_t floor_face=-1;
    bool floor_height_known=false, wall_angle_known=false;
};
struct CameraReleaseWorld {
    const TerrainCollision* terrain=nullptr;
    const SourceAngleTable* angles=nullptr;
    const CastleHubLevelRecords* level=nullptr; // dynamic model collision counts
    const std::vector<ActorInstance>* normal_actors=nullptr;
    std::int32_t normal_head=-1;
    // Caller must supply its complete actual normal pool, not a selected set.
    // Original43A78/44AB8 traverse78A34 only, not the special pool.
    bool normal_pool_complete=false;
};
enum class CameraReleaseQuery { FloorC0, Wall1B6 };
struct CameraReleaseQueryState {
    ActorInstancePose pose;
    CameraReleaseCollisionState collision;
};
struct CameraReleaseQueryEvidence {
    CameraReleaseQuery query=CameraReleaseQuery::FloorC0;
    std::uint32_t original_handler=0, tested_pieces=0, tested_faces=0;
    std::uint32_t wall_contacts=0;
    std::int32_t blocking_actor_id=-1;
    bool static_query_executed=false, dynamic_gates_checked=false;
};
// Source C0 temporarily clears9C40000 before42CC8;1B6 calls44068 directly.
// Both use the actual previousXYZ for wall geometry. Existing parsed static
// terrain queries supply the real results. Any eligible dynamic actor refuses;
// no required dynamic floor/wall branch is silently skipped. The finite domain
// excludes9C100000/200000 (early-query/ceiling effects). Refusal is atomic.
CameraReleaseClearanceStatus query_camera_release_contacts(
    const CameraReleaseClearanceProfile&,const CameraReleaseWorld&,
    const ActorInstance& camera,CameraReleaseQuery,
    const CameraReleaseQueryState&,CameraReleaseQueryState&,
    CameraReleaseQueryEvidence&,std::string& error);

inline constexpr std::size_t max_camera_release_samples=256;
struct CameraReleaseSample {
    std::int32_t distance=0;
    ActorInstancePose candidate;
    std::uint8_t floor_surface=14;
    std::int16_t wall_angle=-1;
    bool wall_query_executed=false, stopped_by_wall=false;
};
struct CameraReleaseClearanceResult {
    bool completed=false, pose_restored=false;
    std::int32_t camera_actor_id=-1;
    std::uint32_t source_helper_byte=0x978;
    // Exact inputs identify which post1100 context this result belongs to.
    ActorInstancePose input_pose, restored_pose;
    ActorInstanceBackupPose backup_pose;
    std::array<std::int32_t,4> input_globals{}; //21,56,25,57
    std::int32_t local9_after=0, global21_after=0;
    CameraReleaseCollisionState collision_after; //70 restores pose ONLY
    std::array<CameraReleaseSample,max_camera_release_samples> samples{};
    std::uint32_t sample_count=0, floor_queries=0, wall_queries=0;
};
bool prepare_camera_release_clearance(const std::filesystem::path& executable,
    const CastleHubLevelRecords&,CameraReleaseClearanceProfile&,
    std::string& error);
// Requires the actual owned ordinary Camera instance and post1100 globals; local9 initially
// becomes0. The six pose fields are restored at70, while probe collision state
// persists. SurfaceE000 subtracts409 (source1C4), not an increment. The ordinary
// path increments409/clamps atg21-1024; the finalg21 islocal9+1024.
// Returns owned data/evidence only: does not apply actor/globals/renderer writes.
CameraReleaseClearanceStatus run_camera_release_clearance(
    const CameraReleaseClearanceProfile&,const CameraReleaseWorld&,
    const ActorInstance& camera,const std::array<std::int32_t,256>& globals,
    const CameraReleaseCollisionState&,CameraReleaseClearanceResult&,
    std::string& error);

} //namespace hp1native
