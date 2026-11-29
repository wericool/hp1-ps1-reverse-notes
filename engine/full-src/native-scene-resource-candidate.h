#pragma once
#include <cstdint>
#include <string>
namespace hp1native {
struct NativeSceneResourceReport {
    bool loaded=false,resource_only=true,isolated_arena_policy=true;
    bool old_scene_released=false,gameplay_activated=false,actor_storage_prepared=false;
    std::uint32_t actor_next_source_pc=0;
    bool static_records_prepared=false,vm_snapshots_prepared=false;
    std::uint32_t static_records=0,constructed=0,skipped=0,pool_exhausted=0,unknown_temporary_outputs=0;
    std::uint64_t source_progress_revision=0,source_request_revision=0;
    std::uint32_t loader_return=0,map_header=0;
    std::string filename;
    const char* phase="source admission";
};
}
