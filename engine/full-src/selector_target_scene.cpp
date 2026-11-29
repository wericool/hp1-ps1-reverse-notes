#include "selector_target_scene.h"

namespace hp1native { namespace {
// THE SELECTOR-TARGET STARTUP PROGRAM IS AN ASSET INVARIANT. These nine words
// are the target actor instructions before its ED dispatch (see the accepted
// r62 stage); the displaced operands inside them that vary per map are the
// map OWN data and are NOT read here.
constexpr std::uint32_t startup_program[]={
    0x000000CFu,0x000000E2u,0xFFFFFC48u,0x00000045u,0x00800000u,
    0x001A0040u,0x00000004u,0x001B0040u,0x000000EDu};
constexpr std::size_t startup_program_words=sizeof(startup_program)/sizeof(*startup_program);
bool begins(const std::vector<std::uint32_t>& words,std::size_t at) {
    if(at+startup_program_words>words.size())return false;
    for(std::size_t i=0;i<startup_program_words;++i)if(words[at+i]!=startup_program[i])return false;
    return true;
}
std::uint32_t raw32(const std::uint8_t* p) {
    return std::uint32_t(p[0])|(std::uint32_t(p[1])<<8)|(std::uint32_t(p[2])<<16)|(std::uint32_t(p[3])<<24);
}
}

const char* selector_target_scene_reason(SelectorTargetSceneStatus status) noexcept {
    switch(status) {
    case SelectorTargetSceneStatus::ProgramPresent:
        return "selector target scene present in this map";
    case SelectorTargetSceneStatus::ProgramAbsent:
        return "Original selector target startup program absent from every script bank";
    case SelectorTargetSceneStatus::ProgramAmbiguous:
        return "Original selector target startup program is not unique in this map";
    case SelectorTargetSceneStatus::EntryActorAbsent:
        return "Original selector target startup program is not a map actor entry";
    case SelectorTargetSceneStatus::EntryActorShapeDiffers:
        return "Original selector target startup actor shape differs";
    case SelectorTargetSceneStatus::EntryActorAmbiguous:
        return "Original selector target scene entry actor is ambiguous in this map";
    case SelectorTargetSceneStatus::BankPayloadMalformed:
        return "Original selector target scene bank payload shape differs";
    }
    return "Original selector target scene status unknown";
}

SelectorTargetSceneStatus discover_selector_target_scene(const CastleHubLevelRecords& level,
    SelectorTargetSceneSite& output,std::string& error) {
    output=SelectorTargetSceneSite{};error.clear();
    if(level.scripts.empty()) {
        error="Selector target scene script banks absent";
        return SelectorTargetSceneStatus::ProgramAbsent;
    }
    std::size_t hits=0,bank=0,at=0;
    for(std::size_t b=0;b<level.scripts.size();++b) {
        const auto& words=level.scripts[b].words;
        for(std::size_t w=0;w<words.size();++w) {
            if(!begins(words,w))continue;
            ++hits;bank=b;at=w;
        }
    }
    if(hits==0) {
        error=selector_target_scene_reason(SelectorTargetSceneStatus::ProgramAbsent);
        return SelectorTargetSceneStatus::ProgramAbsent;
    }
    output.present=true;
    if(hits>1) {
        error=selector_target_scene_reason(SelectorTargetSceneStatus::ProgramAmbiguous);
        return SelectorTargetSceneStatus::ProgramAmbiguous;
    }
    if(at>0x3FFFFFFFu) {
        error="Original selector target startup program entry is out of range";
        return SelectorTargetSceneStatus::BankPayloadMalformed;
    }
    const std::uint32_t entry_byte=std::uint32_t(at)*4u;
    const auto& record=level.scripts[bank];
    std::size_t entry_actors=0,first=0;
    bool shape_differs=false;
    for(std::size_t i=0;i<level.actors.size();++i) {
        const auto& actor=level.actors[i];
        if(actor.script_index!=bank||actor.entry_byte_offset!=entry_byte)continue;
        if(actor.parameters.size()!=4u||(actor.locals&0xFFFFu)!=7u||actor.triggers!=1u) {
            shape_differs=true;continue;
        }
        if(entry_actors==0)first=i;
        ++entry_actors;
    }
    if(shape_differs) {
        error=selector_target_scene_reason(SelectorTargetSceneStatus::EntryActorShapeDiffers);
        return SelectorTargetSceneStatus::EntryActorShapeDiffers;
    }
    if(entry_actors==0) {
        error=selector_target_scene_reason(SelectorTargetSceneStatus::EntryActorAbsent);
        return SelectorTargetSceneStatus::EntryActorAbsent;
    }
    if(record.payload.size!=record.words.size()*4u) {
        error="Original selector target startup bank payload extent differs";
        return SelectorTargetSceneStatus::BankPayloadMalformed;
    }
    if(record.payload.offset>level.dpsx.size()||
       record.payload.size>level.dpsx.size()-record.payload.offset) {
        error="Original selector target startup bank payload is absent from DPSX";
        return SelectorTargetSceneStatus::BankPayloadMalformed;
    }
    for(std::size_t i=0;i<record.words.size();++i) {
        if(raw32(level.dpsx.data()+record.payload.offset+i*4u)!=record.words[i]) {
            error="Original selector target startup bank payload bytes differ";
            return SelectorTargetSceneStatus::BankPayloadMalformed;
        }
    }
    output.script_index=bank;output.entry_byte=entry_byte;
    output.payload_offset=record.payload.offset;output.payload_size=record.payload.size;
    output.entry_actors=entry_actors;output.actor_index=first;
    if(entry_actors>1) {
        error=selector_target_scene_reason(SelectorTargetSceneStatus::EntryActorAmbiguous);
        return SelectorTargetSceneStatus::EntryActorAmbiguous;
    }
    output.program_ready=true;error.clear();
    return SelectorTargetSceneStatus::ProgramPresent;
}
}
