#include "actual_cutscene_program_site.h"
#include <algorithm>
#include <cstring>
namespace hp1native { namespace {
std::int32_t signed_word(std::uint32_t bits){std::int32_t value;std::memcpy(&value,&bits,4);return value;}
std::uint64_t hash(const std::uint8_t* bytes,std::size_t size){
    std::uint64_t h=14695981039346656037ull;while(size--)h=(h^*bytes++)*1099511628211ull;return h;
}
bool valid(const CastleHubLevelRecords& level,const LevelScriptRecord& bank){
    if(bank.payload.size%4||bank.words.size()!=bank.payload.size/4||bank.payload.offset>level.dpsx.size()||
       bank.payload.size>level.dpsx.size()-bank.payload.offset)return false;
    for(std::size_t i=0;i<bank.words.size();++i)for(unsigned b=0;b<4;++b)
        if(std::uint8_t(bank.words[i]>>(8*b))!=level.dpsx[bank.payload.offset+i*4+b])return false;
    return true;
}
bool named(const CastleHubLevelRecords& level,const LevelScriptRecord& bank){
    constexpr char name[]="ActualCutScene";
    if(bank.payload.size<sizeof(name))return false;
    const auto* bytes=level.dpsx.data()+bank.payload.offset;
    for(std::size_t i=0;i+sizeof(name)<=bank.payload.size;++i)
        if((!i||!bytes[i-1])&&!std::memcmp(bytes+i,name,sizeof(name)))return true;
    return false;
}
bool child_descriptor_shape(const LevelScriptRecord& bank,std::size_t i){
    return i+8<=bank.words.size()&&bank.words[i]==0xB1&&bank.words[i+2]==0xD9&&
        bank.words[i+3]==1&&bank.words[i+4]==46&&bank.words[i+5]==0&&
        bank.words[i+6]==0x8000&&bank.words[i+7]==0;
}
}
ActualCutsceneProgramPresence discover_actual_cutscene_program(const CastleHubLevelRecords& level,
    ActualCutsceneProgramSite& output,std::string& error){
    using P=ActualCutsceneProgramPresence;error.clear();
    const auto fail=[&](P status,const char* reason){error=reason;return status;};
    for(std::size_t i=0;i<level.scripts.size();++i){
        const auto& s=level.scripts[i];if(!valid(level,s))return fail(P::InvalidLevel,"ActualCutScene own word/extent provenance differs");
        for(std::size_t j=0;j<i;++j){const auto& b=level.scripts[j];
            if(s.payload.size&&b.payload.size&&std::uint64_t(s.payload.offset)<std::uint64_t(b.payload.offset)+b.payload.size&&
               std::uint64_t(b.payload.offset)<std::uint64_t(s.payload.offset)+s.payload.size)
                return fail(P::InvalidLevel,"ActualCutScene script banks overlap");
        }
    }
    std::size_t selected=level.scripts.size();
    for(std::size_t i=0;i<level.scripts.size();++i){const auto& s=level.scripts[i];
        // Same-size unknowns conservatively refuse rather than masquerade as absence.
        if(s.payload.size!=0x17AC&&!named(level,s))continue;
        if(selected!=level.scripts.size())return fail(P::Ambiguous,"Multiple ActualCutScene program candidates");
        selected=i;
    }
    if(selected==level.scripts.size()){
        for(const auto& s:level.scripts)for(std::size_t i=0;i<s.words.size();++i)
            if(child_descriptor_shape(s,i))return fail(P::InvalidLevel,"ActualCutScene-shaped creator lacks owned program");
        return fail(P::Absent,"ActualCutScene program absent");
    }
    const auto& bank=level.scripts[selected];
    if(bank.payload.size!=0x17AC||hash(level.dpsx.data()+bank.payload.offset,bank.payload.size)!=0xE9D4B0D2DB1EF518ull)
        return fail(P::UnsupportedProgram,"ActualCutScene complete common program differs");
    if(bank.words[0x11F0/4]!=0xCF||bank.words[0x11F4/4]!=0xE2)
        return fail(P::UnsupportedProgram,"ActualCutScene own CF metadata header differs");
    const auto metadata=std::int64_t(0x11FC)+signed_word(bank.words[0x11F8/4]);
    constexpr char name[]="ActualCutScene";
    if(metadata!=0x177||metadata<0||std::uint64_t(metadata)+sizeof(name)>bank.payload.size||
       std::memcmp(level.dpsx.data()+bank.payload.offset+metadata,name,sizeof(name)))
        return fail(P::UnsupportedProgram,"ActualCutScene exact own metadata differs");
    ActualCutsceneProgramSite site;site.payload=bank.payload.offset;site.metadata_dpsx=bank.payload.offset+std::uint32_t(metadata);
    if(resolve_actor_script_entry(level,bank.payload.offset+0x11F0,site.entry)!=ActorInstantiationStatus::Ok||site.entry.script_index!=selected)
        return fail(P::InvalidLevel,"ActualCutScene entry ownership differs");
    for(std::size_t i=0;i<level.actors.size();++i){const auto& a=level.actors[i];
        if(a.entry_offset==site.entry.dpsx_offset){
            if(a.script_index!=selected||a.entry_byte_offset!=0x11F0)
                return fail(P::InvalidLevel,"ActualCutScene static owner provenance differs");
            site.static_entry_owners.push_back(std::uint32_t(i));
        }
    }
    for(std::size_t si=0;si<level.scripts.size();++si){const auto& s=level.scripts[si];
        for(std::size_t i=0;i+3<=s.words.size();++i){
            if(child_descriptor_shape(s,i)&&s.words[i+1]!=site.entry.dpsx_offset)
                return fail(P::InvalidLevel,"ActualCutScene-shaped creator targets another entry");
            if(s.words[i]!=0xB1||s.words[i+1]!=site.entry.dpsx_offset||s.words[i+2]!=0xD9)continue;
            ActorD9Descriptor descriptor;
            if(!child_descriptor_shape(s,i)||decode_actor_d9(level,std::uint32_t(si),std::uint32_t(i+2),s.words[i+1],descriptor)!=ActorInstantiationStatus::Ok)
                return fail(P::UnsupportedProgram,"ActualCutScene own creator descriptor differs");
            site.creation_sites.push_back(descriptor);
        }
    }
    output=std::move(site);return P::Present;
}
} //namespace hp1native
