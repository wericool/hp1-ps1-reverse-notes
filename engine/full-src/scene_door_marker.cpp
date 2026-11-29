#include "scene_door_marker.h"
#include "word_arena.h"
#include <new>
namespace hp1native {
namespace {
bool fail(std::string& e,const char* s){e=s;return false;}
std::uint64_t digest(const std::vector<std::uint8_t>& b){std::uint64_t h=14695981039346656037ULL;for(auto x:b){h=(h^x)*1099511628211ULL;}return h;}
}
bool prepare_scene_door_marker(const std::filesystem::path& gam,const CastleHubLevelRecords& level,
    SceneDoorMarkerProfile& out,std::string& error){
    error.clear();try{
        //Existing qualifier checks the entire original Europe GAM size/FNV,
        //not an unchecked ready flag or a caller-provided instruction span.
        WordArenaProfile source;if(!prepare_word_arena(gam,source,error)){return false;}
        CastleHubLevelRecords actual;LevelRecordsError detail;
        if(load_castle_hub_records(level.source,actual,&detail)!=LevelRecordsStatus::Ok||actual.dpsx!=level.dpsx){
            return fail(error,"Scene marker own WAD binding differs");}
        const auto bytes=std::uint64_t(actual.door_records)*84;
        if(bytes>actual.waypoint_offset||actual.waypoint_offset>actual.dpsx.size()){
            return fail(error,"Scene marker raw84 table extent unavailable");}
        const auto begin=actual.waypoint_offset-std::uint32_t(bytes);SceneDoorMarkerProfile next;
        for(std::uint32_t i=0;i<actual.door_records;++i){
            const auto at=begin+84*i;const auto flags=std::uint32_t(actual.dpsx[at+30])|(std::uint32_t(actual.dpsx[at+31])<<8);
            next.records_.push_back({at,flags});
        }
        next.map_identity_=digest(actual.dpsx);next.ready_=true;out=std::move(next);return true;
    }catch(const std::bad_alloc&){return fail(error,"Scene marker profile host allocation refused");}
}
bool derive_scene_door_marker(const SceneDoorMarkerProfile& p,std::uint32_t scene,
    SceneDoorMarkerEffect& out,std::string& error){
    error.clear();const auto segment=scene&0xE0000000u,physical=scene&0x1FFFFFFFu;
    if(!p.ready_||(scene&3)||(segment!=0&&segment!=0x80000000u&&segment!=0xA0000000u)||physical<0x88744){
        return fail(error,"Scene marker qualified profile/scene coordinate unavailable");}
    SceneDoorMarkerEffect next;next.map_identity=p.map_identity_;
    for(std::size_t i=0;i<p.records_.size();++i){const auto& row=p.records_[i];
        if(std::uint64_t(physical)+row[0]+84>0x200000){return fail(error,"Scene marker raw84 table outside source RAM: modern extent refusal");}
        if(row[1]&8u){next.writes_marker=true;next.record_index=std::uint32_t(i);next.dpsx_offset=row[0];next.raw_coordinate=scene+row[0];}
    }
    out=next;return true;
}
}
