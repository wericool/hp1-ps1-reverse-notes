#include "native_actor_selector.h"
#include <fstream>
namespace hp1native { namespace {
struct Word {std::uint32_t address,value;};
constexpr Word guards[]={
    {0x4009Cu,0x8C820004u},
    {0x400A0u,0x00000000u},
    {0x400A4u,0x2443FFFCu},
    {0x400A8u,0xAC830004u},
    {0x400ACu,0x8C8300DCu},
    {0x400B0u,0x8C48FFFCu},
    {0x400B4u,0x10600026u},
    {0x400B8u,0x3C070001u},
    {0x400BCu,0x34E78000u},
    {0x400C0u,0x24090880u},
    {0x400C4u,0x240A1000u},
    {0x400C8u,0x8C8600DCu},
    {0x400CCu,0x00000000u},
    {0x400D0u,0x8CC200A4u},
    {0x400D4u,0x00000000u},
    {0x400D8u,0x00481024u},
    {0x400DCu,0x14400003u},
    {0x400E0u,0x00000000u},
    {0x400E4u,0x15000014u},
    {0x400E8u,0x00000000u},
    {0x400ECu,0x10C40012u},
    {0x400F0u,0x00000000u},
    {0x400F4u,0x10A00008u},
    {0x400F8u,0x00000000u},
    {0x400FCu,0x8CC300A0u},
    {0x40100u,0x00000000u},
    {0x40104u,0x00671024u},
    {0x40108u,0x1047000Bu},
    {0x4010Cu,0x30620880u},
    {0x40110u,0x10490009u},
    {0x40114u,0x00000000u},
    {0x40118u,0x8CC2009Cu},
    {0x4011Cu,0x00000000u},
    {0x40120u,0x30420004u},
    {0x40124u,0x14400004u},
    {0x40128u,0x00000000u},
    {0x4012Cu,0x8C820004u},
    {0x40130u,0x08010057u},
    {0x40134u,0xAC4A0000u},
    {0x40138u,0x8C8200DCu},
    {0x4013Cu,0x00000000u},
    {0x40140u,0x8C42000Cu},
    {0x40144u,0x00000000u},
    {0x40148u,0x1440FFDFu},
    {0x4014Cu,0xAC8200DCu},
    {0x40150u,0x8C820004u},
    {0x40154u,0x00000000u},
    {0x40158u,0xAC400000u},
    {0x4015Cu,0x24420004u},
    {0x40160u,0x03E00008u},
    {0x40164u,0xAC820004u},
    {0x40168u,0x27BDFFE8u},
    {0x4016Cu,0x3C020008u},
    {0x40170u,0x8C428A34u},
    {0x40174u,0x00002821u},
    {0x40178u,0xAFBF0010u},
    {0x4017Cu,0x0C010027u},
    {0x40180u,0xAC8200DCu},
    {0x40184u,0x8FBF0010u},
    {0x40188u,0x00000000u},
    {0x4018Cu,0x03E00008u},
    {0x40190u,0x27BD0018u},
    {0x40194u,0x27BDFFE8u},
    {0x40198u,0xAFBF0010u},
    {0x4019Cu,0x8C8200DCu},
    {0x401A0u,0x00000000u},
    {0x401A4u,0x10400006u},
    {0x401A8u,0x00002821u},
    {0x401ACu,0x8C42000Cu},
    {0x401B0u,0x0C010027u},
    {0x401B4u,0xAC8200DCu},
    {0x401B8u,0x08010075u},
    {0x401BCu,0x00000000u},
    {0x401C0u,0x8C820004u},
    {0x401C4u,0x00000000u},
    {0x401C8u,0xAC400000u},
    {0x401CCu,0x24420004u},
    {0x401D0u,0xAC820004u},
    {0x401D4u,0x8FBF0010u},
    {0x401D8u,0x00000000u},
    {0x401DCu,0x03E00008u},
    {0x401E0u,0x27BD0018u},
    {0x3CB38u,0x8E220004u},
    {0x3CB3Cu,0x8E030160u},
    {0x3CB40u,0x0800F711u},
    {0x3CB44u,0xAC430000u},
    {0x3D104u,0x26040034u},
    {0x3D108u,0x0C011509u},
    {0x3D10Cu,0x26250034u},
    {0x3D110u,0x8E230004u},
    {0x3D114u,0x0800F701u},
    {0x3D118u,0xAC620000u},
    {0x3DE94u,0x27BDFFE8u},
    {0x3DE98u,0x00A03021u},
    {0x3DE9Cu,0xAFBF0010u},
    {0x3DEA0u,0x8C8500DCu},
    {0x3DEA4u,0x0C00F23Cu},
    {0x3DEA8u,0x00000000u},
    {0x3DEACu,0x8FBF0010u},
    {0x3DEB0u,0x00000000u},
    {0x3DEB4u,0x03E00008u},
    {0x3DEB8u,0x27BD0018u},
    {0x3C8F0u,0x27BDFFE0u},
    {0x3C8F4u,0xAFB10014u},
    {0x3C8F8u,0x00808821u},
    {0x3C8FCu,0xAFB00010u},
    {0x3C900u,0x00A08021u},
    {0x3C904u,0x2CC200B2u},
    {0x3C908u,0x104004D0u},
    {0x3C90Cu,0xAFBF0018u},
    {0x3C910u,0x3C020007u},
    {0x3C914u,0x24426750u},
    {0x3C918u,0x00061880u},
    {0x3C91Cu,0x00621821u},
    {0x3C920u,0x8C620000u},
    {0x3C924u,0x00000000u},
    {0x3C928u,0x00400008u},
    {0x3C92Cu,0x00000000u},
    {0x3DC04u,0x24630004u},
    {0x3DC08u,0x0800F713u},
    {0x3DC0Cu,0xAE230004u},
    {0x3DC4Cu,0x8FBF0018u},
    {0x3DC50u,0x8FB10014u},
    {0x3DC54u,0x8FB00010u},
    {0x3DC58u,0x03E00008u},
    {0x3DC5Cu,0x27BD0020u},
    {0x6B5FCu,0x00040168u},
    {0x6B600u,0x00040194u},
    {0x767BCu,0x0003CB38u},
    {0x76888u,0x0003D104u},
    {0x6B88Cu,0x0003DE94u},
};
constexpr std::uint32_t routine_words[]={0x00000044u,0x000B0041u,0x00000045u,0x00800000u,0x00000189u,0x001B0014u,0x001B0024u,0x00000044u,0x0000004Eu,0x00130014u,0x000B0004u,0x00090014u,0x004E0024u,0x000C0004u,0x0000004Fu,0x00040014u,0x00810007u,0x000B0041u,0x004E0024u,0x000C0041u,0x00080016u,0x004E0024u,0x40000044u,0x0000004Fu,0x00040014u,0x00810007u,0x000B0041u,0x004E0024u,0x000C0041u,0x00000045u,0x00800000u,0x0000018Au,0xFFE50015u,0x000000B2u};
constexpr std::size_t routine_word_count=sizeof(routine_words)/sizeof(*routine_words);
// The routine's own words are the original program's shape and stay LITERAL.
// Only its LOCATION inside the map is map data.
constexpr std::uint32_t script_name_table_terminator=0xCDCDCDCDu;
// Entry byte of the cutscene-trigger program inside its own script bank; this is
// the original program's shape, not a scene value.
constexpr std::uint32_t selector_entry_byte=0x12Cu;
bool routine_at(const std::vector<std::uint32_t>& words,std::size_t at){
    if(at+routine_word_count>words.size())return false;
    for(std::size_t i=0;i<routine_word_count;++i)if(words[at+i]!=routine_words[i])return false;
    return true;
}
bool words_equal_dpsx(const CastleHubLevelRecords& level,const LevelScriptRecord& script){
    if(script.payload.size!=script.words.size()*4u)return false;
    if(script.payload.offset>level.dpsx.size()||script.payload.size>level.dpsx.size()-script.payload.offset)return false;
    for(std::size_t i=0;i<script.words.size();++i){
        const std::uint8_t* p=level.dpsx.data()+script.payload.offset+i*4u;
        const std::uint32_t raw=std::uint32_t(p[0])|(std::uint32_t(p[1])<<8)|
            (std::uint32_t(p[2])<<16)|(std::uint32_t(p[3])<<24);
        if(script.words[i]!=raw)return false;
    }
    return true;
}
struct SelectorSite {std::size_t bank=0,word=0;};
}
const char* selector_script_reason(SelectorScriptStatus status) noexcept {
    switch(status){
    case SelectorScriptStatus::Ok: return "ok";
    case SelectorScriptStatus::ScriptBanksUnavailable: return "Original selector script banks unavailable";
    case SelectorScriptStatus::RoutineSiteAbsent: return "Original selector routine absent from every script program start";
    case SelectorScriptStatus::RoutineSiteAmbiguous: return "Original selector routine site ambiguous";
    case SelectorScriptStatus::ScriptWordsDiffer: return "Original selector script words differ from the owned DPSX bytes";
    }
    return "unknown";
}
SelectorScriptStatus discover_selector_script(const CastleHubLevelRecords& level,
    SelectorScriptSite& output,std::string& error) {
    error.clear();
    if(level.scripts.empty()){
        error=selector_script_reason(SelectorScriptStatus::ScriptBanksUnavailable);
        return SelectorScriptStatus::ScriptBanksUnavailable;
    }
    // A selector routine SITE is a debug-name-table terminator immediately
    // followed by the exact routine: that is the bank's OWN program start.
    std::vector<SelectorSite> sites;
    for(std::size_t bank=0;bank<level.scripts.size();++bank){
        const auto& words=level.scripts[bank].words;
        for(std::size_t w=0;w+1<words.size();++w)
            if(words[w]==script_name_table_terminator&&routine_at(words,w+1))sites.push_back({bank,w+1});
    }
    if(sites.empty()){
        error=selector_script_reason(SelectorScriptStatus::RoutineSiteAbsent);
        return SelectorScriptStatus::RoutineSiteAbsent;
    }
    std::size_t chosen=0;
    if(sites.size()>1u){
        // Several banks carry the routine (T1L1M001 banks 0/13, T1L3M003 banks
        // 1/21). The map's OWN cutscene-trigger actor - the actor entering its
        // own script bank at the program entry - names the generic script.
        unsigned named=0;
        for(std::size_t k=0;k<sites.size();++k)
            for(const auto& actor:level.actors)
                if(std::size_t(actor.script_index)==sites[k].bank&&actor.entry_byte_offset==selector_entry_byte){
                    ++named;chosen=k;break;
                }
        if(named!=1u){
            error=selector_script_reason(SelectorScriptStatus::RoutineSiteAmbiguous);
            return SelectorScriptStatus::RoutineSiteAmbiguous;
        }
    }
    unsigned in_bank=0;
    for(const auto& site:sites)if(site.bank==sites[chosen].bank)++in_bank;
    if(in_bank!=1u){
        error=selector_script_reason(SelectorScriptStatus::RoutineSiteAmbiguous);
        return SelectorScriptStatus::RoutineSiteAmbiguous;
    }
    const auto& script=level.scripts[sites[chosen].bank];
    if(!words_equal_dpsx(level,script)){
        error=selector_script_reason(SelectorScriptStatus::ScriptWordsDiffer);
        return SelectorScriptStatus::ScriptWordsDiffer;
    }
    SelectorScriptSite result;result.ready=true;
    result.script_index=sites[chosen].bank;result.routine_word=sites[chosen].word;
    output=result;error.clear();return SelectorScriptStatus::Ok;
}
bool prepare_native_actor_selector(const std::filesystem::path& path,
    const CastleHubLevelRecords& level,NativeActorSelectorProfile& output,std::string& error) {
    error.clear();
    SelectorScriptSite site;
    const auto site_status=discover_selector_script(level,site,error);
    NativeActorSelectorProfile result;
    if(site_status==SelectorScriptStatus::Ok){
        result.script_index=site.script_index;result.routine_word=site.routine_word;
        result.script_payload_offset=level.scripts[site.script_index].payload.offset;
        result.trigger_program_present=true;result.absent_reason="";
        error.clear();
    } else if(site_status==SelectorScriptStatus::RoutineSiteAbsent){
        // TYPED ABSENCE, decided BY THE MAP with the SAME exact whole-word search.
        // The routine occurs at NO offset of NO bank here, so the map is not
        // credited with one and no other map's program is substituted. The reason
        // string is the accessor's own static literal, kept for the report.
        result.trigger_program_present=false;
        result.absent_reason=selector_script_reason(site_status);
        error.clear();
    } else {
        // ScriptBanksUnavailable / RoutineSiteAmbiguous / ScriptWordsDiffer are
        // NOT absences: they stay hard refusals with their own names.
        return false;
    }
    if(!prepare_actor_selector_distance(path,result.distance,error))return false;
    std::ifstream file(path,std::ios::binary);
    if(!file){error="Cannot open original selector source";return false;}
    for(const auto& guard:guards) {
        file.seekg(0x800+guard.address-0x10000);unsigned char bytes[4]{};
        if(!file.read(reinterpret_cast<char*>(bytes),4)){error="Truncated original selector source";return false;}
        const auto w=std::uint32_t(bytes[0])|(std::uint32_t(bytes[1])<<8)|
            (std::uint32_t(bytes[2])<<16)|(std::uint32_t(bytes[3])<<24);
        if(w!=guard.value){error="Original selector consumer changed at "+std::to_string(guard.address);return false;}
    }
    // ready is TRUE only when the map's own bytes carry the routine: an absent
    // trigger program is published as trigger_program_present=false, ready=false,
    // and the CONSUMER (select_native_actor) refuses BY NAME if it is ever asked
    // to select for such a map. The executable guards above ran either way.
    result.ready=(site_status==SelectorScriptStatus::Ok);
    output=result;return true;
}
NativeActorSelectorStatus select_native_actor(const NativeActorSelectorProfile& p,
    const NativeActorSelectorObservation& o,NativeActorSelectorResult& output,std::string& error) {
    using Status=NativeActorSelectorStatus;error.clear();
    if(!p.ready||!p.distance.ready){
        // CONSUMER POLICY: a map that carries no trigger program cannot be asked
        // to select. Refuse BY NAME with the map's own measured reason; never
        // substitute another map's selector program.
        if(!p.trigger_program_present&&p.absent_reason&&*p.absent_reason)
            error=std::string("Selector trigger program unbound: ")+p.absent_reason;
        else error="Selector profile unavailable";
        return Status::InvalidProfile;
    }
    if(!o.complete_current_normal_pool){error="Actual complete current normal pool required";return Status::IncompletePool;}
    if(o.actors.size()>65535||o.parent_actor_id<0){error="Invalid selector parent/pool";return Status::InvalidList;}
    // Validate all links and uniqueness before exposing any selection result.
    for(std::size_t i=0;i<o.actors.size();++i) {
        if(o.actors[i].actor_id<0){error="Invalid normal actor ID";return Status::InvalidList;}
        for(std::size_t j=0;j<i;++j)if(o.actors[i].actor_id==o.actors[j].actor_id){error="Duplicate normal actor";return Status::InvalidList;}
    }
    std::vector<bool> seen(o.actors.size(),false);NativeActorSelectorResult r;
    auto cursor=o.normal_head;
    while(cursor!=-1) {
        std::size_t index=0;while(index<o.actors.size()&&o.actors[index].actor_id!=cursor)++index;
        if(index==o.actors.size()||seen[index]){error="Broken or cyclic normal list";return Status::InvalidList;}
        seen[index]=true;++r.visited;const auto& a=o.actors[index];cursor=a.next_actor_id;
        if(a.actor_id==o.parent_actor_id||(a.flags_9c&4u))continue;
        if(!a.category_known){error="Current source A4 category required";return Status::MissingCategory;}
        if(!(a.category_a4&0x800000u))continue;
        if(!a.selector_field_known){error="Current source raw160 required";return Status::MissingSelectorField;}
        if(a.selector_field_160)continue;
        std::int32_t metric=0;
        if(!actor_selector_distance(p.distance,a.position,o.parent_position,metric))return Status::InvalidProfile;
        ++r.distance_calls;
        if(metric<(r.selected_actor_id==-1?16384:r.selected_metric)){
            r.selected_actor_id=a.actor_id;r.selected_metric=metric;
            r.selected_metric_written=true;
        }
    }
    if(r.visited!=o.actors.size()){error="Unlinked actors in complete normal pool";return Status::InvalidList;}
    r.final_cursor=-1;output=r;return Status::Ok;
}
}
