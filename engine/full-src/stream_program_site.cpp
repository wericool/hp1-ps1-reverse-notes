#include "stream_program_site.h"
#include <algorithm>
#include <cstring>
namespace hp1native { namespace {
std::int32_t signed_word(std::uint32_t bits) { std::int32_t value; std::memcpy(&value,&bits,4); return value; }
std::uint64_t fnv(const std::uint8_t* bytes,std::size_t count) {
    std::uint64_t hash=14695981039346656037ull;
    while(count--) hash=(hash^*bytes++)*1099511628211ull;
    return hash;
}
bool valid(const CastleHubLevelRecords& l,const LevelScriptRecord& s) {
    if(s.payload.size%4 || s.words.size()!=s.payload.size/4 ||
       s.payload.offset>l.dpsx.size() || s.payload.size>l.dpsx.size()-s.payload.offset) return false;
    for(std::size_t i=0;i<s.words.size();++i) for(unsigned j=0;j<4;++j)
        if(std::uint8_t(s.words[i]>>(8*j))!=l.dpsx[s.payload.offset+i*4+j]) return false;
    return true;
}
} // namespace
StreamProgramStatus discover_stream_program_site(const CastleHubLevelRecords& l,
    StreamProgramSite& output,std::string& error) {
    error.clear();
    const auto fail=[&](StreamProgramStatus status,const char* reason){error=reason;return status;};
    constexpr std::uint32_t table[]={8,0xa29000,0xfffffffau,8,0x44e000,0xfffffff5u,
        8,0x75000,0xffffffd3u,4,0x45,4096,1,0x45,8192,29,0x45,12288,34,0x45,16384,61};
    constexpr char name[]="SpawnableMusicStreamer";
    std::size_t candidates=0; StreamProgramSite site;
    for(std::size_t index=0;index<l.scripts.size();++index) {
        const auto& s=l.scripts[index];
        if(!valid(l,s)) return fail(StreamProgramStatus::InvalidLevel,"Stream program own extent/word provenance differs");
        const auto begin=l.dpsx.begin()+s.payload.offset, end=begin+s.payload.size;
        const bool named=std::search(begin,end,name,name+sizeof(name))!=end;
        const bool shaped=s.words.size()>=22 && std::equal(std::begin(table),std::end(table),s.words.begin());
        if(!named && !shaped) continue;
        if(++candidates>1) return fail(StreamProgramStatus::Ambiguous,"Multiple Stream program banks");
        if(s.payload.size!=0x5a4 || fnv(l.dpsx.data()+s.payload.offset,s.payload.size)!=0xfa9321e09b446dbeull)
            return fail(StreamProgramStatus::Unsupported,"Stream program shared bytes differ");
        site.payload=s.payload.offset;
        ActorInstantiationError failure;
        if(resolve_actor_script_entry(l,s.payload.offset+0x414,site.entry,&failure)!=ActorInstantiationStatus::Ok || site.entry.script_index!=index)
            return fail(StreamProgramStatus::InvalidLevel,"Stream entry ownership differs");
        const auto metadata=std::int64_t(0x414)+12+signed_word(s.words[0x41c/4]);
        if(metadata<0 || std::uint64_t(metadata)+sizeof(name)>s.payload.size ||
           std::memcmp(l.dpsx.data()+s.payload.offset+metadata,name,sizeof(name)))
            return fail(StreamProgramStatus::Unsupported,"Stream CF metadata differs");
        site.metadata_dpsx=s.payload.offset+std::uint32_t(metadata);
        for(unsigned slot=0;slot<3;++slot) {
            const std::uint32_t p=(0x420+slot*12)/4;
            // Original 0C uses second operand P+2, in word units.
            const auto record=std::int64_t(p)+2+signed_word(s.words[p+1]);
            if(s.words[p]!=0x0c || s.words[p+2]!=slot || record<0 || std::uint64_t(record)+3>s.words.size())
                return fail(StreamProgramStatus::Unsupported,"Stream own 0C record differs");
            const auto callback=std::int64_t(p)+2+signed_word(s.words[record+2]);
            if(callback<0 || std::uint64_t(callback)>=s.words.size() || s.words[record]!=8)
                return fail(StreamProgramStatus::Unsupported,"Stream own 0C callback differs");
            site.inbox[slot]={s.words[record],s.words[record+1],s.payload.offset+std::uint32_t(callback)*4,0};
        }
    }
    if(!candidates) return fail(StreamProgramStatus::Absent,"Stream program absent from map");
    for(std::size_t index=0;index<l.scripts.size();++index) {
        const auto& s=l.scripts[index];
        for(std::size_t p=2;p+6<=s.words.size();++p) {
            if(s.words[p]!=0xd9 || s.words[p-2]!=0xb1 || s.words[p-1]!=site.entry.dpsx_offset) continue;
            ActorD9Descriptor d; ActorInstantiationError failure;
            if(decode_actor_d9(l,std::uint32_t(index),std::uint32_t(p),s.words[p-1],d,&failure)!=ActorInstantiationStatus::Ok ||
               d.parameter_count!=5 || d.local_count!=16 || d.trigger_count_raw!=3 || d.extra_raw || d.collision_words_raw)
                return fail(StreamProgramStatus::Unsupported,"Stream literal D9 descriptor differs");
            site.literal_spawns.push_back(d);
        }
    }
    output=std::move(site); return StreamProgramStatus::Present;
}
} // namespace hp1native
