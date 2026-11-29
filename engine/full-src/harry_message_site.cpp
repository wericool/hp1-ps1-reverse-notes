#include "actor_message_handlers.h"
#include <algorithm>
#include <cstring>
namespace hp1native { namespace {
std::uint64_t fnv(const std::uint8_t* p,std::size_t count){std::uint64_t h=14695981039346656037ull;while(count--)h=(h^*p++)*1099511628211ull;return h;}
std::int32_t signed_word(std::uint32_t bits){std::int32_t v;std::memcpy(&v,&bits,4);return v;}
} // namespace
HarryMessageServicePresence discover_harry_message_service(const CastleHubLevelRecords& l,
    HarryMessageServiceSite& output,std::string& error){
    error.clear();
    const auto fail=[&](HarryMessageServicePresence s,const char* why){error=why;return s;};
    constexpr char name[]="HarryPotter";
    for(std::size_t i=0;i<l.scripts.size();++i){const auto& s=l.scripts[i];
        if(s.payload.size%4||s.words.size()!=s.payload.size/4||s.payload.offset>l.dpsx.size()||s.payload.size>l.dpsx.size()-s.payload.offset)
            return fail(HarryMessageServicePresence::InvalidLevel,"Harry message own bank extent differs");
        for(std::size_t j=0;j<s.words.size();++j)for(unsigned b=0;b<4;++b)
            if(std::uint8_t(s.words[j]>>(b*8))!=l.dpsx[s.payload.offset+j*4+b])
                return fail(HarryMessageServicePresence::InvalidLevel,"Harry message word provenance differs");
        for(std::size_t j=0;j<i;++j){const auto& t=l.scripts[j];
            if(s.payload.size&&t.payload.size&&std::uint64_t(s.payload.offset)<std::uint64_t(t.payload.offset)+t.payload.size&&
               std::uint64_t(t.payload.offset)<std::uint64_t(s.payload.offset)+s.payload.size)
                return fail(HarryMessageServicePresence::InvalidLevel,"Harry message bank extents overlap");
        }
    }
    HarryMessageServiceSite site;bool found=false;
    for(std::size_t i=0;i<l.scripts.size();++i){const auto& s=l.scripts[i];
        const auto begin=l.dpsx.begin()+s.payload.offset,end=begin+s.payload.size;
        bool named=false;
        for(auto at=begin;at!=end;){const auto hit=std::search(at,end,name,name+sizeof(name));
            if(hit==end)break;
            if(hit==begin||*(hit-1)==0){named=true;break;}at=hit+1;
        }
        for(std::size_t at=0;!named&&at+3<=s.words.size();++at){
            if(s.words[at]!=0xcf||s.words[at+1]!=0xe2)continue;
            const auto meta=std::int64_t(at*4+12)+signed_word(s.words[at+2]);
            if(meta>=0&&std::uint64_t(meta)+sizeof(name)<=s.payload.size&&
               !std::memcmp(l.dpsx.data()+s.payload.offset+meta,name,sizeof(name)))named=true;
        }
        // Complete supported registration window also identifies a damaged-name
        // candidate; such a bank must refuse rather than appear absent.
        const bool shaped=s.words.size()>=0x3348/4&&
            fnv(l.dpsx.data()+s.payload.offset+0x3330,0x18)==0x382c4bfa13fc9b4cull;
        if(!named&&!shaped)continue;
        if(found)return fail(HarryMessageServicePresence::Ambiguous,"Multiple Harry message program banks");
        if(s.payload.size!=22908)return fail(HarryMessageServicePresence::UnsupportedProgram,"Harry message named program size differs");
        const auto* bytes=l.dpsx.data()+s.payload.offset;
        if(fnv(bytes+0x90,0x18)!=0x4af041c9ff96ea5dull||
           fnv(bytes+0x2bec,0x3c)!=0xb82813a389f22294ull||
           fnv(bytes+0x3330,0x18)!=0x382c4bfa13fc9b4cull||
           fnv(bytes+0x2f04,0xc)!=0x1eadd39f287a3bd4ull)
            return fail(HarryMessageServicePresence::UnsupportedProgram,"Harry message complete common windows differ");
        const auto metadata=std::int64_t(0x2f10)+signed_word(s.words[0x2f0c/4]);
        if(metadata<0||std::uint64_t(metadata)+sizeof(name)>s.payload.size||std::memcmp(bytes+metadata,name,sizeof(name)))
            return fail(HarryMessageServicePresence::UnsupportedProgram,"Harry message own CF metadata differs");
        ActorInstantiationError e;
        if(resolve_actor_script_entry(l,s.payload.offset+0x2f04,site.entry,&e)!=ActorInstantiationStatus::Ok||site.entry.script_index!=i)
            return fail(HarryMessageServicePresence::InvalidLevel,"Harry message CF entry ownership differs");
        site.payload=s.payload.offset;site.metadata_dpsx=s.payload.offset+static_cast<std::uint32_t>(metadata);
        for(unsigned k=0;k<2;++k){const auto at=std::uint32_t(0x3330+k*12)/4;
            const auto record=std::int64_t(at)+2+signed_word(s.words[at+1]);
            if(s.words[at]!=0xc||s.words[at+2]!=12+k||record<0||std::uint64_t(record)+3>s.words.size())
                return fail(HarryMessageServicePresence::UnsupportedProgram,"Harry message own registration record differs");
            const auto callback=std::int64_t(at)+2+signed_word(s.words[static_cast<std::size_t>(record)+2]);
            if(callback<0||std::uint64_t(callback)>=s.words.size()||s.words[static_cast<std::size_t>(record)]!=8)
                return fail(HarryMessageServicePresence::UnsupportedProgram,"Harry message own callback differs");
            auto& r=site.registrations[k];r.slot=s.words[at+2];r.message=s.words[static_cast<std::size_t>(record)+1];
            if(resolve_actor_script_entry(l,s.payload.offset+at*4,r.create_site,&e)!=ActorInstantiationStatus::Ok||
               resolve_actor_script_entry(l,s.payload.offset+static_cast<std::uint32_t>(callback)*4,r.callback,&e)!=ActorInstantiationStatus::Ok||
               r.create_site.script_index!=i||r.callback.script_index!=i)
                return fail(HarryMessageServicePresence::InvalidLevel,"Harry message registration ownership differs");
        }
        found=true;
    }
    if(!found)return fail(HarryMessageServicePresence::Absent,"Harry message program absent from every map bank");
    for(std::size_t i=0;i<l.actors.size();++i){const auto& a=l.actors[i];
        if(a.script_index!=site.entry.script_index||a.entry_byte_offset!=site.entry.word_offset*4)continue;
        if(site.actor_id!=-1)return fail(HarryMessageServicePresence::Ambiguous,"Multiple Harry message static owners");
        if(a.entry_offset!=site.entry.dpsx_offset||a.locals!=108||a.triggers!=35||(a.flags&0x400))
            return fail(HarryMessageServicePresence::UnsupportedProgram,"Harry message static constructor differs");
        site.actor_id=static_cast<std::int32_t>(i);site.local_count=a.locals;site.inbox_count=a.triggers;
    }
    if(site.actor_id<0)return fail(HarryMessageServicePresence::UnsupportedProgram,"Harry message program has no static owner");
    output=std::move(site);return HarryMessageServicePresence::Present;
}
} // namespace hp1native
