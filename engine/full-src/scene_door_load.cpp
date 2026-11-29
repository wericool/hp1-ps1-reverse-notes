#include "scene_door_load.h"
#include <new>
namespace hp1native {
struct SceneDoorLoadAccess {
    static bool ready(const SceneDoorLoadProfile& p){return p.ready_;}
    static const auto& marker(const SceneDoorLoadProfile& p){return p.marker_;}
    static const auto& records(const SceneDoorLoadProfile& p){return p.records_;}
    static auto offset(const SceneDoorLoadProfile& p){return p.door_offset_;}
    static auto count(const SceneDoorLoadProfile& p){return p.count_;}
    static auto& state(OwnedSceneDoorLoad& o){return o.state_;}
};
namespace {bool fail(std::string& e,const char* s){e=s;return false;}}
bool prepare_scene_door_load(const std::filesystem::path& gam,const CastleHubLevelRecords& level,
    SceneDoorLoadProfile& out,std::string& error){
    error.clear();try{
        SceneDoorLoadProfile next;if(!prepare_scene_door_marker(gam,level,next.marker_,error)){return false;}
        CastleHubLevelRecords actual;LevelRecordsError detail;
        if(load_castle_hub_records(level.source,actual,&detail)!=LevelRecordsStatus::Ok||actual.dpsx!=level.dpsx){return fail(error,"Door load fresh own WAD differs");}
        const auto bytes=std::uint64_t(actual.door_records)*84;
        if(bytes>actual.waypoint_offset||actual.waypoint_offset>actual.dpsx.size()){return fail(error,"Door load table extent unavailable");}
        next.count_=actual.door_records;next.door_offset_=actual.waypoint_offset-std::uint32_t(bytes);
        next.records_.assign(actual.dpsx.begin()+next.door_offset_,actual.dpsx.begin()+actual.waypoint_offset);
        next.ready_=true;out=std::move(next);return true;
    }catch(const std::bad_alloc&){return fail(error,"Door load profile host allocation refused");}
}
bool execute_scene_door_load(const SceneDoorLoadProfile& p,const SceneDoorLoadCall& c,
    OwnedSceneDoorLoad& owner,std::string& error){
    error.clear();const auto& old=owner.snapshot();
    if(!SceneDoorLoadAccess::ready(p)||!c.observed||!c.table_publication_observed||c.source_address!=0x189D8||
        !c.generation||c.generation<=old.generation||!c.sequence||c.sequence<=old.last_sequence){
        return fail(error,"Door load actual table/entry/order unavailable");}
    const auto count=SceneDoorLoadAccess::count(p);
    if(!c.count_observed||c.current_count!=count||(count&&!c.table_preimage_observed)){
        return fail(error,"Door load actual count/pristine raw84 preimage unavailable");}
    //Count0 branch skips189E0..189E4 and therefore does not read7B528.
    if(count&&!c.dpsx_base_observed){return fail(error,"Door load current7B528 unavailable");}
    SceneDoorMarkerEffect marker;
    if(!derive_scene_door_marker(SceneDoorLoadAccess::marker(p),c.scene_coordinate,marker,error)){return false;}
    if(c.table_coordinate!=c.scene_coordinate+SceneDoorLoadAccess::offset(p)){
        return fail(error,"Door load actual raw table publication differs");}
    try{
        SceneDoorLoadSnapshot next;next.known=true;next.generation=c.generation;next.last_sequence=c.sequence;
        next.map_identity=marker.map_identity;next.table_coordinate=c.table_coordinate;
        next.next_data_coordinate=c.table_coordinate+84*count; //189DC S1 advance even count0
        next.records=SceneDoorLoadAccess::records(p);next.records_visited=count;next.next_source_address=0x18A48;
        //No source preimage or retained marker capability exists in this
        //bounded prefix yet. Never import prior different-map owner state.
        next.marker_known=marker.writes_marker;next.marker=marker.writes_marker?marker.raw_coordinate:0;
        for(std::uint32_t i=0;i<count;++i){const auto at=std::size_t(i)*84+36;
            auto raw=std::uint32_t(next.records[at])|(std::uint32_t(next.records[at+1])<<8)|
                (std::uint32_t(next.records[at+2])<<16)|(std::uint32_t(next.records[at+3])<<24);
            if(raw){raw+=c.dpsx_base;for(unsigned j=0;j<4;++j){next.records[at+j]=std::uint8_t(raw>>(8*j));}++next.references_relocated;}
        }
        SceneDoorLoadAccess::state(owner)=std::move(next);return true;
    }catch(const std::bad_alloc&){return fail(error,"Door load record host allocation refused");}
}
}
