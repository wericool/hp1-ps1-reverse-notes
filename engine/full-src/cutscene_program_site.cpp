#include "cutscene_program_site.h"
#include <algorithm>
#include <cstring>
namespace hp1native { namespace {
std::uint64_t fnv(const std::uint8_t* p,std::size_t n){std::uint64_t h=14695981039346656037ull;while(n--)h=(h^*p++)*1099511628211ull;return h;}
std::uint32_t word(const std::uint8_t* p){return std::uint32_t(p[0])|(std::uint32_t(p[1])<<8)|(std::uint32_t(p[2])<<16)|(std::uint32_t(p[3])<<24);}
} // namespace
CutsceneProgramPresence discover_cutscene_program_site(const CastleHubLevelRecords& level,
    CutsceneProgramSite& output,std::string& error) {
    error.clear();
    const auto fail=[&](CutsceneProgramPresence status,const char* why){error=why;return status;};
    constexpr char name[]="CutSceneTrigger";
    constexpr std::uint32_t prefix[]={8,0xa5a000,0xffffff54u,6,0x45,0};
    CutsceneProgramSite site;bool found=false;
    for(std::size_t i=0;i<level.scripts.size();++i){
        const auto& s=level.scripts[i];
        if(s.payload.size%4||s.words.size()!=s.payload.size/4||s.payload.offset>level.dpsx.size()||
           s.payload.size>level.dpsx.size()-s.payload.offset)
            return fail(CutsceneProgramPresence::InvalidLevel,"Cutscene own bank extent differs");
        for(std::size_t j=0;j<s.words.size();++j)if(word(level.dpsx.data()+s.payload.offset+j*4)!=s.words[j])
            return fail(CutsceneProgramPresence::InvalidLevel,"Cutscene own bank word provenance differs");
        for(std::size_t j=0;j<i;++j){const auto& other=level.scripts[j];
            if(s.payload.size&&other.payload.size&&std::uint64_t(s.payload.offset)<std::uint64_t(other.payload.offset)+other.payload.size&&
               std::uint64_t(other.payload.offset)<std::uint64_t(s.payload.offset)+s.payload.size)
                return fail(CutsceneProgramPresence::InvalidLevel,"Cutscene bank ownership overlaps");
        }
    }
    for(std::size_t i=0;i<level.scripts.size();++i){const auto& s=level.scripts[i];
        const auto begin=level.dpsx.begin()+s.payload.offset,end=begin+s.payload.size;
        bool named=false;
        // Exact complete metadata name; DoorCutSceneTrigger is a different program.
        for(auto at=begin;at!=end;){
            const auto hit=std::search(at,end,name,name+sizeof(name));
            if(hit==end)break;
            if(hit==begin||*(hit-1)==0){named=true;break;}
            at=hit+1;
        }
        for(std::size_t at=0;!named&&at+3<=s.words.size();++at){
            if(s.words[at]!=0xcf||s.words[at+1]!=0xe2)continue;
            std::int32_t rel;const auto raw=s.words[at+2];std::memcpy(&rel,&raw,4);
            const auto meta=std::int64_t(at*4+12)+rel;
            if(meta>=0&&std::uint64_t(meta)+sizeof(name)<=s.payload.size&&
               !std::memcmp(level.dpsx.data()+s.payload.offset+meta,name,sizeof(name)))named=true;
        }
        const bool shaped=s.words.size()>=6&&std::equal(std::begin(prefix),std::end(prefix),s.words.begin());
        if(!named&&!shaped)continue;
        if(found)return fail(CutsceneProgramPresence::Ambiguous,"Multiple CutSceneTrigger program banks");
        if(s.payload.size!=0x420)return fail(CutsceneProgramPresence::UnsupportedProgram,"CutSceneTrigger program size differs");
        const auto* b=level.dpsx.data()+s.payload.offset;
        // All thirteen original banks share these complete spans. Only the two
        // B1 child-entry operands at330/3AC vary with the map's own allocation.
        if(fnv(b,0x330)!=0x201ce494619a3047ull||fnv(b+0x334,0x78)!=0xd8642b278fc8e47bull||
           fnv(b+0x3b0,0x70)!=0x26d5af80031d9ee2ull)
            return fail(CutsceneProgramPresence::UnsupportedProgram,"CutSceneTrigger shared program bytes differ");
        std::int32_t displacement;const auto bits=s.words[0x134/4];std::memcpy(&displacement,&bits,4);
        const auto metadata=std::int64_t(0x138)+displacement;
        if(metadata<0||std::uint64_t(metadata)+sizeof(name)>s.payload.size||std::memcmp(b+metadata,name,sizeof(name)))
            return fail(CutsceneProgramPresence::UnsupportedProgram,"CutSceneTrigger own CF metadata differs");
        ActorInstantiationError e;
        if(resolve_actor_script_entry(level,s.payload.offset+0x12c,site.entry,&e)!=ActorInstantiationStatus::Ok||site.entry.script_index!=i)
            return fail(CutsceneProgramPresence::InvalidLevel,"CutSceneTrigger entry ownership differs");
        if(decode_actor_d9(level,static_cast<std::uint32_t>(i),0x334/4,s.words[0x330/4],site.first_spawn,&e)!=ActorInstantiationStatus::Ok||
           decode_actor_d9(level,static_cast<std::uint32_t>(i),0x3b0/4,s.words[0x3ac/4],site.second_spawn,&e)!=ActorInstantiationStatus::Ok)
            return fail(CutsceneProgramPresence::UnsupportedProgram,"CutSceneTrigger own D9 descriptor differs");
        site.payload=s.payload.offset;site.metadata_dpsx=s.payload.offset+static_cast<std::uint32_t>(metadata);found=true;
    }
    if(!found)return fail(CutsceneProgramPresence::Absent,"CutSceneTrigger program absent from every map bank");
    for(std::size_t i=0;i<level.actors.size();++i){const auto& a=level.actors[i];
        if(a.script_index!=site.entry.script_index||a.entry_byte_offset!=site.entry.word_offset*4)continue;
        if(a.entry_offset!=site.entry.dpsx_offset)
            return fail(CutsceneProgramPresence::InvalidLevel,"CutSceneTrigger static entry ownership differs");
        site.static_entry_owners.push_back(static_cast<std::uint32_t>(i));
    }
    output=std::move(site);return CutsceneProgramPresence::Present;
}
} // namespace hp1native
