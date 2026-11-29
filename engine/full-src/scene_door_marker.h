#pragma once
#include "level_records.h"
namespace hp1native {
class SceneDoorMarkerProfile {
    std::vector<std::array<std::uint32_t,2>> records_; //Own DPSX offset, raw u16+1E.
    std::uint64_t map_identity_=0;
    bool ready_=false;
    friend bool prepare_scene_door_marker(const std::filesystem::path&,const CastleHubLevelRecords&,SceneDoorMarkerProfile&,std::string&);
    friend bool derive_scene_door_marker(const SceneDoorMarkerProfile&,std::uint32_t,struct SceneDoorMarkerEffect&,std::string&);
};
struct SceneDoorMarkerEffect {
    bool writes_marker=false;
    std::uint32_t raw_coordinate=0,record_index=0,dpsx_offset=0;
    std::uint64_t map_identity=0;
};
bool prepare_scene_door_marker(const std::filesystem::path&,const CastleHubLevelRecords&,SceneDoorMarkerProfile&,std::string&);
//Exact conditional last-selected raw84-byte record from189EC..18A10. This
//pure native effect does not establish actual loader entry/relocation or mint
//an owned current78AD4 receipt. A no-match preserves the prior source word:
//writes_marker=false is NOT known zero. No other loader field is mutated.
bool derive_scene_door_marker(const SceneDoorMarkerProfile&,std::uint32_t scene_coordinate,SceneDoorMarkerEffect&,std::string&);
}
