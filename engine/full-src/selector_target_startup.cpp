#include "selector_target_startup.h"
#include "selector_target_scene.h"
#include <cstddef>
#include <cstdint>
#include <fstream>
namespace hp1native { namespace {
struct Word {std::uint32_t pc,value;};
constexpr Word guards[]={
    {0x3F10Cu,0x8C820000u},
    {0x3F110u,0x00000000u},
    {0x3F114u,0x24430004u},
    {0x3F118u,0xAC830000u},
    {0x3F11Cu,0x8C430004u},
    {0x3F120u,0x24420008u},
    {0x3F124u,0xAC820000u},
    {0x3F128u,0x00431021u},
    {0x3F12Cu,0x03E00008u},
    {0x3F130u,0xAC820020u},
    {0x3E7B0u,0x8C820000u},
    {0x3E7B4u,0x8C830004u},
    {0x3E7B8u,0x8C450000u},
    {0x3E7BCu,0x24420004u},
    {0x3E7C0u,0xAC650000u},
    {0x3E7C4u,0x24630004u},
    {0x3E7C8u,0xAC820000u},
    {0x3E7CCu,0x03E00008u},
    {0x3E7D0u,0xAC830004u},
    {0x3E8F4u,0x00052880u},
    {0x3E8F8u,0x8C820008u},
    {0x3E8FCu,0x8C830004u},
    {0x3E900u,0x00A22821u},
    {0x3E904u,0x8CA20000u},
    {0x3E908u,0x00000000u},
    {0x3E90Cu,0xAC620000u},
    {0x3E910u,0x24630004u},
    {0x3E914u,0x03E00008u},
    {0x3E918u,0xAC830004u},
    {0x3E91Cu,0x27BDFFE8u},
    {0x3E920u,0xAFB00010u},
    {0x3EC38u,0x27BDFFE8u},
    {0x3EC3Cu,0xAFB00010u},
    {0x3EC40u,0x00808021u},
    {0x3EC44u,0x00A03021u},
    {0x3EC48u,0xAFBF0014u},
    {0x3EC4Cu,0x0C00F158u},
    {0x3EC50u,0x02002821u},
    {0x3EC54u,0x8E040004u},
    {0x3EC58u,0x00000000u},
    {0x3EC5Cu,0x2483FFFCu},
    {0x3EC60u,0xAE030004u},
    {0x3EC64u,0x8C83FFFCu},
    {0x3EC68u,0x00000000u},
    {0x3EC6Cu,0xAC430000u},
    {0x3EC70u,0x8FBF0014u},
    {0x3EC74u,0x8FB00010u},
    {0x3EC78u,0x03E00008u},
    {0x3EC7Cu,0x27BD0018u},
    {0x3C560u,0x27BDFFE8u},
    {0x3C564u,0xAFB00010u},
    {0x3C568u,0x00A08021u},
    {0x3C56Cu,0x24C3FFFFu},
    {0x3C570u,0x2C6200AFu},
    {0x3C574u,0x104000D9u},
    {0x3C578u,0xAFBF0014u},
    {0x3C57Cu,0x3C020007u},
    {0x3C580u,0x24426490u},
    {0x3C584u,0x00031880u},
    {0x3C588u,0x00621821u},
    {0x3C58Cu,0x8C620000u},
    {0x3C590u,0x00000000u},
    {0x3C594u,0x00400008u},
    {0x3C598u,0x00000000u},
    {0x3C604u,0x24020001u},
    {0x3C608u,0x3C010008u},
    {0x3C60Cu,0xAC22BA68u},
    {0x3C610u,0x0800F238u},
    {0x3C614u,0x260200A4u},
    {0x3C618u,0x0800F238u},
    {0x3C61Cu,0x26020160u},
    {0x6B8FCu,0x0003EC38u},
    {0x764F4u,0x0003C604u},
    {0x764F8u,0x0003C618u},
};
// THE SELECTOR-TARGET STARTUP SITE IS DISCOVERED BY THE SHARED ACCESSOR.
//
// This module used to own a private copy of the discovery. The scene identity
// (bank index, entry byte, payload offset/size and the entering actor) is ONE
// concept for the whole selector_target_* family, so the single implementation
// lives in selector_target_scene.cpp and every family module reads it from
// there. The nine program words and the bank byte offsets of the scene program
// remain literal there because they are ASSET invariants, not one map data.
using StartupSite=SelectorTargetSceneSite;
bool discover(const CastleHubLevelRecords& level,StartupSite& site,std::string& error) {
    const auto status=discover_selector_target_scene(level,site,error);
    return status==SelectorTargetSceneStatus::ProgramPresent&&site.program_ready;
}
}
bool prepare_selector_target_startup(const std::filesystem::path& path,
    const CastleHubLevelRecords& level,SelectorTargetStartupProfile& output,std::string& error) {
    error.clear();
    StartupSite site;
    if(!discover(level,site,error))return false;
    std::ifstream f(path,std::ios::binary);
    if(!f){error="Cannot open original actor63 startup consumers";return false;}
    for(const auto& g:guards){
        f.seekg(0x800+g.pc-0x10000);unsigned char b[4]{};
        if(!f.read(reinterpret_cast<char*>(b),4)){error="Truncated actor63 startup consumer";return false;}
        const auto w=std::uint32_t(b[0])|(std::uint32_t(b[1])<<8)|(std::uint32_t(b[2])<<16)|(std::uint32_t(b[3])<<24);
        if(w!=g.value){error="Original actor63 startup consumer changed";return false;}
    }
    output.ready=true;return true;
}
SelectorTargetStartupStatus apply_selector_target_startup(const SelectorTargetStartupProfile& p,
    const CastleHubLevelRecords& l,bool admitted,std::uint64_t quantum,
    ActorInstance& actor,std::uint32_t& category,bool& dirty,
    SelectorTargetStartupState& state,std::string& error) {
    using Status=SelectorTargetStartupStatus;error.clear();
    if(!p.ready){error="Actor63 startup profile absent";return Status::InvalidProfile;}
    StartupSite site;
    if(!discover(l,site,error))return Status::InvalidSource;
    if(state.prefix_applied)return Status::AlreadyApplied;
    if(state.source_byte!=site.entry_byte||state.metadata_known){error="Actor63 startup cursor is not fresh";return Status::InvalidState;}
    // The caller's actor id is its own identity; WHICH map actor record it names,
    // and whether that record enters THIS map's startup site, comes from the map.
    if(actor.actor_id<0||std::size_t(actor.actor_id)>=l.actors.size()){
        error="Actual normal actor63 constructor/locals required";return Status::InvalidActor;}
    const auto& record=l.actors[std::size_t(actor.actor_id)];
    if(record.script_index!=site.script_index||record.entry_byte_offset!=site.entry_byte||
       (record.locals&0xFFFFu)!=7||record.triggers!=1||record.parameters.size()!=4){
        error="Actual actor is not this map's startup site entry";return Status::InvalidActor;}
    if(actor.entry.script_index!=site.script_index||actor.entry.word_offset!=site.entry_byte/4||
       actor.entry.dpsx_offset!=site.entry_dpsx_offset()||
       !actor.normal_defaults_initialized||
       actor.construction_pool!=ActorInstance::ConstructionPool::Normal||
       actor.locals.size()!=7||actor.locals[0]!=0||!actor.stream_selector_fields_known){
        error="Actual normal actor63 constructor/locals required";return Status::InvalidActor;
    }
    if(!admitted)return Status::NotAdmitted;
    // Atomic finite source stores; no allocation or fallible work after here.
    category=0x800000;dirty=true;actor.selector_field_160=0;
    state.metadata_dpsx_offset=site.metadata_dpsx_offset();state.metadata_known=true;
    state.source_byte=site.cursor_after_prefix();state.dispatch_quantum=quantum;state.prefix_applied=true;
    return Status::Ok;
}
}
