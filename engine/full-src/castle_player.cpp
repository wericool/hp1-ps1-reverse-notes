#include "castle_player.h"
#include <algorithm>
#include <cstring>
#include <utility>
namespace hp1native {
namespace {
// Original0x36B5C instantiates EVERY actor record; no player index is selected
// at load time. Binding is done by the level's own script: ASL opcode0xC7
// (dispatch table0x6AFD8+op*4, slot0x6B2F4, handler0x3BEF0) stores the
// executing actor at RAM0x78A30. The actor is therefore DISCOVERED here rather
// than assumed to be record13/script11. The literal startup anchors below stay
// as the acceptance test, so a bank word that is merely an operand (0xC7 sits
// off the entry path in the Quidditch/broom/minecart banks) can never be
// accepted by the scan alone.
bool bank_carries_player_bind(std::vector<std::pair<std::size_t,bool>>& cache,
                              const CastleHubLevelRecords& level,std::size_t script_index) {
    for(const auto& known:cache)if(known.first==script_index)return known.second;
    const auto& words=level.scripts[script_index].words;
    const bool found=std::find(words.begin(),words.end(),std::uint32_t(0xC7))!=words.end();
    cache.emplace_back(script_index,found);
    return found;
}
bool validate_player_schedule(const CastleHubLevelRecords& level,const ActorArchive& assets,
                              std::size_t actor_index,CastlePlayerBinding& output,std::string& error) {
    auto refuse=[&](const char* message){error=message;return false;};
    if(actor_index>=level.actors.size()||level.actors[actor_index].script_index>=level.scripts.size())
        return refuse("Unsupported CastleHub player record");
    const auto& actor=level.actors[actor_index];const auto& script=level.scripts[actor.script_index];
    const std::size_t entry=actor.entry_byte_offset/4;
    if(entry+0x254/4>=script.words.size())return refuse("Truncated player startup anchors");
    if(script.words[entry]!=0xCF)return refuse("Player debug header changed");
    std::int32_t displacement;const auto bits=script.words[entry+2];
    std::memcpy(&displacement,&bits,sizeof(bits));
    const auto name_offset=std::int64_t((entry+3)*4)+displacement;
    constexpr char name[]="HarryPotter";
    if(name_offset<0||std::uint64_t(name_offset)+sizeof(name)>script.words.size()*4)
        return refuse("Player name range is invalid");
    for(std::size_t i=0;i<sizeof(name);++i) {
        const auto byte=std::size_t(name_offset)+i;
        if(((script.words[byte/4]>>((byte%4)*8))&255)!=static_cast<unsigned char>(name[i]))
            return refuse("Player script identity differs");
    }
    // B1/3E810 resolves a DPSX reference; packed41/3EC80 stores local67.
    // Later packed04/3E8F4 reads67;54/3EDB8 stores model pointer at actor+C8.
    // Render1F6AC reads+C8 at1F8A4. These anchors are source-proven, not a
    // scan that treats arbitrary operands as opcodes.
    if(script.words[entry+3]!=0xB1||script.words[entry+5]!=0x00430041||
       script.words[entry+0x18C/4]!=0x00430004||script.words[entry+0x190/4]!=0x54)
        return refuse("Player model assignment/consumer anchors differ");
    const auto model_offset=script.words[entry+4];
    std::size_t model=assets.models.size();
    for(std::size_t i=0;i<assets.models.size();++i)
        if(assets.models[i].source.offset>=assets.dpsx.offset &&
           assets.models[i].source.offset-assets.dpsx.offset==model_offset){model=i;break;}
    if(model==assets.models.size()||model>=level.models.size()||level.models[model].header.offset!=model_offset)
        return refuse("Player model reference has no matching original header");
    CastlePlayerBinding next;next.actor_id=static_cast<std::uint32_t>(actor_index);
    next.script_id=actor.script_index;
    next.model_id=static_cast<std::uint32_t>(model);next.model_header_offset=model_offset;
    next.reference_instruction_offset=script.payload.offset+actor.entry_byte_offset+12;
    next.store_instruction_offset=next.reference_instruction_offset+8;
    next.model_consumer_offset=script.payload.offset+actor.entry_byte_offset+0x190;
    next.source_pose=actor.pose;
    // Harry startupA4 ORs actor+9C;14C pops XYZ into collision offsets,
    // field3D sets radius and field34 sets height. Confirmed EU handlers:
    //3BA40,3BB84,3C67C,3C670. Decode actual operands after checking call shape.
    if(script.words[entry+0x194/4]!=0xA4 ||
       script.words[entry+0x1D4/4]!=0x00000044 ||
       (script.words[entry+0x1D8/4]&65535)!=0x44 ||
       script.words[entry+0x1DC/4]!=0x00000044 ||
       script.words[entry+0x1E0/4]!=0x14C ||
       (script.words[entry+0x1E4/4]&65535)!=0x44 ||
       script.words[entry+0x1E8/4]!=0x003D0040 ||
       (script.words[entry+0x1EC/4]&65535)!=0x44 ||
       script.words[entry+0x1F0/4]!=0x00340040)
        return refuse("Player collision setter anchors differ");
    auto argument=[](std::uint32_t word) {const auto value=word>>16;return value<32768?std::int32_t(value):std::int32_t(value)-65536;};
    next.startup_collision_flags=script.words[entry+0x198/4];
    next.collision_flags_instruction_offset=script.payload.offset+actor.entry_byte_offset+0x194;
    next.collision_setup_instruction_offset=script.payload.offset+actor.entry_byte_offset+0x1D4;
    next.collision_vertical_offset=static_cast<std::int16_t>(argument(script.words[entry+0x1D8/4]));
    next.collision_radius=argument(script.words[entry+0x1E4/4]);
    next.collision_height=argument(script.words[entry+0x1EC/4]);
    if(next.collision_radius<=0||next.collision_radius>4096||next.collision_height<=0||next.collision_height>8192)
        return refuse("Player collision dimensions are outside native query bounds");
    // Static script11+3158 /38598 enables the distinct actor+A0 bit2.
    // Constructor348B0 clears+A0; later script modes may disable it again.
    if(script.words[entry+0x254/4]!=0x00010031)
        return refuse("Player interaction startup setter differs");
    next.startup_interaction_enabled=true;
    next.interaction_instruction_offset=script.payload.offset+actor.entry_byte_offset+0x254;
    for(std::size_t i=0;i<next.clip_references.size();++i) {
        const auto word=entry+0x78/4+i*3;
        if(script.words[word]!=0xB1||script.words[word+2]!=((76+i)<<16|0x41))
            return refuse("Player clip reference/store anchors differ");
        const auto offset=script.words[word+1];
        const auto instruction=script.payload.offset+static_cast<std::uint32_t>(word*4);
        if(offset==0) {
            // TYPED ABSENCE, not a relaxed match and not a fabricated clip. The
            // store opcode and immediate above were still compared EXACTLY, so
            // this is the map's own 0xB1 <0> 0x41 <76+i> site. 0x3E824/0x3E830
            // load DPSX_base and add with no zero branch, so the loaded word is
            // DPSX_base+0 and no shipped animation starts there (measured
            // minimum 39760): the local is left UNBOUND. A consumer that needs
            // the clip still refuses by name; the binding itself must not, or
            // every consumer would be denied by a value none of them requires.
            CastlePlayerClipReference absent;
            absent.local_slot=static_cast<std::uint32_t>(76+i);absent.animation_id=unbound_player_clip;
            absent.header_offset=offset;absent.reference_instruction_offset=instruction;absent.unbound=true;
            next.clip_references[i]=absent;++next.unbound_clip_references;continue;
        }
        std::size_t clip=assets.animations.size();
        for(std::size_t a=0;a<assets.animations.size();++a)
            if(assets.animations[a].source.offset>=assets.dpsx.offset &&
               assets.animations[a].source.offset-assets.dpsx.offset==offset){clip=a;break;}
        if(clip==assets.animations.size()||clip>=level.animations.size()||level.animations[clip].entire.offset!=offset)
            return refuse("Player clip reference has no matching original header");
        next.clip_references[i]={static_cast<std::uint32_t>(76+i),static_cast<std::uint32_t>(clip),offset,
            instruction};
    }
    output=next;return true;
}
} // namespace
bool resolve_castle_player(const CastleHubLevelRecords& level,const ActorArchive& assets,
                          CastlePlayerBinding& output,std::string& error) {
    error.clear();
    std::vector<std::pair<std::size_t,bool>> bank_cache;
    std::vector<std::size_t> candidates;
    for(std::size_t i=0;i<level.actors.size();++i) {
        const auto script_index=static_cast<std::size_t>(level.actors[i].script_index);
        if(script_index>=level.scripts.size())continue;
        if(bank_carries_player_bind(bank_cache,level,script_index))candidates.push_back(i);
    }
    if(candidates.empty()){error="No actor script bank carries the player bind opcode 0xC7";return false;}
    CastlePlayerBinding found;
    bool accepted=false;
    std::string first_refusal;
    for(const auto actor_index:candidates) {
        CastlePlayerBinding next;std::string reason;
        if(validate_player_schedule(level,assets,actor_index,next,reason)) {
            if(accepted){error="Several actor scripts satisfy the player startup schedule";return false;}
            accepted=true;found=next;
        } else if(first_refusal.empty()) first_refusal=std::move(reason);
    }
    if(!accepted){error=first_refusal.empty()?"Unsupported CastleHub player record":first_refusal;return false;}
    output=found;return true;
}
}
