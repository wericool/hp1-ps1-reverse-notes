#pragma once
#include "dpsx_load_prefix.h"
#include "level_records.h"
#include "actor_pool_bootstrap.h"
namespace hp1native {
struct QuantumBaseAnimation7D;
// Derived evidence owned by NativeColdSceneContext, whose original scene bytes
// and parsed actor-source DPSX are immutable between explicit source replacement
// operations. Those operations reset this receipt; mutable scene bytes, actor
// fields, animation clocks and membership are NEVER cached here.
// Only the source-owner adapter can issue the receipt after the original full
// hash/equality checks. Generic callers with no receipt retain the old checks.
class NativeAnimationSourceAdmission {
    const DpsxLoadPrefixSnapshot* scene_=nullptr;
    const CastleHubLevelRecords* level_=nullptr;
    const std::uint8_t* original_=nullptr;
    const std::uint8_t* dpsx_=nullptr;
    std::size_t size_=0;
    std::uint64_t scene_generation_=0,pool_generation_=0,map_=0;
    std::uint32_t base_=0;
    std::uint64_t checks_=0,hits_=0;
    friend struct QuantumBaseAnimation7D;
    bool matches(const DpsxLoadPrefixSnapshot& scene,const CastleHubLevelRecords& level,const ActorPoolBootstrapSnapshot& pool)const noexcept{
        return scene_==&scene&&level_==&level&&scene.known&&scene.base==base_&&scene.heap_generation==scene_generation_&&
            pool.generation==pool_generation_&&pool.map_identity==map_&&scene.original_bytes.size()==size_&&level.dpsx.size()==size_&&
            scene.original_bytes.data()==original_&&level.dpsx.data()==dpsx_;
    }
    void remember(const DpsxLoadPrefixSnapshot& scene,const CastleHubLevelRecords& level,const ActorPoolBootstrapSnapshot& pool)noexcept{
        scene_=&scene;level_=&level;original_=scene.original_bytes.data();dpsx_=level.dpsx.data();size_=level.dpsx.size();
        scene_generation_=scene.heap_generation;pool_generation_=pool.generation;map_=pool.map_identity;base_=scene.base;
    }
public:
    void reset()noexcept{scene_=nullptr;level_=nullptr;original_=nullptr;dpsx_=nullptr;}
    std::uint64_t full_checks()const noexcept{return checks_;}
    std::uint64_t hits()const noexcept{return hits_;}
};
}
