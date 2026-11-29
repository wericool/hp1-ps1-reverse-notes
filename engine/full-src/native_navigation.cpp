#include "native_navigation.h"
#include <cmath>
#include <limits>

namespace hp1native {
TerrainStatus navigate_native_step(const TerrainCollision& terrain, const TerrainPosition& from,
                                  std::int32_t dx, std::int32_t dz, std::uint32_t flags,
                                  const NativeNavigationPolicy& policy, NativeNavigationStep& output,
                                  TerrainError* error) noexcept {
    auto invalid=[&](const char* stage) {
        if(error)*error={TerrainStatus::InvalidArgument,0,stage};
        return TerrainStatus::InvalidArgument;
    };
    if(std::int64_t(dx)*dx+std::int64_t(dz)*dz>128ll*128ll || policy.radius<0 || policy.radius>4096 ||
       policy.maximum_step<0 || policy.maximum_step>4096)return invalid("native_control_policy");
    TerrainPosition proposed=from;
    for(unsigned axis=0;axis<3;axis+=2) {
        const auto next=std::int64_t(from[axis])+(axis==0?dx:dz);
        if(next<std::numeric_limits<std::int32_t>::min()||next>std::numeric_limits<std::int32_t>::max())
            return invalid("position_overflow");
        proposed[axis]=static_cast<std::int32_t>(next);
    }
    NativeNavigationStep result;result.position=from;
    // Resolve again after pushout so a corner cannot retain penetration from
    // a previous candidate. This iteration policy is native, not recovered.
    for(unsigned iteration=0;iteration<4;++iteration) {
        TerrainWallQuery query;query.previous=from;query.position=proposed;
        query.actor_flags=flags;query.radius=policy.radius;query.vertical_offset=policy.wall_height_offset;
        TerrainWallContacts walls;
        const auto status=query_terrain_walls(terrain,query,walls,error);
        if(status!=TerrainStatus::Ok)return status;
        result.wall_contacts+=static_cast<std::uint32_t>(walls.contacts.size());
        if(walls.contacts.empty())break;
        for(unsigned axis=0;axis<3;axis+=2) {
            const auto corrected=std::int64_t(proposed[axis])+walls.average_correction[axis];
            if(corrected<std::numeric_limits<std::int32_t>::min()||corrected>std::numeric_limits<std::int32_t>::max())
                return invalid("pushout_overflow");
            proposed[axis]=static_cast<std::int32_t>(corrected);
        }
    }
    TerrainVerticalQuery ground;ground.position=proposed;ground.actor_flags=flags;
    ground.vertical_bias=policy.ground_bias;
    TerrainVerticalContacts contacts;
    const auto status=query_terrain_vertical(terrain,ground,contacts,error);
    if(status==TerrainStatus::OutOfBounds) {result.rejected_missing_floor=true;output=result;if(error)*error={};return TerrainStatus::Ok;}
    if(status!=TerrainStatus::Ok)return status;
    result.floor=contacts.floor_below_probe;
    if(!result.floor.found)result.rejected_missing_floor=true;
    else if(std::abs(std::int64_t(result.floor.height)-from[1])>policy.maximum_step)result.rejected_height=true;
    else {proposed[1]=result.floor.height;result.position=proposed;result.accepted=true;}
    output=result;
    if(error)*error={};
    return TerrainStatus::Ok;
}
}
