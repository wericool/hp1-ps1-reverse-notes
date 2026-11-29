#include "harry_idle_table.h"
#include "actor_message_handlers.h"
#include <algorithm>
#include <fstream>

namespace hp1native {
struct HarryIdleTableAccess {
    static bool ready(const HarryIdleTableProfile& p){return p.ready_;}
    static std::uint64_t source(const HarryIdleTableProfile& p){return p.source_hash_;}
    static std::int32_t actor(const HarryIdleTableProfile& p){return p.actor_id_;}
    static const ActorScriptEntry& entry(const HarryIdleTableProfile& p){return p.entry_;}
    static const auto& parameters(const HarryIdleTableProfile& p){return p.parameters_;}
    static const auto& headers(const HarryIdleTableProfile& p){return p.headers_;}
    static const auto& clips(const HarryIdleTableProfile& p){return p.clips_;}
};
namespace {
constexpr std::array<unsigned,6> locals{2,3,4,5,8,10};
constexpr std::array<unsigned,6> operands{0x34b4,0x34e4,0x3514,0x3544,0x3574,0x35a4};
bool refuse(std::string& e,const char* m){e=m;return false;}
std::uint32_t word(const std::uint8_t* p){return std::uint32_t(p[0])|(std::uint32_t(p[1])<<8)|(std::uint32_t(p[2])<<16)|(std::uint32_t(p[3])<<24);}
std::uint64_t hash(const std::uint8_t* b,std::size_t n){std::uint64_t h=14695981039346656037ULL;while(n--)h=(h^*b++)*1099511628211ULL;return h;}
bool same_entry(const ActorScriptEntry& a,const ActorScriptEntry& b){return a.script_index==b.script_index&&a.word_offset==b.word_offset&&a.dpsx_offset==b.dpsx_offset;}
bool parameter_source(const CastleHubLevelRecords& l,const LevelActorRecord& a){
    const auto bytes=std::uint64_t(l.parameters.size())*4;
    if(l.map_offset>l.dpsx.size()||bytes+4>l.map_offset||a.offset>l.dpsx.size()||a.raw.size()>l.dpsx.size()-a.offset||
       !std::equal(a.raw.begin(),a.raw.end(),l.dpsx.begin()+a.offset))return false;
    const auto start=l.map_offset-static_cast<std::uint32_t>(bytes);
    if(word(l.dpsx.data()+start-4)!=l.parameters.size()||a.parameters.size()!=11||
       word(a.raw.data()+28)!=11||a.parameters_byte_offset<0||(a.parameters_byte_offset&3)||
       word(a.raw.data()+32)!=std::uint32_t(a.parameters_byte_offset))return false;
    for(std::size_t i=0;i<l.parameters.size();++i)
        if(word(l.dpsx.data()+start+i*4)!=std::uint32_t(l.parameters[i]))return false;
    const auto first=std::uint32_t(a.parameters_byte_offset)/4;
    if(first>l.parameters.size()||11>l.parameters.size()-first)return false;
    for(unsigned i=0;i<11;++i)if(a.parameters[i]!=l.parameters[first+i])return false;
    return word(a.raw.data()+24)==a.entry_offset&&word(a.raw.data()+36)==108&&word(a.raw.data()+40)==35;
}
}
bool prepare_harry_idle_table_producer(const std::filesystem::path& exe,const CastleHubLevelRecords& l,
    HarryIdleTableProfile& out,std::string& e){
    HarryMessageServiceSite site;
    if(discover_harry_message_service(l,site,e)!=HarryMessageServicePresence::Present)return false;
    const auto& a=l.actors[static_cast<std::size_t>(site.actor_id)];
    if(!parameter_source(l,a))return refuse(e,"Harry idle table original parameter provenance differs");
    const auto& s=l.scripts[site.entry.script_index];
    std::uint64_t h=14695981039346656037ULL;
    for(unsigned at=0x3444;at<0x35c4;++at){
        const bool operand=std::any_of(operands.begin(),operands.end(),[at](unsigned p){return at>=p&&at<p+4;});
        h=(h^(operand?0:l.dpsx[s.payload.offset+at]))*1099511628211ULL;
    }
    if(h!=0xf8edf17c6c5adff9ULL)return refuse(e,"Harry idle table complete producer code differs");
    if(hash(l.dpsx.data()+s.payload.offset+0x390c,0x38)!=0x316c06130c15c79cULL||
       hash(l.dpsx.data()+s.payload.offset+0x39bc,0x34)!=0xbcebfd18cb4561b9ULL)
        return refuse(e,"Harry idle table membership/lookup caller source differs");
    HarryIdleTableProfile next;next.actor_id_=site.actor_id;next.entry_=site.entry;
    std::copy(a.parameters.begin(),a.parameters.end(),next.parameters_.begin());
    for(unsigned i=0;i<6;++i){
        const auto enabled=a.parameters[locals[i]];
        if(enabled!=0&&enabled!=4096)return refuse(e,"Harry idle table enable parameter unsupported");
        next.headers_[i]=s.words[operands[i]/4];
        if(!enabled)continue; // source branch does not fetch this B1 operand
        bool found=false;
        for(std::size_t j=0;j<l.animations.size();++j){const auto& clip=l.animations[j];
            if(clip.entire.offset!=next.headers_[i])continue;
            if(found||clip.entire.offset>l.dpsx.size()||clip.entire.size>l.dpsx.size()-clip.entire.offset||
               clip.entire.size<48||word(l.dpsx.data()+clip.entire.offset+8)!=clip.total_frames)
                return refuse(e,"Harry idle table own clip provenance differs");
            found=true;next.clips_[i]=static_cast<std::uint32_t>(j);
        }
        if(!found)return refuse(e,"Harry idle table enabled scene reference has no own clip");
    }
    std::ifstream file(exe,std::ios::binary|std::ios::ate);
    if(!file||file.tellg()!=0x69800)return refuse(e,"Harry idle table original executable unavailable/different");
    std::vector<std::uint8_t> bytes(0x69800);file.seekg(0);
    if(!file.read(reinterpret_cast<char*>(bytes.data()),static_cast<std::streamsize>(bytes.size()))||
       hash(bytes.data(),bytes.size())!=0x01ac5fbd8197d1c9ULL)
        return refuse(e,"Harry idle table original executable source differs");
    next.source_hash_=hash(l.dpsx.data(),l.dpsx.size());next.ready_=true;out=next;e.clear();return true;
}
bool initialize_harry_idle_table_producer(const HarryIdleTableProfile& p,const CastleHubLevelRecords& l,
    bool admitted,const HarryIdleTableCapacity& capacity,ActorInstance& actor,
    HarryIdleTableState& state,NativeRandomState& random,std::string& e){
    using A=HarryIdleTableAccess;
    HarryMessageServiceSite site;
    if(!A::ready(p)||hash(l.dpsx.data(),l.dpsx.size())!=A::source(p)||
       discover_harry_message_service(l,site,e)!=HarryMessageServicePresence::Present||
       site.actor_id!=A::actor(p)||!same_entry(site.entry,A::entry(p)))
        return refuse(e,"Harry idle table current source/profile differs");
    const auto& record=l.actors[static_cast<std::size_t>(site.actor_id)];
    if(!parameter_source(l,record)||!std::equal(record.parameters.begin(),record.parameters.end(),A::parameters(p).begin()))
        return refuse(e,"Harry idle table current parameters differ");
    for(unsigned i=0;i<6;++i)if(A::parameters(p)[locals[i]]){
        const auto id=A::clips(p)[i];
        if(id>=l.animations.size())return refuse(e,"Harry idle table current own clip index differs");
        const auto& clip=l.animations[id];
        if(clip.entire.offset!=A::headers(p)[i]||clip.entire.offset>l.dpsx.size()||
           clip.entire.size>l.dpsx.size()-clip.entire.offset||clip.entire.size<48||
           word(l.dpsx.data()+clip.entire.offset+8)!=clip.total_frames)
            return refuse(e,"Harry idle table current own clip provenance differs");
    }
    if(!admitted||!capacity.available||capacity.actor_id!=site.actor_id||!capacity.generation||capacity.words!=7)
        return refuse(e,"Harry idle table startup/seven-word owned capacity unadmitted");
    if(state.initialized||actor.actor_id!=site.actor_id||!same_entry(actor.entry,site.entry)||
       !actor.normal_defaults_initialized||actor.construction_pool!=ActorInstance::ConstructionPool::Normal||
       actor.locals.size()!=108||actor.locals[26]||actor.locals[28]||actor.locals[27]||
       !std::equal(A::parameters(p).begin(),A::parameters(p).end(),actor.locals.begin()))
        return refuse(e,"Harry idle table fresh normal actor/lifetime differs");
    auto next_actor=actor;auto next_random=random;HarryIdleTableState next;
    next.initialized=true;next.actor_id=site.actor_id;next.generation=capacity.generation;next.source_hash=A::source(p);
    for(unsigned i=0;i<6;++i)if(A::parameters(p)[locals[i]]){
        next_actor.locals[locals[i]]=static_cast<std::int32_t>((next.count+1)*4096);
        next.source_words[next.count+1]=A::headers(p)[i];next.clips[next.count]=A::clips(p)[i];++next.count;
    }
    next.source_words[0]=next.count*4096;
    std::uint32_t draw=0;
    if(next.count&&!next_native_random15(next_random,draw))return refuse(e,"Harry idle table BD native RNG unavailable/exhausted");
    // BD uses AND for power-of-two ranges, remainder otherwise; all supported
    // ranges are <=65535, so exactly one15-bit draw. AB clears low12 bits.
    next.index=next.count?(draw%(next.count*4096))/4096:0;
    next.rng_draw_after=next_random.draws;next_actor.locals[27]=static_cast<std::int32_t>(next.index*4096);
    next_actor.locals[28]=static_cast<std::int32_t>(next.count*4096);
    actor=std::move(next_actor);state=next;random=next_random;e.clear();return true;
}
namespace {
bool validate_table(const HarryIdleTableProfile& p,const CastleHubLevelRecords& l,
    const HarryIdleTableCapacity& capacity,const HarryIdleTableState& table,std::string& e){
    using A=HarryIdleTableAccess;
    HarryMessageServiceSite site;
    if(!A::ready(p)||hash(l.dpsx.data(),l.dpsx.size())!=A::source(p)||
       discover_harry_message_service(l,site,e)!=HarryMessageServicePresence::Present||
       site.actor_id!=A::actor(p)||!same_entry(site.entry,A::entry(p)))
        return refuse(e,"Harry idle lookup current owned source differs");
    const auto& record=l.actors[static_cast<std::size_t>(site.actor_id)];
    if(!parameter_source(l,record)||!std::equal(record.parameters.begin(),record.parameters.end(),A::parameters(p).begin()))
        return refuse(e,"Harry idle lookup current parameter provenance differs");
    if(!capacity.available||capacity.words!=7||!capacity.generation||
       capacity.actor_id!=site.actor_id||!table.initialized||
       table.actor_id!=site.actor_id||table.generation!=capacity.generation||table.source_hash!=A::source(p))
        return refuse(e,"Harry idle lookup owned allocation/lifetime differs");
    std::array<std::uint32_t,7> headers{};std::array<std::uint32_t,6> clips{};unsigned count=0;
    for(unsigned i=0;i<6;++i)if(A::parameters(p)[locals[i]]){
        const auto id=A::clips(p)[i];
        if(id>=l.animations.size())return refuse(e,"Harry idle lookup own clip index differs");
        const auto& clip=l.animations[id];
        if(clip.entire.offset!=A::headers(p)[i]||clip.entire.offset>l.dpsx.size()||
           clip.entire.size>l.dpsx.size()-clip.entire.offset||clip.entire.size<48||
           word(l.dpsx.data()+clip.entire.offset+8)!=clip.total_frames)
            return refuse(e,"Harry idle lookup own current clip provenance differs");
        headers[count+1]=A::headers(p)[i];clips[count]=id;++count;
    }
    headers[0]=count*4096;
    if(table.count!=count||table.source_words!=headers||table.clips!=clips)
        return refuse(e,"Harry idle lookup table differs from its own producer");
    return true;
}
}
bool find_harry_idle_table_member(const HarryIdleTableProfile& p,const CastleHubLevelRecords& l,
    const HarryIdleTableCapacity& capacity,const HarryIdleTableState& table,
    const ActorResourceReference* current,std::uint32_t& output,std::string& e){
    if(!validate_table(p,l,capacity,table,e))return false;
    std::uint32_t index=0;
    if(table.count&&current){
        if(current->kind!=ActorResourceReference::Kind::Animation||current->index>=l.animations.size()||
           l.animations[current->index].entire.offset!=current->dpsx_offset)
            return refuse(e,"Harry idle membership current animation reference differs");
        for(unsigned i=0;i<table.count;++i)if(table.source_words[i+1]==current->dpsx_offset){index=(i+1)*4096;break;}
    }
    output=index;e.clear();return true;
}
bool select_harry_idle_table_clip(const HarryIdleTableProfile& p,const CastleHubLevelRecords& l,
    const HarryIdleTableCapacity& capacity,const HarryIdleTableState& table,
    std::uint32_t current,HarryIdleTableSelection& output,std::string& e){
    if(!validate_table(p,l,capacity,table,e))return false;
    // Native bounded consumer excludes fractional/out-of-range pointer arithmetic.
    // No empty-table selection is inferred from local27=0.
    if((current&4095u)||!table.count||(current>>12)>=table.count)
        return refuse(e,"Harry idle table selected index unsupported/outside current allocation");
    HarryIdleTableSelection next;next.actor_id=table.actor_id;next.generation=table.generation;
    next.source_hash=table.source_hash;next.selected_index=current>>12;
    next.clip={ActorResourceReference::Kind::Animation,table.clips[next.selected_index],table.source_words[next.selected_index+1]};
    output=next;e.clear();return true;
}
}
