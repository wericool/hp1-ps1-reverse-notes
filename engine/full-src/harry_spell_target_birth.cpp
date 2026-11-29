#include "harry_spell_target_birth.h"
#include "actor_message_handlers.h"
#include <algorithm>
#include <cstring>
#include <fstream>
namespace hp1native {
struct HarrySpellTargetBirthAccess {
    static bool ready(const HarrySpellTargetBirthProfile& p){return p.ready_;}
    static auto hash(const HarrySpellTargetBirthProfile& p){return p.source_hash_;}
    static auto parent(const HarrySpellTargetBirthProfile& p){return p.parent_id_;}
    static const auto& entry(const HarrySpellTargetBirthProfile& p){return p.parent_entry_;}
    static const auto& descriptor(const HarrySpellTargetBirthProfile& p){return p.descriptor_;}
};
namespace {
bool fail(std::string& e,const char* m){e=m;return false;}
std::uint64_t hash(const std::uint8_t* p,std::size_t n){std::uint64_t h=14695981039346656037ULL;while(n--)h=(h^*p++)*1099511628211ULL;return h;}
std::uint32_t word(const std::uint8_t* p){return std::uint32_t(p[0])|(std::uint32_t(p[1])<<8)|(std::uint32_t(p[2])<<16)|(std::uint32_t(p[3])<<24);}
bool entry(const ActorScriptEntry& a,const ActorScriptEntry& b){return a.script_index==b.script_index&&a.word_offset==b.word_offset&&a.dpsx_offset==b.dpsx_offset;}
bool source(const CastleHubLevelRecords& l,HarryMessageServiceSite& site,ActorD9Descriptor& d,std::string& e){
    if(discover_harry_message_service(l,site,e)!=HarryMessageServicePresence::Present)return false;
    const auto& a=l.actors[static_cast<std::size_t>(site.actor_id)];const auto& s=l.scripts[site.entry.script_index];
    if(a.raw.size()<44||a.offset>l.dpsx.size()||a.raw.size()>l.dpsx.size()-a.offset||
       !std::equal(a.raw.begin(),a.raw.end(),l.dpsx.begin()+a.offset)||word(a.raw.data()+24)!=site.entry.dpsx_offset||
       word(a.raw.data()+36)!=108||word(a.raw.data()+40)!=35||s.words.size()<0x3130/4)
        return fail(e,"Harry SpellTarget own raw actor source differs");
    constexpr std::uint32_t fixed[]{0xb1,0,0xd9,0,14,0,0,0};
    for(unsigned i=0;i<8;++i)if(i!=1&&s.words[0x3110/4+i]!=fixed[i])return fail(e,"Harry SpellTarget own complete D9 site differs");
    ActorInstantiationError failure;
    if(decode_actor_d9(l,site.entry.script_index,0x3118/4,s.words[0x3114/4],d,&failure)!=ActorInstantiationStatus::Ok)
        return fail(e,"Harry SpellTarget own D9 target/descriptor differs");
    const auto& child=l.scripts[d.entry.script_index];const auto at=d.entry.word_offset;
    if(at+3>child.words.size()||child.words[at]!=0xcf)return fail(e,"Harry SpellTarget child CF entry differs");
    std::int32_t displacement;std::memcpy(&displacement,&child.words[at+2],4);
    const auto name=std::int64_t((at+3)*4)+displacement;constexpr char expected[]="SpellTarget";
    if(name<0||std::uint64_t(name)+sizeof(expected)>child.payload.size)return fail(e,"Harry SpellTarget child debug identity extent differs");
    for(unsigned i=0;i<sizeof(expected);++i){const auto offset=std::size_t(name)+i;
        if(std::uint8_t(child.words[offset/4]>>((offset%4)*8))!=std::uint8_t(expected[i]))return fail(e,"Harry SpellTarget child debug identity differs");}
    return true;
}
}
bool prepare_harry_spell_target_birth(const std::filesystem::path& exe,const CastleHubLevelRecords& l,
    HarrySpellTargetBirthProfile& p,std::string& e){
    e.clear();HarryMessageServiceSite site;ActorD9Descriptor d;if(!source(l,site,d,e))return false;
    std::ifstream f(exe,std::ios::binary|std::ios::ate);
    if(!f||f.tellg()!=0x69800)return fail(e,"Original SpellTarget birth executable unavailable/different");
    std::vector<std::uint8_t> bytes(0x69800);f.seekg(0);
    if(!f.read(reinterpret_cast<char*>(bytes.data()),bytes.size())||hash(bytes.data(),bytes.size())!=0x01ac5fbd8197d1c9ULL)
        return fail(e,"Original SpellTarget birth executable source differs");
    HarrySpellTargetBirthProfile next;next.ready_=true;next.source_hash_=hash(l.dpsx.data(),l.dpsx.size());
    next.parent_id_=site.actor_id;next.parent_entry_=site.entry;next.descriptor_=d;p=next;return true;
}
bool create_harry_spell_target_child(const HarrySpellTargetBirthProfile& p,const CastleHubLevelRecords& l,
    const HarrySpellTargetBirthCall& c,NativeActorRegistry& registry,hp1_native::gameplay::ActorState& state,
    HarrySpellTargetBirthResult& output,std::string& e){
    e.clear();HarryMessageServiceSite site;ActorD9Descriptor d;
    if(!HarrySpellTargetBirthAccess::ready(p)||hash(l.dpsx.data(),l.dpsx.size())!=HarrySpellTargetBirthAccess::hash(p)||
       !source(l,site,d,e)||site.actor_id!=HarrySpellTargetBirthAccess::parent(p)||!entry(site.entry,HarrySpellTargetBirthAccess::entry(p)))
        return fail(e,"Harry SpellTarget current private source profile differs");
    if(!c.observed||!c.admitted||!c.prior_startup_admitted||c.owner!=1||c.lifetime!=1||!c.sequence||c.source_call!=0x3118||c.parent_id!=site.actor_id)
        return fail(e,"Harry SpellTarget actual prior startup/call unadmitted");
    if(output.born)return fail(e,"Harry SpellTarget birth already committed");
    if(c.parent_id<0||std::size_t(c.parent_id)>=registry.last_child.size()||registry.last_child[std::size_t(c.parent_id)]!=-1)
        return fail(e,"Harry SpellTarget first D9 constructor-null parent DC unavailable");
    const auto* parent=find_native_actor(registry,c.parent_id);
    if(!parent||!entry(parent->entry,site.entry)||parent->construction_pool!=ActorInstance::ConstructionPool::Normal||
       !parent->normal_defaults_initialized||c.parent_id<0||std::size_t(c.parent_id)>=registry.normal_contexts.size())
        return fail(e,"Harry SpellTarget current owned normal parent unavailable");
    const auto& own=registry.normal_contexts[static_cast<std::size_t>(c.parent_id)];
    if(!own.allocated||!own.references_known||own.actor_id!=c.parent_id||own.owner!=c.owner||own.lifetime!=c.lifetime||!own.allocation_identity||
       own.payload_words!=parent->allocation_word_count)return fail(e,"Harry SpellTarget current parent lifetime differs");
    if(state.cursor!=0x3118/4||state.wait||parent->wait||state.position_q12!=parent->pose.position||state.local_count!=parent->locals.size()||state.local_count!=108||state.flags!=parent->flags_9c||
       state.flags_a0!=parent->flags_a0||!state.stack_size||state.stack_size>state.stack.size())
        return fail(e,"Harry SpellTarget actual parent cursor/state aliases differ");
    for(unsigned i=0;i<108;++i)if(state.locals[i]!=parent->locals[i])return fail(e,"Harry SpellTarget current parent local aliases differ");
    const auto top=state.stack_size-1;
    if(state.stack_kind[top]!=hp1_native::gameplay::ValueKind::SceneReference||state.stack_script[top]||
       std::uint32_t(state.stack[top])!=d.entry.dpsx_offset)
        return fail(e,"Harry SpellTarget typed own D9 target differs");
    // Copy before constructor/list commit: host allocation failures or any
    // registry refusal leave caller registry, ASL state and receipt untouched.
    try{
        auto pool=registry;auto next=state;ActorParentSnapshot snap;snap.available=true;snap.actor_id=parent->actor_id;
        snap.next_actor_id=parent->next_actor_id;snap.flags_a0=parent->flags_a0;snap.pose=parent->pose;snap.waypoints=parent->waypoints;
        std::int32_t id=-1;if(!spawn_native_actor(pool,l,d,snap,nullptr,0,id,e))return false;
        const auto* child=find_native_actor(pool,id);if(!child)return fail(e,"Harry SpellTarget child constructor commit unavailable");
        HarrySpellTargetBirthResult result;result.born=true;result.parent_id=c.parent_id;result.child_id=id;
        result.owner=c.owner;result.lifetime=c.lifetime;result.sequence=c.sequence;result.quantum=c.quantum;
        result.parent_next=d.next_source_word*4;result.child_entry=child->entry;
        result.child_state.local_count=child->locals.size();std::copy(child->locals.begin(),child->locals.end(),result.child_state.locals.begin());
        result.child_state.cursor=child->entry.word_offset;result.child_state.flags=child->flags_9c;result.child_state.flags_a0=child->flags_a0;
        result.child_state.position_q12=child->pose.position;result.child_state.wait=child->wait;
        next.cursor=d.next_source_word;--next.stack_size;
        registry=std::move(pool);state=next;output=result;return true;
    }catch(const std::exception& ex){e=ex.what();return false;}
}
}
