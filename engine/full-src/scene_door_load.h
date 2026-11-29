#pragma once
#include "scene_door_marker.h"
namespace hp1native {
class SceneDoorLoadProfile {
    SceneDoorMarkerProfile marker_;
    std::vector<std::uint8_t> records_;
    std::uint32_t door_offset_=0,count_=0;
    bool ready_=false;
    friend struct SceneDoorLoadAccess;
    friend bool prepare_scene_door_load(const std::filesystem::path&,const CastleHubLevelRecords&,SceneDoorLoadProfile&,std::string&);
};
struct SceneDoorLoadSnapshot {
    bool known=false,marker_known=false;
    std::uint64_t generation=0,last_sequence=0,map_identity=0;
    std::uint32_t marker=0,table_coordinate=0,next_data_coordinate=0,next_source_address=0;
    std::uint32_t records_visited=0,references_relocated=0;
    std::vector<std::uint8_t> records;
};
class OwnedSceneDoorLoad {
    SceneDoorLoadSnapshot state_;
    friend struct SceneDoorLoadAccess;
    friend struct DpsxLoadPrefixAccess;
public:
    const SceneDoorLoadSnapshot& snapshot() const noexcept{return state_;}
};
struct SceneDoorLoadCall {
    bool observed=false,table_publication_observed=false,dpsx_base_observed=false;
    bool count_observed=false,table_preimage_observed=false;
    std::uint32_t source_address=0,scene_coordinate=0,table_coordinate=0,dpsx_base=0,current_count=0;
    std::uint64_t generation=0,sequence=0;
};
bool prepare_scene_door_load(const std::filesystem::path&,const CastleHubLevelRecords&,SceneDoorLoadProfile&,std::string&);
//189D8 count branch/delay through18A44. Own raw84 record loop, flag8 marker
//publication and nonzero+24 raw32 relocation by current7B528. Stops BEFORE
//42B78; incoming marker remains unknown on no-match. Actual preceding loader
//layout/publication/current count/unmodified raw-table preimage/current7B528
//are explicit observed boundaries, not proven
//by parser success. No current42B60/fullloader/main receipt is minted.
bool execute_scene_door_load(const SceneDoorLoadProfile&,const SceneDoorLoadCall&,OwnedSceneDoorLoad&,std::string&);
}
