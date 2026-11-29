#pragma once
#include "level_records.h"
#include <cstddef>
#include <cstdint>
#include <string>

namespace hp1native {
// THE SELECTOR-TARGET WAYPOINT ROUTE IS SCENE PLACEMENT DATA, READ FROM THE MAP.
//
// The five selector_target_* siblings used to demand the SAME route 156..158 and
// the SAME 36 literal record bytes, which are one map's data. MEASURED (r64,
// analysis/native/npc-optional-r64/route_measure.txt) over all eight single-entry
// scene carriers:
//   * the chain FORM is identical in ALL EIGHT - the raw next word chains
//     i -> i+1 and terminates in 0, the raw previous word is always 0,
//     next_index/previous_index are -1 exactly at the two ends, and
//     value == signed32(raw+32); 8/8 chain, value and pose forms hold;
//   * the LENGTH and every NUMBER differ - routes of 1, 2, 2, 2, 3, 3, 6 and 6
//     waypoints, first indices 64/53/67/75/85/122/166/156; only T1L1M001 and
//     T1L4M006 have a 3-waypoint route, and only T1L1M001 has first == 156.
// Therefore the route is READ from the scene entry actor's OWN first..last chain
// instead of being demanded. A map whose route does not have the measured form
// refuses BY NAME and is never substituted from another map.
inline std::uint32_t selector_target_route_raw32(const std::uint8_t* b) {
    return std::uint32_t(b[0])|(std::uint32_t(b[1])<<8)|(std::uint32_t(b[2])<<16)|(std::uint32_t(b[3])<<24);
}
inline std::int32_t selector_target_route_signed(std::uint32_t value) {
    return std::int32_t(value<=0x7fffffffu?std::int64_t(value):std::int64_t(value)-0x100000000ll);
}
// Validates THIS actor's own first..last waypoint chain in THIS map and nothing
// else. Returns the measured form or a typed named reason.
inline bool discover_selector_target_route(const CastleHubLevelRecords& level,
    std::int32_t first,std::int32_t last,std::string& reason) {
    if(first<0||last<first||std::size_t(last)>=level.waypoints.size()) {
        reason="Selector target scene waypoint route is absent or out of range";
        return false;
    }
    for(std::int32_t i=first;i<=last;++i) {
        const auto& waypoint=level.waypoints[std::size_t(i)];
        if(waypoint.raw.size()<36u||waypoint.offset!=level.waypoint_offset+std::uint32_t(i)*36u||
           waypoint.offset>level.dpsx.size()||waypoint.raw.size()>level.dpsx.size()-waypoint.offset) {
            reason="Selector target scene waypoint route provenance differs";
            return false;
        }
        for(std::size_t j=0;j<waypoint.raw.size();++j)
            if(waypoint.raw[j]!=level.dpsx[waypoint.offset+j]) {
                reason="Selector target scene waypoint route provenance differs";
                return false;
            }
        const auto next_raw=selector_target_route_raw32(waypoint.raw.data());
        const auto previous_raw=selector_target_route_raw32(waypoint.raw.data()+4);
        if(previous_raw!=0u||next_raw!=(i==last?0u:std::uint32_t(i+1))||
           waypoint.previous_index!=(i==first?-1:i-1)||waypoint.next_index!=(i==last?-1:i+1)||
           waypoint.value!=selector_target_route_signed(selector_target_route_raw32(waypoint.raw.data()+32))) {
            reason="Selector target scene waypoint route form differs";
            return false;
        }
    }
    reason.clear();
    return true;
}
} // namespace hp1native
