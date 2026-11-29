#include "harry_null_idle_entry.h"
#include "actor_message_handlers.h"
#include <algorithm>
#include <fstream>
namespace hp1native {
struct HarryNullIdleEntryAccess {
    static bool ready(const HarryNullIdleEntryProfile& p){return p.ready_;}
    static auto hash(const HarryNullIdleEntryProfile& p){return p.source_hash_;}
    static auto actor(const HarryNullIdleEntryProfile& p){return p.actor_id_;}
    static const auto& entry(const HarryNullIdleEntryProfile& p){return p.entry_;}
};
namespace {
using V=hp1_native::gameplay::ValueKind;
std::uint64_t hash(const std::uint8_t* p,std::size_t n){std::uint64_t h=14695981039346656037ULL;while(n--)h=(h^*p++)*1099511628211ULL;return h;}
std::uint32_t word(const std::uint8_t* p){return std::uint32_t(p[0])|(std::uint32_t(p[1])<<8)|(std::uint32_t(p[2])<<16)|(std::uint32_t(p[3])<<24);}
bool fail(std::string& e,const char* m){e=m;return false;}
bool same(ActorAnimationContextOwner a,ActorAnimationContextOwner b){return a.actor_id>=0&&a.lifetime&&a.actor_id==b.actor_id&&a.lifetime==b.lifetime;}
bool same(HarrySceneReferenceOwner a,HarrySceneReferenceOwner b){return a.scene&&a.generation&&a.scene==b.scene&&a.generation==b.generation;}
bool entry(const ActorScriptEntry& a,const ActorScriptEntry& b){return a.script_index==b.script_index&&a.word_offset==b.word_offset&&a.dpsx_offset==b.dpsx_offset;}
bool null(const ActorAnimationLayerReference& r){return r.kind==ActorAnimationLayerReference::Kind::Null&&!r.archive_clip&&!r.source_header;}
bool source(const CastleHubLevelRecords& l,HarryMessageServiceSite& site,std::string& e){
    if(discover_harry_message_service(l,site,e)!=HarryMessageServicePresence::Present)return false;
    const auto& a=l.actors[static_cast<std::size_t>(site.actor_id)];const auto& s=l.scripts[site.entry.script_index];
    if(a.raw.size()<44||a.offset>l.dpsx.size()||a.raw.size()>l.dpsx.size()-a.offset||
       !std::equal(a.raw.begin(),a.raw.end(),l.dpsx.begin()+a.offset)||word(a.raw.data()+24)!=site.entry.dpsx_offset||
       word(a.raw.data()+36)!=108||word(a.raw.data()+40)!=35||s.words.size()<0x35fc/4)
        return fail(e,"Harry NULL-entry owned raw source differs");
    for(unsigned at:{0x1298u,0x12a8u,0x12bcu})
        if(s.words[at/4-1]!=0xb1||s.words[at/4]>=l.dpsx.size())return fail(e,"Harry NULL-entry own B1 identity differs");
    std::uint64_t h=14695981039346656037ULL;
    for(unsigned at=0x11b8;at<0x12f4;++at){
        const bool operand=(at>=0x1298&&at<0x129c)||(at>=0x12a8&&at<0x12ac)||(at>=0x12bc&&at<0x12c0);
        h=(h^(operand?0:l.dpsx[s.payload.offset+at]))*1099511628211ULL;
    }
    if(h!=0xa33e1ad952eb53cfULL||hash(l.dpsx.data()+s.payload.offset+0x1f4,0x27c-0x1f4)!=0xd962a7bf7328313fULL||
       s.words[0x35ec/4]!=0x000c0004||s.words[0x35f0/4]!=0xf2ff0017||
       s.words[0x35f4/4]!=0x08df0016||s.words[0x35f8/4]!=0xf6ef0011)
        return fail(e,"Harry NULL-entry complete leaf/mode-dispatch source differs");
    return true;
}
}
bool prepare_harry_null_idle_entry(const std::filesystem::path& exe,const CastleHubLevelRecords& l,
    HarryNullIdleEntryProfile& p,std::string& e){
    e.clear();HarryMessageServiceSite site;if(!source(l,site,e))return false;
    std::ifstream f(exe,std::ios::binary|std::ios::ate);
    if(!f||f.tellg()!=0x69800)return fail(e,"Original NULL-entry executable unavailable/different");
    std::vector<std::uint8_t> bytes(0x69800);f.seekg(0);
    if(!f.read(reinterpret_cast<char*>(bytes.data()),bytes.size())||hash(bytes.data(),bytes.size())!=0x01ac5fbd8197d1c9ULL)
        return fail(e,"Original NULL-entry executable source differs");
    HarryNullIdleEntryProfile next;next.ready_=true;next.source_hash_=hash(l.dpsx.data(),l.dpsx.size());
    next.actor_id_=site.actor_id;next.entry_=site.entry;p=next;return true;
}
bool enter_harry_owned_null_idle(const HarryNullIdleEntryProfile& p,const CastleHubLevelRecords& l,
    const HarryNullIdleEntryCall& c,const ActorAnimationContextOwnerObservation& owner,
    const OwnedActorBaseAnimation& base,const ActorBaseAnimationObservation& observed,
    const HarrySceneReferences& refs,ActorInstance& actor,hp1_native::gameplay::ActorState& state,
    hp1_native::gameplay::Globals& globals,HarryNullIdleEntryLedger& ledger,
    HarryNullIdleEntryResult& output,std::string& e){
    e.clear();HarryMessageServiceSite site;
    if(!HarryNullIdleEntryAccess::ready(p)||hash(l.dpsx.data(),l.dpsx.size())!=HarryNullIdleEntryAccess::hash(p)||
       !source(l,site,e)||site.actor_id!=HarryNullIdleEntryAccess::actor(p)||!entry(site.entry,HarryNullIdleEntryAccess::entry(p)))
        return fail(e,"Harry NULL-entry current private source profile differs");
    if(!c.observed||!c.admitted||!c.startup_chain_admitted||!c.dispatch_observed||!c.sequence||
       c.call_site!=0x35f8||c.callee!=0x11b8||c.return_site!=0x35fc)
        return fail(e,"Harry NULL-entry actual startup/call/dispatch unadmitted");
    if(!owner.observed||!same(owner.current,c.owner)||!same(base.owner,c.owner)||c.owner.actor_id!=site.actor_id||
       actor.actor_id!=site.actor_id||!entry(actor.entry,site.entry)||!actor.normal_defaults_initialized||
       actor.construction_pool!=ActorInstance::ConstructionPool::Normal||actor.locals.size()!=108||state.local_count!=108)
        return fail(e,"Harry NULL-entry current owned actor lifetime differs");
    if(!base.constructor_null_observed||!null(base.reference)||!base.rate.known||base.rate.value!=4096||
       !base.clock_visited||base.last_clock_quantum!=c.quantum||c.sequence<=base.last_call_sequence||!observed.observed||!same(observed.owner,c.owner)||
       !observed.no_intervening_base_writer||!null(observed.reference)||observed.last_base_call_sequence!=base.last_call_sequence||
       !observed.flags_observed||observed.flags_9c!=c.flags_9c||actor.flags_9c!=c.flags_9c||state.flags!=c.flags_9c||
       !observed.rate_observed||observed.rate!=base.rate.value)
        return fail(e,"Harry NULL-entry same-update current base/flags/rate provenance differs");
    if(ledger.visited&&(!same(ledger.owner,c.owner)||c.sequence<=ledger.last_sequence||c.quantum<=ledger.last_quantum))
        return fail(e,"Harry NULL-entry visit repeated/out of order");
    if(!ledger.visited&&(ledger.owner.actor_id!=-1||ledger.owner.lifetime||ledger.last_sequence||ledger.last_quantum))
        return fail(e,"Harry NULL-entry fresh visit ledger malformed");
    if(state.cursor!=0x11b8/4||state.wait||!state.stack_size||state.stack_size>state.stack.size())
        return fail(e,"Harry NULL-entry actual source cursor/return stack differs");
    const auto top=state.stack_size-1;
    if(state.stack_kind[top]!=V::ScriptReturn||state.stack_script[top]!=l.scripts[site.entry.script_index].payload.offset||state.stack[top]!=0x35fc/4)
        return fail(e,"Harry NULL-entry typed own return differs");
    if(globals.values[31]||globals.values[148]||actor.locals[12]!=4096||state.locals[12]!=4096)
        return fail(e,"Harry NULL-entry reset/custom/mode continuation unsupported");
    for(unsigned local:{11u,12u,15u})
        if(actor.locals[local]!=state.locals[local]||state.local_kind[local]!=V::Integer||state.local_script[local])
            return fail(e,"Harry NULL-entry scalar local aliases differ");
    if(!refs.initialized||refs.actor_id!=site.actor_id||!same(refs.owner,c.scene))return fail(e,"Harry NULL-entry current scene identity differs");
    const auto& words=l.scripts[site.entry.script_index].words;
    for(unsigned local:{68u,73u,74u,75u}){
        const auto i=local-67;const auto& ref=refs.locals[i];const auto at=0x2f14u+i*12;
        if(!ref.observed||!same(ref.owner,refs.owner)||ref.local!=local||ref.source_store!=at+4||
           ref.resource_offset!=words[at/4]||ref.resource_offset>=l.dpsx.size()||
           std::uint32_t(ref.storage)!=ref.resource_offset||actor.locals[local]!=ref.storage||state.locals[local]!=ref.storage||
           state.local_kind[local]!=V::SceneReference||state.local_script[local])
            return fail(e,"Harry NULL-entry typed scene-local reference differs");
    }
    auto a=actor;auto s=state;auto g=globals;
    a.flags_9c&=~8u;s.flags&=~8u;
    a.locals[11]=s.locals[11]=s.locals[12];g.values[14]=g.values[43]=0;a.locals[15]=s.locals[15]=0;
    --s.stack_size;s.cursor=0x35fc/4;
    HarryNullIdleEntryLedger next;next.visited=true;next.owner=c.owner;next.last_sequence=c.sequence;next.last_quantum=c.quantum;
    HarryNullIdleEntryResult result;result.owner=c.owner;result.sequence=c.sequence;result.quantum=c.quantum;
    result.source_call=0x35f8;result.source_return=0x35fc;result.playing_cleared=true;
    actor=std::move(a);state=s;globals=g;ledger=next;output=result;return true;
}
}
